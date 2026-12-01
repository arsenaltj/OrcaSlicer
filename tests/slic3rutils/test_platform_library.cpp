#include "slic3r/Utils/PlatformLibrary/LibraryClient.hpp"
#include "slic3r/Utils/PlatformLibrary/LibraryPublication.hpp"
#include "slic3r/Utils/PlatformLibrary/DownloadIdleTimeout.hpp"
#include "slic3r/Utils/PlatformLibrary/LibraryWorker.hpp"
#include "slic3r/GUI/AI/ModelGeneration/LibraryDownloadRequest.hpp"
#include "slic3r/GUI/AI/ModelGeneration/LibraryPublishSession.hpp"
#include "slic3r/GUI/Redesign/LibraryPresentationChannel.hpp"
#include "slic3r/Utils/HonorAccount/HonorOAuth.hpp"
#include "slic3r/Utils/HonorAccount/HonorSession.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelLibraryRepository.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelLibraryExport.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelLibraryDeletion.hpp"
#include "slic3r/GUI/AI/ModelGeneration/VerifiedModelFiles.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelPreview3D.hpp"
#include "libslic3r/Utils.hpp"
#include "libslic3r/miniz_extension.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <boost/filesystem.hpp>
#include <boost/filesystem/fstream.hpp>
#include <boost/nowide/cstdlib.hpp>
#include <condition_variable>
#include <chrono>
#include <future>
#include <tuple>
#include <wx/init.h>

using namespace Slic3r::PlatformLibrary;

TEST_CASE("Missing personal history routes present an empty list without swallowing other failures", "[PlatformLibrary]")
{
    const auto missing = GENERATE("likes", "downloads", "views");
    const auto client = [&](unsigned status, const char* code) {
        return Client({"https://api.cutelion.top", "token", "owner", 1},
            [=](const auto&, const auto&, const auto&, const auto&, auto, auto, auto, auto) -> Binary {
                throw Error(status, "request failed", code);
            });
    };
    CHECK(client(404, "HTTP_404").activity(missing, Json::object(), {}).at("items").empty());
    CHECK_THROWS_AS(client(404, "MODEL_NOT_FOUND").activity(missing, Json::object(), {}), Error);
    CHECK_THROWS_AS(client(401, "AUTH_REQUIRED").activity(missing, Json::object(), {}), Error);
    CHECK_THROWS_AS(client(404, "HTTP_404").activity("favorites", Json::object(), {}), Error);
}

TEST_CASE("An interrupted publication retries the same draft and requires a receipt for success", "[PlatformLibrary]")
{
    namespace HA = Slic3r::HonorAccount;
    const std::string draft = "11111111-1111-4111-8111-111111111111";
    const std::string model = "22222222-2222-4222-8222-222222222222";
    const std::string version = "33333333-3333-4333-8333-333333333333";
    const std::string file = "44444444-4444-4444-8444-444444444444";
    const bool receive_receipt = GENERATE(true, false);
    bool committed = false;
    int submits = 0;
    int draft_creates = 0;
    const auto respond = [](Json value, unsigned status = 200) { return HA::Response{status, value.dump()}; };
    PublicationClient api({"https://api.cutelion.top", "token", "owner", 1, std::make_shared<std::atomic_bool>(false)},
        [&](const HA::Request& request, auto) -> HA::Response {
            REQUIRE(request.bearer == "token");
            if (request.url.find("/v1/library/drafts") != std::string::npos) {
                if (request.method == HA::Request::Method::Post) {
                    ++draft_creates;
                    return respond({{"id", draft}}, 201);
                }
                return respond(committed ? Json::array() : Json::array({{{"id", draft}}}));
            }
            REQUIRE(request.method == HA::Request::Method::Post);
            const auto body = Json::parse(request.json);
            CHECK(body.at("draftId") == draft);
            CHECK(body.at("modelId") == model);
            committed = ++submits == 2;
            if (committed && receive_receipt) return respond({{"id", model}, {"versionId", version}, {"version", 2}}, 201);
            throw HA::Error(HA::Failure::Temporary, "response lost");
        });
    PublicationAttempt attempt;
    attempt.payload = {{"modelId", model}, {"title", "Fixture"}, {"category", "general"},
        {"visibility", "private"}, {"fileIds", Json::array({file})}};
    REQUIRE(api.publish(attempt, {}).at("state") == "retry");
    const auto result = api.publish(attempt, {});
    if (receive_receipt) {
        REQUIRE(result.at("state") == "published");
        REQUIRE(result.at("versionId") == version);
    } else {
        REQUIRE(result.at("state") == "uncertain");
        CHECK_FALSE(result.contains("versionId"));
        REQUIRE(api.publish(attempt, {}).at("state") == "uncertain");
    }
    CHECK(submits == 2);
    CHECK(draft_creates == 1);
}

namespace {
namespace HA = Slic3r::HonorAccount;
using Method = HA::Request::Method;
constexpr auto publish_model = "22222222-2222-4222-8222-222222222222";
constexpr auto publish_file = "44444444-4444-4444-8444-444444444444";
constexpr auto publish_draft = "11111111-1111-4111-8111-111111111111";

HA::Response publication_response(Json value)
{
    return {200, value.dump()};
}

HA::Response publication_file()
{
    return publication_response({{"id", publish_file}, {"filename", "mesh.stl"}, {"mime", "model/stl"},
        {"size", 50}, {"sha256", std::string(64, 'a')}, {"status", "ready"},
        {"createdAt", "2026-11-20T00:00:00Z"}, {"purpose", "model"}, {"failureReason", nullptr}});
}

std::optional<HA::Response> publication_settings(const HA::Request& request)
{
    if (request.url.find("/v1/library/capabilities") != std::string::npos)
        return publication_response({{"modelFormats", {{"stl", "model/stl"}}}, {"imageFormats", {{"png", "image/png"}}},
            {"attachmentFormats", {{"pdf", "application/pdf"}}}, {"maxModelBytes", 100},
            {"maxMediaBytes", 100}, {"maxGalleryImages", 9}});
    if (request.url.find("/v1/library/taxonomy") != std::string::npos)
        return publication_response({{"categories", Json::array({{{"slug", "general"}, {"label", "General"}}})}});
    return {};
}

struct PublishFixture {
    explicit PublishFixture(HA::Transport transport)
        : session([this] { return access; }, [this](Json message) {
            if (message.value("type", "") == "publication") view = std::move(message);
        }, [](const Json&) {}, std::move(transport))
    {}

    void command(const char* action, Json fields = Json::object())
    {
        fields["publicationSession"] = view.at("session");
        fields["action"] = action;
        session.command(fields);
    }

    template <typename Predicate>
    std::optional<std::uint64_t> wait(Predicate ready)
    {
        const auto timeout = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        do {
            const auto generation = session.poll();
            if (ready(view)) return generation;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        } while (std::chrono::steady_clock::now() < timeout);
        FAIL("Publication state did not settle");
        return {};
    }

    std::optional<HA::SessionAccess> access {HA::SessionAccess{
        "https://platform.example.test", "old-token", "owner", 3, std::make_shared<std::atomic_bool>(false)}};
    Json view;
    Slic3r::GUI::LibraryPublishSession session;
};
}

