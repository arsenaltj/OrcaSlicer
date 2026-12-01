#include "LibraryPublishSession.hpp"

#include <boost/filesystem/fstream.hpp>
#include <boost/filesystem/operations.hpp>
#include <boost/log/trivial.hpp>
#include <wx/base64.h>
#include <wx/string.h>
#include <algorithm>
#include <cctype>
#include <set>

namespace Slic3r::GUI {
namespace {
namespace PL = PlatformLibrary;
namespace HA = HonorAccount;
using Json = PL::Json;

const char* formats_key(const std::string& kind)
{
    if (kind == "model") return "modelFormats";
    if (kind == "image") return "imageFormats";
    if (kind == "attachment") return "attachmentFormats";
    throw PL::Error(0, "不支持此文件用途");
}

std::string publication_extension(const boost::filesystem::path& path)
{
    auto value = path.extension().string();
    if (!value.empty()) value.erase(0, 1);
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return char(std::tolower(c)); });
    return value;
}

Json project(const HA::FileMetadata& file)
{
    return {{"id", file.id}, {"name", file.filename}, {"kind", file.purpose},
        {"status", file.status}, {"size", file.size}, {"createdAt", file.created_at},
        {"configuration", file.print_configuration}, {"share", !file.actions || file.actions->share_to_library},
        {"reason", file.failure_reason.value_or("")}};
}

bool ready_model(const HA::FileMetadata& file)
{
    return file.status == "ready" && file.purpose == "model" &&
        (!file.actions || file.actions->share_to_library);
}

bool active_upload(const std::string& state)
{
    return state == "queued" || state == "reconciling" || state == "uploading" ||
        state == "confirming" || state == "checking";
}

template <class Operation>
decltype(auto) upload_step(const char* operation, const char* label, Operation&& perform)
{
    try {
        return perform();
    } catch (const HA::Error& error) {
        if (error.kind == HA::Failure::Cancelled) throw;
        BOOST_LOG_TRIVIAL(warning) << "Library upload " << operation << " failed http=" << error.status
            << " code=" << error.code;
        throw HA::Error(error.kind, std::string(label) + "失败，" + error.what(), error.status, error.code);
    }
}

std::string failure_message(const std::string& reason)
{
    if (reason == "FILE_TOO_LARGE") return "文件超过大小限制";
    if (reason == "CHECKSUM_MISMATCH" || reason == "SHA256_MISMATCH") return "文件摘要校验失败";
    return "文件未通过校验，请检查后重试。";
}

std::string field(const Json& form, const char* key, std::size_t limit, const char* label, std::string fallback = {})
{
    auto value = form.value(key, std::move(fallback));
    if (value.size() > 4 * limit || wxString::FromUTF8(value).length() > limit)
        throw PL::Error(0, std::string(label) + "过长");
    return value;
}

bool contains(const std::string& value, std::initializer_list<std::string_view> options)
{
    return std::find(options.begin(), options.end(), value) != options.end();
}

Json from_detail(const Json& detail, const std::string& subject)
{
    Json form = {{"modelId", detail.at("id")}, {"fileIds", Json::array()}, {"galleryIds", Json::array()},
        {"attachmentIds", Json::array()}, {"configurations", Json::array()}};
    for (const char* key : {"title", "description", "sourceKind", "sourceUrl", "category", "tags", "visibility"})
        if (detail.contains(key) && !detail.at(key).is_null()) form[key] = detail.at(key);
    for (const char* key : {"licenseId", "access"}) form[key] = detail.at("version").at(key);
    for (const auto& file : detail.at("files")) form["fileIds"].push_back(file.at("id"));
    for (const auto& media : detail.value("media", Json::array())) {
        if (media.value("role", "") == "gallery") {
            form["galleryIds"].push_back(media.at("id"));
            if (media.value("cover", false)) form["coverId"] = media.at("id");
        } else if (media.value("role", "") == "attachment") {
            form["attachmentIds"].push_back(media.at("id"));
        }
    }
    for (const auto& config : detail.value("configurations", Json::array())) {
        if (config.value("author", Json::object()).value("id", "") != subject) continue;
        Json next = {{"name", config.at("name")}};
        for (const char* key : {"fileId", "imageId", "printer", "description", "summary"})
            if (config.at("current").contains(key) && !config.at("current").at(key).is_null())
                next[key] = config.at("current").at(key);
        form["configurations"].push_back(std::move(next));
    }
    return form;
}
}

LibraryPublishSession::LibraryPublishSession(std::function<std::optional<HA::SessionAccess>()> access,
    std::function<void(Json)> emit, std::function<void(const Json&)> published, HA::Transport transport)
    : m_access(std::move(access)), m_emit(std::move(emit)), m_published(std::move(published)),
      m_transport(std::move(transport))
{}

