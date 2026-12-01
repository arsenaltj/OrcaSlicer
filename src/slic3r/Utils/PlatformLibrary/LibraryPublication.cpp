#include "LibraryPublication.hpp"

namespace Slic3r::PlatformLibrary {
namespace {
using Method = HonorAccount::Request::Method;

bool valid_receipt(const Json& response, const std::string& target)
{
    if (!response.is_object()) return false;
    const auto id = response.value("id", "");
    const auto version = response.find("version");
    return uuid(id) && (target.empty() || id == target) && uuid(response.value("versionId", "")) &&
        version != response.end() && version->is_number_integer() && *version > 0;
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

Json PublicationClient::reconcile(const PublicationAttempt& attempt, Cancellation cancel) const
{
    for (const auto& draft : drafts(cancel))
        if (draft.value("id", "") == attempt.draft_id)
            return {{"state", "retry"}, {"message", "发布结果未返回，草稿仍可使用同一次请求重试。"}};

    // The draft list can confirm that the same transaction may be retried.
    // It cannot associate a consumed draft with a particular published version.
    return {{"state", "uncertain"}, {"message", "发布结果暂无法确认，请在「我的模型」中核对作品和版本。"}};
}

Json PublicationClient::publish(PublicationAttempt& attempt, Cancellation cancel) const
{
    const bool retry = attempt.dispatched;
    if (retry) {
        auto result = reconcile(attempt, cancel);
        if (result.value("state", "") != "retry") return result;
    } else {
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
            if (!retry) attempt.dispatched = false;
            throw;
        }
        if (error.kind == HonorAccount::Failure::Cancelled) throw;
    } catch (const Json::exception&) {
        // The reply does not identify the version created by this request.
    } catch (const Error&) {
        // An invalid response may still follow a committed transaction.
    }
    return reconcile(attempt, cancel);
}

} // namespace Slic3r::PlatformLibrary
