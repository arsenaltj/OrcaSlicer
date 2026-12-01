#include "LibraryPublication.hpp"

#include <algorithm>
#include <set>

namespace Slic3r::PlatformLibrary {
namespace {
using Method = HonorAccount::Request::Method;

bool valid_receipt(const Json& response, const std::string& target)
{
    if (!response.is_object()) return false;
    const auto id = response.value("id", "");
    return uuid(id) && (target.empty() || id == target) && uuid(response.value("versionId", "")) &&
        response.value("version", 0) > 0;
}

std::set<std::string> file_ids(const Json& files)
{
    std::set<std::string> ids;
    for (const auto& file : files) {
        const auto id = file.is_string() ? file.get<std::string>() : file.value("id", "");
        if (!uuid(id)) throw Error(0, "模型文件记录无效");
        ids.insert(id);
    }
    return ids;
}

bool known_rejection(const HonorAccount::Error& error)
{
    return error.status >= 400 && error.status < 500 && error.status != 408 &&
        error.status != 429 && error.code != "DRAFT_NOT_FOUND";
}
}

PublicationClient::PublicationClient(HonorAccount::SessionAccess access, HonorAccount::Transport transport)
    : m_access(std::move(access)), m_transport(std::move(transport))
{}

Json PublicationClient::request(Method method, const std::string& path, Cancellation cancel, const Json& body) const
{
    HonorAccount::Config config;
    config.api_url = m_access.api_url;
    auto response = HonorAccount::Client(m_transport).request(config, method, path,
        body.is_null() ? std::string() : body.dump(), m_access.access_token,
        cancel, m_access.lifetime, 8 * 1024 * 1024);
    if (response.status < 200 || response.status >= 300)
        HonorAccount::response_error(response.status, response.body);
    auto value = Json::parse(response.body, nullptr, false);
    if (value.is_discarded()) throw Error(0, "平台发布响应格式无效");
    return value;
}

Json PublicationClient::capabilities(Cancellation cancel) const
{
    auto value = request(Method::Get, "/v1/library/capabilities", cancel);
    if (!value.is_object() || !value.contains("modelFormats") || !value.at("modelFormats").is_object() ||
        !value.contains("imageFormats") || !value.at("imageFormats").is_object() ||
        !value.contains("attachmentFormats") || !value.at("attachmentFormats").is_object() ||
        value.value("maxModelBytes", std::int64_t(0)) <= 0 ||
        value.value("maxMediaBytes", std::int64_t(0)) <= 0 ||
        value.value("maxGalleryImages", 0) <= 0)
        throw Error(0, "无法读取模型库支持的文件类型和大小");
    return value;
}

Json PublicationClient::taxonomy(Cancellation cancel) const
{
    auto value = request(Method::Get, "/v1/library/taxonomy", cancel);
    if (!value.is_object() || !value.contains("categories") || !value.at("categories").is_array())
        throw Error(0, "无法读取模型库分类");
    return value;
}

Json PublicationClient::drafts(Cancellation cancel) const
{
    auto value = request(Method::Get, "/v1/library/drafts", cancel);
    if (!value.is_array() || value.size() > 50) throw Error(0, "模型草稿列表无效");
    return value;
}

std::string PublicationClient::save(const Json& payload, const std::string& draft, Cancellation cancel) const
{
    Json body = {{"payload", payload}};
    if (uuid(draft)) body["id"] = draft;
    if (const auto model = payload.value("modelId", ""); uuid(model)) body["modelId"] = model;
    auto response = request(Method::Post, "/v1/library/drafts", cancel, body);
    const auto id = response.value("id", "");
    if (!uuid(id) || (!draft.empty() && draft != id)) throw Error(0, "保存草稿的回执无效");
    return id;
}

Json PublicationClient::owned(Cancellation cancel) const
{
    Json rows = Json::array();
    std::set<std::string> seen;
    for (std::size_t offset = 0;; offset += 100) {
        if (offset > 9999999) throw Error(0, "本人作品数量超出分页范围");
        auto page = request(Method::Get, "/v1/me/models?offset=" + std::to_string(offset), cancel);
        if (!page.is_array() || page.size() > 100) throw Error(0, "无法核对本人作品版本");
        for (auto& item : page) {
            auto id = item.value("id", "");
            auto version = item.value("version", 0);
            if (!uuid(id) || version < 1 || !seen.insert(id + ":" + std::to_string(version)).second)
                throw Error(0, "无法核对本人作品版本");
            rows.push_back(std::move(item));
        }
        if (page.size() < 100) return rows;
    }
}

Json PublicationClient::reconcile(const PublicationAttempt& attempt, Cancellation cancel) const
{
    for (const auto& draft : drafts(cancel))
        if (draft.value("id", "") == attempt.draft_id)
            return {{"state", "retry"}, {"message", "发布结果未返回，草稿仍可使用同一次请求重试。"}};

    const auto target = attempt.payload.value("modelId", "");
    const auto expected_files = file_ids(attempt.payload.at("fileIds"));
    Json matched;
    for (const auto& item : owned(cancel)) {
        const auto id = item.at("id").get<std::string>();
        const auto version = item.at("version").get<int>();
        const auto previous = attempt.previous_versions.find(id);
        if ((!target.empty() && target != id) ||
            (previous != attempt.previous_versions.end() && (target.empty() || version <= previous->second)) ||
            item.value("status", "") != "published" || item.value("title", "") != attempt.payload.at("title"))
            continue;
        const auto detail = request(Method::Get,
            "/v1/library/models/" + id + "?version=" + std::to_string(version), cancel);
        const auto entry = detail.value("version", Json::object());
        if (detail.value("id", "") != id || detail.value("category", "") != attempt.payload.at("category") ||
            detail.value("visibility", "") != attempt.payload.at("visibility") ||
            entry.value("version", 0) != version ||
            file_ids(detail.value("files", Json::array())) != expected_files)
            continue;
        if ((attempt.payload.contains("tags") && detail.value("tags", Json::array()) != attempt.payload.at("tags")) ||
            (attempt.payload.contains("sourceKind") && detail.value("sourceKind", "") != attempt.payload.at("sourceKind")) ||
            (attempt.payload.contains("licenseId") && entry.value("licenseId", "") != attempt.payload.at("licenseId")) ||
            (attempt.payload.contains("access") && entry.value("access", "") != attempt.payload.at("access")))
            continue;
        Json gallery = Json::array(), attachments = Json::array();
        std::string cover;
        for (const auto& media : detail.value("media", Json::array())) {
            if (media.value("role", "") == "gallery") {
                gallery.push_back(media.at("id"));
                if (media.value("cover", false)) cover = media.value("id", "");
            } else if (media.value("role", "") == "attachment") attachments.push_back(media.at("id"));
        }
        if (gallery != attempt.payload.value("galleryIds", Json::array()) ||
            attachments != attempt.payload.value("attachmentIds", Json::array()) ||
            (attempt.payload.contains("coverId") && cover != attempt.payload.at("coverId")))
            continue;
        if (!matched.is_null()) return {{"state", "uncertain"}, {"message", "有多个版本符合本次发布记录，请在我的模型中核对。"}};
        matched = {{"id", id}, {"version", version}, {"versionId", entry.value("id", "")}, {"state", "published"}};
    }
    if (valid_receipt(matched, target)) return matched;
    return {{"state", "uncertain"}, {"message", "暂时无法确认发布结果，请稍后核对。"}};
}

Json PublicationClient::publish(PublicationAttempt& attempt, Cancellation cancel) const
{
    if (attempt.dispatched) {
        auto result = reconcile(attempt, cancel);
        if (result.value("state", "") != "retry") return result;
    } else {
        for (const auto& item : owned(cancel)) {
            const auto id = item.at("id").get<std::string>();
            auto& current = attempt.previous_versions[id];
            current = std::max(current, item.at("version").get<int>());
        }
        attempt.draft_id = save(attempt.payload, attempt.draft_id, cancel);
    }

    auto body = attempt.payload;
    body["draftId"] = attempt.draft_id;
    attempt.dispatched = true;
    try {
        auto result = request(Method::Post, "/v1/library/models", cancel, body);
        if (valid_receipt(result, attempt.payload.value("modelId", ""))) {
            result["state"] = "published";
            return result;
        }
    } catch (const HonorAccount::Error& error) {
        if (known_rejection(error)) {
            attempt.dispatched = false;
            throw;
        }
    } catch (const Error&) {
        // An invalid response may still follow a committed transaction.
    }
    return reconcile(attempt, cancel);
}

} // namespace Slic3r::PlatformLibrary