TEST_CASE("A model update waits for file restoration and keeps its original target", "[PlatformLibrary]")
{
    unsigned file_reads = 0;
    Json saved;
    const auto other_model = "55555555-5555-4555-8555-555555555555";
    PublishFixture wizard([&](const HA::Request& request, auto) -> HA::Response {
        if (const auto settings = publication_settings(request)) return *settings;
        if (request.url.find("/v1/files/") != std::string::npos)
            return ++file_reads <= 3 ? HA::Response{503, "{}"} : publication_file();
        if (request.method == Method::Get)
            return publication_response(Json::array({{{"id", publish_draft}, {"model_id", other_model},
                {"payload", {{"modelId", other_model}}}}}));
        saved = Json::parse(request.json);
        return publication_response({{"id", publish_draft}});
    });
    unsigned picker_calls = 0;
    wizard.session.set_picker([&](const auto&) { ++picker_calls; return std::vector<boost::filesystem::path>{}; });
    wizard.session.open({{"id", publish_model}, {"title", "Original"},
        {"version", {{"licenseId", "personal"}, {"access", "free"}}},
        {"files", Json::array({{{"id", publish_file}}})}});
    wizard.wait([](const Json& view) { return view.at("busy") == ""; });
    REQUIRE(wizard.view.at("restorePending") == true);
    CHECK(wizard.view.at("updating") == true);
    wizard.command("choose", {{"kind", "model"}});
    wizard.command("save");
    CHECK(picker_calls == 0);
    CHECK(wizard.view.at("busy") == "");

    wizard.command("load");
    wizard.wait([](const Json& view) { return view.at("restorePending") == false; });
    REQUIRE(wizard.view.at("files").size() == 1);
    REQUIRE(wizard.view.at("form").at("modelId") == publish_model);
    wizard.command("drafts");
    wizard.wait([](const Json& view) { return view.at("drafts").size() == 1; });
    wizard.command("restore", {{"file", publish_draft}});
    CHECK(wizard.view.at("error") == "草稿不属于当前要更新的模型");
    CHECK(wizard.view.at("form").at("modelId") == publish_model);
    CHECK(wizard.view.at("files").at(0).at("id") == publish_file);

    wizard.command("save", {{"form", wizard.view.at("form")}});
    wizard.wait([](const Json& view) { return view.at("message") == "草稿已保存"; });
    CHECK(saved.at("modelId") == publish_model);
    CHECK(saved.at("payload").at("modelId") == publish_model);
}

TEST_CASE("Publication retains the draft and files during access refresh and skips queued work with a rejected token",
    "[PlatformLibrary][HonorAccount]")
{
    std::promise<void> allow_unauthorized_response;
    auto released = allow_unauthorized_response.get_future();
    const Json form = {{"title", "Saved draft"}, {"fileIds", Json::array({publish_file})}};
    std::vector<std::pair<std::string, Json>> writes;
    PublishFixture wizard([&](const HA::Request& request, auto) -> HA::Response {
        if (const auto settings = publication_settings(request)) return *settings;
        if (request.url.find("/v1/files?") != std::string::npos) {
            released.wait_for(std::chrono::seconds(5));
            return {401, "{}"};
        }
        if (request.url.find("/v1/files/") != std::string::npos) return publication_file();
        if (request.method == Method::Get)
            return publication_response(Json::array({{{"id", publish_draft}, {"model_id", nullptr}, {"payload", form}}}));
        writes.emplace_back(request.bearer, Json::parse(request.json));
        return publication_response({{"id", publish_draft}});
    });
    wizard.session.open();
    wizard.wait([](const Json& view) { return view.at("capabilities").is_object(); });
    wizard.command("drafts");
    wizard.wait([](const Json& view) { return view.at("drafts").size() == 1; });
    wizard.command("restore", {{"file", publish_draft}});
    wizard.wait([](const Json& view) { return view.at("files").size() == 1; });
    const auto revision = wizard.view.at("formRevision");
    wizard.command("cloud");
    wizard.command("save", {{"form", form}});
    allow_unauthorized_response.set_value();
    const auto refresh = wizard.wait([](const Json& view) {
        return view.at("refreshing") == true && view.at("busy") == "";
    });
    REQUIRE(refresh == wizard.access->generation);
    CHECK(writes.empty());

    auto replacement = *wizard.access;
    replacement.lifetime->store(true);
    wizard.access.reset();
    wizard.session.credentials_changed(wizard.access, true);
    CHECK(wizard.view.at("available") == false);
    replacement.lifetime = std::make_shared<std::atomic_bool>(false);
    replacement.access_token = "new-token";
    wizard.access = replacement;
    wizard.session.credentials_changed(wizard.access, false);
    CHECK_FALSE(wizard.session.poll().has_value());
    REQUIRE(wizard.view.at("available") == true);
    CHECK(wizard.view.at("formRevision") == revision);
    CHECK(wizard.view.at("form") == form);
    CHECK(wizard.view.at("files").at(0).at("id") == publish_file);
    wizard.command("save", {{"form", form}});
    wizard.wait([](const Json& view) { return view.at("message") == "草稿已保存"; });
    REQUIRE(writes.size() == 1);
    CHECK(writes.front().first == "new-token");
    CHECK(writes.front().second.at("id") == publish_draft);
    CHECK(writes.front().second.at("payload").at("fileIds") == form.at("fileIds"));
}

