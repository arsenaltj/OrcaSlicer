#pragma once

#include "LibraryClient.hpp"

namespace Slic3r::PlatformLibrary {

// One guarded publication across transport failures. The worker is the sole
// user of this value once the first request has been queued.
struct PublicationAttempt {
    Json payload;
    std::string draft_id;
    bool dispatched {false};
};

class PublicationClient {
public:
    explicit PublicationClient(HonorAccount::SessionAccess access,
        HonorAccount::Transport transport = HonorAccount::https_request);

    Json capabilities(Cancellation) const;
    Json taxonomy(Cancellation) const;
    Json drafts(Cancellation) const;
    std::string save(const Json& payload, const std::string& draft, Cancellation) const;
    Json publish(PublicationAttempt&, Cancellation) const;

private:
    Json request(HonorAccount::Request::Method, const std::string& path, Cancellation, const Json& body = nullptr) const;
    Json reconcile(const PublicationAttempt&, Cancellation) const;

    HonorAccount::SessionAccess m_access;
    HonorAccount::Transport m_transport;
};

} // namespace Slic3r::PlatformLibrary
