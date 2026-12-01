#include "HonorSession.hpp"
#include <nlohmann/json.hpp>
#ifdef _WIN32
#include "HonorStoreWindows.hpp"
#include <boost/filesystem/operations.hpp>
#include <wx/string.h>
#include <windows.h>
#include <shlobj.h>
#include <wincred.h>
#include <wincrypt.h>
#else
#include <wx/secretstore.h>
#endif

namespace Slic3r::HonorAccount {
namespace {
#ifdef _WIN32

constexpr std::size_t maximum_secret = 64 * 1800;
constexpr std::size_t maximum_protected_size = maximum_secret + 4096;

struct ProtectedBlob {
    DATA_BLOB value {};
    ~ProtectedBlob()
    {
        if (value.pbData) {
            SecureZeroMemory(value.pbData, value.cbData);
            LocalFree(value.pbData);
        }
    }
};

class NativeFile {
public:
    explicit NativeFile(HANDLE handle) : handle(handle) {}
    NativeFile(const NativeFile&) = delete;
    NativeFile& operator=(const NativeFile&) = delete;
    ~NativeFile() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
    HANDLE handle;
};

std::optional<std::string> legacy_value(const std::wstring& target)
{
    PCREDENTIALW credential = nullptr;
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) {
        if (GetLastError() == ERROR_NOT_FOUND) return {};
        throw Error(Failure::Protocol, "无法读取本机旧版安全凭据");
    }
    std::unique_ptr<CREDENTIALW, decltype(&CredFree)> data(credential, CredFree);
    if (!data || !data->CredentialBlob || data->CredentialBlobSize == 0)
        throw Error(Failure::Protocol, "本机旧版安全凭据不完整");
    return std::string(reinterpret_cast<const char*>(data->CredentialBlob), data->CredentialBlobSize);
}

struct LegacyIndex {
    unsigned count;
    std::string generation;
};

LegacyIndex legacy_index(const std::string& value)
{
    const auto index = nlohmann::json::parse(value, nullptr, false);
    if (index.is_object()) {
        const auto count = index.value("chunks", 65u);
        if (count == 0) return {0, {}};
        const auto generation = index.value("generation", "");
        if (count <= 64 && generation.size() == 64 &&
            generation.find_first_not_of("0123456789abcdef") == std::string::npos)
            return {count, generation};
    }
    throw Error(Failure::Protocol, "本机旧版安全凭据不完整");
}

class SystemStore final : public Store {
public:
    explicit SystemStore(const std::string& profile)
        : SystemStore(profile, local_directory(), legacy_value, [](const std::wstring& target) {
            return CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) != FALSE;
        })
    {}

    SystemStore(const std::string& profile, const boost::filesystem::path& directory,
        detail::ReadLegacyCredential read_legacy, detail::DeleteLegacyCredential delete_legacy)
        : m_profile(digest(profile)), m_directory(directory.empty() ? directory : directory / m_profile),
          m_read_legacy(std::move(read_legacy)), m_delete_legacy(std::move(delete_legacy))
    {}

    static boost::filesystem::path local_directory()
    {
        wchar_t root[MAX_PATH] = {};
        if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, root)))
            return boost::filesystem::path(root) / L"OrcaSlicer" / L"HonorAccount" / L"v2";
        return {};
    }

    std::optional<std::string> load(const std::string& key) override
    {
        if (const auto current = read(key)) return unpack(*current);
        std::optional<std::string> legacy;
        try {
            legacy = load_legacy(key);
        } catch (const std::exception&) {
            // Another instance can remove the legacy chunks after saving a
            // replacement or signing out. Read that record before reporting corruption.
            if (const auto current = read(key)) return unpack(*current);
            throw;
        }
        // Concurrent saves or sign-outs win over a migration.
        if (legacy && write(key, *legacy, false)) return legacy;
        if (const auto current = read(key)) return unpack(*current);
        return legacy;
    }

    bool save(const std::string& key, const std::string& value) override
    {
        if (!write(key, value, true)) return false;
        remove_legacy(key);
        return true;
    }

    bool erase(const std::string& key) override
    {
        // Persist deletion so an old credential cannot return via fallback.
        if (!write(key, {}, true)) return false;
        remove_legacy(key);
        return true;
    }