// Explicit local QA only. Read the existing access token without refreshing,
// saving or erasing the user's session; never log credentials or account data.
TEST_CASE("A free platform model downloads and reuses a verified consumable local asset", "[.PlatformLibraryLiveQA]") {
    const auto profile_value = boost::nowide::getenv("ORCA_LIBRARY_QA_PROFILE");
    if (!profile_value) SKIP("Set the existing credential profile.");
    // Own the first value before nowide reuses its environment string buffer.
    const std::string profile(profile_value);
    const auto output = boost::nowide::getenv("ORCA_LIBRARY_QA_OUTPUT");
    if (!output) SKIP("Set an independent QA output directory.");
    wxInitializer init; REQUIRE(init.IsOk());
    const boost::filesystem::path evidence(output);
    boost::filesystem::create_directories(evidence);
    Json report = {{"scope", "free_download_native_transaction"}, {"session_read_only", true},
                   {"session_refreshed", false}, {"main_window", false}, {"status", "pending"}};
    const auto save_report = [&] {
        boost::filesystem::ofstream stream(evidence / "live-download.json"); stream << report.dump(2);
    };
    auto store = Slic3r::HonorAccount::system_store(profile);
    Slic3r::HonorAccount::Config config;
    config.api_url = "https://api.cutelion.top";
    if (const auto raw = store->load("configuration")) config = Slic3r::HonorAccount::parse_config(*raw);
    REQUIRE(config.api_url == "https://api.cutelion.top");
    const auto saved = store->load("platform-session-" + config.key());
    if (!saved || Slic3r::HonorAccount::is_refresh_tombstone(*saved)) {
        report["status"] = "not_verified"; report["reason"] = "no_existing_access_session"; save_report();
        SKIP("No existing platform access session; the user's login is left unchanged.");
    }
    const auto session = Slic3r::HonorAccount::parse_session(*saved);
    if (session.access_expires_at <= Slic3r::HonorAccount::now_seconds()) {
        report["status"] = "not_verified"; report["reason"] = "existing_access_expired"; save_report();
        SKIP("Existing access expired; this QA never rotates or refreshes credentials.");
    }
    Client client({config.api_url, session.access_token, session.identity.subject, 1});
    const auto cancel = std::make_shared<std::atomic_bool>(false);
    try {
        // Fixed small public GLB; refuse a changed version or any paid access.
        const auto selected = client.detail("2c8b7618-119e-4c72-a7a7-5f24cfd7b3c6", 1, cancel);
        REQUIRE(selected.at("version").value("access", "") == "free");
        REQUIRE(selected.at("access").value("allowed", false));
        const auto spec = DownloadSpec::from_detail(selected, "8cc05093-3714-4944-823c-3ed22f3a2fa5");
        REQUIRE(spec.size <= 1024 * 1024);
        const auto models = evidence / "下载模型" / "models";
        const auto started = std::chrono::steady_clock::now();
        auto download = StagedDownload::prepare(client, spec, models, cancel);
        REQUIRE(download->commit(cancel) == spec.key());
        const auto path = models / "website" / spec.key() / "model.glb";
        REQUIRE(file_digest(path) == spec.sha256);
        REQUIRE(boost::filesystem::file_size(path) == spec.size);
        std::size_t extra_network_calls = 0;
        Client reuse(client.identity(), [&](const Identity&, const std::string&, const std::string&, const std::string&,
            Cancellation, std::size_t, std::function<bool(const char*, std::size_t)>,
            std::function<void(std::size_t, std::size_t)>) -> Binary {
                ++extra_network_calls; throw Error(0, "Duplicate download must reuse the local bytes");
        });
        REQUIRE(StagedDownload::prepare(reuse, spec, models, cancel)->commit(cancel) == spec.key());
        REQUIRE(extra_network_calls == 0);
        Slic3r::GUI::ModelPreview3D::PreparedModel prepared;
        std::string error;
        REQUIRE(Slic3r::GUI::ModelPreview3D::prepare_model(path, prepared, error));
        REQUIRE(prepared.triangles > 0);
        const auto entries = Slic3r::GUI::ModelLibraryRepository::read(models, *cancel);
        REQUIRE(std::any_of(entries.begin(), entries.end(), [&](const auto& entry) {
            return entry.job_id == spec.key() && entry.model_path == path;
        }));
        report.update({{"status", "passed"}, {"model", spec.model}, {"version", spec.version},
            {"file", spec.file}, {"sha256", spec.sha256}, {"size", spec.size},
            {"triangles", prepared.triangles}, {"repeat_network_calls", extra_network_calls},
            {"milliseconds", std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started).count()}});
        save_report();
    } catch (const Error& error) {
        report["status"] = "not_verified"; report["http_status"] = error.status;
        report["reason"] = error.what(); save_report();
        if (error.status == 401) SKIP("The existing access token is no longer valid; no refresh is attempted.");
        throw;
    }
}

TEST_CASE("Canceling accumulated library results allows new account work to complete", "[PlatformLibrary][UiLifecycle]") {
    Worker worker;
    std::mutex mutex;
    std::condition_variable changed;
    int produced=0;
    for(int i=0;i<40;++i) REQUIRE(worker.submit(1,"old","",[&](Cancellation) {
        {std::lock_guard<std::mutex> lock(mutex);++produced;changed.notify_all();}
        return Worker::Value{Json::object(),{}};
    }));
    bool filled;
    {std::unique_lock<std::mutex> lock(mutex);
     filled=changed.wait_for(lock,std::chrono::seconds(3),[&]{return produced>=16;});}
    worker.cancel();
    REQUIRE(worker.submit(2,"new","",[](Cancellation){return Worker::Value{Json::object(),{}};}));
    std::deque<Worker::Result> results;
    const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(results.empty() && std::chrono::steady_clock::now()<end) {results=worker.take(1);std::this_thread::yield();}
    worker.stop();
    REQUIRE(filled);
    REQUIRE(results.size()==1);
    REQUIRE(results.front().epoch==2);
    REQUIRE(results.front().kind=="new");
}

namespace {
constexpr const char* model="11111111-1111-4111-8111-111111111111";
constexpr const char* version="22222222-2222-4222-8222-222222222222";
constexpr const char* file="33333333-3333-4333-8333-333333333333";
struct Directory {
    boost::filesystem::path path=boost::filesystem::temp_directory_path()/boost::filesystem::unique_path("library-%%%%%%%%");
    Directory(){boost::filesystem::create_directories(path);}
    ~Directory(){boost::system::error_code ec;boost::filesystem::remove_all(path,ec);}
};
Json detail(const std::string& bytes,const std::string& filename="model.glb") {
    return {{"id",model},{"title","Test source"},{"version",{{"id",version},{"version",2}}},
        {"access",{{"allowed",true}}},{"files",Json::array({{{"id",file},{"filename",filename},
            {"size",std::to_string(bytes.size())},{"status","ready"},{"sha256",Slic3r::HonorAccount::digest(bytes)}}})}};
}
Client fixture_client(std::string bytes, std::function<void(Cancellation)> effect={}) {
    return Client({"https://platform.example.test","native-only-token","account",4},
        [bytes=std::move(bytes),effect](const Identity&,const std::string&,const std::string&,const std::string&,
            Cancellation cancel,std::size_t,std::function<bool(const char*,std::size_t)> sink,std::function<void(std::size_t,std::size_t)>) {
            if(effect) effect(cancel);
            if(sink && !sink(bytes.data(),bytes.size())) throw Error(0,"write failed");
            return Binary{200,sink?"":bytes,"application/octet-stream"};
        });
}
Cancellation cancellation(){return std::make_shared<std::atomic_bool>(false);}
}
TEST_CASE("Download specifications bind the exact authorized version and file digest", "[PlatformLibrary]") {
    const auto good=detail("complete");const auto s=DownloadSpec::from_detail(good,file);
    REQUIRE(s.version_number==2);REQUIRE(s.size==8);REQUIRE(s.sha256==Slic3r::HonorAccount::digest("complete"));
    auto denied=good;denied["access"]["allowed"]=false;REQUIRE_THROWS(DownloadSpec::from_detail(denied,file));
    REQUIRE_THROWS(DownloadSpec::from_detail(good,model));
    auto bad=good;bad["files"][0]["sha256"]="";REQUIRE_THROWS(DownloadSpec::from_detail(bad,file));
    bad=good;bad["files"][0]["size"]="104857601";REQUIRE_THROWS(DownloadSpec::from_detail(bad,file));
    bad=good;bad["files"][0]["filename"]="model.exe";REQUIRE_THROWS(DownloadSpec::from_detail(bad,file));
    REQUIRE(DownloadSpec::from_detail(detail("complete","MODEL.GLB"),file).extension()==".glb");
    auto invalid=s;invalid.file="../../other";
    Directory root;REQUIRE_THROWS(StagedDownload::prepare(fixture_client("complete"),invalid,root.path,cancellation()));
    REQUIRE(boost::filesystem::is_empty(root.path));
}
TEST_CASE("Only issued platform preview resources can reach the image adapter", "[PlatformLibrary]") {
    REQUIRE(preview_path(std::string("/v1/library/models/")+model+"/preview?version=2"));
    REQUIRE(preview_path(std::string("/v1/library/media/")+file));
    for(const auto& path:{"https://other.test/image.png","file:///C:/secret","/v1/library/media/../../file","/v1/library/media/not-a-uuid?url=secret"})
        REQUIRE_FALSE(preview_path(path));
    REQUIRE(escaped("q /&?")=="q%20%2F%26%3F");
}
TEST_CASE("Uncommitted verified downloads remain invisible and clean their temporary bytes", "[PlatformLibrary]") {
    Directory root;const std::string bytes="complete";
    auto staged=StagedDownload::prepare(fixture_client(bytes),DownloadSpec::from_detail(detail(bytes),file),root.path,cancellation());
    REQUIRE(boost::filesystem::is_empty(root.path/"downloads"));
    REQUIRE(boost::filesystem::is_empty(root.path/"website")==false);
    staged.reset();REQUIRE(boost::filesystem::is_empty(root.path/"website"));
}

