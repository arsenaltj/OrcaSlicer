#include <catch2/catch_test_macros.hpp>
#include "test_utils.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelWorkspaceCapabilities.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelLibraryLoader.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchHistorySnapshot.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchImportPresentation.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchTopologyDetails.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyWorkbenchSession.hpp"
#include "slic3r/GUI/AI/ColorMatching/ColorMatchingComputation.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include <boost/filesystem.hpp>
#include <boost/filesystem/fstream.hpp>
#include <condition_variable>
#include <chrono>

using namespace Slic3r;
using namespace Slic3r::GUI;

TEST_CASE("Library thumbnails remain bounded and every requested thumbnail is delivered", "[AtomicModelCapabilities][UiLifecycle]")
{
    std::mutex mutex;
    std::condition_variable changed;
    size_t decoded = 0;
    ModelLibraryLoader loader({{}, [&](const auto&, const auto&, int, const auto&) {
        { std::lock_guard<std::mutex> lock(mutex); ++decoded; changed.notify_all(); }
        ModelLibraryLoader::Thumbnail result {0, 0};
        result.width = result.height = 1; result.rgb = {4, 5, 6}; return result;
    }});
    auto request = std::make_shared<ModelLibraryLoader::Request>();
    request->revision = 1; request->entries.resize(130);
    REQUIRE(loader.submit(request));
    bool filled;
    { std::unique_lock<std::mutex> lock(mutex);
      filled = changed.wait_for(lock, std::chrono::seconds(3), [&] { return decoded >= 64; }); }
    std::optional<ModelLibraryLoader::Snapshot> snapshot;
    std::vector<ModelLibraryLoader::Thumbnail> batch;
    std::vector<size_t> delivered;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (delivered.size() < 130 && std::chrono::steady_clock::now() < deadline) {
        loader.take(snapshot, batch, 2);
        CHECK(batch.size() <= 2);
        for (const auto& thumbnail : batch) delivered.push_back(thumbnail.index);
        std::this_thread::yield();
    }
    loader.stop();
    REQUIRE(filled);
    REQUIRE(delivered.size() == 130);
    for (size_t i = 0; i < delivered.size(); ++i) CHECK(delivered[i] == i);
}

TEST_CASE("Canceling a full thumbnail queue permits a replacement scan and shutdown", "[AtomicModelCapabilities][UiLifecycle]")
{
    std::mutex mutex;
    std::condition_variable changed;
    size_t decoded = 0;
    ModelLibraryLoader loader({[](const auto&, const auto&) { return std::vector<ModelLibraryEntry>{}; },
        [&](const auto&, const auto&, int, const auto&) {
            { std::lock_guard<std::mutex> lock(mutex); ++decoded; changed.notify_all(); }
            return ModelLibraryLoader::Thumbnail {0, 0};
        }});
    auto thumbnails = std::make_shared<ModelLibraryLoader::Request>();
    thumbnails->revision = 1; thumbnails->entries.resize(200);
    REQUIRE(loader.submit(thumbnails));
    bool filled;
    { std::unique_lock<std::mutex> lock(mutex);
      filled = changed.wait_for(lock, std::chrono::seconds(3), [&] { return decoded >= 64; }); }
    loader.cancel();
    auto scan = std::make_shared<ModelLibraryLoader::Request>(); scan->revision = 2; scan->scan = true;
    REQUIRE(loader.submit(scan));
    std::optional<ModelLibraryLoader::Snapshot> snapshot;
    std::vector<ModelLibraryLoader::Thumbnail> batch;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!snapshot && std::chrono::steady_clock::now() < deadline) { loader.take(snapshot, batch, 2); std::this_thread::yield(); }
    loader.stop();
    REQUIRE(filled);
    REQUIRE(snapshot.has_value());
    REQUIRE(snapshot->revision == 2);
    REQUIRE(batch.empty());
}

TEST_CASE("Saved versions in one task retain independent asset and thumbnail identities", "[AtomicModelCapabilities][WorkbenchHistory]")
{
    ModelLibraryEntry original, saved;
    original.job_id = "task"; original.model_path = "original.obj";
    saved = original; saved.model_path = "saved.obj";
    CHECK(workbench_history_key(original) != workbench_history_key(saved));
    const auto identity = workbench_history_key(original);
    original.title = "Renamed";
    CHECK(workbench_history_key(original) == identity);
    ModelGenerationUIHistoryEntry previous, next;
    previous.asset_key = workbench_history_key(saved); previous.thumbnail_source = "source96";
    previous.thumbnail_ready = true; previous.thumbnail_revision = 7;
    previous.thumbnail_width = 1; previous.thumbnail_height = 1; previous.thumbnail_rgb = {10, 20, 30};
    next.asset_key = previous.asset_key; next.thumbnail_source = previous.thumbnail_source;
    REQUIRE(retain_workbench_thumbnail(next, previous));
    CHECK(next.thumbnail_rgb == previous.thumbnail_rgb); CHECK(next.thumbnail_revision == 7);
    next.asset_key = workbench_history_key(original);
    CHECK_FALSE(retain_workbench_thumbnail(next, previous));
}