bool LibraryPublishSession::submit(const std::string& kind, const std::string& key, Work work)
{
    const auto access = m_access();
    if (!access || !access->lifetime || access->subject != m_owner || access->api_url != m_api || !m_worker) return false;
    if (!m_requests || m_requests->access.lifetime != access->lifetime)
        m_requests = std::make_shared<Requests>(*access);
    if (access_rejected()) return false;
    return m_worker->submit(m_session, kind, key,
        [requests = m_requests, transport = m_transport, work = std::move(work)](PL::Cancellation cancel) {
            const auto ensure_access = [&] {
                if (requests->rejected.load() || requests->access.lifetime->load())
                    throw PL::Error(0, "登录状态已变化，请重试。");
            };
            ensure_access();
            const HA::Transport request_with_access = [&](const HA::Request& request, PL::Cancellation request_cancel) {
                ensure_access();
                auto response = transport(request, std::move(request_cancel));
                if (response.status == 401 && !request.bearer.empty())
                    requests->rejected.store(true);
                return response;
            };
            return work(requests->access, request_with_access, std::move(cancel));
        });
}

void LibraryPublishSession::open(const Json& detail)
{
    const auto access = m_access();
    if (!access || m_active) return;
    if (!detail.is_null() && !PL::uuid(detail.value("id", "")))
        throw PL::Error(0, "要更新的模型记录无效");
    m_initial = detail.is_null() ? Json() : from_detail(detail, access->subject);
    m_target = m_initial.is_object() ? m_initial.at("modelId").get<std::string>() : std::string();
    m_owner = access->subject;
    m_api = access->api_url;
    if (!m_worker) m_worker = std::make_unique<Worker>();
    ++m_session;
    m_active = m_available = true;
    load();
    show();
}

void LibraryPublishSession::close(bool notify)
{
    if (!m_active) return;
    if (m_worker) {
        m_worker->cancel();
        for (auto& row : m_files)
            if (row.upload && (active_upload(row.state) || row.state == "cancelled" || row.state == "failed"))
                cancel_upload(row);
    }
    ++m_session;
    m_active = false;
    m_files.clear();
    m_cloud.clear();
    m_capabilities = m_taxonomy = m_initial = m_drafts = m_cloud_page = Json();
    m_form = Json::object();
    m_attempt.reset();
    m_geometry.reset();
    m_geometry_offset = 0;
    m_preview_key.clear();
    m_error.clear();
    m_message.clear();
    m_busy.clear();
    m_draft.clear();
    m_target.clear();
    m_requests.reset();
    m_owner.clear();
    m_api.clear();
    m_step = 1;
    m_refreshing = false;
    m_cloud_busy = m_drafts_busy = m_preview_busy = m_publish_unresolved = false;
    if (notify) show();
}

std::thread LibraryPublishSession::begin_shutdown()
{
    close(false);
    return m_worker ? m_worker->begin_shutdown() : std::thread();
}

void LibraryPublishSession::credentials_changed(const std::optional<HA::SessionAccess>& access, bool refreshing)
{
    if (!m_active) return;
    if (m_requests && (!access || m_requests->access.lifetime != access->lifetime))
        m_requests.reset();
    m_available = bool(access);
    m_refreshing = refreshing;
    show();
}

void LibraryPublishSession::load()
{
    if (submit("init", "", [](const auto& access, const auto& transport, auto cancel) {
        const PL::PublicationClient api(access, transport);
        return Worker::Value{{{"capabilities", api.capabilities(cancel)}, {"taxonomy", api.taxonomy(cancel)}}};
    })) m_busy = "load";
    else fail("加载发布设置失败，请重试。");
}

void LibraryPublishSession::list_cloud(unsigned offset)
{
    if (m_cloud_busy) return;
    m_cloud_busy = submit("cloud", std::to_string(offset), [offset](const auto& access, const auto& transport, auto cancel) {
        const auto page = HA::Services(access, transport).list_cloud(offset, cancel);
        Json items = Json::array();
        for (const auto& file : page.files)
            if (ready_model(file)) items.push_back(project(file));
        return Worker::Value{{{"items", std::move(items)}, {"offset", offset},
            {"more", page.next_offset ? Json(*page.next_offset) : Json()}}};
    });
    if (!m_cloud_busy) fail("读取云文件失败，请重试。");
}

void LibraryPublishSession::list_drafts()
{
    if (m_drafts_busy) return;
    m_drafts_busy = submit("drafts", "", [](const auto& access, const auto& transport, auto cancel) {
        return Worker::Value{PL::PublicationClient(access, transport).drafts(cancel)};
    });
    if (!m_drafts_busy) fail("读取草稿失败，请重试。");
}