TEST_CASE("Download progress counts staged writes when the transfer has no content length", "[PlatformLibrary][LibraryDownload]") {
    using Phase = StagedDownload::Phase;
    Directory root;
    const std::string bytes = "complete";
    const auto spec = DownloadSpec::from_detail(detail(bytes), file);
    const Client client({"https://platform.example.test","native-only-token","account",4},
        [&](const Identity&, const std::string&, const std::string&, const std::string&, Cancellation, std::size_t limit,
            std::function<bool(const char*,std::size_t)> sink, std::function<void(std::size_t,std::size_t)> transport_progress) {
            REQUIRE(limit == bytes.size());
            if (transport_progress) transport_progress(0, 0);
            REQUIRE(sink(bytes.data(), 3));
            if (transport_progress) transport_progress(3, 0);
            REQUIRE(sink(bytes.data() + 3, bytes.size() - 3));
            return Binary{200, "", "application/octet-stream"};
        });
    std::vector<std::tuple<Phase, std::size_t, std::size_t>> progress;
    auto staged = StagedDownload::prepare(client,spec,root.path,cancellation(),
        [&](Phase phase, std::size_t done, std::size_t total) {progress.emplace_back(phase,done,total);});
    const decltype(progress) expected = {
        {Phase::Transfer,0,bytes.size()}, {Phase::Transfer,3,bytes.size()},
        {Phase::Transfer,bytes.size(),bytes.size()}, {Phase::Verify,bytes.size(),bytes.size()},
    };
    REQUIRE(progress == expected);
    REQUIRE(staged->commit(cancellation()) == spec.key());
}

TEST_CASE("An active download expires only after a continuous gap between writes", "[PlatformLibrary][LibraryDownload]") {
    using namespace std::chrono_literals;
    auto now = DownloadIdleTimeout::Clock::time_point{};
    DownloadIdleTimeout idle(now);
    for (int chunk = 0; chunk < 60; ++chunk) {
        now += 19s;
        REQUIRE_FALSE(idle.expired(now));
        idle.bytes_written(now);
    }
    REQUIRE_FALSE(idle.expired(now + 19s));
    REQUIRE(idle.expired(now + 20s));
}
TEST_CASE("A verified download atomically registers without overwriting source or repair history", "[PlatformLibrary]") {
    Directory root;const std::string bytes="complete";boost::filesystem::create_directories(root.path/"downloads");
    {boost::filesystem::ofstream original(root.path/"downloads"/"original.json");original<<"untouched";}
    auto spec=DownloadSpec::from_detail(detail(bytes,"model.3mf"),file);
    auto staged=StagedDownload::prepare(fixture_client(bytes),spec,root.path,cancellation());
    const auto id=staged->commit(cancellation());REQUIRE(id==spec.key());
    const auto metadata=root.path/"downloads"/("orcaslicer-ai-"+id+".json");REQUIRE(boost::filesystem::is_regular_file(metadata));
    boost::filesystem::ifstream input(metadata);Json record;input>>record;
    REQUIRE(record.at("website_sha256")==Slic3r::HonorAccount::digest(bytes));
    REQUIRE_FALSE(record.contains("check"));REQUIRE_FALSE(record.contains("access_token"));
    REQUIRE(boost::filesystem::is_regular_file(root.path/record.at("model_path").get<std::string>()));
    REQUIRE(Slic3r::GUI::ModelLibraryRepository::read(root.path,*cancellation()).empty());
    auto entries=Slic3r::GUI::ModelLibraryRepository::read(root.path,*cancellation(),true);
    REQUIRE(entries.size()==1);REQUIRE(entries.front().website_model_id==model);REQUIRE(entries.front().model_path.extension()==".3mf");
    REQUIRE(entries.front().website_original_verified);
    CHECK_FALSE(entries.front().can_direct_import);
    boost::filesystem::path destination;std::string error;
    Slic3r::GUI::ModelLibraryExportRequest export_request;export_request.model=entries.front().model_path;export_request.id=id;
    REQUIRE(Slic3r::GUI::export_model_library_copy(export_request,root.path,destination,error));
    REQUIRE(file_digest(destination/"model.3mf")==Slic3r::HonorAccount::digest(bytes));
    REQUIRE_FALSE(boost::filesystem::exists(destination/"model.glb"));
    boost::filesystem::ifstream original(root.path/"downloads"/"original.json");std::string text;original>>text;REQUIRE(text=="untouched");
}

TEST_CASE("Local library cards distinguish native import from workbench import", "[PlatformLibrary][ModelLibraryDirectImport]")
{
    const auto filename = GENERATE("model.STL", "model.step", "model.stp", "model.GLB", "model.obj");
    const bool direct = std::string_view(filename) != "model.GLB" && std::string_view(filename) != "model.obj";
    Directory root;
    const std::string bytes = "registered model";
    const auto spec = DownloadSpec::from_detail(detail(bytes, filename), file);
    StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation())->commit(cancellation());

    const auto entries = Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation(), true);
    REQUIRE(entries.size() == 1);
    CHECK(entries.front().can_direct_import == direct);
    REQUIRE(boost::filesystem::remove(entries.front().model_path));
    CHECK(Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation(), true).empty());
}

TEST_CASE("A 3MF needs a mesh to offer direct slicing", "[PlatformLibrary][ModelLibraryDirectImport]")
{
    const bool has_mesh = GENERATE(false, true);
    const bool has_toolpath = GENERATE(false, true);
    Directory root;
    mz_zip_archive archive {};
    REQUIRE(mz_zip_writer_init_heap(&archive, 0, 0));
    Slic3r::ScopeGuard close_archive([&archive] { mz_zip_writer_end(&archive); });
    const std::string model_xml = has_mesh ?
        R"(<model xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><resources><object id="1"><mesh><vertices/><triangles/></mesh></object></resources><build><item objectid="1"/></build></model>)" :
        "<model><resources/><build/></model>";
    REQUIRE(mz_zip_writer_add_mem(&archive, "3D/3dmodel.model", model_xml.data(), model_xml.size(), 0));
    if (has_toolpath) {
        const std::string toolpath = "; preview";
        REQUIRE(mz_zip_writer_add_mem(&archive, "Metadata/plate_1.gcode", toolpath.data(), toolpath.size(), 0));
    }
    void* data = nullptr;
    size_t size = 0;
    REQUIRE(mz_zip_writer_finalize_heap_archive(&archive, &data, &size));
    Slic3r::ScopeGuard free_data([data] { mz_free(data); });
    const std::string bytes(static_cast<const char*>(data), size);
    const auto spec = DownloadSpec::from_detail(detail(bytes, "model.3mf"), file);
    StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation())->commit(cancellation());

    const auto entries = Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation(), true);
    REQUIRE(entries.size() == 1);
    CHECK(entries.front().can_direct_import == has_mesh);
}