private:
    std::optional<std::string> load_legacy(const std::string& key) const
    {
        const auto target = legacy_target(key);
        const auto index = m_read_legacy(target);
        if (!index) return {};
        const auto record = legacy_index(*index);
        if (!record.count) return {};
        std::string value;
        for (unsigned i = 0; i < record.count; ++i) {
            const auto part = m_read_legacy(chunk_target(target, record, i));
            if (!part || part->size() > 1800)
                throw Error(Failure::Protocol, "本机旧版安全凭据不完整");
            value += *part;
        }
        return value;
    }

    std::wstring legacy_target(const std::string& key) const
    {
        return wxString::FromUTF8("OrcaSlicer/HONOR/" + m_profile + "/" + key).ToStdWstring();
    }

    static std::wstring chunk_target(const std::wstring& target, const LegacyIndex& index, unsigned part)
    {
        return target + L"/" + wxString::FromUTF8(index.generation).ToStdWstring() + L"/" + std::to_wstring(part);
    }

    void remove_legacy(const std::string& key) const
    {
        try {
            const auto target = legacy_target(key);
            const auto value = m_read_legacy(target);
            if (!value) return;
            const auto index = legacy_index(*value);
            if (m_delete_legacy(target))
                for (unsigned i = 0; i < index.count; ++i)
                    m_delete_legacy(chunk_target(target, index, i));
        } catch (...) {
            // The protected replacement or deletion has already been committed.
        }
    }

    boost::filesystem::path path(const std::string& key) const { return m_directory / (digest(key) + ".dpapi"); }

    DATA_BLOB context(std::string& entropy, const std::string& key) const
    {
        entropy = "OrcaSlicer/HONOR/v2/" + m_profile + "/" + key;
        return {DWORD(entropy.size()), reinterpret_cast<BYTE*>(entropy.data())};
    }

    static std::optional<std::string> unpack(const std::string& record)
    {
        if (record == std::string(1, '\0')) return {};
        if (!record.empty() && record[0] == '\1') return record.substr(1);
        throw Error(Failure::Protocol, "本机安全凭据格式无效");
    }

    std::optional<std::string> read(const std::string& key) const
    {
        if (m_directory.empty()) return {};
        const auto file = path(key);
        const NativeFile in(CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (in.handle == INVALID_HANDLE_VALUE) {
            const auto error = GetLastError();
            if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) return {};
            throw Error(Failure::Protocol, "无法读取本机安全凭据");
        }
        LARGE_INTEGER size {};
        if (!GetFileSizeEx(in.handle, &size) || size.QuadPart <= 0 ||
            std::uint64_t(size.QuadPart) > maximum_protected_size)
            throw Error(Failure::Protocol, "本机安全凭据格式无效");
        std::string encrypted(std::size_t(size.QuadPart), '\0');
        DWORD count = 0;
        if (!ReadFile(in.handle, encrypted.data(), DWORD(encrypted.size()), &count, nullptr) || count != encrypted.size())
            throw Error(Failure::Protocol, "无法读取本机安全凭据");

        std::string entropy;
        auto binding = context(entropy, key);
        DATA_BLOB source {DWORD(encrypted.size()), reinterpret_cast<BYTE*>(encrypted.data())};
        ProtectedBlob plain;
        if (!CryptUnprotectData(&source, nullptr, &binding, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &plain.value) ||
            plain.value.cbData == 0 || plain.value.cbData > maximum_secret + 1)
            throw Error(Failure::Protocol, "无法解密本机安全凭据");
        return std::string(reinterpret_cast<const char*>(plain.value.pbData), plain.value.cbData);
    }

    bool write(const std::string& key, const std::string& value, bool replace) const
    {
        if (m_directory.empty() || value.size() > maximum_secret) return false;
        boost::system::error_code ec;
        boost::filesystem::create_directories(m_directory, ec);
        if (ec) return false;

        std::string entropy;
        auto binding = context(entropy, key);
        std::string record(1, value.empty() ? '\0' : '\1');
        record += value;
        DATA_BLOB source {DWORD(record.size()), reinterpret_cast<BYTE*>(record.data())};
        ProtectedBlob encrypted;
        const bool protected_ok = CryptProtectData(&source, L"Honor Forge Studio", &binding, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &encrypted.value);
        SecureZeroMemory(record.data(), record.size());
        if (!protected_ok || encrypted.value.cbData > maximum_protected_size) return false;

        const auto file = path(key);
        auto temporary = file;
        temporary += "." + random_value().substr(0, 16) + ".tmp";
        bool complete = false;
        {
            const NativeFile out(CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
            if (out.handle == INVALID_HANDLE_VALUE) return false;
            DWORD count = 0;
            complete = WriteFile(out.handle, encrypted.value.pbData, encrypted.value.cbData, &count, nullptr) &&
                count == encrypted.value.cbData && FlushFileBuffers(out.handle);
        }
        const DWORD flags = MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0);
        if (complete && MoveFileExW(temporary.c_str(), file.c_str(), flags)) return true;
        DeleteFileW(temporary.c_str());
        return false;
    }

    std::string m_profile;
    boost::filesystem::path m_directory;
    detail::ReadLegacyCredential m_read_legacy;
    detail::DeleteLegacyCredential m_delete_legacy;
};