TEST_CASE("Deleting a displayed history version selects its next neighbor before its previous neighbor",
          "[AtomicModelCapabilities][WorkbenchHistory]")
{
    const std::vector<std::string> keys {"first", "current", "next"};
    REQUIRE(workbench_history_fallback_key(keys, "current"));
    CHECK(*workbench_history_fallback_key(keys, "current") == "next");
    CHECK(*workbench_history_fallback_key({"first", "current"}, "current") == "first");
    CHECK_FALSE(workbench_history_fallback_key({"current"}, "current"));
    CHECK_FALSE(workbench_history_fallback_key(keys, "stale"));
}

TEST_CASE("Changed thumbnail sources DPI and unfinished decodes invalidate only their cached image", "[AtomicModelCapabilities][WorkbenchHistory]")
{
    ModelGenerationUIHistoryEntry previous, next;
    previous.asset_key = next.asset_key = "model";
    previous.thumbnail_source = next.thumbnail_source = "stamp72";
    CHECK_FALSE(retain_workbench_thumbnail(next, previous));
    previous.thumbnail_ready = true;
    CHECK(retain_workbench_thumbnail(next, previous)); // Unavailable thumbnail is also a completed decode.
    next.thumbnail_source = "stamp96";
    CHECK_FALSE(retain_workbench_thumbnail(next, previous));
    ModelLibraryEntry entry;
    entry.ai_image_path = "missing-primary.png"; entry.reference_image_path = "missing-fallback.png";
    const auto signature = workbench_thumbnail_source(entry, "library", 72);
    CHECK(workbench_thumbnail_source(entry, "library", 96) != signature);
    entry.reference_image_path = "different.png";
    CHECK(workbench_thumbnail_source(entry, "library", 72) != signature);
    CHECK(fit_workbench_thumbnail_size(640, 480, 96, 96) == wxSize(96, 72));
    CHECK(fit_workbench_thumbnail_size(480, 640, 96, 96) == wxSize(72, 96));
    CHECK(fit_workbench_thumbnail_size(0, 640, 96, 96) == wxSize());
}

TEST_CASE("Workbench check details report the current result and only verified repair counts",
          "[AtomicModelCapabilities][PostGenerationWorkbench]")
{
    WorkbenchCheckResult result;
    CHECK(workbench_check_status_line(result) == "模型尚未检查");
    result.status = WorkbenchCheckStatus::Running;
    result.phase = WorkbenchCheckPhase::Repairing;
    CHECK(workbench_check_status_line(result) == "高级修复进行中");
    result.status = WorkbenchCheckStatus::Normal;
    result.phase = WorkbenchCheckPhase::Idle;
    result.summary = "开放边 0；非流形边 0。";
    CHECK(workbench_check_status_line(result) == "检查通过");
    result.before_faces = 10;
    CHECK(workbench_check_face_counts(result).current == 10);
    CHECK(workbench_check_face_counts(result).before_repair == 0);
    CHECK(workbench_check_next_step(result).empty());

    result.after_faces = 8;
    result.candidate_status = RepairCandidateStatus::Ready;
    CHECK(workbench_check_status_line(result) == "正在保存修复结果……");
    CHECK(workbench_check_face_counts(result).before_repair == 0);

    result.candidate_status = RepairCandidateStatus::Accepted;
    CHECK(workbench_check_status_line(result) == "已修复并保存");
    CHECK(workbench_check_face_counts(result).current == 8);
    CHECK(workbench_check_face_counts(result).before_repair == 10);
    result.before_faces = 0;
    CHECK(workbench_check_face_counts(result).current == 8);
    CHECK(workbench_check_face_counts(result).before_repair == 0);

    // A reopened certificate can describe the current mesh without publication state.
    result.candidate_status = RepairCandidateStatus::None;
    result.before_faces = 8;
    CHECK(workbench_check_status_line(result) == "检查通过");
    CHECK(workbench_check_face_counts(result).current == 8);
    CHECK(workbench_check_face_counts(result).before_repair == 0);

    result.status = WorkbenchCheckStatus::Attention;
    result.boundary_edges = 12;
    result.appearance_confidence = 0.42;
    result.repair_reason = "内部诊断";
    CHECK(workbench_check_status_line(result) == "检查失败");
    CHECK(workbench_check_next_step(result) == "模型表面有未闭合区域，请重新检查。");
    result.candidate_status = RepairCandidateStatus::Failed;
    CHECK(workbench_check_status_line(result) == "修复失败");
    result.issue = WorkbenchCheckIssue::RecheckFailed;
    CHECK(workbench_check_next_step(result) == "修复结果未通过复检，请重新检查。");
    result.issue = WorkbenchCheckIssue::SaveFailed;
    CHECK(workbench_check_status_line(result) == "保存失败");
    CHECK(workbench_check_next_step(result).find("重新检查") != std::string::npos);
    result.issue = WorkbenchCheckIssue::Canceled;
    CHECK(workbench_check_status_line(result) == "已取消");
    CHECK(workbench_check_next_step(result).find("重新检查") != std::string::npos);

    CHECK_FALSE(workbench_check_can_locate(result, ""));
    result.model_sha256 = "checked-mesh";
    CHECK_FALSE(workbench_check_can_locate(result, "checked-mesh"));
    result.issue_faces = {1, 2};
    CHECK_FALSE(workbench_check_can_locate(result, "checked-mesh"));
    result.issue = WorkbenchCheckIssue::RepairFailed;
    CHECK_FALSE(workbench_check_can_locate(result, "different-mesh"));
    CHECK(workbench_check_can_locate(result, "checked-mesh"));
}