void LibraryPublishSession::restore(Json form, std::string draft)
{
    const auto model = form.value("modelId", "");
    if (!model.empty() && !PL::uuid(model)) throw PL::Error(0, "草稿的模型记录无效");
    if (!m_target.empty() && model != m_target) throw PL::Error(0, "草稿不属于当前要更新的模型");
    if (submit("restore", "", [form = std::move(form), draft = std::move(draft)](
            const auto& access, const auto& transport, auto cancel) {
        HA::Services files(access, transport);
        Json rows = Json::array();
        std::set<std::string> seen;
        const auto add = [&](const Json& id_value, const char* kind, bool included = true) {
            if (!id_value.is_string()) return;
            const auto id = id_value.get<std::string>();
            if (!PL::uuid(id) || !seen.insert(id).second) return;
            if (seen.size() > 70) throw PL::Error(0, "草稿包含过多文件");
            try {
                auto file = files.file(id, cancel);
                if (file.purpose != kind || file.status != "ready")
                    throw PL::Error(0, "云端文件未通过校验");
                auto item = project(file);
                item["included"] = included;
                rows.push_back(std::move(item));
            } catch (const HA::Error& error) {
                if (error.status != 403 && error.status != 404) throw;
                rows.push_back({{"id", id}, {"name", id}, {"kind", kind}, {"status", "failed"}});
            } catch (const PL::Error&) {
                rows.push_back({{"id", id}, {"name", id}, {"kind", kind}, {"status", "failed"}});
            }
        };
        for (const auto& id : form.value("fileIds", Json::array())) add(id, "model");
        for (const auto& id : form.value("galleryIds", Json::array())) add(id, "image");
        for (const auto& id : form.value("attachmentIds", Json::array())) add(id, "attachment");
        for (const auto& config : form.value("configurations", Json::array())) {
            add(config.value("fileId", Json()), "model", false);
            add(config.value("imageId", Json()), "image", false);
        }
        return Worker::Value{{{"form", form}, {"draft", draft}, {"files", std::move(rows)}}};
    })) m_busy = "restore";
    else fail("恢复草稿失败，请重试。");
}