#else

class SystemStore final : public Store {
public:
    explicit SystemStore(const std::string& profile):m_prefix("OrcaSlicer/HONOR/"+digest(profile)+"/") {}
    std::optional<std::string> load(const std::string& key) override
    {
        auto index=read(key);if(!index)return {};
        auto j=nlohmann::json::parse(*index);const auto count=j.at("chunks").get<unsigned>();
        if(count>64)throw Error(Failure::Protocol,"本机安全凭据不完整");
        if(!count)return {};
        const auto generation=j.at("generation").get<std::string>();
        if(generation.size()!=64)throw Error(Failure::Protocol,"本机安全凭据不完整");
        std::string value;
        for(unsigned i=0;i<count;++i) {
            auto part=read(key+"/"+generation+"/"+std::to_string(i));
            if(!part)throw Error(Failure::Protocol,"本机安全凭据不完整");
            value+=*part;
        }
        return value;
    }
    bool save(const std::string& key,const std::string& value) override
    {
        // Windows Credential Manager caps each blob. Split UTF-8 as opaque
        // bytes, then atomically replace the small index only after all chunks
        // were saved. A failed rotation keeps the previous complete credential.
        const auto count=(value.size()+1799)/1800;
        if(count>64)return false;
        const auto previous=read(key);const auto generation=random_value();
        for(size_t i=0;i<count;++i)if(!write(key+"/"+generation+"/"+std::to_string(i),value.substr(i*1800,1800))) {
            cleanup(key,nlohmann::json{{"chunks",i},{"generation",generation}}.dump());return false;
        }
        const auto index=nlohmann::json{{"chunks",count},{"generation",generation}}.dump();
        if(!write(key,index)) {cleanup(key,index);return false;}
        if(previous)cleanup(key,*previous);
        return true;
    }
    bool erase(const std::string& key) override
    {
        auto previous=read(key);
        if(!previous)return wxSecretStore::GetDefault().IsOk();
        // Tombstone first: chunk deletion can fail without restoring an account.
        if(!write(key,"{\"chunks\":0,\"generation\":\"\"}"))return false;
        cleanup(key,*previous);return true;
    }
private:
    std::string m_prefix;
    std::optional<std::string> read(const std::string& key)
    {
        auto store=wxSecretStore::GetDefault();if(!store.IsOk())return {};
        wxString user;wxSecretValue secret;
        if(!store.Load(wxString::FromUTF8(m_prefix+key),user,secret))return {};
        return std::string(static_cast<const char*>(secret.GetData()),secret.GetSize());
    }
    bool write(const std::string& key,const std::string& value)
    {
        auto store=wxSecretStore::GetDefault();
        return store.IsOk()&&store.Save(wxString::FromUTF8(m_prefix+key),"HONOR",wxSecretValue(value.size(),value.data()));
    }
    void cleanup(const std::string& key,const std::string& index)
    {
        try {
            auto j=nlohmann::json::parse(index);const auto count=j.at("chunks").get<unsigned>();
            const auto generation=j.at("generation").get<std::string>();if(count>64||generation.size()!=64)return;
            auto store=wxSecretStore::GetDefault();
            for(unsigned i=0;i<count;++i)store.Delete(wxString::FromUTF8(m_prefix+key+"/"+generation+"/"+std::to_string(i)));
        } catch(...) {} // The active index was already committed.
    }
};

#endif

class ConfigurationStore final : public Store {
public:
    std::optional<std::string> load(const std::string& key) override
    { return key=="configuration"?m_store.load(key):std::nullopt; }
    bool save(const std::string& key,const std::string& value) override
    { return key=="configuration" && m_store.save(key,value); }
    bool erase(const std::string& key) override
    { return key=="configuration" && m_store.erase(key); }
private:
    // Per OS user, independent of datadir spelling or launch arguments. Keep
    // the old profile namespaces unchanged so existing sessions remain intact.
    SystemStore m_store {"application-configuration/v1"};
};
}
std::unique_ptr<Store> system_store(const std::string& profile) { return std::make_unique<SystemStore>(profile); }
std::unique_ptr<Store> application_configuration_store() { return std::make_unique<ConfigurationStore>(); }
#ifdef _WIN32
std::unique_ptr<Store> detail::windows_store(const std::string& profile, const boost::filesystem::path& directory,
    ReadLegacyCredential read_legacy, DeleteLegacyCredential delete_legacy)
{
    return std::make_unique<SystemStore>(profile, directory, std::move(read_legacy), std::move(delete_legacy));
}
#endif
} // namespace Slic3r::HonorAccount