TEST_CASE("Topology details show verified measurements for the current preview",
          "[AtomicModelCapabilities][PostGenerationWorkbench]")
{
    WorkbenchCheckResult check;
    check.model_sha256 = "checked-mesh";

    SECTION("Clean topology stays compact after repair and after reopening history") {
        check.status = WorkbenchCheckStatus::Normal;
        check.candidate_status = RepairCandidateStatus::Accepted;
        check.self_intersections_checked = true;
        check.isolated_components = 2;

        const auto repaired = workbench_topology_details(check, "checked-mesh");
        CHECK(repaired.summary == "未发现拓扑异常");
        REQUIRE(repaired.rows.size() == 3);
        CHECK(repaired.rows[1] == "连通组件 2 个");
        CHECK(repaired.rows[2] == "未发现自交");

        check.candidate_status = RepairCandidateStatus::None;
        CHECK(workbench_topology_details(check, "checked-mesh").rows == repaired.rows);
    }

    SECTION("Measured problems include their counts and the self check state") {
        check.status = WorkbenchCheckStatus::Failed;
        check.issue = WorkbenchCheckIssue::RepairFailed;
        check.boundary_edges = 3;
        check.boundary_loops = 1;
        check.nonmanifold_edges = 2;
        check.nonmanifold_vertices = 4;
        check.degenerate_faces = 5;
        check.duplicate_faces = 6;
        check.inconsistent_edges = 7;

        const auto details = workbench_topology_details(check, "checked-mesh");
        CHECK(details.summary == "发现拓扑异常");
        REQUIRE(details.rows.size() == 5);
        CHECK(details.rows[0] == "开放边 3 条 · 边界环 1 个");
        CHECK(details.rows[1] == "非流形边 2 条 · 非流形顶点 4 个");
        CHECK(details.rows[2] == "退化面 5 个 · 重复面 6 个");
        CHECK(details.rows[3] == "方向不一致 7 条边");
        CHECK(details.rows[4] == "自交检测未完成");
    }

    SECTION("Self intersection is presented as a detection result") {
        check.status = WorkbenchCheckStatus::Failed;
        check.self_intersections_checked = true;
        check.self_intersections = 1;

        const auto details = workbench_topology_details(check, "checked-mesh");
        CHECK(details.summary == "发现自交");
        REQUIRE(details.rows.size() == 1);
        CHECK(details.rows.front() == "发现自交");
    }

    SECTION("Completed mesh checks report an unfinished self intersection test separately") {
        check.status = WorkbenchCheckStatus::Normal;
        const auto details = workbench_topology_details(check, "checked-mesh");
        CHECK(details.summary == "自交检测未完成");
        REQUIRE(details.rows.size() == 2);
        CHECK(details.rows.front() == "未发现拓扑异常");
        CHECK(details.rows.back() == "自交检测未完成");
    }

    SECTION("Missing, unfinished, or obsolete results stay unavailable") {
        check.status = WorkbenchCheckStatus::Failed;
        check.before_faces = 10;
        CHECK(workbench_topology_details(check, "checked-mesh").summary == "暂无拓扑记录");

        check.boundary_edges = 3;
        check.status = WorkbenchCheckStatus::Running;
        CHECK(workbench_topology_details(check, "checked-mesh").rows.empty());
        check.status = WorkbenchCheckStatus::Failed;
        CHECK(workbench_topology_details(check, "").rows.empty());
        CHECK(workbench_topology_details(check, "other-mesh").rows.empty());
        check.issue = WorkbenchCheckIssue::SourceChanged;
        CHECK(workbench_topology_details(check, "checked-mesh").rows.empty());
        check.issue = WorkbenchCheckIssue::None;
        check.candidate_status = RepairCandidateStatus::Ready;
        CHECK(workbench_topology_details(check, "checked-mesh").rows.empty());
    }
}