TEST_CASE("An explicit verified download restores removed history while cancellation keeps it hidden", "[PlatformLibrary][ModelLibraryDeletion]") {
    const bool shared = GENERATE(false, true);
    CAPTURE(shared);
    Directory root;
    const std::string bytes = "complete";
    const auto spec = DownloadSpec::from_detail(detail(bytes), file);
    StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation())->commit(cancellation());
    const auto entries = Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation());
    REQUIRE(entries.size() == 1);
    const auto selected = entries.front();
    if (shared) {
        boost::filesystem::ofstream reference(root.path / "downloads/retained-version.json");
        reference << Json{{"source_model", selected.model_path.generic_string()}}.dump();
    }
    const auto removed = Slic3r::GUI::ModelLibraryDeletion::remove(root.path, selected, entries);
    REQUIRE(removed.committed);
    CHECK(removed.retained_dependencies == shared);
    REQUIRE(Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation()).empty());

    const auto cancel = cancellation();
    auto retry = StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancel);
    *cancel = true;
    REQUIRE_THROWS(retry->commit(cancel));
    CHECK(Slic3r::GUI::ModelLibraryDeletion::removed(root.path, selected.job_id, selected.model_path));
    CHECK(Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation()).empty());
    retry.reset();

    retry = StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation());
    REQUIRE(retry->commit(cancellation()) == spec.key());
    CHECK_FALSE(Slic3r::GUI::ModelLibraryDeletion::removed(root.path, selected.job_id, selected.model_path));
    const auto restored = Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation());
    REQUIRE(restored.size() == 1);
    CHECK(restored.front().model_path == selected.model_path);
    CHECK(file_digest(restored.front().model_path) == spec.sha256);
    CHECK(retry->commit(cancellation()) == spec.key());
}

#ifdef _WIN32
TEST_CASE("Failed history restoration preserves the registered download and can retry without another transfer", "[PlatformLibrary][ModelLibraryDeletion]") {
    Directory root;
    const std::string bytes = "complete";
    const auto spec = DownloadSpec::from_detail(detail(bytes), file);
    StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation())->commit(cancellation());
    const auto entries = Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation());
    REQUIRE(entries.size() == 1);
    REQUIRE(Slic3r::GUI::ModelLibraryDeletion::remove(root.path, entries.front(), entries).committed);
    const auto receipt = root.path / "downloads" / ("orcaslicer-ai-" + spec.key() + ".removed");
    auto retry = StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation());
    {
        Slic3r::GUI::VerifiedModelFiles lease;
        REQUIRE(lease.verify(receipt, Slic3r::AI::model_artifact_sha256(receipt)));
        REQUIRE_THROWS_AS(retry->commit(cancellation()), Error);
        CHECK(boost::filesystem::exists(receipt));
        CHECK(file_digest(entries.front().model_path) == spec.sha256);
        CHECK(boost::filesystem::exists(root.path / "downloads" / ("orcaslicer-ai-" + spec.key() + ".json")));
    }
    REQUIRE(retry->commit(cancellation()) == spec.key());
    CHECK_FALSE(boost::filesystem::exists(receipt));
    CHECK(Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation()).size() == 1);
}
#endif

TEST_CASE("Explicit download registration leaves removal records for a different resource unchanged", "[PlatformLibrary][ModelLibraryDeletion]") {
    Directory root;
    const std::string bytes = "complete";
    const auto spec = DownloadSpec::from_detail(detail(bytes), file);
    const auto receipt = root.path / "downloads" / ("orcaslicer-ai-" + spec.key() + ".removed");
    boost::filesystem::create_directories(receipt.parent_path());
    {
        boost::filesystem::ofstream output(receipt);
        output << Json{{"schema", "orca.model-library-removal/v1"}, {"job_id", spec.key()},
            {"asset", "another/model.glb"}, {"design_only", false}}.dump();
    }
    const auto before = file_digest(receipt);
    const auto prepared = StagedDownload::prepare(fixture_client(bytes), spec, root.path, cancellation());
    REQUIRE(prepared->commit(cancellation()) == spec.key());
    CHECK(file_digest(receipt) == before);
    CHECK(Slic3r::GUI::ModelLibraryRepository::read(root.path, *cancellation()).size() == 1);
}

TEST_CASE("Size or digest mismatches and cancellation leave no registered asset", "[PlatformLibrary]") {
    Directory root;const auto spec=DownloadSpec::from_detail(detail("complete"),file);
    REQUIRE_THROWS(StagedDownload::prepare(fixture_client("wrong"),spec,root.path,cancellation()));
    REQUIRE(boost::filesystem::is_empty(root.path/"downloads"));REQUIRE(boost::filesystem::is_empty(root.path/"website"));
    REQUIRE_THROWS(StagedDownload::prepare(fixture_client("badbytes"),spec,root.path,cancellation()));
    REQUIRE(boost::filesystem::is_empty(root.path/"website"));
    auto cancel=cancellation();
    REQUIRE_THROWS(StagedDownload::prepare(fixture_client("complete",[](Cancellation c){*c=true;}),spec,root.path,cancel));
    REQUIRE(boost::filesystem::is_empty(root.path/"downloads"));REQUIRE(boost::filesystem::is_empty(root.path/"website"));
    cancel=cancellation();auto staged=StagedDownload::prepare(fixture_client("complete"),spec,root.path,cancel);*cancel=true;
    REQUIRE_THROWS(staged->commit(cancel));staged.reset();REQUIRE(boost::filesystem::is_empty(root.path/"website"));
}
TEST_CASE("Repeated content reuses the registered version and refuses modified local bytes", "[PlatformLibrary]") {
    Directory root;const auto spec=DownloadSpec::from_detail(detail("complete"),file);
    auto first=StagedDownload::prepare(fixture_client("complete"),spec,root.path,cancellation());first->commit(cancellation());
    int calls=0;auto reused=StagedDownload::prepare(fixture_client("unused",[&](Cancellation){++calls;}),spec,root.path,cancellation());
    REQUIRE(reused->commit(cancellation())==spec.key());REQUIRE(calls==0);
    {boost::filesystem::ofstream edit(root.path/"website"/spec.key()/"model.glb");edit<<"useredit";}
    auto entries=Slic3r::GUI::ModelLibraryRepository::read(root.path,*cancellation());
    REQUIRE(entries.size()==1);REQUIRE_FALSE(entries.front().website_original_verified);
    REQUIRE_THROWS(StagedDownload::prepare(fixture_client("complete"),spec,root.path,cancellation()));
    REQUIRE(boost::filesystem::is_regular_file(root.path/"website"/spec.key()/"model.glb"));
}
TEST_CASE("Changed registration cannot overwrite an existing download history", "[PlatformLibrary]") {
    Directory root;const auto spec=DownloadSpec::from_detail(detail("complete"),file);
    StagedDownload::prepare(fixture_client("complete"),spec,root.path,cancellation())->commit(cancellation());
    const auto marker=root.path/"downloads"/("orcaslicer-ai-"+spec.key()+".json");
    {boost::filesystem::ofstream out(marker);out<<"{\"source\":\"user-edited\"}";}
    auto staged=StagedDownload::prepare(fixture_client("complete"),spec,root.path,cancellation());
    REQUIRE_THROWS(staged->commit(cancellation()));
    REQUIRE(file_digest(root.path/"website"/spec.key()/"model.glb")==spec.sha256);
    boost::filesystem::ifstream input(marker);Json record;input>>record;REQUIRE(record.at("source")=="user-edited");
}
TEST_CASE("A missing registered model can be downloaded again without changing its history", "[PlatformLibrary]") {
    const bool keep_empty_directory = GENERATE(false, true);
    Directory root;
    const auto spec = DownloadSpec::from_detail(detail("complete"), file);
    StagedDownload::prepare(fixture_client("complete"), spec, root.path, cancellation())->commit(cancellation());
    const auto model = root.path / "website" / spec.key() / "model.glb";
    const auto marker = root.path / "downloads" / ("orcaslicer-ai-" + spec.key() + ".json");
    const auto marker_digest = file_digest(marker);
    REQUIRE(boost::filesystem::remove(model));
    if (!keep_empty_directory) REQUIRE(boost::filesystem::remove(model.parent_path()));
    CHECK(spec.registered_original_missing(root.path));

    const auto retry = StagedDownload::prepare(fixture_client("complete"), spec, root.path, cancellation());
    CHECK_FALSE(boost::filesystem::exists(model));
    REQUIRE(retry->commit(cancellation()) == spec.key());
    CHECK(file_digest(model) == spec.sha256);
    CHECK(file_digest(marker) == marker_digest);
    CHECK_FALSE(spec.registered_original_missing(root.path));
}

