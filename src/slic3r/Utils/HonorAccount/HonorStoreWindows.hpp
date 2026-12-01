#pragma once

#ifdef _WIN32
#include <boost/filesystem/path.hpp>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace Slic3r::HonorAccount {
class Store;
namespace detail {
using ReadLegacyCredential = std::function<std::optional<std::string>(const std::wstring&)>;
using DeleteLegacyCredential = std::function<bool(const std::wstring&)>;

std::unique_ptr<Store> windows_store(const std::string& profile, const boost::filesystem::path& directory,
    ReadLegacyCredential, DeleteLegacyCredential);
}
}
#endif