TEST_CASE("Automatic checks wait for the workbench and keep one progress card through every phase",
          "[AtomicModelCapabilities][PostGenerationWorkbench][UiRedesign]")
{
    CHECK_FALSE(workbench_automatic_check_should_start(false, true, true));
    CHECK_FALSE(workbench_automatic_check_should_start(true, false, true));
    CHECK_FALSE(workbench_automatic_check_should_start(true, true, false));
    CHECK(workbench_automatic_check_should_start(true, true, true));

    WorkbenchCheckResult result;
    result.source = WorkbenchCheckSource::Automatic;
    result.status = WorkbenchCheckStatus::Running;
    for (const auto phase : {WorkbenchCheckPhase::Inspecting, WorkbenchCheckPhase::Repairing,
                             WorkbenchCheckPhase::Rechecking}) {
        result.phase = phase;
        CHECK_FALSE(workbench_check_card_should_show(false, true, true, true, false, result));
        CHECK_FALSE(workbench_check_card_should_show(true, false, true, true, false, result));
        CHECK(workbench_check_card_should_show(true, true, true, true, false, result));
        CHECK(workbench_floating_card_mode(true, true, false, true, true, false, false, result) ==
              WorkbenchFloatingCardMode::ModelCheck);
        CHECK(workbench_floating_card_mode(true, true, true, true, true, false, false, result) ==
              WorkbenchFloatingCardMode::HonorSuiteSemantic);
    }

    CHECK(workbench_floating_card_mode(false, true, true, true, true, false, false, result) ==
          WorkbenchFloatingCardMode::None);
    CHECK(workbench_floating_card_mode(true, false, true, true, true, false, false, result) ==
          WorkbenchFloatingCardMode::None);

    result.status = WorkbenchCheckStatus::Normal;
    result.phase = WorkbenchCheckPhase::Idle;
    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));
    CHECK(workbench_check_card_should_show(true, true, true, false, true, result));
    CHECK(workbench_floating_card_mode(true, true, false, true, false, false, false, result) ==
          WorkbenchFloatingCardMode::None);
    CHECK(workbench_floating_card_mode(true, true, false, true, false, true, false, result) ==
          WorkbenchFloatingCardMode::ModelCheck);

    result.source = WorkbenchCheckSource::Manual;
    result.status = WorkbenchCheckStatus::Running;
    result.phase = WorkbenchCheckPhase::Inspecting;
    CHECK(workbench_check_card_should_show(true, true, false, true, false, result));
    CHECK_FALSE(workbench_modal_navigation_blocked(true, false, false, false, true, false, false, result));
    CHECK(workbench_modal_navigation_blocked(true, true, false, false, true, false, false, result));
    result.phase = WorkbenchCheckPhase::Repairing;
    CHECK(workbench_check_card_should_show(true, true, false, true, false, result));
}

TEST_CASE("Both check entry points show cancellable progress from inspection through rechecking",
          "[AtomicModelCapabilities][PostGenerationWorkbench][WorkbenchCheckLifecycle]")
{
    for (const auto source : {WorkbenchCheckSource::Automatic, WorkbenchCheckSource::Manual}) {
        for (const auto phase : {WorkbenchCheckPhase::Inspecting, WorkbenchCheckPhase::Repairing,
                                WorkbenchCheckPhase::Rechecking}) {
            WorkbenchCheckResult result;
            result.source = source;
            result.phase = phase;
            result.status = WorkbenchCheckStatus::Running;
            CHECK(workbench_floating_card_mode(true, true, false, false, true, false, false, result) ==
                  WorkbenchFloatingCardMode::ModelCheck);
            CHECK_FALSE(workbench_check_card_should_show(true, false, true, true, false, result));
            CHECK_FALSE(workbench_check_card_should_show(false, true, true, true, false, result));
        }
    }
}

TEST_CASE("Manual check results stay visible until dismissed, including saved models",
          "[AtomicModelCapabilities][PostGenerationWorkbench][WorkbenchCheckLifecycle]")
{
    WorkbenchCheckResult result;
    result.source = WorkbenchCheckSource::Manual;
    result.purpose = WorkbenchCheckPurpose::SavedModelReadOnly;
    result.status = WorkbenchCheckStatus::Normal;
    CHECK(workbench_check_card_should_show(true, true, true, false, false, result));
    CHECK_FALSE(workbench_check_card_should_show(true, true, false, false, false, result));

    result.status = WorkbenchCheckStatus::Failed;
    result.issue = WorkbenchCheckIssue::RepairFailed;
    CHECK(workbench_check_card_should_show(true, true, true, false, false, result));
    result.issue = WorkbenchCheckIssue::Canceled;
    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));

    result.status = WorkbenchCheckStatus::Normal;
    result.issue = WorkbenchCheckIssue::None;
    result.candidate_status = RepairCandidateStatus::Accepted;
    CHECK(workbench_check_card_should_show(true, true, true, false, false, result));
    result.source = WorkbenchCheckSource::Automatic;
    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));
}

TEST_CASE("External model rechecks use the details table for every completed inspection",
          "[AtomicModelCapabilities][PostGenerationWorkbench][WorkbenchCheckLifecycle]")
{
    WorkbenchCheckResult result;
    result.status = WorkbenchCheckStatus::Running;
    CHECK_FALSE(workbench_modal_navigation_blocked(true, true, false, false, true, false, false, result, true));
    CHECK_FALSE(workbench_external_recheck_has_result(result));

    result.source = WorkbenchCheckSource::Manual;
    CHECK(workbench_floating_card_mode(true, true, false, false, true, false, false, result, true) ==
          WorkbenchFloatingCardMode::ModelCheck);
    CHECK_FALSE(workbench_external_recheck_has_result(result));

    for (const auto status : {WorkbenchCheckStatus::Normal, WorkbenchCheckStatus::Attention,
                             WorkbenchCheckStatus::Invalid, WorkbenchCheckStatus::Failed}) {
        result.status = status;
        CHECK(workbench_external_recheck_has_result(result));
        CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result, true));
        CHECK_FALSE(workbench_modal_navigation_blocked(true, true, false, true, false, false, false, result, true));
    }
    result.issue = WorkbenchCheckIssue::Canceled;
    CHECK_FALSE(workbench_external_recheck_has_result(result));
}