TEST_CASE("A missing original retry preserves a file that arrives before the download is committed", "[PlatformLibrary]") {
    Directory root;
    const auto spec = DownloadSpec::from_detail(detail("complete"), file);
    StagedDownload::prepare(fixture_client("complete"), spec, root.path, cancellation())->commit(cancellation());
    const auto model = root.path / "website" / spec.key() / "model.glb";
    REQUIRE(boost::filesystem::remove(model));

    const auto retry = StagedDownload::prepare(fixture_client("complete"), spec, root.path, cancellation());
    { boost::filesystem::ofstream output(model); output << "user edit"; }
    REQUIRE_THROWS_AS(retry->commit(cancellation()), Error);
    CHECK(file_digest(model) == Slic3r::HonorAccount::digest("user edit"));
}

TEST_CASE("A new website version keeps an independently edited older download", "[PlatformLibrary]") {
    Directory root;const auto old_spec=DownloadSpec::from_detail(detail("complete"),file);
    StagedDownload::prepare(fixture_client("complete"),old_spec,root.path,cancellation())->commit(cancellation());
    const auto original=root.path/"website"/old_spec.key()/"model.glb";
    {boost::filesystem::ofstream edit(original);edit<<"useredit";}
    auto newer=detail("newbytes");
    newer["version"]={{"id","44444444-4444-4444-8444-444444444444"},{"version",3}};
    const auto new_spec=DownloadSpec::from_detail(newer,file);
    const auto id=StagedDownload::prepare(fixture_client("newbytes"),new_spec,root.path,cancellation())->commit(cancellation());
    REQUIRE(id!=old_spec.key());
    REQUIRE(file_digest(original)==Slic3r::HonorAccount::digest("useredit"));
    REQUIRE(file_digest(root.path/"website"/id/"model.glb")==new_spec.sha256);
    const auto entries=Slic3r::GUI::ModelLibraryRepository::read(root.path,*cancellation());
    REQUIRE(entries.size()==2);
}
TEST_CASE("Network and disk failures never register a partial model", "[PlatformLibrary]") {
    Directory root;const auto spec=DownloadSpec::from_detail(detail("complete"),file);
    int calls=0;
    REQUIRE_THROWS(StagedDownload::prepare(fixture_client("complete",[&](Cancellation){++calls;}),spec,root.path,cancellation(),{},
        [](const boost::filesystem::path&){return 0;}));
    REQUIRE(calls==0);REQUIRE(boost::filesystem::is_empty(root.path/"website"));
    REQUIRE_THROWS(StagedDownload::prepare(fixture_client("complete",[](Cancellation){throw Error(0,"connection lost");}),spec,root.path,cancellation()));
    REQUIRE(boost::filesystem::is_empty(root.path/"website"));REQUIRE(boost::filesystem::is_empty(root.path/"downloads"));
}
TEST_CASE("An invalidated asynchronous query cannot publish into a later request", "[PlatformLibrary]") {
    Worker worker;std::mutex mutex;std::condition_variable ready;bool entered=false,release=false;
    worker.submit(1,"old","",[&](Cancellation){std::unique_lock<std::mutex> lock(mutex);entered=true;ready.notify_all();ready.wait(lock,[&]{return release;});return Worker::Value{1,{}};});
    bool started;
    {std::unique_lock<std::mutex> lock(mutex);started=ready.wait_for(lock,std::chrono::seconds(2),[&]{return entered;});
        if(!started) release=true;}
    ready.notify_all();REQUIRE(started);
    worker.cancel();worker.submit(2,"new","",[](Cancellation){return Worker::Value{2,{}};});
    {std::lock_guard<std::mutex> lock(mutex);release=true;}ready.notify_all();
    std::deque<Worker::Result> results;const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(results.empty() && std::chrono::steady_clock::now()<end){results=worker.take();std::this_thread::yield();}
    REQUIRE(results.size()==1);REQUIRE(results.front().epoch==2);REQUIRE(results.front().value.json==2);
}
namespace {
Client catalog_client(std::function<Json(const std::string&,Cancellation)> response,std::string account="account",std::uint64_t generation=4) {
    return Client({"https://platform.example.test","native-only-token",std::move(account),generation},
        [response](const Identity&,const std::string& path,const std::string&,const std::string&,
            Cancellation cancel,std::size_t,std::function<bool(const char*,std::size_t)>,std::function<void(std::size_t,std::size_t)>) {
            return Binary{200,response(path,cancel).dump(),"application/json"};
        });
}
Json owned_record(int n) {
    const auto id=std::string("11111111-1111-4111-8111-")+std::string(12-std::to_string(n).size(),'0')+std::to_string(n);
    return {{"id",id},{"version_id",version},{"version",2},{"title","作品 "+std::to_string(n)},
        {"created_at","2026-11-10T00:00:00Z"},{"visibility",n%2?"private":"public"},
        {"status",n%3?"published":"draft"},{"withdrawn_at",n==2?Json("2026-11-11"):Json()}};
}
}
TEST_CASE("Owned uploads read every hundred-item page and preserve all publication states", "[PlatformLibrary]") {
    std::vector<std::string> calls;
    auto c=catalog_client([&](const std::string& path,Cancellation) {
        calls.push_back(path);const auto offset=std::stoul(path.substr(path.find('=')+1));
        Json batch=Json::array();for(auto n=offset;n<std::min<unsigned long>(offset+100,205);++n) batch.push_back(owned_record(int(n)));
        return batch;
    });
    const auto items=c.owned_models(cancellation());REQUIRE(items.size()==205);
    REQUIRE(calls==std::vector<std::string>{"/v1/me/models?offset=0","/v1/me/models?offset=100","/v1/me/models?offset=200"});
    REQUIRE(items[0].at("status")=="draft");REQUIRE(items[1].at("visibility")=="private");
    REQUIRE(items[2].at("withdrawn")==true);REQUIRE(items[0].at("versionId")==version);
    REQUIRE_FALSE(items[0].contains("viewCount"));
}
TEST_CASE("Owned uploads normalize before search sort and pagination and isolate their account cache", "[PlatformLibrary]") {
    int calls=0;auto c=catalog_client([&](const std::string&,Cancellation) {
        ++calls;Json batch=Json::array();for(int i=0;i<30;++i) batch.push_back(owned_record(i));return batch;
    });
    const auto first=c.personal("models",{{"sort","title"},{"offset","0"}},cancellation());
    REQUIRE(first.at("items").size()==24);REQUIRE(first.at("hasMore")==true);REQUIRE(first.at("total")==30);
    auto second=c.personal("models",{{"sort","title"},{"offset","24"}},cancellation(),first.at("cache"));
    REQUIRE(second.at("items").size()==6);REQUIRE(second.at("hasMore")==false);REQUIRE(calls==1);
    const auto search=c.personal("models",{{"q","作品 12"}},cancellation(),first.at("cache"));
    REQUIRE(search.at("items").size()==1);REQUIRE(search.at("items")[0].at("title")=="作品 12");
    auto other=catalog_client([&](const std::string&,Cancellation){++calls;return Json::array();},"other");
    REQUIRE(other.personal("models",Json::object(),cancellation(),first.at("cache")).at("items").empty());REQUIRE(calls==2);
    auto refreshed=catalog_client([&](const std::string&,Cancellation){++calls;return Json::array();},"account",5);
    REQUIRE(refreshed.personal("models",Json::object(),cancellation(),first.at("cache")).at("items").empty());REQUIRE(calls==3);
    REQUIRE(c.personal("models",Json::object(),cancellation()).at("total")==30);REQUIRE(calls==4);
}
TEST_CASE("Partial account endpoints preserve uploaded models and successful activity without invented counts", "[PlatformLibrary]") {
    auto record=owned_record(1);
    const auto c=catalog_client([&](const std::string& path,Cancellation) {
        if(path.find("/me/models?")!=std::string::npos) return Json::array({record});
        if(path.find("/likes?")!=std::string::npos) return Json{{"items",Json::array({{{"id",record.at("id")},
            {"versionId",version},{"version",2},{"title","public title"},{"likeCount",7}}})},{"total",1}};
        throw Error(404,"not deployed");
    });
    const auto all=c.personal("all",Json::object(),cancellation());
    REQUIRE(all.at("items").size()==1);REQUIRE(all.at("items")[0].at("visibility")=="private");
    REQUIRE(all.at("items")[0].at("likeCount")==7);REQUIRE_FALSE(all.at("items")[0].contains("viewCount"));
    REQUIRE(all.at("unavailable").size()==3);
    auto offline=catalog_client([](const std::string&,Cancellation)->Json {throw Error(0,"offline");});
    REQUIRE(offline.personal("all",Json::object(),cancellation()).at("items").empty());
    REQUIRE(offline.personal("all",Json::object(),cancellation()).at("unavailable").size()==5);
}
TEST_CASE("Cancelled or nonadvancing owned pages never become a reusable collection", "[PlatformLibrary]") {
    int calls=0;auto stop=cancellation();
    auto cancelled=catalog_client([&](const std::string&,Cancellation c) {++calls;*c=true;return Json::array({owned_record(1)});});
    REQUIRE_THROWS(cancelled.personal("models",Json::object(),stop));REQUIRE(calls==1);
    auto repeats=catalog_client([&](const std::string&,Cancellation) {++calls;Json batch=Json::array();
        for(int i=0;i<100;++i) batch.push_back(owned_record(i));return batch;});
    REQUIRE_THROWS(repeats.owned_models(cancellation()));REQUIRE(calls==3);
}
TEST_CASE("Details remain usable when optional statistics or engagement fail and restrict private interactions", "[PlatformLibrary]") {
    auto value=detail("complete");value["author"]={{"id","account"}};value["visibility"]="public";value["withdrawn"]=false;
    value["versions"]=Json::array({{{"id",version},{"version",2},{"status","published"}}});
    int optional=0;auto c=catalog_client([&](const std::string& path,Cancellation) {
        if(path.find("?version=")!=std::string::npos) return value;
        ++optional;throw Error(503,"unavailable");return Json();
    });
    auto result=c.presentation_detail(model,2,"visitor",cancellation());
    REQUIRE(result.at("id")==model);REQUIRE(result.at("owned")==true);REQUIRE(result.at("statistics").empty());
    REQUIRE(result.at("publicInteraction")==true);REQUIRE(optional==3);
    value["visibility"]="private";value["versions"][0]["status"]="draft";
    result=c.presentation_detail(model,2,"visitor",cancellation());
    REQUIRE(result.at("publicInteraction")==false);REQUIRE(result.at("version").at("status")=="draft");REQUIRE(optional==3);
}
TEST_CASE("A malformed account source cannot discard other successful personal collections", "[PlatformLibrary]") {
    const auto c=catalog_client([](const std::string& path,Cancellation) {
        if(path.find("/me/models?")!=std::string::npos) return Json::array({owned_record(1)});
        if(path.find("/likes?")!=std::string::npos) return Json{{"items",Json::array()},{"total","invalid"}};
        throw Error(503,"unavailable");return Json();
    });
    const auto result=c.personal("all",Json::object(),cancellation());
    REQUIRE(result.at("items").size()==1);REQUIRE(result.at("unavailable").size()==4);
}