void LibraryPublishSession::choose(const std::string& kind)
{
    if (!m_picker || m_capabilities.is_null()) return;
    const auto& formats = m_capabilities.at(formats_key(kind));
    std::string pattern;
    for (const auto& item : formats.items()) {
        if (item.key().empty() || item.key().find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789") != std::string::npos)
            continue;
        if (!pattern.empty()) pattern += ";";
        pattern += "*." + item.key();
    }
    if (pattern.empty()) return;
    const auto session = m_session;
    auto paths = m_picker(pattern);
    if (!m_active || m_session != session || !m_access()) return;
    const auto limit = m_capabilities.at(kind == "model" ? "maxModelBytes" : "maxMediaBytes").get<std::uint64_t>();
    const auto count_limit = kind == "model" ? 20 : kind == "attachment" ? 10 : m_capabilities.at("maxGalleryImages").get<int>();
    for (const auto& path : paths) {
        if (std::count_if(m_files.begin(), m_files.end(), [&](const Row& r) { return r.kind == kind; }) >= count_limit) {
            fail("所选文件数量超过上限。");
            break;
        }
        const auto name = std::string(wxString(path.filename().wstring()).utf8_string());
        boost::system::error_code ec;
        const auto size = boost::filesystem::file_size(path, ec);
        if (!formats.contains(publication_extension(path)) || ec || !size || size > limit || name.size() > 180) {
            fail("无法添加 " + name + "，请检查格式、大小和文件名。");
            continue;
        }
        if (std::any_of(m_files.begin(), m_files.end(), [&](const Row& r) { return r.path == path && r.kind == kind; }))
            continue;
        auto& row = m_files.emplace_back();
        row.key = std::to_string(++m_file_sequence);
        row.kind = kind;
        row.name = name;
        row.path = path;
        row.total = size;
        row.upload = std::make_shared<HA::UploadAttempt>();
        queue_upload(row);
    }
}

void LibraryPublishSession::select_cloud(const Json& ids)
{
    if (!ids.is_array() || ids.size() > 20) return;
    for (const auto& id : ids) {
        if (std::count_if(m_files.begin(), m_files.end(), [](const Row& row) { return row.kind == "model"; }) >= 20) {
            fail("最多选择 20 个模型文件。");
            break;
        }
        const auto item = m_cloud.find(id.get<std::string>());
        if (item == m_cloud.end() || std::any_of(m_files.begin(), m_files.end(),
                [&](const Row& row) { return row.file.id == item->first; })) continue;
        auto& row = m_files.emplace_back();
        row.key = std::to_string(++m_file_sequence);
        set_file(row, project(item->second));
    }
}

void LibraryPublishSession::queue_upload(Row& row)
{
    using Phase = HA::UploadAttempt::Phase;
    const auto type = m_capabilities.at(formats_key(row.kind)).at(publication_extension(row.path)).get<std::string>();
    const auto session = m_session;
    const auto key = row.key;
    auto* worker = m_worker.get();
    row.error.clear();
    row.checks = 0;
    const bool queued = submit("upload", key, [worker, session, key, type, path = row.path, name = row.name,
        kind = row.kind, size = row.total, attempt = row.upload](const auto& access, const auto& transport, auto cancel) {
        HA::Services api(access, transport);
        const auto read = [&] {
            boost::filesystem::ifstream in(path, std::ios::binary);
            auto bytes = std::make_shared<std::string>(size, '\0');
            if (!in.read(bytes->data(), std::streamsize(size)) || in.peek() != std::char_traits<char>::eof())
                throw PL::Error(0, "无法读取文件或文件大小已变化");
            return HA::UploadInput{name, type, std::move(bytes), kind};
        };
        const auto progress = [&](Phase phase, std::size_t sent) {
            const bool confirming = phase == Phase::Confirm;
            worker->publish(session, "uploadProgress", key,
                Worker::Value{{{"state", confirming ? "confirming" : "uploading"},
                    {"sent", confirming ? size : sent}, {"total", size}}}, cancel);
        };
        return Worker::Value{project(api.upload_file(*attempt, read, progress, cancel))};
    });
    row.state = queued ? (row.retry_check || row.sent ? "reconciling" : "queued") : "failed";
    if (!queued) row.error = "无法开始上传，请重试。";
}

void LibraryPublishSession::cancel_upload(Row& row)
{
    m_worker->cancel("upload", row.key);
    m_worker->cancel("uploadProgress", row.key);
    m_worker->cancel("check", row.key);
    if (row.upload) {
        submit("cancelUpload", row.key, [receipt = row.upload](const auto& access, const auto& transport, auto cancel) {
            if (!receipt->id.empty()) {
                HA::Services api(access, transport);
                if (api.file(receipt->id, cancel).status == "pending") api.cancel_upload(receipt->id, cancel);
                *receipt = {};
            }
            return Worker::Value{};
        });
    }
    row.state = "cancelled";
    row.checking = false;
}

void LibraryPublishSession::check_uploads()
{
    const auto now = std::chrono::steady_clock::now();
    if (!m_available || access_rejected() || now < m_next_check) return;
    m_next_check = now + std::chrono::seconds(2);
    for (auto& row : m_files) {
        if (row.state != "checking" || row.checking) continue;
        if (row.checks++ >= 60) {
            row.state = "failed";
            row.retry_check = true;
            row.error = "校验等待超时，请重试查询文件状态。";
            show();
            continue;
        }
        row.checking = submit("check", row.key, [id = row.file.id](const auto& access, const auto& transport, auto cancel) {
            return Worker::Value{project(upload_step("verify", "查询校验状态", [&] {
                return HA::Services(access, transport).file(id, cancel);
            }))};
        });
    }
}

void LibraryPublishSession::set_file(Row& row, const Json& item)
{
    row.file.id = item.value("id", "");
    row.name = row.file.filename = item.value("name", "");
    row.kind = row.file.purpose = item.value("kind", "");
    row.file.size = item.value("size", std::int64_t(0));
    row.file.status = item.value("status", "");
    row.file.created_at = item.value("createdAt", "");
    row.file.print_configuration = item.value("configuration", false);
    row.included = item.value("included", true);
    row.state = row.file.status == "ready" ? "ready" : row.file.status == "pending" ? "checking" : "failed";
    row.checking = false;
    row.retry_check = false;
    row.error = row.state == "failed" ? failure_message(item.value("reason", "")) : "";
    if (row.state == "ready" && row.kind == "image") send_image(row);
}

void LibraryPublishSession::send_image(const Row& row)
{
    if (!PL::uuid(row.file.id)) return;
    submit("image", row.key, [id = row.file.id](const auto& access, const auto&, auto cancel) {
        PL::Client api({access.api_url, access.access_token, access.subject, access.generation});
        return Worker::Value{api.image("/v1/library/media/" + id, cancel)};
    });
}

void LibraryPublishSession::preview(const std::string& key)
{
    auto row = std::find_if(m_files.begin(), m_files.end(), [&](const Row& item) {
        return item.key == key && item.kind == "model" && item.state == "ready";
    });
    if (row == m_files.end()) return;
    if (!m_preview_key.empty()) m_worker->cancel("preview", m_preview_key);
    m_geometry.reset();
    m_geometry_offset = 0;
    m_preview_key = row->key;
    ++m_preview_revision;
    m_preview_busy = submit("preview", m_preview_key, [id = row->file.id](const auto& access, const auto& transport, auto cancel) {
        auto glb = HA::Services(access, transport).preview_glb(id, cancel);
        if (glb.size() < 20 || glb.size() > 64 * 1024 * 1024)
            throw PL::Error(0, "3D 预览超出可用大小");
        return Worker::Value{Json(), {}, std::make_shared<const std::string>(std::move(glb))};
    });
    if (!m_preview_busy) fail("无法加载 3D 预览，可以重试。");
}

void LibraryPublishSession::send_geometry()
{
    if (!m_geometry || m_step != 3) return;
    for (int i = 0; i < 2 && m_geometry_offset < m_geometry->size(); ++i) {
        const auto size = std::min<std::size_t>(192 * 1024, m_geometry->size() - m_geometry_offset);
        m_emit({{"type", "publicationGeometryChunk"}, {"session", m_session}, {"key", m_preview_key},
            {"epoch", m_preview_revision}, {"offset", m_geometry_offset},
            {"data", std::string(wxBase64Encode(m_geometry->data() + m_geometry_offset, size).utf8_string())}});
        m_geometry_offset += size;
    }
    if (m_geometry_offset == m_geometry->size()) {
        m_emit({{"type", "publicationGeometryEnd"}, {"session", m_session}, {"key", m_preview_key},
            {"epoch", m_preview_revision}});
        m_geometry.reset();
    }
}

LibraryPublishSession::Json LibraryPublishSession::payload(const Json& form, bool final) const
{
    if (!form.is_object()) throw PL::Error(0, "模型资料无效");
    Json result = {
        {"title", field(form, "title", 120, "模型名称")},
        {"description", field(form, "description", 20000, "模型说明")},
        {"sourceKind", field(form, "sourceKind", 16, "模型来源", "original")},
        {"category", field(form, "category", 60, "分类", "general")},
        {"visibility", field(form, "visibility", 8, "可见性", "public")},
        {"access", field(form, "access", 8, "原件下载资格", "free")},
        {"licenseId", field(form, "licenseId", 8, "使用许可", "personal")},
        {"fileIds", Json::array()}, {"galleryIds", Json::array()}, {"attachmentIds", Json::array()},
        {"configurations", Json::array()}, {"tags", Json::array()}
    };
    const auto source = field(form, "sourceUrl", 2000, "来源链接");
    if (!source.empty()) {
        if (source.compare(0, 8, "https://") != 0) throw PL::Error(0, "来源链接需要 HTTPS");
        result["sourceUrl"] = source;
    }
    if (!m_target.empty()) result["modelId"] = m_target;
    if (!contains(result.at("sourceKind").get<std::string>(), {"original", "remix", "shared"}) ||
        !contains(result.at("visibility").get<std::string>(), {"public", "private"}) ||
        !contains(result.at("access").get<std::string>(), {"free", "member", "purchase"}) ||
        !contains(result.at("licenseId").get<std::string>(), {"personal", "cc0"}))
        throw PL::Error(0, "发布设置无效");

    const auto tags = form.value("tags", Json::array());
    if (!tags.is_array() || tags.size() > 20) throw PL::Error(0, "最多添加 20 个标签");
    std::set<std::string> seen;
    for (const auto& value : tags) {
        auto tag = wxString::FromUTF8(value.get<std::string>()).Trim(true).Trim(false);
        if (tag.length() > 40) throw PL::Error(0, "单个标签最多 40 个字符");
        std::string clean(tag.utf8_string());
        if (!clean.empty() && seen.insert(clean).second) result["tags"].push_back(std::move(clean));
    }
    const auto title = wxString::FromUTF8(result.at("title").get<std::string>()).Trim(true).Trim(false);
    result["title"] = std::string(title.utf8_string());
    if (final && title.empty()) throw PL::Error(0, "请填写模型名称");
    if (final && result.at("tags").empty()) throw PL::Error(0, "请填写至少一个标签");
    if (final && std::none_of(m_taxonomy.at("categories").begin(), m_taxonomy.at("categories").end(),
        [&](const Json& category) { return category.value("slug", "") == result.at("category"); }))
        throw PL::Error(0, "请选择有效的模型分类");

    for (const auto& row : m_files) {
        if (row.state != "ready" || !PL::uuid(row.file.id)) {
            if (final && row.state != "cancelled") throw PL::Error(0, "请先处理尚未完成的文件");
            continue;
        }
        if (row.included)
            result[row.kind == "model" ? "fileIds" : row.kind == "image" ? "galleryIds" : "attachmentIds"]
                .push_back(row.file.id);
    }
    if (final && result.at("fileIds").empty()) throw PL::Error(0, "请先添加并校验模型文件");
    const auto cover = form.value("coverId", "");
    const auto& gallery = result.at("galleryIds");
    if (std::find(gallery.begin(), gallery.end(), cover) != gallery.end()) result["coverId"] = cover;

    const auto ready = [&](const std::string& id, const char* kind) {
        return std::find_if(m_files.begin(), m_files.end(), [&](const Row& row) {
            return row.state == "ready" && row.kind == kind && row.file.id == id;
        });
    };
    const auto configs = form.value("configurations", Json::array());
    if (!configs.is_array() || configs.size() > 20) throw PL::Error(0, "最多添加 20 个打印配置");
    for (const auto& config : configs) {
        auto name = field(config, "name", 120, "配置名称");
        const auto file = ready(config.value("fileId", ""), "model");
        if (final && (wxString::FromUTF8(name).Trim(true).Trim(false).empty() || file == m_files.end() ||
            !file->file.print_configuration ||
            publication_extension(boost::filesystem::path(wxString::FromUTF8(file->name).ToStdWstring())) != "3mf"))
            throw PL::Error(0, "请填写配置名称并选择已校验的打印配置 3MF");
        Json value = {{"name", std::move(name)}, {"printer", field(config, "printer", 120, "打印机名称")},
            {"description", field(config, "description", 10000, "配置说明")}};
        if (file != m_files.end()) value["fileId"] = file->file.id;
        const auto image = ready(config.value("imageId", ""), "image");
        if (image != m_files.end()) value["imageId"] = image->file.id;
        if (const auto summary = config.find("summary"); summary != config.end() && summary->is_object() &&
            summary->dump().size() <= 8192) value["summary"] = *summary;
        result["configurations"].push_back(std::move(value));
    }
    return result;
}

void LibraryPublishSession::save(const Json& form)
{
    if (std::any_of(m_files.begin(), m_files.end(), [](const Row& row) { return active_upload(row.state); }))
        throw PL::Error(0, "请等待正在上传的文件校验完成或取消上传");
    const auto value = payload(form, false);
    if (submit("save", "", [value, draft = m_draft](const auto& access, const auto& transport, auto cancel) {
        const auto id = PL::PublicationClient(access, transport).save(value, draft, cancel);
        return Worker::Value{{{"id", id}}};
    })) m_busy = "save";
    else fail("保存草稿失败，请重试。");
}

void LibraryPublishSession::publish()
{
    if (m_step != 3) return;
    if (!m_attempt) {
        m_attempt = std::make_shared<PL::PublicationAttempt>();
        m_attempt->payload = payload(m_form, true);
        m_attempt->draft_id = m_draft;
    }
    if (submit("publish", "", [attempt = m_attempt](const auto& access, const auto& transport, auto cancel) {
        return Worker::Value{PL::PublicationClient(access, transport).publish(*attempt, cancel)};
    })) m_busy = "publish";
    else fail("无法提交发布，请重试。");
}

void LibraryPublishSession::command(const Json& value)
{
    if (!m_active || value.value("publicationSession", std::uint64_t(0)) != m_session) return;
    if (!m_busy.empty()) return;
    const auto action = value.value("action", "");
    m_error.clear();
    m_message.clear();
    try {
        if (action == "close") { close(); return; }
        if (m_refreshing || access_rejected()) throw PL::Error(0, "正在恢复登录，请稍候。");
        if (!m_available || !m_access()) throw PL::Error(401, "登录已失效，请重新登录");
        if (m_publish_unresolved && action != "publish" && action != "previewFile") return;
        if (action == "load") {
            if (m_capabilities.is_null()) load();
            else if (!m_initial.is_null()) restore(m_initial, "");
        }
        else if (!m_initial.is_null()) throw PL::Error(0, "请先恢复要更新的模型");
        else if (!m_capabilities.is_object()) throw PL::Error(0, "请先加载发布设置");
        else if (action == "choose" && m_step == 1) choose(value.value("kind", ""));
        else if (action == "cloud" && m_step == 1) list_cloud(value.value("offset", 0u));
        else if (action == "selectCloud" && m_step == 1) select_cloud(value.at("selection"));
        else if (action == "drafts" && m_step == 1) list_drafts();
        else if (action == "restore" && m_step == 1) {
            for (const auto& draft : m_drafts) {
                const auto id = draft.value("id", "");
                if (!PL::uuid(id) || id != value.value("file", "")) continue;
                auto form = draft.at("payload");
                if (const auto model = draft.find("model_id"); model != draft.end()) {
                    const auto id = model->is_null() ? std::string() : model->get<std::string>();
                    if (form.value("modelId", id) != id) throw PL::Error(0, "草稿的模型记录不一致");
                    if (!id.empty()) form["modelId"] = id;
                }
                restore(std::move(form), id);
                break;
            }
        } else if (action == "next" && m_step == 1) {
            if (!std::any_of(m_files.begin(), m_files.end(), [](const Row& row) {
                    return row.kind == "model" && row.state == "ready" && row.included;
                })) throw PL::Error(0, "请先添加并校验模型文件");
            if (std::any_of(m_files.begin(), m_files.end(), [](const Row& row) { return active_upload(row.state); }))
                throw PL::Error(0, "请等待正在上传的文件校验完成");
            m_step = 2;
        } else if (action == "back") {
            if (m_step > 1) {
                if (!m_preview_key.empty()) m_worker->cancel("preview", m_preview_key);
                m_geometry.reset();
                m_preview_busy = false;
                --m_step;
            }
        } else if (action == "preview" && m_step == 2) {
            m_form = payload(value.at("form"), true);
            m_step = 3;
            const auto first = std::find_if(m_files.begin(), m_files.end(), [](const Row& row) {
                return row.kind == "model" && row.state == "ready" && row.included;
            });
            preview(first->key);
        } else if (action == "previewFile" && m_step == 3) preview(value.value("file", ""));
        else if (action == "save") save(m_step == 3 ? m_form : value.value("form", Json::object()));
        else if (action == "publish") publish();
        else if (m_step == 1 && contains(action, {"remove", "cancelFile", "retryFile"})) {
            const auto key = value.value("file", "");
            const auto row = std::find_if(m_files.begin(), m_files.end(),
                [&](const Row& item) { return item.key == key; });
            if (row != m_files.end()) {
                if (action == "cancelFile" && active_upload(row->state)) cancel_upload(*row);
                if (action == "remove" && !active_upload(row->state)) {
                    if (row->upload && row->state == "failed") cancel_upload(*row);
                    m_files.erase(row);
                }
                if (action == "retryFile" && row->upload && contains(row->state, {"failed", "cancelled"})) queue_upload(*row);
            }
        }
    } catch (const PL::Error& error) {
        fail(error.what());
    } catch (const Json::exception&) {
        fail("模型资料无效，请检查后重试。");
    } catch (const std::exception&) {
        fail("未能完成本次操作，请重试。");
    }
    show();
}

void LibraryPublishSession::fail(const std::string& message)
{
    m_error = message;
}

void LibraryPublishSession::show()
{
    if (!m_active) {
        m_emit({{"type", "publication"}, {"active", false}, {"session", m_session}});
        return;
    }
    Json files = Json::array(), drafts = Json::array();
    for (const auto& row : m_files) {
        files.push_back({{"key", row.key}, {"kind", row.kind}, {"name", row.name}, {"state", row.state},
            {"id", row.file.id}, {"size", row.file.size}, {"error", row.error}, {"retry", bool(row.upload)},
            {"retryCheck", row.retry_check},
            {"sent", row.sent}, {"total", row.total}, {"configuration", row.file.print_configuration},
            {"included", row.included}});
    }
    for (const auto& draft : m_drafts) {
        if (!draft.is_object() || !draft.contains("payload") || !draft.at("payload").is_object()) continue;
        drafts.push_back({{"id", draft.value("id", "")}, {"title", draft.at("payload").value("title", "")},
            {"updatedAt", draft.value("updated_at", "")}});
    }
    const bool refreshing = m_refreshing || access_rejected();
    m_emit({{"type", "publication"}, {"active", true}, {"available", m_available && !refreshing},
        {"refreshing", refreshing}, {"session", m_session}, {"restorePending", !m_initial.is_null()},
        {"step", m_step}, {"busy", m_busy}, {"files", std::move(files)}, {"form", m_form},
        {"formRevision", m_form_revision}, {"capabilities", m_capabilities}, {"taxonomy", m_taxonomy},
        {"cloud", m_cloud_page}, {"cloudBusy", m_cloud_busy}, {"drafts", std::move(drafts)}, {"draftsBusy", m_drafts_busy},
        {"previewBusy", m_preview_busy}, {"previewKey", m_preview_key}, {"previewRevision", m_preview_revision},
        {"updating", !m_target.empty()}, {"unresolved", m_publish_unresolved},
        {"error", m_error}, {"message", m_message}});
}

std::optional<std::uint64_t> LibraryPublishSession::poll()
{
    if (!m_worker) return {};
    for (auto& result : m_worker->take(8)) {
        if (!m_active || result.epoch != m_session) continue;
        try {
            receive(result);
        } catch (const std::exception&) {
            m_busy.clear();
            fail("发布服务返回了无效数据，请重试。");
            show();
        }
    }
    if (m_active) {
        check_uploads();
        send_geometry();
    }
    const auto access = access_rejected() ? m_access() : std::nullopt;
    if (m_active && access && access->lifetime == m_requests->access.lifetime)
        return access->generation;
    return {};
}

void LibraryPublishSession::receive(Worker::Result& result)
{
    const auto& kind = result.kind;
    const auto& value = result.value.json;
    if (kind == "cancelUpload") return;
    if (kind == "cloudImage") {
        if (result.error.empty())
            m_emit({{"type", "publicationCloudImage"}, {"session", m_session}, {"key", result.key}, {"data", value}});
        return;
    }
    if (result.status == 401 && access_rejected())
        result.error = "请求未完成，登录恢复后请重试。";
    if (contains(kind, {"upload", "check", "uploadProgress", "image"})) {
        const auto row = std::find_if(m_files.begin(), m_files.end(),
            [&](const Row& item) { return item.key == result.key; });
        if (row == m_files.end() || row->state == "cancelled") return;
        if (kind == "image") {
            if (result.error.empty())
                m_emit({{"type", "publicationImage"}, {"session", m_session}, {"key", result.key}, {"data", value}});
            return;
        }
        if (kind == "uploadProgress") {
            if (!active_upload(row->state) || row->state == "checking") return;
            row->state = value.value("state", "uploading");
            row->retry_check = row->state == "confirming";
            row->sent = value.value("sent", std::size_t(0));
            row->total = value.value("total", row->total);
        } else if (!result.error.empty()) {
            row->retry_check = row->retry_check || kind == "check";
            row->state = "failed";
            row->checking = false;
            row->error = result.error;
        } else set_file(*row, value);
        show();
        return;
    }
    if (kind == "cloud") m_cloud_busy = false;
    if (kind == "drafts") m_drafts_busy = false;
    if (kind == "preview" && (result.key != m_preview_key || m_step != 3)) return;
    if (kind == "preview") m_preview_busy = false;
    if (m_busy == kind || (kind == "init" && m_busy == "load")) m_busy.clear();
    if (kind == "publish" && m_attempt) {
        m_draft = m_attempt->draft_id;
        m_publish_unresolved = m_attempt->dispatched;
        if (!m_publish_unresolved) m_attempt.reset();
    }
    if (!result.error.empty()) {
        fail(kind == "preview" ? "3D 预览暂不可用，可以重试。" : result.error);
        show();
        return;
    }
    if (kind == "init") {
        m_capabilities = value.at("capabilities");
        m_taxonomy = value.at("taxonomy");
        if (!m_initial.is_null()) restore(m_initial, "");
    } else if (kind == "restore") {
        for (auto& row : m_files)
            if (active_upload(row.state)) cancel_upload(row);
        m_files.clear();
        m_form = value.at("form");
        m_target = m_form.value("modelId", "");
        m_draft = value.value("draft", "");
        m_initial = Json();
        ++m_form_revision;
        for (const auto& file : value.at("files")) {
            auto& row = m_files.emplace_back();
            row.key = std::to_string(++m_file_sequence);
            set_file(row, file);
        }
    } else if (kind == "cloud") {
        m_cloud_page = value;
        unsigned images = 0;
        for (const auto& file : value.at("items")) {
            Row row;
            set_file(row, file);
            const auto id = row.file.id;
            m_cloud[id] = std::move(row.file);
            if (images++ < 12 && PL::uuid(id)) {
                submit("cloudImage", id, [id](const auto& access, const auto&, auto cancel) {
                    PL::Client api({access.api_url, access.access_token, access.subject, access.generation});
                    return Worker::Value{api.image("/v1/files/" + id + "/preview", cancel)};
                });
            }
        }
    } else if (kind == "drafts") {
        m_drafts = value;
    } else if (kind == "save") {
        m_draft = value.at("id").get<std::string>();
        m_message = "草稿已保存";
    } else if (kind == "publish") {
        if (value.value("state", "") == "published") {
            const auto receipt = value;
            close();
            m_published(receipt);
            return;
        }
        fail(value.value("message", "发布结果未确认，请重试核对。"));
    } else if (kind == "preview") {
        m_geometry = result.value.geometry;
        m_geometry_offset = 0;
        m_emit({{"type", "publicationGeometryBegin"}, {"session", m_session}, {"key", m_preview_key},
            {"epoch", m_preview_revision}, {"total", m_geometry->size()}});
    }
    show();
}

} // namespace Slic3r::GUI