TEST_CASE("Portrait source risk checks never become generic failure modals",
          "[AtomicModelCapabilities][PostGenerationWorkbench][WorkbenchArtifactValidation][P0]")
{
    WorkbenchCheckResult result;
    result.source = WorkbenchCheckSource::Automatic;
    result.purpose = WorkbenchCheckPurpose::PortraitSourceRisk;
    result.status = WorkbenchCheckStatus::Invalid;
    result.phase = WorkbenchCheckPhase::Idle;
    CHECK(workbench_check_status_line(result) == "检查失败");
    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));

    result.status = WorkbenchCheckStatus::Running;
    result.phase = WorkbenchCheckPhase::Inspecting;
    CHECK(workbench_check_card_should_show(true, true, true, true, false, result));

    result.status = WorkbenchCheckStatus::Failed;
    result.phase = WorkbenchCheckPhase::Idle;
    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));
}

TEST_CASE("Native partition repair keeps the original repair modal above terminal checks",
          "[AtomicModelCapabilities][PostGenerationWorkbench][PortraitNativePartition][P0]")
{
    WorkbenchCheckResult result;
    result.source = WorkbenchCheckSource::Automatic;
    result.purpose = WorkbenchCheckPurpose::GeneralImport;
    result.status = WorkbenchCheckStatus::Invalid;
    result.phase = WorkbenchCheckPhase::Idle;

    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));
    CHECK(workbench_floating_card_mode(true, true, true, true, false, false, true, result) ==
          WorkbenchFloatingCardMode::ModelCheck);
    CHECK(workbench_modal_navigation_blocked(true, true, true, true, false, false, true, result));

    result.status = WorkbenchCheckStatus::Failed;
    CHECK_FALSE(workbench_check_card_should_show(true, true, true, false, false, result));
    CHECK(workbench_floating_card_mode(true, true, true, true, false, false, true, result) ==
          WorkbenchFloatingCardMode::ModelCheck);

    CHECK(workbench_floating_card_mode(true, true, true, true, false, false, false, result) ==
          WorkbenchFloatingCardMode::HonorSuiteSemantic);
}

TEST_CASE("Partial thumbnail requests publish into their original asset slots", "[AtomicModelCapabilities][WorkbenchHistory]")
{
    ModelLibraryLoader loader({{}, [](const auto&, const auto&, int, const auto&) {
        ModelLibraryLoader::Thumbnail result {0, 0}; result.width = result.height = 1; result.rgb = {4, 5, 6}; return result;
    }});
    auto request = std::make_shared<ModelLibraryLoader::Request>();
    request->revision = 23; request->for_shell = true; request->entries.resize(2); request->indices = {3, 8};
    request->indices.pop_back(); CHECK_FALSE(loader.submit(request));
    request->indices.push_back(8);
    REQUIRE(loader.submit(request));
    std::optional<ModelLibraryLoader::Snapshot> snapshot;
    std::vector<ModelLibraryLoader::Thumbnail> results, batch;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (results.size() < 2 && std::chrono::steady_clock::now() < deadline) {
        batch.clear();
        loader.take(snapshot, batch); results.insert(results.end(), batch.begin(), batch.end()); std::this_thread::yield();
    }
    loader.stop(); REQUIRE(results.size() == 2);
    CHECK(results[0].index == 3); CHECK(results[1].index == 8);
    CHECK(results[0].revision == 23); CHECK(results[1].for_shell);
}

TEST_CASE("Import feedback remains inside the center viewport across sidebar sizes and clipping", "[AtomicModelCapabilities][WorkbenchImportPresentation]")
{
    const wxRect content(0, 0, 1200, 800);
    const auto center = workbench_import_feedback_bounds(wxRect(280, 12, 628, 776), content);
    CHECK(center == wxRect(280, 12, 628, 776));
    CHECK(center.GetRight() < 920); // Visible right asset rail.
    CHECK(workbench_import_feedback_bounds(wxRect(-100, 10, 600, 780), content) == wxRect(0, 10, 500, 780));
    CHECK(workbench_import_feedback_bounds(wxRect(280, 0, 900, 900), wxRect(0, 0, 900, 600)) == wxRect(280, 0, 620, 600));
    CHECK(workbench_import_feedback_bounds(wxRect(1300, 0, 100, 100), content).IsEmpty());

    CHECK(workbench_import_card_bounds(wxRect(280, 12, 628, 776), content, wxSize(410, 184)) ==
          wxRect(389, 308, 410, 184));
    CHECK(workbench_import_card_bounds(wxRect(-100, 10, 300, 150), content, wxSize(410, 184)) ==
          wxRect(0, 10, 200, 150));
    CHECK(workbench_import_card_bounds(wxRect(1300, 0, 100, 100), content, wxSize(410, 184)).IsEmpty());
}