TEST_CASE("The installed library handshake survives account publication and rejects obsolete documents", "[PlatformLibrary][LibraryBridge]") {
    using Channel=Slic3r::GUI::LibraryPresentationChannel;
    Channel channel;
    auto init=channel.begin("document-one");
    channel.push({{"type","account"},{"accountTag","first"},{"accountGeneration",4u}});
    REQUIRE(channel.take().empty());
    REQUIRE(init.at("type")=="init");
    Json ready={{"command","ready"},{"nonce","document-one"},{"documentGeneration",init.at("documentGeneration")}};
    REQUIRE(channel.accept(ready)==Channel::Acceptance::Ready);
    REQUIRE(channel.accept(ready)==Channel::Acceptance::Rejected);
    channel.push({{"type","account"},{"accountTag","first"},{"accountGeneration",4u}});
    channel.push({{"type","catalog"},{"items",Json::array({owned_record(1)})}});
    auto batch=channel.take();REQUIRE(batch.size()==2);
    REQUIRE(batch[1].at("accountTag")=="first");REQUIRE(batch[1].at("requestGeneration")==0);
    Json command={{"command","query"},{"nonce","document-one"},{"documentGeneration",init.at("documentGeneration")},
        {"accountTag","first"},{"accountGeneration",4u},{"requestGeneration",1u}};
    REQUIRE(channel.accept(command)==Channel::Acceptance::Command);
    REQUIRE(channel.accept(command)==Channel::Acceptance::Rejected);
    channel.push({{"type","catalog"},{"items",Json::array({owned_record(1)})}});
    auto old=channel.take();
    channel.push({{"type","account"},{"accountTag","second"},{"accountGeneration",5u}});
    channel.retry(std::move(old));
    batch=channel.take();REQUIRE(batch.size()==1);REQUIRE(batch[0].at("accountTag")=="second");
    command["requestGeneration"]=2u;REQUIRE(channel.accept(command)==Channel::Acceptance::Rejected);
    const auto newer=channel.begin("document-two");
    REQUIRE(newer.at("documentGeneration")!=init.at("documentGeneration"));
    REQUIRE(channel.accept(ready)==Channel::Acceptance::Rejected);
    REQUIRE(channel.take().empty());
}

