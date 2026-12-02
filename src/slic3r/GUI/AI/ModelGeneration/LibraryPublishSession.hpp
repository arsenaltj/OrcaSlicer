#pragma once

#include "slic3r/Utils/HonorAccount/HonorServices.hpp"
#include "slic3r/Utils/PlatformLibrary/LibraryPublication.hpp"
#include "slic3r/Utils/PlatformLibrary/LibraryWorker.hpp"
#include <map>

namespace Slic3r::GUI {

// File paths, ticket lifetimes, and server-side transactions belong to this
// session. The WebView only edits the form and selects projected file keys.
class LibraryPublishSession {
public:
    using Json = PlatformLibrary::Json;
    using Picker = std::function<std::vector<boost::filesystem::path>(const std::string&)>;

    LibraryPublishSession(std::function<std::optional<HonorAccount::SessionAccess>()> access,
        std::function<void(Json)> emit, std::function<void(const Json&)> published,
        HonorAccount::Transport transport = HonorAccount::https_request);
    void set_picker(Picker picker) { m_picker = std::move(picker); }
    void open(const Json& detail = nullptr);
    void close(bool notify = true);
    std::optional<std::uint64_t> poll(); // Generation of the lease that needs a refresh.
    void command(const Json&);
    void credentials_changed(const std::optional<HonorAccount::SessionAccess>&, bool refreshing);
    std::thread begin_shutdown();
    bool active() const { return m_active; }

private:
    using File = HonorAccount::FileMetadata;
    using Worker = PlatformLibrary::Worker;
    using Work = std::function<Worker::Value(const HonorAccount::SessionAccess&,
        const HonorAccount::Transport&, PlatformLibrary::Cancellation)>;
    struct Requests {
        explicit Requests(HonorAccount::SessionAccess access) : access(std::move(access)) {}
        HonorAccount::SessionAccess access;
        std::atomic_bool rejected {false};
    };
    struct Row {
        std::string key, kind, name, state, error;
        boost::filesystem::path path;
        File file;
        std::shared_ptr<HonorAccount::UploadAttempt> upload;
        std::size_t sent {0}, total {0};
        bool checking {false}, included {true}, retry_check {false};
        unsigned checks {0};
    };

    bool submit(const std::string&, const std::string&, Work);
    bool access_rejected() const { return m_requests && m_requests->rejected.load(); }
    void load();
    void list_cloud(unsigned offset);
    void list_drafts();
    void restore(Json form, std::string draft);
    void choose(const std::string&);
    void select_cloud(const Json&);
    void queue_upload(Row&);
    void cancel_upload(Row&);
    void check_uploads();
    void set_file(Row&, const Json&);
    void send_image(const Row&);
    void preview(const std::string&);
    void send_geometry();
    Json payload(const Json& form, bool final) const;
    void save(const Json&);
    void publish();
    void receive(Worker::Result&);
    void show();
    void fail(const std::string&);

    std::function<std::optional<HonorAccount::SessionAccess>()> m_access;
    std::function<void(Json)> m_emit;
    std::function<void(const Json&)> m_published;
    HonorAccount::Transport m_transport;
    Picker m_picker;
    std::unique_ptr<Worker> m_worker;
    std::shared_ptr<Requests> m_requests;
    std::vector<Row> m_files;
    std::map<std::string, File> m_cloud;
    std::shared_ptr<PlatformLibrary::PublicationAttempt> m_attempt;
    std::shared_ptr<const std::string> m_geometry;
    std::size_t m_geometry_offset {0};
    std::chrono::steady_clock::time_point m_next_check;
    Json m_capabilities, m_taxonomy, m_form, m_initial, m_drafts, m_cloud_page;
    std::string m_busy, m_error, m_message, m_draft, m_target, m_preview_key;
    std::string m_owner, m_api;
    std::uint64_t m_session {0}, m_file_sequence {0}, m_form_revision {0}, m_preview_revision {0};
    int m_step {1};
    bool m_active {false}, m_available {false}, m_refreshing {false};
    bool m_cloud_busy {false}, m_drafts_busy {false};
    bool m_preview_busy {false}, m_publish_unresolved {false};
};

} // namespace Slic3r::GUI