TEST_CASE("Loading feedback follows the owner window from the visible source view", "[AtomicModelCapabilities][WorkbenchImportPresentation]")
{
    const wxRect owner(100, 60, 1200, 800), content(160, 80, 1140, 760);
    const wxRect source_viewport(380, 95, 700, 730);
    const wxSize card_size(410, 184);
    const WorkbenchLoadingCardAnchor anchor(source_viewport, content, owner);
    CHECK(anchor.bounds(owner, card_size) == wxRect(525, 368, 410, 184));
    CHECK(anchor.bounds(wxRect(230, 95, 1200, 800), card_size) == wxRect(655, 403, 410, 184));
    CHECK(anchor.bounds(wxRect(100, 60, 600, 400), card_size) == wxRect(240, 167, 350, 184));

    const WorkbenchLoadingCardAnchor from_history(wxRect{}, content, owner);
    CHECK(from_history.bounds(owner, card_size) == workbench_import_card_bounds(content, owner, card_size));
}
namespace Matching = LocalPrintColorMatching;

namespace {
Matching::Input input()
{
    Matching::Input value;
    value.identity.source_sha256 = std::string(64, 'a'); value.identity.geometry_id = std::string(64, 'b');
    value.identity.material_fingerprint = "materials"; value.identity.process_fingerprint = "process";
    value.identity.requested_color_count = 2; value.identity.face_count = 2;
    value.identity.physical_channels = {{0, "#FFFFFF", "PLA", true}, {1, "#000000", "PLA", true}};
    value.faces = {{{1.f, 1.f, 1.f}, 1.0}, {{0.f, 0.f, 0.f}, 1.0}};
    return value;
}
struct Snapshot { boost::filesystem::path candidate, source; int value; };
}

TEST_CASE("Minimal model capabilities compose without creating a window or generation panel", "[AtomicModelCapabilities]")
{
    int opened = 0;
    ModelWorkspaceCapabilities capabilities("fixture-root", {{}, [&](ModelLibraryCommand kind, const ModelLibraryEntry& item) {
        CHECK(kind == ModelLibraryCommand::OpenModel); CHECK(item.job_id == "existing"); ++opened; return true;
    }});
    ModelLibraryEntry asset; asset.job_id = "existing"; asset.model_path = "existing.glb";
    capabilities.library->replace({asset});
    CHECK(capabilities.library->execute(ModelLibraryCommand::OpenModel, capabilities.library->token(0)));
    capabilities.colors->draft().input = input();
    auto result = Matching::compute(capabilities.colors->draft().input); REQUIRE(result.ok());
    CHECK(capabilities.colors->publish(0, std::string(64, 'a'), std::string(64, 'b'), std::move(result)));
    CHECK(opened == 1); CHECK(capabilities.colors->draft().has_result);
}

TEST_CASE("Library actions reject changed snapshots and active edits without invoking ports", "[AtomicModelCapabilities]")
{
    bool editable = true; int calls = 0;
    ModelLibraryApplication library("root", {[&] { return editable; }, [&](auto, const auto&) { ++calls; return true; }});
    ModelLibraryEntry asset; asset.job_id = "asset"; asset.model_path = "asset.glb";
    library.replace({asset}); const auto token = library.token(0);
    SECTION("list replacement") { library.replace({asset}); }
    SECTION("active edit") { editable = false; }
    SECTION("design cannot be imported") { asset.design_only = true; library.replace({asset}); }
    CHECK_FALSE(library.execute(ModelLibraryCommand::Import, token)); CHECK(calls == 0);
}

TEST_CASE("Library actions preserve the selected asset across synchronous list replacement", "[AtomicModelCapabilities]")
{
    ModelLibraryApplication library("root");
    ModelLibraryEntry asset; asset.job_id = "source"; library.replace({asset});
    library.set_ports({{}, [&](auto, const ModelLibraryEntry& entry) {
        library.replace({}); CHECK(entry.job_id == "source"); return true;
    }});
    CHECK(library.execute(ModelLibraryCommand::OpenImage, library.token(0)));
}

TEST_CASE("Library permission callbacks cannot execute detached or replaced assets", "[AtomicModelCapabilities]")
{
    ModelLibraryApplication library("root");
    ModelLibraryEntry asset; asset.job_id = "source"; library.replace({asset});
    int calls = 0;
    SECTION("list changes while permission is checked") {
        library.set_ports({[&] { library.replace({}); return true; }, [&](auto, const auto&) { ++calls; return true; }});
        CHECK_FALSE(library.execute(ModelLibraryCommand::OpenModel, library.token(0)));
    }
    SECTION("ports detach while permission is checked") {
        library.set_ports({[&] { library.set_ports({}); return true; }, [&](auto, const auto&) { ++calls; return true; }});
        CHECK_FALSE(library.execute(ModelLibraryCommand::OpenModel, library.token(0)));
    }
    SECTION("local import detaches while permission is checked") {
        library.set_ports({[&] { library.set_ports({}); return true; }, {}, [&] { ++calls; }});
        library.choose_local();
    }
    SECTION("old token cannot invoke a new policy") {
        const auto token = library.token(0);
        library.set_ports({[&] { ++calls; return true; }, [&](auto, const auto&) { ++calls; return true; }});
        CHECK_FALSE(library.execute(ModelLibraryCommand::OpenModel, token));
    }
    CHECK(calls == 0);
}