TEST_CASE("Library presentation coalesces progress and retries only current snapshots", "[PlatformLibrary][LibraryBridge]") {
    using Channel=Slic3r::GUI::LibraryPresentationChannel;
    Channel channel;const auto init=channel.begin("nonce");
    REQUIRE(channel.accept({{"command","ready"},{"nonce","nonce"},
        {"documentGeneration",init.at("documentGeneration")}})==Channel::Acceptance::Ready);
    channel.push({{"type","account"},{"accountTag","account"},{"accountGeneration",4u}});
    for(unsigned i=0;i<1000;++i) channel.push({{"type","loading"},{"done",i}});
    auto batch=channel.take();REQUIRE(batch.size()==2);REQUIRE(batch.back().at("done")==999);
    channel.retry(batch);REQUIRE(channel.take()==batch);
    channel.push({{"type","loading"},{"active",true}});
    REQUIRE(channel.accept({{"command","cancel"},{"nonce","nonce"},{"documentGeneration",init.at("documentGeneration")},
        {"accountTag","account"},{"accountGeneration",4u},{"requestGeneration",1u}})==Channel::Acceptance::Command);
    REQUIRE(channel.take().empty());
    channel.retry(batch);REQUIRE(channel.take().empty());
    channel.push({{"type","loading"},{"active",false}});
    REQUIRE(channel.take()[0].at("requestGeneration")==1);
}

TEST_CASE("Personal uploads are presented before optional activity requests finish", "[PlatformLibrary][LibraryBridge]") {
    int snapshots=0;bool got_uploads=false;
    const auto c=catalog_client([&](const std::string& path,Cancellation) {
        if(path.find("/me/models?")!=std::string::npos) return Json::array({owned_record(1)});
        REQUIRE(got_uploads);
        throw Error(503,"unavailable");return Json();
    });
    const auto result=c.personal("all",Json::object(),cancellation(),Json::object(),[&](const Json& value) {
        ++snapshots;REQUIRE(value.at("items").size()==1);got_uploads=true;
    });
    REQUIRE(snapshots==5);REQUIRE(result.at("items").size()==1);
    REQUIRE(result.at("unavailable").size()==4);
}

TEST_CASE("An invalid owned upload cannot hide the remaining valid uploads", "[PlatformLibrary][LibraryBridge]") {
    auto invalid=owned_record(2);invalid["version_id"]=nullptr;
    const auto c=catalog_client([&](const std::string&,Cancellation) {return Json::array({owned_record(1),invalid,owned_record(3)});});
    const auto result=c.personal("models",Json::object(),cancellation());
    REQUIRE(result.at("items").size()==2);REQUIRE(result.at("unavailable")==Json::array({"models"}));
    const auto cached=c.personal("models",Json::object(),cancellation(),result.at("cache"));
    REQUIRE(cached.at("items").size()==2);REQUIRE(cached.at("unavailable")==result.at("unavailable"));
}

TEST_CASE("A rejected library queue never executes its download command", "[PlatformLibrary][LibraryDownload]") {
    Worker worker;worker.stop();bool executed=false;
    REQUIRE_FALSE(worker.submit(1,"download",file,[&](Cancellation){executed=true;return Worker::Value{};},true));
    REQUIRE_FALSE(executed);REQUIRE(worker.take().empty());
}

TEST_CASE("Cancelled library progress and partial results cannot contaminate the next request", "[PlatformLibrary][LibraryDownload]") {
    Worker worker;std::promise<void> entered,release;const auto released=release.get_future().share();
    Cancellation old;
    REQUIRE(worker.submit(1,"download","old",[&](Cancellation cancel) {
        old=cancel;worker.publish(1,"download","old",Worker::Value{10,{}},cancel);entered.set_value();released.wait();
        worker.publish(1,"download","old",Worker::Value{99,{}},cancel);
        return Worker::Value{};
    }));
    const auto started=entered.get_future().wait_for(std::chrono::seconds(2));
    if(started!=std::future_status::ready) release.set_value();
    REQUIRE(started==std::future_status::ready);
    const auto intermediate = worker.take();
    worker.cancel("download","old");release.set_value();
    REQUIRE(intermediate.size()==1);
    REQUIRE(intermediate.front().value.json==10);
    REQUIRE(worker.submit(2,"download","new",[](Cancellation) {return Worker::Value{5,{}};}));
    std::deque<Worker::Result> results;const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(results.empty() && std::chrono::steady_clock::now()<end) {results=worker.take();std::this_thread::yield();}
    REQUIRE(results.size()==1);REQUIRE(results.front().epoch==2);REQUIRE(results.front().value.json==5);
    REQUIRE_FALSE(worker.publish(1,"download","old",Worker::Value{99,{}},old));
}

TEST_CASE("An interrupted download can start once with the renewed credentials", "[PlatformLibrary][LibraryDownload]") {
    using Slic3r::GUI::LibraryDownloadRequest;
    using Phase = LibraryDownloadRequest::Phase;
    LibraryDownloadRequest request{std::string(model) + ":" + version, file, 27};
    request.phase = Phase::Transfer;
    request.done = 32;
    request.total = 64;
    request.credentials_changed(true);
    REQUIRE(request.phase == Phase::WaitingForAccount);
    REQUIRE(request.done == 32);
    request.credentials_changed(true);
    REQUIRE(request.resume());
    REQUIRE(request.phase == Phase::Checking);
    REQUIRE(request.done == 0);
    REQUIRE(request.total == 64);
    REQUIRE(request.request == 27);
    REQUIRE(request.file == file);
    request.credentials_changed(true);
    REQUIRE(request.phase == Phase::Failed);
    REQUIRE_FALSE(request.resume());
}

TEST_CASE("Credential changes leave local registration attached to its download", "[PlatformLibrary][LibraryDownload]") {
    using Slic3r::GUI::LibraryDownloadRequest;
    using Phase = LibraryDownloadRequest::Phase;
    LibraryDownloadRequest request{std::string(model) + ":" + version, file, 27};
    request.phase = Phase::Registering;
    request.registration_scan = 42;
    request.done = request.total = 64;
    request.credentials_changed(true);
    request.credentials_changed(false);
    REQUIRE_FALSE(request.resume());
    REQUIRE_FALSE(request.cancelable());
    REQUIRE(request.phase == Phase::Registering);
    REQUIRE(request.registration_scan == 42);
    REQUIRE(request.done == request.total);
}

TEST_CASE("Download failures leave Chinese-path storage clean and keep existing files", "[PlatformLibrary][LibraryDownload]") {
    Directory temporary;const auto root=temporary.path/boost::filesystem::path(L"中文模型目录");
    const auto spec=DownloadSpec::from_detail(detail("complete"),file);
    for(const unsigned status:{401u,403u,404u}) {
        auto client=fixture_client("complete",[status](Cancellation){throw Error(status,"下载请求未完成");});
        try {StagedDownload::prepare(client,spec,root,cancellation());FAIL("Expected rejected download");}
        catch(const Error& error) {REQUIRE(error.status==status);}
        REQUIRE(boost::filesystem::is_empty(root/"website"));REQUIRE(boost::filesystem::is_empty(root/"downloads"));
    }
    REQUIRE(StagedDownload::prepare(fixture_client("complete"),spec,root,cancellation())->commit(cancellation())==spec.key());
    REQUIRE(file_digest(root/"website"/spec.key()/"model.glb")==spec.sha256);
}