TEST_CASE("Library worker cancellation cannot publish an old scan into a new request", "[AtomicModelCapabilities]")
{
    std::mutex mutex; std::condition_variable wake; bool first_started = false, release = false;
    std::atomic<bool> observed_cancellation {false};
    ModelLibraryLoader loader({[&](const boost::filesystem::path& root, const std::atomic<bool>& cancelled) {
        if (root == "old") {
            std::unique_lock<std::mutex> lock(mutex); first_started = true; wake.notify_one();
            wake.wait(lock, [&] { return release; }); observed_cancellation = cancelled.load();
        }
        ModelLibraryEntry entry; entry.job_id = root.string(); return std::vector<ModelLibraryEntry>{entry};
    }, {}});
    struct ReleaseWorker {
        std::mutex& mutex; std::condition_variable& wake; bool& release;
        ~ReleaseWorker() { { std::lock_guard<std::mutex> lock(mutex); release = true; } wake.notify_one(); }
    } release_worker {mutex, wake, release};
    auto old = std::make_shared<ModelLibraryLoader::Request>(); old->scan = true; old->revision = 1; old->root = "old";
    REQUIRE(loader.submit(old));
    { std::unique_lock<std::mutex> lock(mutex); REQUIRE(wake.wait_for(lock, std::chrono::seconds(3), [&] { return first_started; })); }
    auto current = std::make_shared<ModelLibraryLoader::Request>(); current->scan = true; current->revision = 2; current->root = "current";
    REQUIRE(loader.submit(current));
    { std::lock_guard<std::mutex> lock(mutex); release = true; } wake.notify_one();
    std::optional<ModelLibraryLoader::Snapshot> result; std::vector<ModelLibraryLoader::Thumbnail> thumbnails;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!result && std::chrono::steady_clock::now() < deadline) { loader.take(result, thumbnails); std::this_thread::yield(); }
    loader.stop(); REQUIRE(result); CHECK(result->revision == 2); REQUIRE(result->entries.size() == 1);
    CHECK(result->entries[0].job_id == "current"); CHECK_FALSE(loader.submit(current));
    CHECK(observed_cancellation.load());
}

TEST_CASE("Library read failures preserve the request identity", "[AtomicModelCapabilities]")
{
    ModelLibraryLoader loader({[](const auto&, const auto&) -> std::vector<ModelLibraryEntry> { throw std::runtime_error("offline failure"); }, {}});
    auto request = std::make_shared<ModelLibraryLoader::Request>(); request->scan = true; request->revision = 7;
    REQUIRE(loader.submit(request));
    std::optional<ModelLibraryLoader::Snapshot> result; std::vector<ModelLibraryLoader::Thumbnail> thumbnails;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!result && std::chrono::steady_clock::now() < deadline) { loader.take(result, thumbnails); std::this_thread::yield(); }
    loader.stop(); REQUIRE(result); CHECK(result->failed); CHECK(result->revision == 7);
}

TEST_CASE("Malformed library thumbnails preserve assets and cancellation rejects deferred publication", "[AtomicModelCapabilities]")
{
    ModelLibraryLoader loader({{}, [](const auto&, const auto&, int, const auto&) -> ModelLibraryLoader::Thumbnail {
        throw std::runtime_error("malformed image");
    }});
    auto request = std::make_shared<ModelLibraryLoader::Request>(); request->revision = 9;
    ModelLibraryEntry asset; asset.job_id = "retained"; request->entries.push_back(asset);
    REQUIRE(loader.submit(request));
    std::optional<ModelLibraryLoader::Snapshot> result; std::vector<ModelLibraryLoader::Thumbnail> thumbnails;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (thumbnails.empty() && std::chrono::steady_clock::now() < deadline) { loader.take(result, thumbnails); std::this_thread::yield(); }
    REQUIRE(thumbnails.size() == 1); CHECK(thumbnails[0].revision == 9); CHECK(thumbnails[0].rgb.empty());
    REQUIRE(request->entries.size() == 1); CHECK(request->entries[0].job_id == "retained");
    const auto late = thumbnails[0]; loader.cancel(); loader.defer(late); thumbnails.clear();
    loader.take(result, thumbnails); CHECK_FALSE(result); CHECK(thumbnails.empty()); loader.stop();
}

TEST_CASE("Color session history retains drafts and blocks restoration during computation", "[AtomicModelCapabilities]")
{
    ColorMatchingSession session; session.draft().input = input(); session.checkpoint();
    session.draft().input.identity.requested_color_count = 1;
    session.operation().busy = true; CHECK_FALSE(session.restore(false));
    session.operation().busy = false; REQUIRE(session.restore(false)); CHECK(session.draft().input.identity.requested_color_count == 2);
    REQUIRE(session.restore(true)); CHECK(session.draft().input.identity.requested_color_count == 1);
    CHECK_FALSE(session.draft().has_result);
}

TEST_CASE("Color session rejects cancellation stale geometry and late results", "[AtomicModelCapabilities]")
{
    ColorMatchingSession session; session.draft().input = input(); session.operation().revision = 4;
    auto result = Matching::compute(session.draft().input); REQUIRE(result.ok());
    uint64_t revision = 4; std::string source(64, 'a'), geometry(64, 'b');
    SECTION("late result") { revision = 3; }
    SECTION("cancellation") { session.operation().cancel = true; }
    SECTION("changed source") { source = std::string(64, 'c'); }
    SECTION("changed geometry") { geometry = std::string(64, 'c'); }
    SECTION("shutdown") { session.shutdown(); }
    CHECK_FALSE(session.publish(revision, source, geometry, std::move(result))); CHECK_FALSE(session.draft().has_result);
}

TEST_CASE("Color session confirmation guards use fresh material process and intent", "[AtomicModelCapabilities]")
{
    ColorMatchingSession session; session.draft().input = input(); auto result = Matching::compute(session.draft().input);
    REQUIRE(result.ok()); REQUIRE(session.publish(0, std::string(64, 'a'), std::string(64, 'b'), std::move(result)));
    AI::PrintablePaletteSnapshot current; current.material_fingerprint = "materials"; current.process_fingerprint = "process";
    CHECK(session.can_apply(current, 2, false, true));
    current.material_fingerprint = "changed"; CHECK_FALSE(session.can_apply(current, 2, false, true));
    current.material_fingerprint = "materials"; current.process_fingerprint = "changed"; CHECK_FALSE(session.can_apply(current, 2, false, true));
    current.process_fingerprint = "process"; CHECK_FALSE(session.can_apply(current, 1, false, true)); CHECK_FALSE(session.can_apply(current, 2, true, true));
}

TEST_CASE("Beauty session keeps accepted files and failed restoration on the undo timeline", "[AtomicModelCapabilities]")
{
    BeautyWorkbenchSession<Snapshot> session; int restored = 0; std::vector<std::string> removed;
    bool valid = true;
    auto before = std::make_shared<Snapshot>(Snapshot{{}, "source.glb", 1});
    auto after = std::make_shared<Snapshot>(Snapshot{"candidate.glb", "source.glb", 2});
    BeautyWorkbenchSession<Snapshot>::Ports ports {[&](const auto&) { return valid; }, [&](const auto& value) { restored = value.value; return true; },
        [&](const auto& path) { removed.push_back(path.string()); }};
    session.record(BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor, before, after, ports);
    valid = false; CHECK_FALSE(session.transactions().undo()); CHECK(session.transactions().undo_count() == 1); CHECK(restored == 0);
    valid = true; REQUIRE(session.transactions().undo()); CHECK(restored == 1); REQUIRE(session.transactions().redo()); CHECK(restored == 2);
    session.preserve_publication("candidate.glb"); session.track_candidate("temporary.glb");
    session.clear_candidates(0, "source.glb", ports); REQUIRE(removed.size() == 1); CHECK(removed[0] == "temporary.glb");
}

TEST_CASE("Color computation fails safely without a frozen surface", "[AtomicModelCapabilities]")
{
    ColorMatchingComputationRequest request; request.input = input(); std::atomic<bool> cancelled {false};
    const auto result = compute_color_matching(std::move(request), cancelled);
    CHECK_FALSE(result.matching.ok());
    CHECK_FALSE(result.matching.error.empty());
    CHECK_FALSE(result.matching.cancelled);
}

TEST_CASE("Production color computation composes with source identity without a GUI", "[AtomicModelCapabilities]")
{
    namespace fs = boost::filesystem;
    ScopedTemporaryFile file(".obj"); const auto& path = file.path();
    const auto topology = std::make_shared<const indexed_triangle_set>(its_make_cube(10, 10, 10));
    { fs::ofstream output(path);
      for (const auto& vertex : topology->vertices) output << "v " << vertex.x() << ' ' << vertex.y() << ' ' << vertex.z() << " 1 1 1\n";
      for (const auto& face : topology->indices) output << "f " << face.x() + 1 << ' ' << face.y() + 1 << ' ' << face.z() + 1 << '\n'; }
    ColorMatchingComputationRequest request;
    request.input = input(); request.input.identity.source_sha256 = AI::model_artifact_sha256(path);
    request.input.identity.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(*topology);
    request.input.identity.face_count = topology->indices.size();
    request.input.faces.clear();
    for (size_t index = 0; index < topology->indices.size(); ++index)
        request.input.faces.push_back({index % 2 ? AI::PrintRgb {1.f, 1.f, 1.f} : AI::PrintRgb {0.f, 0.f, 0.f}, 50.0});
    request.source = path; request.topology = topology;
    std::atomic<bool> cancelled {false};
    const auto result = compute_color_matching(request, cancelled);
    REQUIRE(result.matching.ok()); CHECK(result.matching.result.face_targets.size() == topology->indices.size());
    cancelled = true; CHECK(compute_color_matching(request, cancelled).matching.cancelled);
    cancelled = false; { fs::ofstream changed(path, std::ios::app); changed << "# source changed\n"; }
    CHECK_FALSE(compute_color_matching(request, cancelled).matching.ok());
}
