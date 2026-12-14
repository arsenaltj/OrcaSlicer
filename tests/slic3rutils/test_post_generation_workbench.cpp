#include "slic3r/GUI/TextureImportModel.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "slic3r/GUI/AI/ModelGeneration/PostGenerationUiState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PortraitWorkbenchEntry.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchHistorySidebar.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelPreviewTextureColor.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchImportSession.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchImportEligibility.hpp"
#include "slic3r/GUI/Presentation/UiRuntime.hpp"
#include <wx/init.h>
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchImportUiGuard.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchProjectColor.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchModelInspection.hpp"
#include "slic3r/GUI/AI/ModelGeneration/NativeWorkbenchPublication.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchRoundBasePreview.hpp"
#include "slic3r/GUI/AI/Model/ModelFinishing.hpp"
#include "slic3r/GUI/AI/Model/BeautyDocument.hpp"
#include "slic3r/GUI/AI/Orca/AIImportSeamRepair.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchImportTopology.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchNativeImportTopology.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PortraitNativePartitionCache.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PortraitNativeCheckpoint.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PortraitColorBlockPostprocess.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/Semver.hpp"
#include "libslic3r/FilamentMixer.hpp"
#include "test_utils.hpp"
#include <boost/filesystem/fstream.hpp>
#include <cstdlib>
#include "slic3r/GUI/AI/ModelGeneration/BeautyColorPaint.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyWorkbenchTransactionController.hpp"
#include "slic3r/GUI/AI/SmartSlicing/SmartSlicingWorkbenchState.hpp"
#include "slic3r/GUI/AI/Orca/OrcaPlateRevisionConfig.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchModelDecode.hpp"
#include "slic3r/GUI/AI/Orca/LocalPrintModelImport.hpp"
#include "slic3r/GUI/AI/Orca/SlicingModelPalette.hpp"
#include "slic3r/GUI/Redesign/RedesignModelRoute.hpp"
#include "slic3r/GUI/Redesign/RedesignWorkspaceNavigation.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelPreviewColorState.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PrinterFilamentPreview.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyCandidateSnapshot.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyWorkbenchControls.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyPartitionSelection.hpp"

#include "slic3r/GUI/AI/ModelGeneration/BeautyWorkbenchColorGate.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchImportColorDialog.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchPrinterFilaments.hpp"
#include "slic3r/GUI/AI/Orca/External3mfFilamentDraft.hpp"
#include "slic3r/GUI/PrinterFilamentSlotRemap.hpp"
#include "slic3r/Utils/ProjectConfigUndo.hpp"
#ifdef __WXMSW__
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchStyle.hpp"
#endif
#include <future>
#include <cstring>
#include <cmath>
#include <limits>
#include <memory>
#include <type_traits>
#include <vector>

using namespace Slic3r::GUI;

TEST_CASE("People six shows portrait progress through partition, cached continuation and recognition",
    "[PostGenerationWorkbench][HonorFilamentSuite][Regression]")
{
    namespace PP = Slic3r::GUI::WorkbenchArtifacts;
    using Consumer = PP::NativeWorkbenchPartitionConsumer;
    const auto automatic = PP::native_workbench_partition_consumer(Consumer::AutomaticPalette);
    const auto suit = PP::native_workbench_partition_consumer(Consumer::HonorSuite);
    const std::string expected = "正在进行人像优化";
    REQUIRE(PP::honor_people_optimization_status(suit, false, false));
    CHECK(expected == PP::honor_people_optimization_status(suit, false, false));
    CHECK(expected == PP::honor_people_optimization_status(automatic | suit, false, false));
    CHECK(expected == PP::honor_people_optimization_status(0, true, false));
    CHECK(expected == PP::honor_people_optimization_status(0, false, true));
    CHECK(PP::honor_people_optimization_status(automatic, false, false) == nullptr);
    CHECK(PP::honor_people_optimization_status(0, false, false) == nullptr);
    WorkbenchCheckResult check;
    check.status = WorkbenchCheckStatus::Running;
    check.phase = WorkbenchCheckPhase::Repairing;
    CHECK(workbench_check_status_line(check) == "高级修复进行中");
}

TEST_CASE("Workbench cancellation follows the active stage and skips a retired continuation",
    "[PostGenerationWorkbench][HonorFilamentSuite][Regression]")
{
    using Target = WorkbenchCheckCancelTarget;
    CHECK(workbench_check_cancel_target(true, false, false, false, false) == Target::NativePartition);
    CHECK(workbench_check_cancel_target(false, true, false, false, false) == Target::HonorContinuation);
    CHECK(workbench_check_cancel_target(false, false, true, false, false) == Target::HonorRecognition);
    CHECK(workbench_check_cancel_target(false, false, false, true, false) == Target::RepairSave);
    CHECK(workbench_check_cancel_target(false, false, false, false, true) == Target::Check);
    CHECK(workbench_check_cancel_target(false, false, false, false, false) == Target::None);

    Presentation::TaskScope continuation;
    const auto canceled = continuation.begin("same-model");
    continuation.cancel();
    const auto retry = continuation.begin("same-model");
    CHECK_FALSE(continuation.matches(canceled));
    CHECK(continuation.matches(retry));
}

TEST_CASE("A refined default palette only replaces the matching untouched initial palette",
    "[PostGenerationWorkbench][ModelPreviewPalette][Regression]")
{
    ModelPreviewInitialColorState initial;
    initial.geometry_id = "g";
    initial.default_ai_palette = true;
    initial.basis.basis_signature = initial.trial.automatic_basis_signature = "current-basis";
    initial.trial.source = 0;
    initial.trial.enabled = true;
    initial.trial.count = 2;
    initial.trial.colors = initial.trial.mapping_colors = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}};
    CHECK(initial.matches_default_workbench_palette("g", initial.trial));
    CHECK_FALSE(initial.matches_default_workbench_palette("other", initial.trial));
    auto edited = initial.trial;
    edited.source = 2;
    CHECK_FALSE(initial.matches_default_workbench_palette("g", edited));
    edited = initial.trial;
    edited.locks[1] = true;
    CHECK_FALSE(initial.matches_default_workbench_palette("g", edited));
    edited = initial.trial;
    std::swap(edited.mapping_colors[0], edited.mapping_colors[1]);
    CHECK_FALSE(initial.matches_default_workbench_palette("g", edited));
    edited = initial.trial;
    edited.automatic_basis_signature = "new-basis";
    CHECK_FALSE(initial.matches_default_workbench_palette("g", edited));
}

TEST_CASE("Partition consumers cannot activate a new choice from an uploading checkpoint",
          "[PostGenerationWorkbench][WorkbenchCheckLifecycle][PortraitNativePartition]")
{
    namespace PP = Slic3r::GUI::WorkbenchArtifacts;
    const auto automatic = PP::native_workbench_partition_consumer(PP::NativeWorkbenchPartitionConsumer::AutomaticPalette);
    const auto suite = PP::native_workbench_partition_consumer(PP::NativeWorkbenchPartitionConsumer::HonorSuite);
    const auto both = PP::native_workbench_partition_consumers(
        PP::NativeWorkbenchPartitionConsumer::AutomaticPalette, PP::NativeWorkbenchPartitionConsumer::HonorSuite);
    CHECK(PP::native_workbench_partition_can_join(automatic, suite, false));
    CHECK(PP::native_workbench_partition_can_join(automatic, automatic, true));
    CHECK_FALSE(PP::native_workbench_partition_can_join(automatic, suite, true));
    CHECK_FALSE(PP::native_workbench_partition_can_join(automatic, both, true));
    CHECK(PP::native_workbench_partition_can_join(both, suite, true));
    CHECK(PP::native_workbench_partition_can_join(automatic, suite, false));
    CHECK_FALSE(PP::native_workbench_partition_can_join(automatic, 0, false));
}

TEST_CASE("Returning through advanced creation reacquires the shared smart history without changing drawer preferences",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    const bool collapsed = GENERATE(false, true);
    WorkbenchHistorySidebarState state;
    if (collapsed) state.toggle(true, false);
    state.toggle(false, false); // Workbench preference remains independent.
    const bool creation_open = state.creation_open;
    const bool workbench_open = state.workbench_open;
    using Page = RedesignWorkspacePage;
    using Action = WorkbenchHistoryMountAction;

    // The shared drawer is taken back by the workbench, then the creator
    // returns to advanced mode. Neither retained page may claim the drawer.
    CHECK_FALSE(creation_history_sidebar_active(Page::Model, true, true));
    CHECK_FALSE(creation_history_sidebar_active(Page::Image, true, true));
    CHECK(creation_history_sidebar_active(Page::Image, true, false));
    CHECK(workbench_history_mount_action(false, false, false) == Action::Attach);
    CHECK(state.panel_visible(true, false, false) == creation_open);

    // Repeated navigation/restore notifications refresh the same attachment;
    // they must never add a second sizer item or reset a collapsed drawer.
    for (int cycle = 0; cycle < 20; ++cycle) {
        CHECK(workbench_history_mount_action(true, true, true) == Action::Refresh);
        CHECK(state.panel_visible(true, false, false) == creation_open);
        CHECK(state.workbench_open == workbench_open);
        CHECK_FALSE(creation_history_sidebar_active(Page::Image, true, true));
        CHECK(creation_history_sidebar_active(Page::Image, true, false));
    }
}

TEST_CASE("History mounting preserves temporary import ownership and refuses a different retained host",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    using Action = WorkbenchHistoryMountAction;
    CHECK(workbench_history_mount_action(false, false, true) == Action::Skip);
    CHECK(workbench_history_mount_action(true, false, true) == Action::Skip);
    CHECK(workbench_history_mount_action(true, false, false) == Action::Skip);
    // Import rollback restores the home before the smart page can reacquire it.
    CHECK(workbench_history_mount_action(false, false, false) == Action::Attach);
    CHECK(workbench_history_mount_action(true, true, true) == Action::Refresh);
}

TEST_CASE("A deferred smart history refresh cannot claim another page or creation mode",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    using Page = RedesignWorkspacePage;
    CHECK(creation_history_sidebar_active(Page::Image, true, false));
    const auto destination = GENERATE(Page::Assets, Page::Model, Page::Print, Page::Account);
    CHECK_FALSE(creation_history_sidebar_active(destination, true, false));
    CHECK_FALSE(creation_history_sidebar_active(Page::Image, true, true));
    CHECK_FALSE(creation_history_sidebar_active(Page::Image, false, false));
    CHECK(creation_history_sidebar_active(Page::Image, true, false));
}

TEST_CASE("History drawers retain independent page preferences across temporary hiding",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    WorkbenchHistorySidebarState state;
    REQUIRE(state.panel_visible(false, true, false));
    state.toggle(false, false);
    CHECK_FALSE(state.panel_visible(false, true, false));
    CHECK(state.panel_visible(true, false, false));
    state.toggle(true, false);
    CHECK_FALSE(state.panel_visible(true, true, true));
    state.toggle(false, false);
    CHECK(state.panel_visible(false, true, false));
    CHECK_FALSE(state.panel_visible(false, false, false));
    CHECK_FALSE(state.panel_visible(false, true, true));
    CHECK(state.panel_visible(false, true, false));
    CHECK_FALSE(state.panel_visible(true, false, false));
    state.toggle(true, false);
    CHECK(state.panel_visible(true, true, true));
}

TEST_CASE("Returning from beauty opens history without toggling the creation drawer",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    WorkbenchHistorySidebarState state;
    state.toggle(false, false);
    state.toggle(true, false);
    state.toggle(false, true);
    CHECK(state.workbench_open);
    CHECK_FALSE(state.creation_open);
    CHECK(state.panel_visible(false, true, false));
}

TEST_CASE("History handles touch the actual drawer boundary independently of preview insets",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    const double scale = GENERATE(1., 1.25, 1.5, 2.);
    const int inset = GENERATE(0, 32, 74);
    const auto pixels = [scale](int dip) { return int(std::lround(dip * scale)); };
    const auto handle_dip = workbench_history_handle_size();
    const wxSize client(pixels(1200), pixels(800));
    const wxSize handle(pixels(handle_dip.x), pixels(handle_dip.y));
    const wxRect preview(pixels(280), pixels(60), pixels(640 - inset), pixels(600));
    const auto rect = workbench_history_toggle_bounds(client, preview, handle, pixels(940));
    REQUIRE(rect);
    CHECK(rect->x + rect->width == pixels(940));
    CHECK(std::abs(2 * rect->y + rect->height - 2 * preview.y - preview.height) <= 1);
    CHECK(rect->GetSize() == handle);
}

TEST_CASE("Collapsed history handles remain inside the visible viewport after scrolling",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    const int preview_x = GENERATE(-640, 0, 280);
    const auto rect = workbench_history_toggle_bounds({900, 700}, {preview_x, 80, 1400, 600}, workbench_history_handle_size(), std::nullopt);
    REQUIRE(rect);
    CHECK(rect->x + rect->width == 900);
    CHECK(wxRect(0, 0, 900, 700).Contains(*rect));
    const auto outside = workbench_history_toggle_bounds({900, 700}, {preview_x, 80, 1400, 600}, workbench_history_handle_size(), 1400);
    REQUIRE(outside);
    CHECK(outside->x + outside->width == 900);
}

TEST_CASE("Transient empty history hosts leave the last handle geometry untouched",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    const auto size = GENERATE(wxSize(0, 700), wxSize(900, 0), wxSize(-1, 700));
    CHECK_FALSE(workbench_history_toggle_bounds(size, {0, 60, 600, 500}, workbench_history_handle_size(), 640));
    CHECK_FALSE(workbench_history_toggle_bounds({900, 700}, {0, 60, 600, 0}, workbench_history_handle_size(), 640));
    CHECK_FALSE(workbench_history_toggle_bounds({10, 700}, {0, 60, 600, 500}, workbench_history_handle_size(), 640));
    CHECK_FALSE(workbench_history_toggle_bounds({900, 37}, {0, 0, 600, 37}, workbench_history_handle_size(), 640));
    const auto restored = workbench_history_toggle_bounds({900, 700}, {0, 60, 600, 500}, workbench_history_handle_size(), 640);
    REQUIRE(restored);
    CHECK(restored->x + restored->width == 640);
}

TEST_CASE("Opening history scrolls only when needed to expose the drawer",
          "[PostGenerationWorkbench][WorkbenchHistorySidebar]")
{
    CHECK(workbench_history_scroll_target(900, 920, 280, 0, 12, 19) == 25);
    CHECK(workbench_history_scroll_target(900, 620, 280, 25, 12, 19) == 25);
    CHECK(workbench_history_scroll_target(900, -112, 280, 40, 12, 19) < 40);
    CHECK(workbench_history_scroll_target(0, 920, 280, 25, 12, 19) == 25);
    CHECK(workbench_history_scroll_target(900, 920, 280, 25, 0, 19) == 25);
}

TEST_CASE("Saved coloring and native geometry never restart first-import partitioning",
          "[PostGenerationWorkbench][WorkbenchCheckLifecycle]")
{
    CHECK(workbench_initial_partition_requested(true, true, false, false, false));
    CHECK_FALSE(workbench_initial_partition_requested(false, true, false, false, false));
    CHECK_FALSE(workbench_initial_partition_requested(true, false, false, false, false));
    CHECK_FALSE(workbench_initial_partition_requested(true, true, true, false, false));
    CHECK_FALSE(workbench_initial_partition_requested(true, true, false, true, false));
    CHECK_FALSE(workbench_initial_partition_requested(true, true, false, false, true));
}

TEST_CASE("Check scheduling recovers after temporary blockers without requiring Beauty color matching",
          "[PostGenerationWorkbench][WorkbenchCheckLifecycle]")
{
    // The previous editing session may have no compatible filament binding.
    // Geometry inspection can still run when the model is presented and idle.
    CHECK(workbench_check_start_allowed(true, true, false, false, false));
    CHECK_FALSE(workbench_check_start_allowed(false, true, false, false, false));
    CHECK_FALSE(workbench_check_start_allowed(true, false, false, false, false));
    CHECK_FALSE(workbench_check_start_allowed(true, true, true, false, false));
    CHECK(workbench_check_start_allowed(true, true, false, false, false));
    CHECK_FALSE(workbench_check_start_allowed(true, true, false, true, false));
    CHECK_FALSE(workbench_check_start_allowed(true, true, false, false, true));
}

TEST_CASE("A loaded model is pending until its current check and repair publication finish",
          "[PostGenerationWorkbench][WorkbenchCheckLifecycle]")
{
    WorkbenchCheckResult result;
    CHECK(workbench_check_outcome(result) == WorkbenchCheckOutcome::Pending);
    result.status = WorkbenchCheckStatus::Running;
    CHECK(workbench_check_outcome(result) == WorkbenchCheckOutcome::Processing);
    result.status = WorkbenchCheckStatus::Normal;
    result.candidate_status = RepairCandidateStatus::Ready;
    CHECK(workbench_check_outcome(result) == WorkbenchCheckOutcome::Processing);
    result.candidate_status = RepairCandidateStatus::Accepted;
    CHECK(workbench_check_outcome(result, true) == WorkbenchCheckOutcome::Processing);
    CHECK(workbench_check_outcome(result) == WorkbenchCheckOutcome::Passed);
    for (const auto status : {WorkbenchCheckStatus::Attention, WorkbenchCheckStatus::Invalid, WorkbenchCheckStatus::Failed}) {
        result.status = status;
        result.candidate_status = RepairCandidateStatus::None;
        CHECK(workbench_check_outcome(result) == WorkbenchCheckOutcome::Failed);
        // A rejected or unloadable preview must never keep the terminal UI
        // processing just because an old temporary-candidate flag remains.
        result.candidate_status = RepairCandidateStatus::Ready;
        CHECK(workbench_check_outcome(result) == WorkbenchCheckOutcome::Failed);
        CHECK(workbench_check_outcome(result, true) == WorkbenchCheckOutcome::Processing);
    }
}

TEST_CASE("Manual and automatic repairs publish only verified topology geometry and appearance",
          "[WorkbenchTopology][WorkbenchCheckLifecycle]")
{
    auto check = inspect_workbench_mesh(Slic3r::make_cube(20., 20., 20.));
    REQUIRE(workbench_topology_safe(check));
    check.candidate_status = RepairCandidateStatus::Ready;
    check.appearance_mapped = true;
    check.appearance_confidence = 1.;
    for (const auto source : {WorkbenchCheckSource::Automatic, WorkbenchCheckSource::Manual}) {
        check.source = source;
        CHECK(workbench_repair_publication_allowed(check, true));
        CHECK_FALSE(workbench_repair_publication_allowed(check, false));
        check.appearance_mapped = false;
        CHECK_FALSE(workbench_repair_publication_allowed(check, true));
        check.appearance_mapped = true;
        check.appearance_confidence = 0.98;
        CHECK_FALSE(workbench_repair_publication_allowed(check, true));
        check.appearance_confidence = 1.;
        check.self_intersections = 1;
        CHECK_FALSE(workbench_repair_publication_allowed(check, true));
        check.self_intersections = 0;
    }
}

TEST_CASE("Workbench palette status shows a short label for each nearest color fallback",
          "[PostGenerationWorkbench][ModelPreviewPalette][UiRedesign]")
{
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, false, 0, 6) == "当前色卡 · 6 色");
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, true, 5, 6) ==
        "荣耀耗材套装 · 模型当前使用 5/6 色");
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, true, 4, 4,
        "未检测到人物，已回退为全局相近色匹配。") ==
        "近色回退\n模型当前使用 4/6 色");
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, true, 5, 6,
        "近色回退：未检测到人物。") == "近色回退\n模型当前使用 5/6 色");
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, true, 5, 6,
        "近色回退：未检测到人像，保留 AI 源色区域并近色匹配。") ==
        "近色回退\n模型当前使用 5/6 色");
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, true, 5, 6,
        "近色回退：本地人物语义识别不可用。") ==
        "近色回退\n模型当前使用 5/6 色");
    CHECK(workbench_palette_status_line(WorkbenchOriginalAppearanceState::Available, true, 5, 6,
        "近色回退：缺少可信的人像区域。") ==
        "近色回退\n模型当前使用 5/6 色");
}

TEST_CASE("Workbench defers original appearance diagnostics until the current model is loaded",
          "[PostGenerationWorkbench][ModelPreviewPalette]")
{
    using Status = PostGenerationUiState::Status;
    using Appearance = WorkbenchOriginalAppearanceState;
    const bool previous_appearance_available = GENERATE(false, true);
    const bool previous_appearance_error = GENERATE(false, true);
    auto appearance = workbench_original_appearance_state(Status::Empty, false, false,
        previous_appearance_available, previous_appearance_error);
    CHECK(appearance == Appearance::Empty);
    CHECK(workbench_palette_status_line(appearance, false, 0, 0) == "请从右侧选择或打开3D模型");

    appearance = workbench_original_appearance_state(Status::Loading, false, false,
        previous_appearance_available, previous_appearance_error);
    CHECK(appearance == Appearance::Loading);
    CHECK(workbench_palette_status_line(appearance, false, 0, 0) == "正在加载模型…");

    // A replacement load may keep the previous ready model and diagnostics.
    appearance = workbench_original_appearance_state(Status::Processing, true, true,
        previous_appearance_available, previous_appearance_error);
    CHECK(appearance == Appearance::Loading);
    CHECK(workbench_palette_status_line(appearance, true, 6, 6) == "正在加载模型…");
}

TEST_CASE("Loaded workbench distinguishes uncolored models from invalid original appearance",
          "[PostGenerationWorkbench][ModelPreviewPalette]")
{
    using Status = PostGenerationUiState::Status;
    using Appearance = WorkbenchOriginalAppearanceState;
    const auto status = GENERATE(Status::Ready, Status::Processing, Status::Editing,
        Status::CandidateReady, Status::ComparingBefore);
    auto appearance = workbench_original_appearance_state(status, false, true, false, false);
    CHECK(appearance == Appearance::Uncolored);
    CHECK(workbench_palette_status_line(appearance, false, 0, 0) ==
        "当前模型不含原始颜色，原色对照不可用");

    appearance = workbench_original_appearance_state(status, false, true, false, true);
    CHECK(appearance == Appearance::Invalid);
    CHECK(workbench_palette_status_line(appearance, false, 0, 0) == "原始配色证据不可用");

    appearance = workbench_original_appearance_state(status, false, true, true, false);
    CHECK(appearance == Appearance::Available);
    CHECK(workbench_original_appearance_hint(appearance).empty());
    CHECK(workbench_palette_status_line(appearance, false, 0, 6) == "当前色卡 · 6 色");
}

TEST_CASE("Workbench load failure suppresses secondary original appearance diagnostics",
          "[PostGenerationWorkbench][ModelPreviewPalette]")
{
    using Status = PostGenerationUiState::Status;
    using Appearance = WorkbenchOriginalAppearanceState;
    const bool previous_model_ready = GENERATE(false, true);
    const auto appearance = workbench_original_appearance_state(Status::Error, false,
        previous_model_ready, false, true);
    CHECK(appearance == Appearance::ModelError);
    CHECK(workbench_palette_status_line(appearance, true, 6, 6).empty());
    CHECK(workbench_original_appearance_hint(appearance) == "模型加载失败，请重新打开模型");
    // Retrying still shows loading while the old failure is being cleared.
    CHECK(workbench_original_appearance_state(Status::Error, true, previous_model_ready,
        false, true) == Appearance::Loading);
}

#ifdef __WXMSW__
TEST_CASE("Workbench slider custom draw ignores tooltip window notifications",
          "[PostGenerationWorkbench][UiRedesign]")
{
    int slider_storage = 0;
    int tooltip_storage = 0;
    const WXHWND slider = reinterpret_cast<WXHWND>(&slider_storage);
    NMHDR notification {};
    notification.code = NM_CUSTOMDRAW;
    notification.hwndFrom = reinterpret_cast<HWND>(slider);
    CHECK(workbench_slider_owns_custom_draw(slider, notification));

    notification.hwndFrom = reinterpret_cast<HWND>(&tooltip_storage);
    CHECK_FALSE(workbench_slider_owns_custom_draw(slider, notification));
    notification.code = NM_CUSTOMDRAW + 1;
    notification.hwndFrom = reinterpret_cast<HWND>(slider);
    CHECK_FALSE(workbench_slider_owns_custom_draw(slider, notification));
}
#endif

TEST_CASE("AI palette automatic checks hand topology risks to the shared strict partition",
          "[PostGenerationWorkbench][ModelPreviewPalette][PortraitNativePartition][P0]")
{
    for (const auto status : {WorkbenchCheckStatus::Normal, WorkbenchCheckStatus::Attention,
                              WorkbenchCheckStatus::Invalid})
        CHECK(workbench_native_partition_should_start(true, WorkbenchCheckSource::Automatic,
            status, RepairCandidateStatus::None, false));

    CHECK_FALSE(workbench_native_partition_should_start(false, WorkbenchCheckSource::Automatic,
        WorkbenchCheckStatus::Normal, RepairCandidateStatus::None, false));
    CHECK_FALSE(workbench_native_partition_should_start(true, WorkbenchCheckSource::Manual,
        WorkbenchCheckStatus::Invalid, RepairCandidateStatus::None, false));
    CHECK_FALSE(workbench_native_partition_should_start(true, WorkbenchCheckSource::Automatic,
        WorkbenchCheckStatus::Failed, RepairCandidateStatus::None, false));
    CHECK_FALSE(workbench_native_partition_should_start(true, WorkbenchCheckSource::Automatic,
        WorkbenchCheckStatus::Attention, RepairCandidateStatus::Ready, true));
}

TEST_CASE("Accepted automatic repair resumes the pending AI palette exactly once",
          "[PostGenerationWorkbench][ModelPreviewPalette][Regression]")
{
    CHECK(workbench_ai_palette_should_resume_after_accept(true,
        WorkbenchCheckSource::Automatic, true, RepairCandidateStatus::Ready));

    CHECK_FALSE(workbench_ai_palette_should_resume_after_accept(false,
        WorkbenchCheckSource::Automatic, true, RepairCandidateStatus::Ready));
    CHECK_FALSE(workbench_ai_palette_should_resume_after_accept(true,
        WorkbenchCheckSource::Manual, true, RepairCandidateStatus::Ready));
    CHECK_FALSE(workbench_ai_palette_should_resume_after_accept(true,
        WorkbenchCheckSource::Automatic, false, RepairCandidateStatus::Ready));
    CHECK_FALSE(workbench_ai_palette_should_resume_after_accept(true,
        WorkbenchCheckSource::Automatic, true, RepairCandidateStatus::Accepted));
}

TEST_CASE("Automatic portrait entry requires a real native six-color AI palette",
          "[PostGenerationWorkbench][ModelPreviewPalette][WorkbenchArtifactValidation][Regression]")
{
    CHECK(workbench_default_ai_palette_ready(true, 0, 6, false, true));

    CHECK_FALSE(workbench_default_ai_palette_ready(false, 0, 6, false, true));
    CHECK_FALSE(workbench_default_ai_palette_ready(true, 1, 6, false, true));
    CHECK_FALSE(workbench_default_ai_palette_ready(true, 0, 5, false, true));
    CHECK_FALSE(workbench_default_ai_palette_ready(true, 0, 6, true, true));
    CHECK_FALSE(workbench_default_ai_palette_ready(true, 0, 6, false, false));
}

TEST_CASE("Only the people suite waits for portrait partitioning",
          "[PostGenerationWorkbench][HonorFilamentSuite][PortraitNativePartition][Regression]")
{
    const auto& people = honor_people_suite();
    const auto* pets = find_honor_filament_suite("honor.pets.six");
    REQUIRE(pets);
    CHECK(workbench_honor_suite_requires_native_partition(people.id, false));
    CHECK_FALSE(workbench_honor_suite_requires_native_partition(people.id, true));
    CHECK_FALSE(workbench_honor_suite_requires_native_partition(pets->id, false));
    CHECK_FALSE(workbench_honor_suite_requires_native_partition(pets->id, true));
}

TEST_CASE("Round base preview is reversible and bound to one geometry identity",
          "[PostGenerationWorkbench][OrcaModelPreparation]")
{
    Slic3r::BoundingBoxf3 bounds;
    bounds.merge(Slic3r::Vec3d(-10., -20., 5.));
    bounds.merge(Slic3r::Vec3d(10., 20., 45.));
    WorkbenchRoundBasePreviewState preview;
    preview.reset("geometry-a");
    CHECK_FALSE(preview.enabled("geometry-a"));
    REQUIRE(preview.available(bounds));

    std::string error;
    REQUIRE(preview.set_enabled(true, bounds, error));
    CHECK(error.empty());
    REQUIRE(preview.enabled("geometry-a"));
    REQUIRE_FALSE(preview.enabled("geometry-b"));
    const auto layout = preview.layout("geometry-a", bounds);
    REQUIRE(layout);
    CHECK_THAT(layout->height, Catch::Matchers::WithinAbs(3.0, 1e-9));
    CHECK(layout->body_transform.linear().isIdentity());
    CHECK(layout->bounds.size().isApprox(Slic3r::Vec3d(44.0, 44.0, 42.8)));
    CHECK_THAT(layout->radius, Catch::Matchers::WithinAbs(22.0, 1e-9));
    CHECK_THAT((layout->body_transform * Slic3r::Vec3d(0, 0, 5)).z(),
        Catch::Matchers::WithinAbs(7.8, 1e-9));
    CHECK_THAT((layout->body_transform * Slic3r::Vec3d(0, 0, 45)).z(),
        Catch::Matchers::WithinAbs(47.8, 1e-9));
    CHECK_THAT((layout->base_transform * Slic3r::Vec3d(0, 0, 0)).z(),
        Catch::Matchers::WithinAbs(5.0, 1e-9));

    REQUIRE(preview.set_enabled(false, bounds, error));
    CHECK_FALSE(preview.layout("geometry-a", bounds));
    preview.reset("geometry-b");
    CHECK_FALSE(preview.enabled("geometry-b"));
}

TEST_CASE("Round base supports thin bodies and rejects degenerate geometry",
          "[PostGenerationWorkbench][OrcaModelPreparation]")
{
    Slic3r::BoundingBoxf3 bounds;
    bounds.merge(Slic3r::Vec3d(0., 0., 0.));
    const double thickness = GENERATE(0.2, 0.4, 3.0);
    bounds.merge(Slic3r::Vec3d(2., 3., thickness));
    WorkbenchRoundBasePreviewState preview;
    preview.reset("geometry");
    std::string error;
    REQUIRE(preview.set_enabled(true, bounds, error));
    const auto layout = preview.layout("geometry", bounds);
    REQUIRE(layout);
    const double lift = 3.0 - std::min(0.2, thickness / 2.0);
    CHECK(layout->body_transform.linear().isIdentity());
    CHECK_THAT(layout->body_transform.translation().z(), Catch::Matchers::WithinAbs(lift, 1e-9));
    CHECK(layout->bounds.size().isApprox(Slic3r::Vec3d(8.0, 8.0, thickness + lift)));
    auto degenerate = bounds;
    degenerate.max.z() = degenerate.min.z();
    CHECK_FALSE(preview.set_enabled(true, degenerate, error));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(preview.enabled("geometry"));
}

TEST_CASE("Workbench filament rows use native compact height and mixed-slot identity mapping",
          "[PostGenerationWorkbench][PrinterFilaments]")
{
    CHECK(PrinterFilamentConfig::workbench_row_height_dip == 28);
    const std::vector<size_t> mixed {3, 6, 9};
    CHECK(PrinterFilamentConfig::mixed_panel_index(mixed, 3) == 0);
    CHECK(PrinterFilamentConfig::mixed_panel_index(mixed, 6) == 1);
    CHECK(PrinterFilamentConfig::mixed_panel_index(mixed, 9) == 2);
    CHECK_FALSE(PrinterFilamentConfig::mixed_panel_index(mixed, 4));
}

TEST_CASE("Workbench import keeps round base preparation opt-in",
          "[PostGenerationWorkbench][OrcaModelPreparation]")
{
    Slic3r::AI::ModelImportRequest request;
    CHECK_FALSE(request.apply_round_base_preparation);
    request.apply_round_base_preparation = true;
    CHECK(request.apply_round_base_preparation);
}
TEST_CASE("Workbench placement adds a round base only to its detached import copy",
          "[PostGenerationWorkbench][OrcaModelPreparation][LocalPrintModelImport]")
{
    using namespace Slic3r;
    Model source;
    auto* object = source.add_object();
    object->input_file = "portrait.glb";
    const double thickness = GENERATE(40.0, 0.2);
    auto* body = object->add_volume(TriangleMesh(its_make_cube(20, 40, thickness)));
    body->source.input_file = object->input_file;
    body->config.set("extruder", 3);
    const auto vertices = body->mesh().its.vertices;
    const auto indices = body->mesh().its.indices;

    std::unique_ptr<Model> prepared;
    std::string error;
    const auto layout = workbench_round_base_layout(body->mesh().bounding_box());
    REQUIRE(layout);
    REQUIRE(LocalPrintModelImport::prepare(*object, {100, 100}, {250, 250}, prepared, error, true));
    REQUIRE(error.empty());
    REQUIRE(prepared);
    REQUIRE(prepared->objects.size() == 1);
    const auto* imported = prepared->objects.front();
    REQUIRE(imported->instances.size() == 1);
    REQUIRE(imported->volumes.size() == 2);
    CHECK(imported->volumes.back()->name == "AI round base");
    CHECK(imported->volumes.back()->extruder_id() == 3);
    CHECK((imported->instance_bounding_box(0).size() - layout->bounds.size()).norm() < 0.001);
    TriangleMesh base_mesh = imported->volumes.back()->mesh();
    base_mesh.transform(imported->instances.front()->get_matrix() * imported->volumes.back()->get_matrix());
    const auto base_bounds = base_mesh.bounding_box();
    CHECK_THAT(base_bounds.min.z(), Catch::Matchers::WithinAbs(0., 0.001));
    CHECK_THAT(base_bounds.max.z(), Catch::Matchers::WithinAbs(3., 0.001));
    TriangleMesh body_mesh = imported->volumes.front()->mesh();
    body_mesh.transform(imported->instances.front()->get_matrix() * imported->volumes.front()->get_matrix());
    const auto body_bounds = body_mesh.bounding_box();
    CHECK_THAT(body_bounds.min.z(), Catch::Matchers::WithinAbs(layout->body_transform.translation().z(), 0.001));
    CHECK((body_bounds.size() - Vec3d(20.0, 40.0, thickness)).norm() < 0.001);
    CHECK_THAT(base_bounds.size().x(), Catch::Matchers::WithinAbs(base_bounds.size().y(), 0.001));
    CHECK_THAT(base_bounds.size().x(), Catch::Matchers::WithinAbs(
        std::max(body_bounds.size().x(), body_bounds.size().y()) + 4.0, 0.001));
    CHECK(object->instances.empty());
    REQUIRE(object->volumes.size() == 1);
    CHECK(body->mesh().its.vertices == vertices);
    CHECK(body->mesh().its.indices == indices);

    Model flat;
    auto* unsafe = flat.add_object();
    unsafe->input_file = "unsafe.glb";
    auto* unsafe_body = unsafe->add_volume(TriangleMesh(its_make_cube(10, 10, 0)));
    unsafe_body->source.input_file = unsafe->input_file;
    std::unique_ptr<Model> rejected;
    CHECK_FALSE(LocalPrintModelImport::prepare(*unsafe, {100, 100}, {250, 250}, rejected, error, true));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(rejected);
    CHECK(unsafe->instances.empty());
    REQUIRE(unsafe->volumes.size() == 1);
}

TEST_CASE("An OBJ repair snapshot saves physical face colors through the appearance pipeline", "[WorkbenchTopology][BeautyAppearance]")
{
    using namespace Slic3r;
    ScopedTemporaryDir directory("repair-appearance");
    const boost::filesystem::path source = boost::filesystem::path(directory.string()) / "repaired.obj";
    const auto format = GENERATE("obj", "glb");
    const auto destination = source.parent_path() / (std::string("applied.") + format);
    const auto cube = its_make_cube(10, 10, 10);
    std::string error;
    REQUIRE(AI::write_model_artifact(source, cube, std::vector<RGBA>(cube.vertices.size(), {0.2f, 0.4f, 0.6f, 1.f}), error));
    const auto source_hash = AI::model_artifact_sha256(source);
    TriangleMesh original; ObjInfo colors;
    REQUIRE(AI::load_model_artifact(source, original, colors, error));
    AI::BeautyDocument document;
    document.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(original.its);
    document.face_count = original.its.indices.size(); document.face_patch.assign(document.face_count, 0);
    AI::ModelFinishingOptions options;
    options.smooth_surface = options.repair_mesh = false; options.beauty_appearance = true;
    options.beauty_document = document.encode();
    options.appearance.face_weights.assign(document.face_count, 1.f);
    for (size_t face = 0; face < document.face_count; ++face) {
        options.selected_faces.push_back(face);
        options.appearance.face_target_colors.push_back(face % 2 ? std::array<float, 3>{1.f, 0.f, 0.f} : std::array<float, 3>{0.f, 1.f, 0.f});
    }
    const auto saved = AI::finish_model_artifact(source, destination, options);
    INFO(saved.error);
    REQUIRE(saved.success);
    CHECK(saved.source_sha256 == source_hash);
    TriangleMesh output; ObjInfo painted;
    REQUIRE(AI::load_model_artifact(destination, output, painted, error));
    REQUIRE(output.its.indices.size() == original.its.indices.size());
    for (size_t face = 0; face < output.its.indices.size(); ++face) for (int corner = 0; corner < 3; ++corner) {
        const auto id = output.its.indices[face][corner];
        CHECK((output.its.vertices[id] - original.its.vertices[original.its.indices[face][corner]]).norm() < 1e-4f);
        for (int channel = 0; channel < 3; ++channel)
            CHECK_THAT(painted.vertex_colors[id][channel], Catch::Matchers::WithinAbs(options.appearance.face_target_colors[face][channel], 0.005f));
    }
    AI::ModelImportResult imported;
    REQUIRE(prepare_workbench_import_topology(output, false, imported, error));
    CHECK_FALSE(imported.topology_risk);
    CHECK(AI::model_artifact_sha256(source) == source_hash);
    const auto cancelled_path = source.parent_path() / (std::string("cancelled.") + format);
    const auto cancelled = AI::finish_model_artifact(source, cancelled_path, options, [] { return true; });
    CHECK(cancelled.canceled);
    CHECK_FALSE(boost::filesystem::exists(cancelled_path));
}

TEST_CASE("A local repaired model remains closed through native color import", "[.WorkbenchRepairQA]")
{
    using namespace Slic3r;
    const char* fixture = std::getenv("ORCASLICER_MODEL_ARTIFACT_FIXTURE");
    REQUIRE(fixture);
    const boost::filesystem::path source(fixture);
    const auto source_hash = AI::model_artifact_sha256(source);
    const auto directory = boost::filesystem::temp_directory_path() / boost::filesystem::unique_path("orca-repair-qa-%%%%%%%%");
    boost::filesystem::create_directories(directory);
    struct Cleanup {
        boost::filesystem::path path;
        ~Cleanup() { boost::system::error_code ec; boost::filesystem::remove_all(path, ec); }
    } cleanup {directory};
    auto candidate = directory / "repaired.obj";
    AI::ModelFinishingOptions options;
    options.smooth_surface = false;
    options.repair_mesh = true;
    const auto before = inspect_workbench_model(source);
    AI::ModelFinishingResult repaired;
    if (workbench_topology_safe(before)) {
        candidate = source;
        repaired.success = true;
        repaired.faces_before = repaired.faces_after = before.before_faces;
        repaired.repair_geometry_verified = true;
    } else repaired = AI::finish_model_artifact(source, candidate, options);
    INFO(repaired.error);
    REQUIRE(repaired.success);
    if (const char* output = std::getenv("ORCASLICER_REPAIR_QA_OUTPUT")) {
        boost::filesystem::create_directories(output);
        boost::filesystem::copy_file(candidate, boost::filesystem::path(output) / "candidate.obj");
    }
    const auto check = inspect_workbench_model(candidate);
    INFO(check.summary);
    if (const char* report = std::getenv("ORCASLICER_REPAIR_QA_REPORT")) {
        boost::filesystem::ofstream output(report);
        output << nlohmann::json {{"source_sha256", source_hash}, {"faces_before", repaired.faces_before},
            {"faces_after", repaired.faces_after}, {"before", before.summary}, {"summary", check.summary}, {"status", int(check.status)},
            {"repair_geometry_verified", repaired.repair_geometry_verified}, {"strategy", repaired.repair_strategy},
            {"sampled_deviation", repaired.repair_sampled_deviation}, {"area_change_ratio", repaired.repair_area_change_ratio}}.dump(2);
    }
    CHECK(check.boundary_edges == 0);
    CHECK(check.nonmanifold_edges == 0);
    CHECK(check.nonmanifold_vertices == 0);
    CHECK(check.self_intersections == 0);
    CHECK(check.self_intersections_checked);
    CHECK(repaired.repair_geometry_verified);
    CHECK(check.status == WorkbenchCheckStatus::Normal);
    DecodedWorkbenchModel decoded;
    std::string error;
    REQUIRE(decode_workbench_model(candidate, decoded, error));
    CHECK(its_num_open_edges(decoded.mesh.its) == 0);
    auto model = assemble_workbench_model(decoded, candidate, false);
    REQUIRE(model->texture_mesh);
    auto* volume = model->objects.front()->volumes.front();
    const auto face_corners = volume->mesh().its;
    PaintedMesh painted;
    painted.vertices = model->texture_mesh->vertices;
    painted.indices = model->texture_mesh->indices;
    painted.cluster_colors = {{204,128,77}, {242,242,242}};
    for (size_t face = 0; face < painted.indices.size(); ++face)
        painted.face_colors.push_back(painted.cluster_colors[face % 2]);
    std::vector<FilamentMatch> matches(2);
    for (int i = 0; i < 2; ++i) { matches[i].cluster_index = i; matches[i].filament_index = i; }
    REQUIRE(apply_painted_mesh_to_volume(painted, matches, *volume, true));
    const auto before_painting = volume->mmu_segmentation_facets.get_data();
    AI::ModelImportResult imported;
    TriangleMesh final_mesh = volume->mesh();
    const bool topology_ok = prepare_workbench_import_topology(final_mesh, false, imported, error);
    INFO(error);
    REQUIRE(topology_ok);
    CHECK_FALSE(imported.topology_risk);
    CHECK(its_num_open_edges(final_mesh.its) == 0);
    REQUIRE(LocalPrintColorApplication::same_surface_partition(face_corners, final_mesh.its, false));
    volume->set_mesh(std::move(final_mesh));
    CHECK(volume->mmu_segmentation_facets.get_data() == before_painting);
    model->texture_mesh.reset();
    model->objects.front()->add_instance();
    ScopedTemporaryDir backup("repaired-qa-backup"); model->set_backup_path(backup.string());
    const auto native = directory / "repaired.3mf";
    const std::string native_path = native.string();
    DynamicPrintConfig config = DynamicPrintConfig::full_print_config();
    PlateData plate; plate.plate_index = 0;
    StoreParams params; params.path = native_path.c_str(); params.model = model.get(); params.config = &config;
    params.strategy = SaveStrategy::Zip64 | SaveStrategy::Silence; params.plate_data_list.push_back(&plate);
    REQUIRE(store_bbs_3mf(params));
    Model restored; ScopedTemporaryDir restored_backup("repaired-qa-restored"); restored.set_backup_path(restored_backup.string());
    DynamicPrintConfig restored_config;
    ConfigSubstitutionContext substitutions {ForwardCompatibilitySubstitutionRule::Enable};
    PlateDataPtrs plates; std::vector<Preset*> presets; bool bbl = false, orca = false; Semver version;
    const bool loaded = load_bbs_3mf(native_path.c_str(), &restored_config, &substitutions, &restored, &plates,
        &presets, &bbl, &orca, &version, nullptr, LoadStrategy::LoadModel | LoadStrategy::LoadConfig);
    release_PlateData_list(plates); for (auto* preset : presets) delete preset;
    REQUIRE(loaded);
    REQUIRE(restored.objects.size() == 1);
    auto* reopened = restored.objects.front()->volumes.front();
    CHECK(its_num_open_edges(reopened->mesh().its) == 0);
    CHECK_FALSE(MeshBoolean::cgal::does_self_intersect(reopened->mesh()));
    CHECK(reopened->mmu_segmentation_facets.get_data() == before_painting);
    if (const char* output = std::getenv("ORCASLICER_REPAIR_QA_OUTPUT")) {
        const boost::filesystem::path output_directory(output);
        boost::filesystem::create_directories(output_directory);
        boost::filesystem::copy_file(candidate, output_directory / "repaired.obj");
        boost::filesystem::copy_file(native, output_directory / "repaired.3mf");
    }
    CHECK(AI::model_artifact_sha256(source) == source_hash);
    if (const char* report = std::getenv("ORCASLICER_REPAIR_QA_REPORT")) {
        boost::filesystem::ifstream input(report);
        auto result = nlohmann::json::parse(input);
        result["native_import_and_3mf_reopen"] = true;
        boost::filesystem::ofstream output(report);
        output << result.dump(2);
    }
}

TEST_CASE("Native workbench painting preserves distinct near-coincident repaired coordinates", "[WorkbenchTopology][WorkbenchImportUnits]")
{
    using namespace Slic3r;
    // Separate closed tetrahedra face each other across a representable gap.
    // Subtracting their bbox center in float would erase that gap and join
    // their faces during the final seam pass.
    indexed_triangle_set raw;
    raw.vertices = {{0,0,0}, {0,1,0}, {0,0,1}, {-10,0,0},
                    {1e-8f,0,0}, {1e-8f,1,0}, {1e-8f,0,1}, {1,0,0}};
    raw.indices = {{0,1,2}, {0,3,1}, {0,2,3}, {1,3,2},
                   {4,6,5}, {4,5,7}, {4,7,6}, {5,6,7}};
    REQUIRE(workbench_topology_safe(inspect_workbench_mesh(TriangleMesh(raw))));
    DecodedWorkbenchModel decoded;
    decoded.mesh = TriangleMesh(raw);
    auto model = assemble_workbench_model(decoded, "near-coincident.obj", false);
    auto* volume = model->objects.front()->volumes.front();
    CHECK(volume->mesh().its.vertices == raw.vertices);
    PaintedMesh painted;
    painted.cluster_colors = {{200,100,50}, {50,100,200}};
    for (size_t face = 0; face < raw.indices.size(); ++face) {
        const int begin = int(painted.vertices.size());
        for (int vertex : raw.indices[face]) {
            const auto& p = raw.vertices[vertex]; painted.vertices.push_back({p.x(),p.y(),p.z()});
        }
        painted.indices.push_back({begin,begin+1,begin+2});
        painted.face_colors.push_back(painted.cluster_colors[face % 2]);
    }
    std::vector<FilamentMatch> matches(2);
    for (int i = 0; i < 2; ++i) { matches[i].cluster_index = i; matches[i].filament_index = i; }
    REQUIRE(apply_painted_mesh_to_volume(painted, matches, *volume, true));
    const auto painting = volume->mmu_segmentation_facets.get_data();
    TriangleMesh final_mesh = volume->mesh();
    AI::ModelImportResult result; std::string error;
    const bool safe = prepare_workbench_import_topology(final_mesh, false, result, error);
    INFO(error);
    REQUIRE(safe);
    CHECK_FALSE(result.topology_risk);
    CHECK(final_mesh.its.indices.size() == raw.indices.size());
    volume->set_mesh(std::move(final_mesh));
    CHECK(volume->mmu_segmentation_facets.get_data() == painting);
    std::unique_ptr<Model> placed;
    REQUIRE(LocalPrintModelImport::prepare(*model->objects.front(), {100,100}, {300,300}, placed, error));
    CHECK(workbench_topology_safe(inspect_workbench_mesh(placed->objects.front()->volumes.front()->mesh())));
    // Save a shared-mesh copy too: archive loading must preserve the source
    // frame for both the first volume and subsequent shared volumes.
    placed->add_object(*placed->objects.front());
    ScopedTemporaryDir directory("source-frame-roundtrip");
    ScopedTemporaryDir backup("source-frame-backup"); placed->set_backup_path(backup.string());
    const std::string native_path = (boost::filesystem::path(directory.string()) / "placed.3mf").string();
    DynamicPrintConfig config = DynamicPrintConfig::full_print_config();
    PlateData plate; plate.plate_index = 0;
    StoreParams params; params.path = native_path.c_str(); params.model = placed.get(); params.config = &config;
    params.strategy = SaveStrategy::Zip64 | SaveStrategy::Silence | SaveStrategy::SplitModel | SaveStrategy::ShareMesh;
    params.plate_data_list.push_back(&plate);
    REQUIRE(store_bbs_3mf(params));
    Model restored; ScopedTemporaryDir restored_backup("source-frame-restored"); restored.set_backup_path(restored_backup.string());
    DynamicPrintConfig restored_config;
    ConfigSubstitutionContext substitutions {ForwardCompatibilitySubstitutionRule::Enable};
    PlateDataPtrs plates; std::vector<Preset*> presets; bool bbl = false, orca = false; Semver version;
    const bool loaded = load_bbs_3mf(native_path.c_str(), &restored_config, &substitutions, &restored, &plates,
        &presets, &bbl, &orca, &version, nullptr, LoadStrategy::LoadModel | LoadStrategy::LoadConfig);
    release_PlateData_list(plates); for (auto* preset : presets) delete preset;
    REQUIRE(loaded);
    REQUIRE(restored.objects.size() == 2);
    CHECK(restored.objects[0]->volumes[0]->get_mesh_shared_ptr() == restored.objects[1]->volumes[0]->get_mesh_shared_ptr());
    for (const auto* object : restored.objects) {
        const auto* reopened = object->volumes.front();
        CHECK(workbench_topology_safe(inspect_workbench_mesh(reopened->mesh())));
        CHECK(reopened->mmu_segmentation_facets.get_data() == painting);
        CHECK(reopened->mesh().its.vertices == volume->mesh().its.vertices);
        CHECK_THAT((object->instance_bounding_box(0).center() - placed->objects.front()->instance_bounding_box(0).center()).norm(),
            Catch::Matchers::WithinAbs(0., 1e-6));
    }
}

TEST_CASE("A checked local artifact retains its topology through native placement and painting", "[.WorkbenchArtifactImportQA]")
{
    using namespace Slic3r;
    const char* fixture = std::getenv("ORCASLICER_MODEL_ARTIFACT_FIXTURE");
    REQUIRE(fixture);
    const boost::filesystem::path path(fixture);
    const auto original_hash = AI::model_artifact_sha256(path);
    std::string error;
    TriangleMesh source; ObjInfo colors;
    REQUIRE(AI::load_model_artifact(path, source, colors, error));
    const auto describe = [&](const char* stage, const TriangleMesh& mesh) {
        const auto check = inspect_workbench_mesh(mesh);
        std::cout << stage << ": " << check.summary << " native_open=" << its_num_open_edges(mesh.its) << '\n';
        return check;
    };
    REQUIRE(workbench_topology_safe(describe("artifact", source)));
    DecodedWorkbenchModel decoded;
    REQUIRE(decode_workbench_model(path, decoded, error));
    REQUIRE(workbench_topology_safe(describe("decoded", decoded.mesh)));
    auto model = assemble_workbench_model(decoded, path, false);
    auto* volume = model->objects.front()->volumes.front();
    REQUIRE(workbench_topology_safe(describe("assembled", volume->mesh())));
    REQUIRE(model->texture_mesh);
    PaintedMesh painted;
    painted.vertices = model->texture_mesh->vertices;
    painted.indices = model->texture_mesh->indices;
    painted.cluster_colors = {{204,128,77}, {242,242,242}};
    for (size_t face = 0; face < painted.indices.size(); ++face)
        painted.face_colors.push_back(painted.cluster_colors[face % 2]);
    std::vector<FilamentMatch> matches(2);
    for (int i = 0; i < 2; ++i) { matches[i].cluster_index = i; matches[i].filament_index = i; }
    REQUIRE(apply_painted_mesh_to_volume(painted, matches, *volume, true));
    REQUIRE(workbench_topology_safe(describe("painted", volume->mesh())));
    const auto painting = volume->mmu_segmentation_facets.get_data();
    TriangleMesh final_mesh = volume->mesh();
    AI::ModelImportResult result;
    const bool safe = prepare_workbench_import_topology(final_mesh, false, result, error);
    describe("final", final_mesh);
    INFO(error);
    REQUIRE(safe);
    CHECK_FALSE(result.topology_risk);
    CHECK(its_num_open_edges(final_mesh.its) == 0);
    REQUIRE(LocalPrintColorApplication::same_surface_partition(source.its, final_mesh.its, false));
    volume->set_mesh(std::move(final_mesh));
    model->texture_mesh.reset();
    std::unique_ptr<Model> placed;
    REQUIRE(LocalPrintModelImport::prepare(*model->objects.front(), {100,100}, {300,300}, placed, error));
    auto* placed_volume = placed->objects.front()->volumes.front();
    REQUIRE(workbench_topology_safe(describe("placed", placed_volume->mesh())));
    CHECK(placed_volume->mmu_segmentation_facets.get_data() == painting);
    ScopedTemporaryDir directory("artifact-import-qa");
    ScopedTemporaryDir backup("artifact-import-backup"); placed->set_backup_path(backup.string());
    const std::string native_path = (boost::filesystem::path(directory.string()) / "imported.3mf").string();
    DynamicPrintConfig config = DynamicPrintConfig::full_print_config();
    PlateData plate; plate.plate_index = 0;
    StoreParams params; params.path = native_path.c_str(); params.model = placed.get(); params.config = &config;
    params.strategy = SaveStrategy::Zip64 | SaveStrategy::Silence; params.plate_data_list.push_back(&plate);
    REQUIRE(store_bbs_3mf(params));
    Model restored; ScopedTemporaryDir restored_backup("artifact-import-restored"); restored.set_backup_path(restored_backup.string());
    DynamicPrintConfig restored_config;
    ConfigSubstitutionContext substitutions {ForwardCompatibilitySubstitutionRule::Enable};
    PlateDataPtrs plates; std::vector<Preset*> presets; bool bbl = false, orca = false; Semver version;
    const bool loaded = load_bbs_3mf(native_path.c_str(), &restored_config, &substitutions, &restored, &plates,
        &presets, &bbl, &orca, &version, nullptr, LoadStrategy::LoadModel | LoadStrategy::LoadConfig);
    release_PlateData_list(plates); for (auto* preset : presets) delete preset;
    REQUIRE(loaded);
    REQUIRE(restored.objects.size() == 1);
    auto* reopened = restored.objects.front()->volumes.front();
    REQUIRE(workbench_topology_safe(describe("reopened", reopened->mesh())));
    CHECK(its_num_open_edges(reopened->mesh().its) == 0);
    CHECK(reopened->mesh().its.indices.size() == source.its.indices.size());
    CHECK(reopened->mmu_segmentation_facets.get_data() == painting);
    CHECK(AI::model_artifact_sha256(path) == original_hash);
}

TEST_CASE("Final color import stitches exact seams without changing faces or subface painting", "[WorkbenchTopology]")
{
    using namespace Slic3r;
    const auto source = its_make_cube(10, 10, 10);
    indexed_triangle_set seams;
    for (const auto& face : source.indices) {
        const int offset = int(seams.vertices.size());
        for (int corner : face) seams.vertices.push_back(source.vertices[corner]);
        seams.indices.emplace_back(offset, offset + 1, offset + 2);
    }
    Model model;
    auto* volume = model.add_object()->add_volume(TriangleMesh(seams));
    TriangleSelector selector(volume->mesh());
    for (size_t face = 0; face < seams.indices.size(); ++face)
        selector.set_facet(int(face), face % 2 ? EnforcerBlockerType::Extruder1 : EnforcerBlockerType::Extruder2);
    volume->mmu_segmentation_facets.set(selector);
    const auto painting = volume->mmu_segmentation_facets.get_data();
    const auto original = volume->mesh().its;
    TriangleMesh candidate = volume->mesh();
    AI::ModelImportResult result;
    std::string error;
    REQUIRE(prepare_workbench_import_topology(candidate, false, result, error));
    CHECK_FALSE(result.topology_risk);
    CHECK(its_num_open_edges(candidate.its) == 0);
    REQUIRE(LocalPrintColorApplication::same_surface_partition(original, candidate.its, false));
    volume->set_mesh(std::move(candidate));
    CHECK(volume->mmu_segmentation_facets.get_data() == painting);
}

TEST_CASE("A genuine hole cannot pass normal import and a confirmed exception stays risky", "[WorkbenchTopology]")
{
    using namespace Slic3r;
    auto its = its_make_cube(10, 10, 10);
    its.indices.pop_back();
    TriangleMesh mesh(its);
    AI::ModelImportResult result;
    std::string error;
    CHECK_FALSE(prepare_workbench_import_topology(mesh, false, result, error));
    CHECK(result.topology_risk);
    CHECK_FALSE(error.empty());
    CHECK(mesh.its.vertices == its.vertices);
    CHECK(mesh.its.indices == its.indices);
    error.clear();
    REQUIRE(prepare_workbench_import_topology(mesh, true, result, error));
    CHECK(result.topology_risk);
    CHECK(result.manual_repair_required);
    CHECK_FALSE(result.topology_risk_reason.empty());
}

TEST_CASE("Closed fans sharing a vertex remain unsafe while independent closed shells can import", "[WorkbenchTopology]")
{
    using namespace Slic3r;
    auto first = its_make_cube(10, 10, 10);
    auto second = its_make_cube(10, 10, 10);
    for (auto& vertex : second.vertices) vertex += Vec3f(10, 10, 10);
    its_merge(first, second);
    TriangleMesh touching(first);
    its_merge_vertices(touching.its);
    CHECK(its_num_open_edges(touching.its) == 0);
    const auto bad = inspect_workbench_mesh(touching);
    CHECK(bad.nonmanifold_vertices == 1);
    CHECK_FALSE(workbench_topology_safe(bad));
    for (auto& vertex : second.vertices) vertex += Vec3f(10, 10, 10);
    auto disjoint = its_make_cube(10, 10, 10); its_merge(disjoint, second);
    const auto good = inspect_workbench_mesh(TriangleMesh(disjoint));
    CHECK(good.isolated_components == 2);
    CHECK(workbench_topology_safe(good));
}

TEST_CASE("Small nonzero triangles close a surface while collapsed triangles remain invalid", "[WorkbenchTopology]")
{
    using namespace Slic3r;
    indexed_triangle_set surface;
    surface.vertices = {{0,0,0}, {10,0,0}, {0,1e-11f,0}, {0,0,10}};
    surface.indices = {{0,2,1}, {0,1,3}, {1,2,3}, {2,0,3}};
    const auto valid = inspect_workbench_mesh(TriangleMesh(surface));
    CHECK(valid.small_faces > 0);
    CHECK(valid.degenerate_faces == 0);
    CHECK(valid.boundary_edges == 0);
    CHECK(valid.self_intersections_checked);
    CHECK(workbench_topology_safe(valid));
    surface.vertices[2] = {5,0,0};
    const auto collapsed = inspect_workbench_mesh(TriangleMesh(surface));
    CHECK(collapsed.degenerate_faces > 0);
    CHECK_FALSE(collapsed.self_intersections_checked);
    CHECK_FALSE(workbench_topology_safe(collapsed));
    CHECK_FALSE(collapsed.issue_faces.empty());
    CHECK(collapsed.summary.find("尚未完成") != std::string::npos);
}

TEST_CASE("Canceled or unavailable final topology checks cannot authorize an import", "[WorkbenchTopology]")
{
    using namespace Slic3r;
    AI::ModelImportResult result;
    std::string error;
    TriangleMesh empty;
    CHECK_FALSE(prepare_workbench_import_topology(empty, true, result, error));
    TriangleMesh mesh(its_make_cube(10, 10, 10));
    CHECK_FALSE(prepare_workbench_import_topology(mesh, true, result, error, [] { return true; }));
}

TEST_CASE("An asynchronous color match admits slicing from the released editor instead of a stale busy view", "[WorkbenchImportEligibility][PostGenerationWorkbench][UiLifecycle]")
{
    wxInitializer init;
    REQUIRE(init.IsOk());
    PostGenerationWorkbenchState live;
    live.asset_id = "matched-model";
    live.model_path = "generated/matched.glb";
    live.check.status = WorkbenchCheckStatus::Normal;
    live.check.self_intersections_checked = true;
    live.check.model_sha256 = std::string(64, 'a');
    live.can_import_for_slicing = true;
    // The Shell snapshot was published while the match was still running.
    const auto cached_busy = live;
    Slic3r::AI::ModelImportRequest request;
    request.artifact.local_path = live.model_path;
    request.topology_check_sha256 = live.check.model_sha256;
    CHECK_FALSE(workbench_import_request_allowed(cached_busy, request));
    const int change = GENERATE(0, 1, 2, 3, 4, 5);
    Presentation::TaskScope scope;
    const auto context = scope.begin(live.asset_id);
    std::promise<std::function<void()>> delivery;
    auto queued = delivery.get_future();
    Presentation::TaskRunner tasks([&](auto callback) { delivery.set_value(std::move(callback)); });
    WorkbenchImportSession transaction;
    unsigned commits = 0;
    const auto gui_thread = std::this_thread::get_id();
    REQUIRE(tasks.submit(context, [request](const auto&) { return request; },
        [&](Presentation::TaskResult<Slic3r::AI::ModelImportRequest> result) {
            REQUIRE(std::this_thread::get_id() == gui_thread);
            REQUIRE_FALSE(result.error);
            if (!scope.matches(context) || result.canceled || !result.value) return;
            // Completion releases processing before requesting the next action.
            live.actions.can_import = change != 4;
            if (current_workbench_import_source(*result.value, [&] { return live; }) &&
                transaction.advance(WorkbenchImportPhase::Committing)) ++commits;
        }));
    REQUIRE(queued.wait_for(std::chrono::seconds(5)) == std::future_status::ready);
    if (change == 1) scope.cancel();
    if (change == 2) live.model_path = "generated/replacement.glb";
    if (change == 3) live.check.model_sha256 = std::string(64, 'b');
    if (change == 5) scope.begin("newer-asset");
    queued.get()();
    REQUIRE(tasks.idle());
    CHECK(commits == (change == 0 ? 1u : 0u));
    CHECK_FALSE(workbench_import_request_allowed(cached_busy, request));
    if (change == 0) {
        CHECK_FALSE(transaction.advance(WorkbenchImportPhase::Committing));
        CHECK(current_workbench_import_source(request, [&] { return live; }).has_value());
    }
}

TEST_CASE("background import handoffs preserve the UI tracker list and source guard", "[WorkbenchImportUiGuard][PostGenerationWorkbench]")
{
    struct Window : wxTrackable {};
    using Guard = WorkbenchImportUiGuard<Window>;
    static_assert(!std::is_copy_constructible_v<Guard>);
    auto window = std::make_unique<Window>();
    bool source_current = true;
    auto guard = std::make_shared<Guard>(window.get(),
        [weak = wxWeakRef<Window>(window.get()), &source_current] { return weak && source_current; });
    auto* trackers = window->GetFirst();
    auto pending = std::async(std::launch::async, [guard] {
        std::vector<std::function<bool()>> callbacks;
        for (size_t index = 0; index < 256; ++index)
            callbacks.emplace_back([guard] { return guard->current(); });
        return callbacks;
    }).get();
    CHECK(window->GetFirst() == trackers);
    for (const auto& callback : pending) CHECK(callback());
    source_current = false;
    CHECK_FALSE(pending.back()());
    pending.clear();
    guard.reset();
    CHECK(window->GetFirst() == nullptr);
}

TEST_CASE("a delayed import callback skips a destroyed window without consulting its source", "[WorkbenchImportUiGuard][PostGenerationWorkbench]")
{
    struct Window : wxTrackable {};
    auto window = std::make_unique<Window>();
    size_t source_checks = 0;
    auto guard = std::make_shared<WorkbenchImportUiGuard<Window>>(window.get(), [&] { ++source_checks; return true; });
    auto pending = std::async(std::launch::async, [guard] {
        return std::function<bool()>([guard] { return guard->current(); });
    }).get();
    window.reset();
    CHECK(guard->window() == nullptr);
    CHECK_FALSE(pending());
    CHECK(source_checks == 0);
}

TEST_CASE("partition filling preserves protected and unrelated face colors", "[BeautyManualColor][PostGenerationWorkbench]")
{
    using namespace Slic3r::AI::SurfaceSelectionPersistence;
    const std::array<float, 3> red {1.f, 0.f, 0.f}, blue {0.f, 0.f, 1.f};
    const FaceColorOverrides before {{1, blue}, {3, blue}};
    SelectionState selection;
    selection.selected = {1, 1, 1, 0};
    selection.protected_faces = {0, 1, 0, 0};
    const auto result = paint_beauty_face_colors(before, selection, {0, 1, 2, 3, 99}, red);
    REQUIRE(result.changed == 2);
    CHECK(result.colors == FaceColorOverrides({{0, red}, {1, blue}, {2, red}, {3, blue}}));
    CHECK(selection.protected_faces == std::vector<uint8_t>({0, 1, 0, 0}));
    const std::string geometry(64, 'a');
    FaceColorOverrides restored;
    std::string error;
    REQUIRE(decode_colors(encode_colors(result.colors, 4, geometry), 4, geometry, restored, error));
    CHECK(restored == result.colors);
    CHECK_FALSE(decode_colors(encode_colors(result.colors, 4, geometry), 4, std::string(64, 'b'), restored, error));
}

TEST_CASE("a paint stroke changes only touched faces even when a whole partition is selected", "[BeautyManualColor][PostGenerationWorkbench]")
{
    using namespace Slic3r::AI::SurfaceSelectionPersistence;
    SelectionState selection;
    selection.selected = {1, 1, 1, 1};
    const std::array<float, 3> red {1.f, 0.f, 0.f};
    const auto result = paint_beauty_face_colors({}, selection, {1, 1, 99}, red);
    REQUIRE(result.changed == 1);
    CHECK(result.colors == FaceColorOverrides({{1, red}}));
    CHECK(paint_beauty_face_colors(result.colors, selection, {1}, red).changed == 0);
    CHECK(paint_beauty_face_colors(result.colors, selection, {2}, {-1.f, 0.f, 0.f}).changed == 0);
    CHECK(paint_beauty_face_colors(result.colors, selection, {2}, {NAN, 0.f, 0.f}).colors == result.colors);
}

TEST_CASE("manual strokes undo independently and a new stroke replaces the redo branch", "[BeautyManualColor][PostGenerationWorkbench]")
{
    using namespace Slic3r::AI::SurfaceSelectionPersistence;
    FaceColorOverrides current;
    BeautyWorkbenchTransactionController history;
    SelectionState selection;
    selection.selected = {1, 1, 1};
    const auto stroke = [&](size_t face, const std::array<float, 3>& color) {
        const auto before = current;
        const auto result = paint_beauty_face_colors(current, selection, {face}, color);
        if (!result.changed) return;
        current = result.colors;
        BeautyWorkbenchTransactionController::Entry entry;
        entry.kind = BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor;
        entry.undo = [&, before] { current = before; };
        entry.redo = [&, after = current] { current = after; };
        history.record(std::move(entry));
    };
    const std::array<float, 3> red {1.f, 0.f, 0.f}, blue {0.f, 0.f, 1.f};
    stroke(0, red);
    stroke(1, blue);
    stroke(1, blue);
    CHECK(history.undo_count() == 2);
    REQUIRE(history.undo());
    CHECK(current == FaceColorOverrides({{0, red}}));
    REQUIRE(history.redo());
    CHECK(current == FaceColorOverrides({{0, red}, {1, blue}}));
    REQUIRE(history.undo());
    stroke(2, blue);
    CHECK_FALSE(history.redo());
    CHECK(current == FaceColorOverrides({{0, red}, {2, blue}}));
    REQUIRE(history.undo());
    REQUIRE(history.undo());
    CHECK(current.empty());
}

TEST_CASE("a canceled Beauty transaction releases the editing lock without changing history",
          "[BeautyWorkbench][BeautySidebar][PostGenerationWorkbench]")
{
    BeautyWorkbenchTransactionController history;
    int value = 1;
    history.record({BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor,
        "existing edit", [&] { value = 0; }, [&] { value = 1; }});
    REQUIRE(history.begin(BeautyWorkbenchTransactionController::OperationKind::Selection));
    history.request_cancel();
    REQUIRE(history.processing());
    CHECK_FALSE(history.capabilities().can_edit_selection);

    history.finish(false, false, "orphaned operation cancelled");
    CHECK_FALSE(history.processing());
    CHECK(history.capabilities().can_edit_selection);
    CHECK(history.undo_count() == 1);
    CHECK(value == 1);
    REQUIRE(history.undo());
    CHECK(value == 0);
}

TEST_CASE("Beauty comparison keeps current editor context without changing entry appearance",
          "[BeautyWorkbench][BeautySidebar][PostGenerationWorkbench]")
{
    BeautyCandidateSnapshot baseline;
    baseline.geometry_id = std::string(64, 'a');
    baseline.face_overrides = {{0, {0.1f, 0.2f, 0.3f}}};
    baseline.leaf_edits = {{"entry", true}};
    baseline.selection.selected = {0, 0};
    baseline.partition = std::make_shared<BeautyPartitionSnapshot>();

    BeautyCandidateSnapshot current;
    current.geometry_id = baseline.geometry_id;
    current.face_overrides = {{0, {0.8f, 0.7f, 0.6f}}};
    current.leaf_edits = {{"draft", true}};
    current.selection.selected = {1, 0};
    current.selection.protected_faces = {0, 1};
    current.manual_color_dirty = true;
    current.dirty = true;
    auto partition = std::make_shared<BeautyPartitionSnapshot>();
    partition->selected_pieces = {10, 20};
    current.partition = partition;

    const auto comparison = beauty_comparison_baseline(baseline, current);
    CHECK(comparison.face_overrides == baseline.face_overrides);
    CHECK(comparison.leaf_edits == baseline.leaf_edits);
    CHECK(comparison.selection.selected == current.selection.selected);
    CHECK(comparison.selection.protected_faces == current.selection.protected_faces);
    CHECK(comparison.manual_color_dirty == current.manual_color_dirty);
    CHECK(comparison.dirty == current.dirty);
    CHECK(comparison.partition == current.partition);
    CHECK(comparison.partition->selected_pieces == std::vector<uint32_t>{10, 20});

    current.geometry_id = std::string(64, 'b');
    const auto stale = beauty_comparison_baseline(baseline, current);
    CHECK(stale.selection.selected == baseline.selection.selected);
    CHECK(stale.partition == baseline.partition);
}

TEST_CASE("Beauty partition picks accumulate, toggle, and skip protected faces",
          "[BeautyWorkbench][PostGenerationWorkbench]")
{
    const std::vector<uint32_t> pieces {10, 10, 20, 20, 0};
    const std::vector<uint8_t> protected_faces {0, 1, 0, 0, 0};
    const std::vector<uint8_t> empty(5, 0);
    const auto first = toggle_beauty_partition_pick(pieces, protected_faces, empty, 0);
    REQUIRE(first.valid);
    CHECK(first.selected == std::vector<uint8_t>{1, 0, 0, 0, 0});
    CHECK(first.complete_pieces == std::vector<uint32_t>{10});

    const auto second = toggle_beauty_partition_pick(pieces, protected_faces, first.selected, 2);
    REQUIRE(second.valid);
    CHECK(second.selected == std::vector<uint8_t>{1, 0, 1, 1, 0});
    CHECK(second.complete_pieces == std::vector<uint32_t>{10, 20});

    const auto remove = toggle_beauty_partition_pick(pieces, protected_faces, second.selected, 2);
    CHECK(remove.selected == first.selected);
    CHECK(remove.complete_pieces == first.complete_pieces);
    CHECK(toggle_beauty_partition_pick(pieces, protected_faces, remove.selected, 0).selected == empty);
    CHECK_FALSE(toggle_beauty_partition_pick(pieces, protected_faces, empty, 4).valid);
    CHECK_FALSE(toggle_beauty_partition_pick(pieces, protected_faces, empty, 5).valid);
}

TEST_CASE("Beauty semantic completion refreshes stale processing state before partition resume",
          "[BeautyWorkbench][BeautySidebar][PostGenerationWorkbench]")
{
    bool sidebar_processing = true;
    bool current_asset = true;
    bool partition_started = false;
    std::vector<std::string> calls;

    REQUIRE(continue_beauty_partition_after_semantics(
        true,
        [&] { calls.emplace_back("refresh"); sidebar_processing = false; },
        [&] { return current_asset; },
        [&] {
            calls.emplace_back("resume");
            partition_started = !sidebar_processing;
        }));
    CHECK(calls == std::vector<std::string>{"refresh", "resume"});
    CHECK(partition_started);

    calls.clear();
    current_asset = false;
    CHECK_FALSE(continue_beauty_partition_after_semantics(
        true,
        [&] { calls.emplace_back("refresh"); },
        [&] { return current_asset; },
        [&] { calls.emplace_back("resume"); }));
    CHECK(calls == std::vector<std::string>{"refresh"});

    calls.clear();
    CHECK_FALSE(continue_beauty_partition_after_semantics(
        false,
        [&] { calls.emplace_back("refresh"); },
        [] { return true; },
        [&] { calls.emplace_back("resume"); }));
    CHECK(calls.empty());

    CHECK_FALSE(beauty_workbench_has_active_processing(false, false, false, false));
    CHECK(beauty_workbench_has_active_processing(true, false, false, false));
    CHECK(beauty_workbench_has_active_processing(false, true, false, false));
    CHECK(beauty_workbench_has_active_processing(false, false, true, false));
    CHECK(beauty_workbench_has_active_processing(false, false, false, true));
}

TEST_CASE("background workbench decoding preserves native geometry units and texture handoff", "[PostGenerationWorkbench][UiRedesign][TextureImport]")
{
    using namespace Slic3r;
    const std::string file = GENERATE("20mm_cube.obj", "model_artifact/textured.obj", "model_artifact/vertex-material-color.obj",
        "model_artifact/textured.glb", "model_artifact/outward-textured.glb", "model_artifact/vertex-material-color.glb",
        "model_artifact/transformed.glb", "model_artifact/nested-negative-nodes.glb");
    CAPTURE(file);
    const auto path = boost::filesystem::path(std::string(TEST_DATA_DIR)) / file;
    DecodedWorkbenchModel decoded;
    std::string error;
    const bool loaded = std::async(std::launch::async, [&] { return decode_workbench_model(path, decoded, error); }).get();
    INFO(error);
    REQUIRE(loaded);
    const bool meters = path.extension() == ".glb";
    auto actual = assemble_workbench_model(decoded, path, meters);
    auto expected = Model::read_from_file(path.string(), nullptr, nullptr, LoadStrategy::LoadModel);
    if (meters) expected.convert_from_meters(false);
    REQUIRE(actual->objects.size() == expected.objects.size());
    const auto* av = actual->objects.front()->volumes.front();
    const auto* ev = expected.objects.front()->volumes.front();
    const auto& am = av->mesh().its;
    const auto& em = ev->mesh().its;
    REQUIRE(am.vertices.size() == em.vertices.size());
    REQUIRE(am.indices.size() == em.indices.size());
    for (size_t i = 0; i < am.vertices.size(); ++i)
        CHECK_THAT((am.vertices[i].cast<double>() + av->get_offset() - em.vertices[i].cast<double>() - ev->get_offset()).norm(),
            Catch::Matchers::WithinAbs(0., 1e-4));
    for (size_t i = 0; i < am.indices.size(); ++i) CHECK(am.indices[i] == em.indices[i]);
    CHECK(av->source.is_converted_from_meters == ev->source.is_converted_from_meters);
    CHECK_THAT(av->source.mesh_offset.norm(),
        Catch::Matchers::WithinAbs(0., 1e-6));
    CHECK(av->source.input_file == ev->source.input_file);
    if (!expected.texture_mesh) {
        // An uncoloured OBJ now supplies the real Orca default material to
        // workbench partitioning. Its native geometry still matches above.
        REQUIRE(path.extension() == ".obj");
        REQUIRE(actual->texture_mesh);
        const auto& material = *actual->texture_mesh;
        CHECK(material.textures.empty());
        CHECK(material.indices.size() == am.indices.size());
        REQUIRE(material.precomputed_face_colors.size() == am.indices.size());
        for (const auto& color : material.precomputed_face_colors)
            CHECK((color == std::array<size_t, 3>{192, 192, 192}));
        return;
    }
    REQUIRE(bool(actual->texture_mesh) == bool(expected.texture_mesh));
    if (actual->texture_mesh) {
        const auto& at = *actual->texture_mesh;
        const auto& et = *expected.texture_mesh;
        if (path.extension() == ".obj") {
            // The legacy OBJ loader centers texture vertices. Workbench
            // painting retains raw source coordinates, matching GLB.
            REQUIRE(at.vertices.size() == et.vertices.size());
            for (size_t i = 0; i < at.vertices.size(); ++i)
                for (int axis = 0; axis < 3; ++axis)
                    CHECK_THAT(at.vertices[i][axis] - float(ev->source.mesh_offset[axis]),
                        Catch::Matchers::WithinAbs(et.vertices[i][axis], 1e-5f));
        } else CHECK(at.vertices == et.vertices);
        CHECK(at.indices == et.indices);
        CHECK(at.uvs == et.uvs);
        CHECK(at.uv_coords == et.uv_coords);
        CHECK(at.uv_indices == et.uv_indices);
        CHECK(at.material_ids == et.material_ids);
        CHECK(at.material_colors == et.material_colors);
        CHECK(at.material_texture_map == et.material_texture_map);
        CHECK(at.precomputed_face_colors == et.precomputed_face_colors);
        CHECK(at.precomputed_vertex_colors == et.precomputed_vertex_colors);
        REQUIRE(at.textures.size() == et.textures.size());
        for (size_t i = 0; i < at.textures.size(); ++i) CHECK(at.textures[i].data == et.textures[i].data);

        // Exercise the color handoff as well as initial geometry: a wrong
        // source offset can be hidden by later recentering of the replacement.
        PaintedMesh painted;
        painted.vertices = at.vertices;
        painted.indices = at.indices;
        painted.cluster_colors = {{255, 0, 0}};
        painted.face_colors.assign(painted.indices.size(), painted.cluster_colors.front());
        FilamentMatch match;
        match.cluster_index = 0;
        match.filament_index = 0;
        // The workbench retains the source frame; ordinary native imports
        // still center the mesh. Compare their world geometry, not the
        // different local coordinates produced by those two policies.
        const auto source_geometry = am;
        const Vec3d original_offset = av->get_offset();
        REQUIRE(apply_painted_mesh_to_volume(painted, {match}, *actual->objects.front()->volumes.front(), true));
        REQUIRE(apply_painted_mesh_to_volume(painted, {match}, *expected.objects.front()->volumes.front()));
        const auto& painted_actual = av->mesh().its;
        const auto& painted_expected = ev->mesh().its;
        REQUIRE(painted_actual.vertices.size() == painted_expected.vertices.size());
        REQUIRE(painted_actual.indices.size() == painted_expected.indices.size());
        CHECK_THAT((av->get_offset() - original_offset).norm(), Catch::Matchers::WithinAbs(0., 1e-6));
        // UV seams may duplicate texture vertices that the printable mesh
        // welded. Preserve ordered face corners independently of that aliasing.
        REQUIRE(painted_actual.indices.size() == source_geometry.indices.size());
        for (size_t face = 0; face < painted_actual.indices.size(); ++face)
            for (int corner = 0; corner < 3; ++corner)
                CHECK_THAT((painted_actual.vertices[painted_actual.indices[face][corner]] -
                    source_geometry.vertices[source_geometry.indices[face][corner]]).norm(),
                    Catch::Matchers::WithinAbs(0., 1e-6));
        for (size_t i = 0; i < painted_actual.vertices.size(); ++i) {
            CHECK_THAT((painted_actual.vertices[i].cast<double>() + av->get_offset() -
                painted_expected.vertices[i].cast<double>() - ev->get_offset()).norm(),
                Catch::Matchers::WithinAbs(0., 1e-4));
        }
        for (size_t i = 0; i < painted_actual.indices.size(); ++i) CHECK(painted_actual.indices[i] == painted_expected.indices[i]);
        CHECK(av->mmu_segmentation_facets.get_data() == ev->mmu_segmentation_facets.get_data());
    }
}

TEST_CASE("cancelled decoding leaves no model or texture to commit", "[PostGenerationWorkbench][UiRedesign]")
{
    DecodedWorkbenchModel decoded;
    std::string error;
    const auto path = boost::filesystem::path(std::string(TEST_DATA_DIR)) / "20mm_cube.obj";
    int polls = 0;
    CHECK_FALSE(decode_workbench_model(path, decoded, error, [&] { return ++polls >= 3; }));
    CHECK_FALSE(error.empty());
    CHECK(decoded.mesh.empty());
    CHECK_FALSE(decoded.texture);
}

TEST_CASE("cancelling model preparation prevents a late project commit", "[PostGenerationWorkbench][UiRedesign]")
{
    const auto phase = GENERATE(WorkbenchImportPhase::CheckingFilaments, WorkbenchImportPhase::Reading,
        WorkbenchImportPhase::Colors, WorkbenchImportPhase::Placement);
    WorkbenchImportSession session(WorkbenchImportPhase::CheckingFilaments);
    REQUIRE(session.advance(phase));
    REQUIRE(session.can_cancel());
    REQUIRE(session.cancel());
    CHECK_FALSE(session.advance(WorkbenchImportPhase::Committing));
    CHECK_FALSE(session.advance(WorkbenchImportPhase::UpdatingView));
    CHECK_FALSE(session.cancel());
    CHECK(session.cancelled());
}

TEST_CASE("project import commits once and cannot cancel an adopted model", "[PostGenerationWorkbench][UiRedesign]")
{
    WorkbenchImportSession session;
    REQUIRE(session.advance(WorkbenchImportPhase::Placement));
    REQUIRE(session.advance(WorkbenchImportPhase::Committing));
    CHECK_FALSE(session.advance(WorkbenchImportPhase::Committing));
    CHECK_FALSE(session.can_cancel());
    CHECK_FALSE(session.cancel());
    REQUIRE(session.advance(WorkbenchImportPhase::UpdatingView));
    CHECK_FALSE(session.advance(WorkbenchImportPhase::Colors));
    REQUIRE(session.advance(WorkbenchImportPhase::Completed));
    CHECK_FALSE(session.advance(WorkbenchImportPhase::Committing));
}

TEST_CASE("Retrying a committed import view cannot enter project preparation or commit",
          "[PostGenerationWorkbench][UiRedesign][WorkbenchImportPresentation]")
{
    WorkbenchImportSession retry(WorkbenchImportPhase::UpdatingView);
    CHECK_FALSE(retry.can_cancel());
    CHECK_FALSE(retry.cancel());
    CHECK_FALSE(retry.advance(WorkbenchImportPhase::CheckingFilaments));
    CHECK_FALSE(retry.advance(WorkbenchImportPhase::Reading));
    CHECK_FALSE(retry.advance(WorkbenchImportPhase::Committing));
    REQUIRE(retry.advance(WorkbenchImportPhase::Completed));
    CHECK_FALSE(retry.advance(WorkbenchImportPhase::Completed));
}

TEST_CASE("closed import sessions reject queued UI updates and commits", "[PostGenerationWorkbench][UiRedesign]")
{
    WorkbenchImportSession session;
    REQUIRE(session.advance(WorkbenchImportPhase::Colors));
    session.invalidate();
    CHECK_FALSE(session.valid());
    CHECK(session.cancelled());
    CHECK_FALSE(session.advance(WorkbenchImportPhase::Placement));
    CHECK_FALSE(session.advance(WorkbenchImportPhase::Committing));
}

TEST_CASE("AI slicing requires a candidate and native slicing requires its explicit tab", "[SmartSlicing][UiRedesign]")
{
    CHECK(workbench_slice_route(false, false, false, false, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, false, false, true, true) == WorkbenchSliceRoute::AiCandidate);
    CHECK(workbench_slice_route(false, false, true, true, true) == WorkbenchSliceRoute::AiRetry);
    CHECK(workbench_slice_route(true, false, true, true, true) == WorkbenchSliceRoute::Native);
    CHECK(workbench_slice_route(true, false, true, true, false) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, false, false, false, false) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, true, true, true, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(true, false, false, true, true, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, false, false, true, true, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, false, true, true, true, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(true, false, false, false, true, false, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, false, false, true, true, false, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(false, false, true, false, true, false, true) == WorkbenchSliceRoute::Unavailable);
    CHECK(workbench_slice_route(true, false, false, false, true, false, false) == WorkbenchSliceRoute::Native);
}

TEST_CASE("native background slicing keeps the workbench running through a stale phase", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    CHECK(workbench_slice_running(true, OfficialSlicePhase::Rejected));
    CHECK(workbench_slice_running(true, OfficialSlicePhase::Failed));
    CHECK(workbench_slice_running(false, OfficialSlicePhase::Slicing));
    CHECK_FALSE(workbench_slice_running(false, OfficialSlicePhase::Completed));
    CHECK_FALSE(workbench_slice_running(false, OfficialSlicePhase::Failed));
}

TEST_CASE("workbench goals require explicit selection in the reviewed workspace", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    WorkbenchGoalSelection selection;
    WorkspaceRevision revision{1, 2, 3, "project"};
    CHECK_FALSE(selection.selected(revision));
    CHECK_FALSE(selection.select(RecommendationGoal::Balanced, {}));
    REQUIRE(selection.select(RecommendationGoal::Quality, revision));
    CHECK(selection.selected(revision) == RecommendationGoal::Quality);
    auto changed = revision;
    ++changed.config_revision;
    CHECK_FALSE(selection.selected(changed));
    ++changed.model_revision;
    CHECK_FALSE(selection.selected(changed));
    selection.clear();
    CHECK_FALSE(selection.selected(revision));
}

TEST_CASE("successful slicing remembers its goal without treating config changes as model changes",
          "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    WorkbenchSliceGoalHistory history;
    WorkspaceRevision revision{11, 21, 31, "project"};
    history.begin(RecommendationGoal::Quality);
    history.complete(true, revision);
    CHECK(history.last_sliced_goal(revision) == RecommendationGoal::Quality);

    auto config_changed = revision;
    ++config_changed.config_revision;
    CHECK(history.last_sliced_goal(config_changed) == RecommendationGoal::Quality);

    auto model_changed = revision;
    ++model_changed.model_revision;
    CHECK_FALSE(history.last_sliced_goal(model_changed));
    auto plate_changed = revision;
    ++plate_changed.plate_revision;
    CHECK_FALSE(history.last_sliced_goal(plate_changed));

    WorkbenchSliceGoalHistory guarded;
    guarded.begin(RecommendationGoal::Speed, revision);
    guarded.complete(true, model_changed);
    CHECK_FALSE(guarded.last_sliced_goal(model_changed));
}

TEST_CASE("failed slicing does not replace the last successful goal and current selection stays distinct",
          "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    WorkbenchSliceGoalHistory history;
    WorkspaceRevision revision{12, 22, 32, "project"};
    history.begin(RecommendationGoal::Balanced);
    history.complete(true, revision);
    history.begin(RecommendationGoal::Speed);
    history.complete(false, revision);
    CHECK(history.last_sliced_goal(revision) == RecommendationGoal::Balanced);

    SmartSlicingWorkbenchState state;
    state.has_selected_goal = true;
    state.selected_goal = RecommendationGoal::Speed;
    state.pending_slice_goal = RecommendationGoal::Quality;
    state.last_sliced_goal = RecommendationGoal::Balanced;
    CHECK(workbench_goal_is_currently_selected(state, RecommendationGoal::Speed));
    CHECK_FALSE(workbench_goal_is_currently_selected(state, RecommendationGoal::Balanced));
    CHECK(workbench_goal_was_last_sliced(state, RecommendationGoal::Balanced));
    CHECK_FALSE(workbench_goal_was_last_sliced(state, RecommendationGoal::Speed));
    CHECK(workbench_goal_is_pending(state, RecommendationGoal::Quality));
    CHECK_FALSE(workbench_goal_is_pending(state, RecommendationGoal::Balanced));
}

TEST_CASE("slicing palette prepares subface colors atomically without changing other models", "[UiRedesign][ProjectConfigUndo]")
{
    using namespace Slic3r;
    Model model;
    auto* object = model.add_object("target", "target.obj", TriangleMesh(its_make_cube(20., 20., 20.)));
    auto* volume = object->volumes.front();
    auto* other = model.add_object("other", "other.obj", TriangleMesh(its_make_cube(10., 10., 10.)));
    SlicingModelPalette::Selector selector(volume->mesh());
    REQUIRE(selector.set_facet_midpoint_subfaces(0, EnforcerBlockerType::Extruder1,
        {{1, 0, EnforcerBlockerType::Extruder2}}));
    volume->mmu_segmentation_facets.set_data(selector.serialize());
    const auto before = volume->mmu_segmentation_facets.get_data();
    const auto unrelated = other->volumes.front()->mmu_segmentation_facets.get_data();
    LocalPrintColorApplication::PreparedPainting painting;
    std::vector<size_t> slots;
    std::string error;
    const std::vector<PreviewPalette::Color> colors{{1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}};
    CHECK_FALSE(SlicingModelPalette::prepare(volume->mesh(), before, 1, colors, {false, false},
        {colors[1]}, painting, slots, error));
    CHECK(volume->mmu_segmentation_facets.get_data() == before);
    REQUIRE(SlicingModelPalette::prepare(volume->mesh(), before, 1, colors, {true, true},
        {colors[1]}, painting, slots, error));
    CHECK(slots == std::vector<size_t>{1});
    LocalPrintColorCommit::Prepared prepared;
    REQUIRE(LocalPrintColorCommit::prepare(*volume, std::move(painting), "target.obj", prepared, error));
    REQUIRE(LocalPrintColorCommit::validate(*volume, prepared, error));
    CHECK(volume->mmu_segmentation_facets.get_data() == before);
    LocalPrintColorCommit::commit(*volume, prepared);
    CHECK(SlicingModelPalette::base_extruder(*volume) == 2);
    CHECK_FALSE(volume->mmu_segmentation_facets.get_data() == before);
    CHECK(other->volumes.front()->mmu_segmentation_facets.get_data() == unrelated);
    CHECK_FALSE(LocalPrintColorCommit::validate(*volume, prepared, error));
}

TEST_CASE("slicing automatic colors reduce painted regions and respect the selected source", "[UiRedesign][ProjectConfigUndo]")
{
    using namespace Slic3r;
    const std::vector<PreviewPalette::Color> colors{{0.f,0.f,0.f}, {1.f,1.f,1.f}, {0.f,1.f,0.f}, {1.f,0.f,0.f}};
    PreviewPalette::Histogram histogram;
    histogram.add(0x000000, 100.);
    histogram.add(0xffffff, 100.);
    histogram.add(0x00ff00, 100.);
    histogram.add(0xff0000, 100.);
    const auto automatic = SlicingModelPalette::select_targets(histogram, colors, {true,true,true,true}, 2, 0);
    REQUIRE(automatic.size() == 2);
    CHECK(SlicingModelPalette::select_targets(histogram, colors, {false,true,false,true}, 4, 1) ==
        std::vector<PreviewPalette::Color>{colors[1],colors[3]});
    CHECK(SlicingModelPalette::select_targets(histogram, colors, {true,true,true,true}, 2, 2, {colors[3]}) ==
        std::vector<PreviewPalette::Color>{colors[3]});
    CHECK(SlicingModelPalette::select_targets(histogram, colors, {true,true,true,true}, 2, 0, {}, {colors[2]}) ==
        std::vector<PreviewPalette::Color>{colors[2]});
    const TriangleMesh mesh(its_make_cube(20.,20.,20.));
    SlicingModelPalette::Selector selector(mesh);
    for (size_t face = 0; face < mesh.facets_count(); ++face)
        selector.set_facet(face, static_cast<EnforcerBlockerType>(face % 4 + 1));
    const auto original = selector.serialize();
    LocalPrintColorApplication::PreparedPainting prepared;
    std::vector<size_t> slots;
    std::string error;
    REQUIRE(SlicingModelPalette::prepare(mesh, original, 1, colors, {true,true,true,true}, automatic, prepared, slots, error));
    CHECK(slots.size() <= 2);
    CHECK_FALSE(prepared.data == original);
    CHECK(selector.serialize() == original);
}

TEST_CASE("ordinary region optimization remains available without portrait protection", "[PostGenerationWorkbench]")
{
    PostGenerationWorkbenchState state;
    state.portrait_enabled = GENERATE(false, true);
    state.portrait_available = false;
    state.actions.can_edit = true;
    CHECK(workbench_region_optimization_allowed(state.actions, false, true));
    CHECK_FALSE(workbench_region_optimization_allowed(state.actions, true, true));
    CHECK_FALSE(workbench_region_optimization_allowed(state.actions, false, false));
    state.actions.can_edit = false;
    CHECK_FALSE(workbench_region_optimization_allowed(state.actions, false, true));
    CHECK_FALSE(state.can_print);
}

TEST_CASE("Printer trial actions cannot interrupt model palette publication",
          "[PostGenerationWorkbench][PrinterFilamentPreview]")
{
    CHECK(workbench_printer_trial_action_allowed(false, false, true, true));
    CHECK(workbench_printer_trial_action_allowed(true, false, false, false));
    CHECK_FALSE(workbench_printer_trial_action_allowed(false, false, true, false));
    CHECK_FALSE(workbench_printer_trial_action_allowed(false, false, false, true));
    CHECK_FALSE(workbench_printer_trial_action_allowed(false, true, true, true));
    CHECK_FALSE(workbench_printer_trial_action_allowed(true, true, true, true));
}

TEST_CASE("project color changes use physical slot identity and preserve unrelated config", "[PostGenerationWorkbench][ProjectConfigUndo]")
{
    using namespace Slic3r;
    AI::PrintablePaletteSnapshot palette;
    AI::PhysicalFilamentChannel first, fourth;
    first.slot = 0; first.display_color = "#FFFFFF";
    fourth.slot = 3; fourth.display_color = "#FFFFFF";
    palette.physical_channels = {first, fourth};
    DynamicPrintConfig config;
    config.set_key_value("filament_colour", new ConfigOptionStrings({"#FFFFFF", "#111111", "#222222", "#FFFFFF"}));
    const std::vector<std::string> display_colors = {"#FFFFFF", "#111111 #222222", "#222222", "#FFFFFF"};
    config.set_key_value("filament_multi_colour", new ConfigOptionStrings(display_colors));
    config.set_key_value("filament_colour_type", new ConfigOptionStrings({"1", "0", "1", "0"}));
    config.set_key_value("layer_height", new ConfigOptionFloat(0.2));
    bool changed = true;
    std::string error;
    REQUIRE(prepare_workbench_project_color(config, palette.physical_channels, 3, "#ab12Cd", changed, error));
    CHECK(changed);
    const auto& colors = config.option<ConfigOptionStrings>("filament_colour")->values;
    CHECK(colors.at(0) == "#FFFFFF");
    CHECK(colors.at(3) == "#AB12CD");
    const auto& display = config.option<ConfigOptionStrings>("filament_multi_colour")->values;
    const auto& types = config.option<ConfigOptionStrings>("filament_colour_type")->values;
    CHECK(display.at(3) == colors.at(3));
    CHECK(types.at(3) == "1");
    CHECK(display.at(1) == display_colors.at(1));
    CHECK(types.at(1) == "0");
    CHECK(config.option<ConfigOptionFloat>("layer_height")->value == 0.2);
    REQUIRE(prepare_workbench_project_color(config, palette.physical_channels, 3, "#ab12cd", changed, error));
    CHECK_FALSE(changed);
    // Older workbench edits could save the RGB value with stale native icon data.
    config.option<ConfigOptionStrings>("filament_multi_colour")->values.at(3) = "#FFFFFF";
    REQUIRE(prepare_workbench_project_color(config, palette.physical_channels, 3, "#ab12cd", changed, error));
    CHECK(changed);
    CHECK(display.at(3) == colors.at(3));
    const auto before = config;
    CHECK_FALSE(prepare_workbench_project_color(config, palette.physical_channels, 1, "#000000", changed, error));
    CHECK_FALSE(error.empty());
    CHECK(before.diff(config).empty());
    CHECK_FALSE(prepare_workbench_project_color(config, palette.physical_channels, 0, "#GG0000", changed, error));
    CHECK(before.diff(config).empty());
}

TEST_CASE("all physical project slots remain editable beyond the generation limit", "[PostGenerationWorkbench][ProjectConfigUndo]")
{
    using namespace Slic3r;
    DynamicPrintConfig config;
    config.set_key_value("filament_colour", new ConfigOptionStrings(
        {"#FFFFFF", "#111111", "#222222", "#333333", "#444444", "#555555", "#FFFFFF", "#777777"}));
    config.set_key_value("filament_is_mixed", new ConfigOptionBools({false, true, false, false, false, false, false, false}));
    const auto channels = workbench_project_channels(config);
    REQUIRE(channels.size() == 7);
    CHECK(channels.front().slot == 0);
    CHECK(channels.back().slot == 7);
    CHECK_FALSE(workbench_physical_slot_exists(channels, 1));
    bool changed = false;
    std::string error;
    REQUIRE(prepare_workbench_project_color(config, channels, 6, "#ab12cd", changed, error));
    CHECK(changed);
    const auto& colors = config.option<ConfigOptionStrings>("filament_colour")->values;
    CHECK(colors.at(0) == "#FFFFFF");
    CHECK(colors.at(6) == "#AB12CD");
    CHECK(colors.at(1) == "#111111");
}

TEST_CASE("OBJ and GLB repairs use candidates while pending versions and unsaved edits stay blocked", "[WorkbenchTopology][PostGenerationWorkbench]")
{
    CHECK(workbench_safe_repair_allowed("obj", false, false, false));
    CHECK(workbench_safe_repair_allowed("glb", false, false, false));
    CHECK(workbench_safe_repair_allowed("obj", true, false, false));
    CHECK_FALSE(workbench_safe_repair_allowed("obj", false, true, false));
    CHECK_FALSE(workbench_safe_repair_allowed("obj", false, false, true));
}

TEST_CASE("Portrait-owned checks never create a second generic repair candidate",
          "[WorkbenchTopology][PostGenerationWorkbench][WorkbenchArtifactValidation][P0]")
{
    CHECK(workbench_check_allows_topology_repair(false));
    CHECK_FALSE(workbench_check_allows_topology_repair(true));
}

TEST_CASE("automatic nozzle writeback preserves slice input identity", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r;
    const auto mode = GENERATE(fmmAutoForFlush, fmmAutoForMatch);
    DynamicPrintConfig before;
    before.set_key_value("layer_height", new ConfigOptionFloat(0.2));
    auto after = before;
    after.set_key_value("filament_map", new ConfigOptionInts({1, 2}));
    after.set_key_value("filament_volume_map", new ConfigOptionInts({0, 0}));
    after.set_key_value("filament_nozzle_map", new ConfigOptionInts({1, 2}));
    CHECK(slice_input_plate_config(before, mode).diff(slice_input_plate_config(after, mode)).empty());
    CHECK(after.has("filament_map"));
    after.set_key_value("layer_height", new ConfigOptionFloat(0.28));
    CHECK_FALSE(slice_input_plate_config(before, mode).diff(slice_input_plate_config(after, mode)).empty());
}

TEST_CASE("manual routing remains part of slice input identity", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r;
    const auto mode = GENERATE(fmmManual, fmmNozzleManual);
    DynamicPrintConfig before;
    before.set_key_value("filament_map", new ConfigOptionInts({1, 2}));
    before.set_key_value("filament_volume_map", new ConfigOptionInts({0, 0}));
    before.set_key_value("filament_nozzle_map", new ConfigOptionInts({1, 2}));
    auto after = before;
    after.set_key_value(mode == fmmNozzleManual ? "filament_nozzle_map" : "filament_map",
        new ConfigOptionInts({2, 1}));
    CHECK_FALSE(slice_input_plate_config(before, mode).diff(slice_input_plate_config(after, mode)).empty());
    after = before;
    after.set_key_value("filament_volume_map", new ConfigOptionInts({1, 0}));
    CHECK_FALSE(slice_input_plate_config(before, mode).diff(slice_input_plate_config(after, mode)).empty());
    after = before;
    after.set_key_value("filament_nozzle_map", new ConfigOptionInts({2, 1}));
    CHECK(slice_input_plate_config(before, mode).diff(slice_input_plate_config(after, mode)).empty()
        == (mode != fmmNozzleManual));
}

TEST_CASE("Each slicing goal overlays its actual proposal on the captured parameter values", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    const std::vector<ConfigPatchEntry> baseline {
        {ConfigScope::Plate, PresetOwner::Process, 1, "layer_height", 0.2, 0.2, {}},
        {ConfigScope::Plate, PresetOwner::Process, 2, "layer_height", 0.3, 0.3, {}},
        {ConfigScope::Plate, PresetOwner::Process, 1, "wall_loops", int64_t(2), int64_t(2), {}}};
    for (const double height : {0.2, 0.28, 0.12}) {
        ParameterProposal proposal;
        proposal.entries.push_back({ConfigScope::Plate, PresetOwner::Process, 1,
            "layer_height", 0.2, height, {}});
        const auto effective = effective_candidate_parameters(baseline, proposal);
        REQUIRE(effective.size() == baseline.size());
        CHECK_THAT(std::get<double>(effective[0].new_value), Catch::Matchers::WithinAbs(height, 1e-9));
        CHECK_THAT(std::get<double>(effective[1].new_value), Catch::Matchers::WithinAbs(0.3, 1e-9));
        CHECK(std::get<int64_t>(effective[2].new_value) == 2);
        CHECK_THAT(std::get<double>(baseline[0].new_value), Catch::Matchers::WithinAbs(0.2, 1e-9));
    }
}

TEST_CASE("every pending model operation blocks replacement even outside the editor", "[PostGenerationWorkbench]")
{
    const int blocker = GENERATE(-1, 0, 1, 2, 3, 4, 5);
    CHECK(post_generation_asset_switch_allowed(blocker == 0, blocker == 1, blocker == 2,
        blocker == 3, blocker == 4, blocker == 5) == (blocker == -1));
}

TEST_CASE("native slicing retains its failure after a verified rollback", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    NativeSliceSession session;
    const WorkspaceRevision applied {1, 2, 3, "applied"};
    const WorkspaceRevision restored {2, 3, 3, "restored"};
    const WorkspaceRevision edited {3, 3, 3, "edited"};
    const std::string diagnostic = GENERATE("official_slice_canceled", "official_slice_failed");
    session.start(applied);
    CHECK_FALSE(session.restore_failure(restored, {OfficialSlicePhase::Failed, diagnostic}));
    session.complete(false, applied, diagnostic);
    const auto failure = session.result();
    session.refresh(restored);
    CHECK(session.result().diagnostic_code == "workspace_changed");
    REQUIRE(session.restore_failure(restored, failure));
    session.refresh(restored);
    CHECK(session.result().diagnostic_code == diagnostic);
    CHECK_FALSE(session.result().can_print);
    CHECK_FALSE(session.completed_for(restored));
    session.refresh(edited);
    CHECK(session.result().diagnostic_code == "workspace_changed");
}

TEST_CASE("native slicing rejects late completions and retains an active run until its callback", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    NativeSliceSession session;
    const WorkspaceRevision original {1, 2, 3, "original"};
    const WorkspaceRevision changed {2, 2, 3, "changed"};
    CHECK_FALSE(session.completed_for(original));
    session.start(original);
    CHECK_FALSE(session.completed_for(original));
    CHECK_FALSE(session.reset());
    session.refresh(changed);
    CHECK(session.pending());
    CHECK(session.result().phase == OfficialSlicePhase::Failed);
    CHECK(session.result().diagnostic_code == "workspace_changed");
    session.complete(true, changed, {});
    CHECK_FALSE(session.pending());
    CHECK_FALSE(session.completed_for(changed));
    CHECK(session.result().phase == OfficialSlicePhase::Failed);
    CHECK_FALSE(session.result().can_print);
    REQUIRE(session.reset());
    session.start(changed);
    session.complete(true, changed, {});
    CHECK(session.result().phase == OfficialSlicePhase::Completed);
    CHECK(session.completed_for(changed));
    CHECK_FALSE(session.completed_for(original));
    session.refresh(original);
    CHECK_FALSE(session.completed_for(changed));
    CHECK(session.result().phase == OfficialSlicePhase::Failed);
    CHECK_FALSE(session.result().can_print);
}

TEST_CASE("replayed native completion does not replace the current successful result", "[SmartSlicing][UiRedesign]")
{
    using namespace Slic3r::AI::SmartSlicing;
    NativeSliceSession session;
    const WorkspaceRevision current {1, 2, 3, "current"};
    session.start(current);
    session.complete(true, current, {});
    REQUIRE(session.completed_for(current));

    session.complete(true, current, {});
    session.complete(false, current, "official_slice_canceled");
    CHECK_FALSE(session.pending());
    CHECK(session.completed_for(current));
    CHECK(session.result().diagnostic_code.empty());
}

TEST_CASE("Returning to AI waits for native slicing to drain after a workspace change", "[SmartSlicing][UiRedesign]")
{
    NativeSliceSession session;
    const Slic3r::AI::SmartSlicing::WorkspaceRevision original {1,2,3,"original"};
    const Slic3r::AI::SmartSlicing::WorkspaceRevision changed {2,2,3,"changed"};
    session.start(original);
    session.refresh(changed);
    REQUIRE(session.result().phase == Slic3r::AI::SmartSlicing::OfficialSlicePhase::Failed);
    // The UI phase can already report failure while the native worker still
    // owns the project. A phase-only guard would allow a premature switch.
    CHECK_FALSE(workbench_mode_switch_allowed(false, session.pending(), false, false));
    session.complete(false, changed, "cancelled");
    CHECK(workbench_mode_switch_allowed(false, session.pending(), false, false));
    CHECK_FALSE(session.result().can_print);
}

TEST_CASE("a pending candidate or dirty edits prevent changing assets and project import", "[PostGenerationWorkbench]")
{
    const bool candidate = GENERATE(false, true);
    const bool dirty = GENERATE(false, true);
    const auto state = derive_post_generation_ui_state(PostGenerationUiState::Mode::Workbench,
        true, true, false, false, false, candidate, false, dirty, true, true);
    CHECK(state.can_switch_version == (!candidate && !dirty));
    CHECK(state.can_import == (!candidate && !dirty));
    CHECK(state.can_accept == candidate);
    CHECK(state.can_discard == candidate);
    CHECK(state.can_undo);
    CHECK(state.can_redo);
}

TEST_CASE("failed or processing models cannot commit or edit a working copy", "[PostGenerationWorkbench]")
{
    const int blocked = GENERATE(0, 1, 2, 3, 4);
    const auto state = derive_post_generation_ui_state(PostGenerationUiState::Mode::Workbench,
        blocked != 4, true, blocked == 0, blocked == 1, blocked == 2, true, blocked == 3, false, true, true, blocked == 4);
    CHECK_FALSE(state.can_edit);
    CHECK_FALSE(state.can_switch_version);
    CHECK_FALSE(state.can_import);
    CHECK_FALSE(state.can_accept);
    CHECK_FALSE(state.can_discard);
    CHECK_FALSE(state.can_undo);
    CHECK_FALSE(state.can_redo);
}

TEST_CASE("an empty or loading preview never exposes model actions", "[PostGenerationWorkbench]")
{
    const bool loading = GENERATE(false, true);
    const auto state = derive_post_generation_ui_state(PostGenerationUiState::Mode::Workbench,
        false, false, loading, false, false, false, false, false, false, false);
    CHECK(state.status == (loading ? PostGenerationUiState::Status::Loading : PostGenerationUiState::Status::Empty));
    CHECK_FALSE(state.can_edit);
    CHECK_FALSE(state.can_import);
    CHECK(state.can_switch_version == !loading);
}

TEST_CASE("a failed history replacement preserves actions for the retained valid model", "[PostGenerationWorkbench]")
{
    const auto retained = derive_post_generation_ui_state(PostGenerationUiState::Mode::Workbench,
        true, true, false, false, false, false, false, false, true, true, true);
    CHECK(retained.status == PostGenerationUiState::Status::Error);
    CHECK(retained.can_edit);
    CHECK(retained.can_switch_version);
    CHECK(retained.can_import);
    CHECK(retained.can_undo);
    CHECK(retained.can_redo);

    const auto recovered = derive_post_generation_ui_state(PostGenerationUiState::Mode::Workbench,
        true, true, false, false, false, false, false, false, true, true, false);
    CHECK(recovered.status == PostGenerationUiState::Status::Ready);
    CHECK(recovered.can_edit);
    CHECK(recovered.can_import);
}

TEST_CASE("post-generation status tones preserve semantic meaning during original comparison",
          "[PostGenerationWorkbench][UiRedesign]")
{
    using Status = PostGenerationUiState::Status;
    CHECK(post_generation_status_tone(Status::Empty) == PostGenerationStatusTone::Neutral);
    CHECK(post_generation_status_tone(Status::Loading) == PostGenerationStatusTone::Accent);
    CHECK(post_generation_status_tone(Status::Processing) == PostGenerationStatusTone::Accent);
    CHECK(post_generation_status_tone(Status::CandidateReady) == PostGenerationStatusTone::Accent);
    CHECK(post_generation_status_tone(Status::Ready) == PostGenerationStatusTone::Success);
    CHECK(post_generation_status_tone(Status::Editing) == PostGenerationStatusTone::Information);
    CHECK(post_generation_status_tone(Status::ComparingBefore) == PostGenerationStatusTone::Information);
    CHECK(post_generation_status_tone(Status::Error) == PostGenerationStatusTone::Error);
    CHECK(post_generation_status_tone(Status::Ready, true) == PostGenerationStatusTone::Information);
    CHECK(post_generation_status_tone(Status::Loading, true) == PostGenerationStatusTone::Accent);
    CHECK(post_generation_status_tone(Status::Error, true) == PostGenerationStatusTone::Error);
}

TEST_CASE("original comparison requires an imported material appearance",
          "[PostGenerationWorkbench][UiRedesign][TextureImport]")
{
    Slic3r::AI::ModelArtifactTextureSurface surface;
    CHECK_FALSE(preview_has_source_appearance(false, false, surface));
    CHECK(preview_has_source_appearance(true, false, surface));
    CHECK(preview_has_source_appearance(false, true, surface));
    surface.faces.emplace_back();
    CHECK(preview_has_source_appearance(false, false, surface));
}


static Slic3r::PresetBundle printer_filament_fixture(size_t nozzles, size_t slots)
{
    using namespace Slic3r;
    PresetBundle bundle;
    auto material = bundle.filaments.default_preset().config;
    material.set_key_value("filament_type", new ConfigOptionStrings({"PLA"}));
    material.set_key_value("nozzle_temperature", new ConfigOptionInts({210}));
    material.set_key_value("nozzle_temperature_range_low", new ConfigOptionInts({190}));
    material.set_key_value("nozzle_temperature_range_high", new ConfigOptionInts({230}));
    bundle.filaments.load_preset("", "Loaded PLA", material, false);
    bundle.printers.get_edited_preset().config.option<ConfigOptionFloats>("nozzle_diameter",true)->values.assign(nozzles,.4);
    bundle.printers.get_edited_preset().config.option<ConfigOptionBool>("single_extruder_multi_material",true)->value=false;
    bundle.set_num_filaments(unsigned(slots),"#123456");
    bundle.filament_presets.assign(slots,"Loaded PLA");
    bundle.project_config.option<ConfigOptionStrings>("filament_colour")->values.assign(slots,"#123456");
    bundle.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values.assign(slots,"#123456");
    return bundle;
}

static Slic3r::PresetBundle honor_suite_with_old_recipes(size_t physical_count)
{
    using namespace Slic3r;
    auto bundle = printer_filament_fixture(6, physical_count + 2);
    for (size_t slot = physical_count; slot < physical_count + 2; ++slot) {
        bundle.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[slot] = true;
        bundle.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[slot] =
            slot == physical_count ? "2,1" : "1,3";
        bundle.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[slot] = "0.8,0.2";
    }
    return bundle;
}

TEST_CASE("printer filament readiness validates loaded spools and permits idle nozzles", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const size_t nozzles=GENERATE(1u,4u,6u);
    auto bundle=printer_filament_fixture(nozzles,nozzles);
    auto state=PrinterFilamentConfig::capture(bundle);
    REQUIRE(state.ready); CHECK(state.nozzles==nozzles); CHECK(state.physical_count==nozzles);
    for(const auto& slot:state.slots) CHECK(slot.removable == (nozzles > 1));
    auto draft=bundle;
    draft.project_config.option<ConfigOptionStrings>("filament_colour")->values.back().clear();
    CHECK_FALSE(PrinterFilamentConfig::capture(draft).ready);
    CHECK(bundle.project_config!=draft.project_config);
    CHECK(PrinterFilamentConfig::capture(bundle).ready);
    draft.project_config.option<ConfigOptionBools>("filament_is_mixed")->values.back()=true;
    state=PrinterFilamentConfig::capture(draft);
    CHECK(state.physical_count==nozzles-1); CHECK(state.slots.size()==nozzles-1); CHECK(state.ready == (nozzles > 1));
}

TEST_CASE("multiple nozzle spools can be removed safely while at least one remains", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const size_t nozzles = GENERATE(4u, 6u);
    auto bundle = printer_filament_fixture(nozzles, nozzles + 1);
    bundle.printers.get_edited_preset().config.option<ConfigOptionBool>("single_extruder_multi_material")->value = true;
    REQUIRE(bundle.can_remove_physical_filament(0));
    const auto state = PrinterFilamentConfig::capture(bundle);
    for (size_t i = 0; i < nozzles; ++i) CHECK(state.slots[i].removable);
    CHECK(state.slots.back().removable);
    std::string error;
    auto original = bundle;
    CHECK(PrinterFilamentConfig::remove(original, 0, nozzles, error));
    REQUIRE(PrinterFilamentConfig::remove(bundle, nozzles, 0, error));
    CHECK(bundle.num_physical_filaments() == nozzles);
}

TEST_CASE("physical filament lists retain equal colors and more than six slot identities", "[PrinterFilaments][PostGenerationWorkbench]")
{
    auto bundle=printer_filament_fixture(1,9);
    auto state=PrinterFilamentConfig::capture(bundle);
    REQUIRE(state.ready); REQUIRE(state.slots.size()==9);
    for(size_t i=0;i<state.slots.size();++i){CHECK(state.slots[i].slot==i);CHECK(state.slots[i].color=="#123456");}
    const auto identity=state.identity;
    bundle.printers.get_edited_preset().config.option<Slic3r::ConfigOptionFloats>("nozzle_diameter")->values={.6};
    CHECK(PrinterFilamentConfig::capture(bundle).identity!=identity);
    bundle.filaments.find_preset("Loaded PLA",false)->is_compatible=false;
    CHECK_FALSE(PrinterFilamentConfig::capture(bundle).ready);
}

TEST_CASE("printer trial keeps slot bindings through color and preset edits", "[PrinterFilaments][PrinterFilamentPreview][PostGenerationWorkbench]")
{
    using Color = PreviewPalette::Color;
    auto bundle = printer_filament_fixture(1, 2);
    const auto initial = PrinterFilamentConfig::capture(bundle);
    REQUIRE(initial.ready);

    Slic3r::AI::ColorTrialPersistence::State trial;
    trial.colors = {{1, 0, 0}, {0, 0, 1}};
    trial.mapping_colors = trial.colors;
    trial.count = 2;
    trial.source = 2;
    const Color original {.0705882f, .203922f, .337255f};
    REQUIRE(PrinterFilamentPreview::apply_bound(trial, {0, 1}, {original, original}, initial.identity));

    bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour")->values[0] = "#00FFFF";
    const auto recolored = PrinterFilamentConfig::capture(bundle);
    CHECK(recolored.layout == initial.layout);
    CHECK(recolored.identity != initial.identity);
    CHECK(recolored.signature != initial.signature);
    const Color cyan {0, 1, 1};
    REQUIRE(Slic3r::AI::ColorTrialPersistence::synchronize_project_targets(
        trial, {0, 1}, {cyan, original}, recolored.identity));
    CHECK(trial.project_color_slots == std::vector<size_t>{0, 1});
    CHECK(trial.colors[0] == cyan);

    auto alternate = bundle.filaments.find_preset("Loaded PLA", false)->config;
    alternate.option<Slic3r::ConfigOptionInts>("nozzle_temperature")->values = {215};
    bundle.filaments.load_preset("", "Loaded PLA Alternate", alternate, false);
    bundle.filament_presets[1] = "Loaded PLA Alternate";
    const auto preset_changed = PrinterFilamentConfig::capture(bundle);
    REQUIRE(preset_changed.ready);
    CHECK(preset_changed.layout == recolored.layout);
    CHECK(preset_changed.identity != recolored.identity);
    REQUIRE(Slic3r::AI::ColorTrialPersistence::synchronize_project_targets(
        trial, {0, 1}, {cyan, original}, preset_changed.identity));
    CHECK(trial.project_color_slots == std::vector<size_t>{0, 1});

    bundle.set_num_filaments(3, "#ABCDEF");
    bundle.filament_presets[2] = "Loaded PLA";
    const auto expanded = PrinterFilamentConfig::capture(bundle);
    REQUIRE(expanded.ready);
    CHECK(expanded.layout != preset_changed.layout);
    const Color appended {.670588f, .803922f, .937255f};
    REQUIRE(Slic3r::AI::ColorTrialPersistence::synchronize_project_targets(
        trial, {0, 1, 2}, {cyan, original, appended}, expanded.identity));
    CHECK(trial.project_color_slots == std::vector<size_t>{0, 1});

    bundle.update_num_filaments(1);
    const auto reduced = PrinterFilamentConfig::capture(bundle);
    CHECK_FALSE(Slic3r::AI::ColorTrialPersistence::synchronize_project_targets(
        trial, {0}, {cyan}, reduced.identity));
}

TEST_CASE("draft filament additions preserve live configuration and cannot exceed fixed nozzle capacity", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const size_t nozzles=GENERATE(1u,4u,6u);
    auto live=printer_filament_fixture(nozzles,nozzles);
    const auto before=live.project_config; const auto names=live.filament_presets;
    auto draft=live; const auto inserted=PrinterFilamentConfig::add(draft);
    CHECK(inserted==nozzles); CHECK(draft.filament_presets.size()==nozzles+1);
    CHECK_FALSE(PrinterFilamentConfig::capture(draft).ready);
    draft.filament_presets[inserted]="Loaded PLA";
    draft.project_config.option<ConfigOptionStrings>("filament_colour")->values[inserted]="#123456";
    CHECK(PrinterFilamentConfig::capture(draft).ready == (nozzles == 1));
    std::string error;
    auto alternative = draft;
    CHECK(PrinterFilamentConfig::remove(alternative,0,inserted,error));
    REQUIRE(PrinterFilamentConfig::remove(draft,inserted,0,error));
    CHECK(draft.filament_presets==names);
    CHECK(live.project_config==before); CHECK(live.filament_presets==names);
}

TEST_CASE("filament deletion substitutes mixed references or rejects duplicate components without live writes", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live=printer_filament_fixture(1,4);
    live.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[3]=true;
    live.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[3]="1,3";
    live.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[3]="0.5,0.5";
    const auto before=live.project_config; std::string error;
    auto draft=live; REQUIRE(PrinterFilamentConfig::remove(draft,2,1,error));
    CHECK(draft.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[2]=="1,2");
    draft=live; CHECK_FALSE(PrinterFilamentConfig::remove(draft,2,0,error)); CHECK_FALSE(error.empty());
    CHECK(live.project_config==before);
    draft=live; const auto inserted=PrinterFilamentConfig::add(draft);
    CHECK(inserted==3); CHECK(draft.is_mixed_filament(4));
    CHECK(draft.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[4]=="1,3");
}

TEST_CASE("mixed filament recipes can be removed from the suffix with a native slot remap", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(4, 4);
    live.set_num_filaments(5, "#8A6A5A");
    live.filament_presets[4] = live.filament_presets[0];
    live.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[4] = true;
    live.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[4] = "1,2";
    live.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[4] = "0.5,0.5";
    const auto before = live;
    auto staged = live;
    std::string error;
    REQUIRE(PrinterFilamentConfig::remove_mixed(staged, 4, 0, error));
    CHECK(staged.filament_presets.size() == 4);
    CHECK(PrinterFilamentConfig::capture(staged).mixed.empty());
    CHECK(live.filament_presets.size() == before.filament_presets.size());
    CHECK(live.project_config == before.project_config);
    staged = live;
    CHECK_FALSE(PrinterFilamentConfig::remove_mixed(staged, 3, 0, error));
    CHECK(staged.filament_presets.size() == live.filament_presets.size());
}

TEST_CASE("explicit compatible replacement can delete an extra spool of a different material", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(4,5);
    auto petg = live.filaments.find_preset("Loaded PLA", false)->config;
    petg.option<ConfigOptionStrings>("filament_type")->values = {"PETG"};
    live.filaments.load_preset("", "Loaded PETG", petg, false);
    live.filament_presets.back() = "Loaded PETG";
    const auto before = live.project_config;
    const auto names = live.filament_presets;
    auto staged = live;
    std::string error;
    REQUIRE(PrinterFilamentConfig::remove(staged,4,0,error));
    CHECK(staged.num_physical_filaments() == 4);
    CHECK(staged.filament_presets.front() == "Loaded PLA");
    CHECK(live.project_config == before);
    CHECK(live.filament_presets == names);
    staged = live;
    staged.filaments.find_preset("Loaded PLA", false)->is_compatible = false;
    CHECK_FALSE(PrinterFilamentConfig::remove(staged,4,0,error));
    CHECK(staged.filament_presets == names);
}

TEST_CASE("printer matching preserves source groups and semantic bindings and can use slots beyond six", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using Color=PreviewPalette::Color;
    Slic3r::AI::ColorTrialPersistence::State state;
    const Color red{1,0,0}, blue{0,0,1};
    state.colors={red,blue};state.mapping_colors={Color{.8f,.1f,.1f},Color{.1f,.1f,.8f}};state.count=2;
    state.semantic_palette=state.colors;state.semantic_mapping_palette=state.mapping_colors;
    state.semantic_region_slots={0,1,0,1};state.source=2;
    const auto before=state;
    const std::vector<Color> actual={Color{.1f,.1f,.1f},red,red,Color{.3f,.3f,.3f},Color{.4f,.4f,.4f},Color{.5f,.5f,.5f},blue};
    const std::vector<size_t> slots={0,1,2,3,4,5,8};
    REQUIRE(PrinterFilamentPreview::apply(state,slots,actual,"printer-A"));
    CHECK(state.mapping_colors==before.mapping_colors);CHECK(state.semantic_mapping_palette==before.semantic_mapping_palette);
    CHECK(state.semantic_region_slots==before.semantic_region_slots);CHECK(state.project_color_slots==std::vector<size_t>{1,8});
    CHECK_FALSE(Slic3r::AI::ColorTrialPersistence::synchronize_project_targets(state,slots,actual,"printer-B"));
    state.project_color_slots[0]=2;state.project_semantic_slots[0]=2;
    REQUIRE(PrinterFilamentPreview::apply(state,slots,actual,"printer-A"));CHECK(state.project_color_slots[0]==2);
    BeautyWorkbenchTransactionController history;
    const auto after=state; history.record({BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor,"Apply printer filaments",
        [&]{state=before;},[&]{state=after;}});
    REQUIRE(history.undo());CHECK(state.mapping_colors==before.mapping_colors);CHECK(state.source==2);
    REQUIRE(history.redo());CHECK(state.project_color_slots==after.project_color_slots);
    const std::string geometry(64,'a');
    Slic3r::AI::ColorTrialPersistence::State restored;std::string error;
    REQUIRE(Slic3r::AI::ColorTrialPersistence::decode(Slic3r::AI::ColorTrialPersistence::encode(state,12,geometry),12,geometry,restored,error));
    CHECK(restored.project_color_slots==state.project_color_slots);CHECK(restored.mapping_colors==state.mapping_colors);
}

TEST_CASE("Exact printer coverage normalizes RGB8 and preserves duplicate slot identity",
          "[PrinterFilamentPreview][PrinterFilamentImport][PostGenerationWorkbench]")
{
    using Color = PreviewPalette::Color;
    const auto red_key = PrinterFilamentPreview::rgb8("#aA0011");
    const auto blue_key = PrinterFilamentPreview::rgb8("#0000fF");
    REQUIRE(red_key);
    REQUIRE(blue_key);
    CHECK(PrinterFilamentPreview::rgb8_hex(*red_key) == "#AA0011");
    CHECK(PrinterFilamentPreview::rgb8(PrinterFilamentPreview::rgb8_color(*red_key)) == *red_key);

    const Color red = PrinterFilamentPreview::rgb8_color(*red_key);
    const Color blue = PrinterFilamentPreview::rgb8_color(*blue_key);
    const Color missing = PrinterFilamentPreview::rgb8_color(0x010203);
    const std::vector<PrinterFilamentPreview::NativeColorSlot> candidates {
        {2, red, false}, {7, red, false}, {11, blue, true}
    };
    const auto covered = PrinterFilamentPreview::bind_exact_colors(
        {red, blue}, candidates, {std::optional<size_t>{7}, {}});
    REQUIRE(covered.complete(2));
    CHECK(covered.slots == std::vector<size_t>{7, 11});

    const auto binding = PrinterFilamentPreview::bind_exact_colors(
        {red, red, blue, missing, missing}, candidates,
        {std::optional<size_t>{7}, std::optional<size_t>{99}, std::optional<size_t>{11}, {}, {}});

    CHECK_FALSE(binding.complete(5));
    REQUIRE(binding.slots.size() == 5);
    CHECK(binding.slots[0] == 7);
    CHECK(binding.slots[1] == 2);
    CHECK(binding.slots[2] == 11);
    CHECK(binding.slots[3] == size_t(-1));
    CHECK(binding.slots[4] == size_t(-1));
    CHECK(binding.missing_colors == std::vector<std::string>{"#010203"});
}

TEST_CASE("Beauty color gate covers every face and subface without merging duplicate RGB slots",
          "[BeautyWorkbench][BeautyColorGate][PostGenerationWorkbench]")
{
    BeautyColorGateRequest request;
    request.source_sha256 = std::string(64, 'a');
    request.geometry_id = std::string(64, 'b');
    request.material_fingerprint = std::string(64, 'c');
    request.process_fingerprint = std::string(64, 'd');
    request.configuration_signature = "printer-configuration";
    request.palette = {{2, "#AA0011", "PLA", true}, {7, "#AA0011", "PLA", true},
                       {9, "#0000FF", "PLA", true}};
    const auto red = PrinterFilamentPreview::rgb8_color(*PrinterFilamentPreview::rgb8("#AA0011"));
    const auto blue = PrinterFilamentPreview::rgb8_color(*PrinterFilamentPreview::rgb8("#0000FF"));
    request.faces = {{red, 7}, {blue, 9}};
    request.subfaces = {{{red, 2}, 1, 1, 0}};

    const auto result = match_beauty_workbench_colors(request);
    REQUIRE(result.compatible());
    CHECK(result.matched->face_slots == std::vector<size_t>{7, 9});
    REQUIRE(result.matched->subface_slots.size() == 1);
    CHECK(result.matched->subface_slots.front().slot == 2);
    CHECK(Slic3r::AI::matched_model_default_slot(result.matched->face_slots) == 7);
    CHECK(matched_model_default_color(*result.matched) == red);

    const auto remapped = [&] {
        auto different = request;
        different.faces[0] = {blue, 9};
        return match_beauty_workbench_colors(different);
    }();
    REQUIRE(remapped.compatible());
    CHECK(Slic3r::AI::matched_model_default_slot(remapped.matched->face_slots) == 9);
    CHECK(matched_model_default_color(*remapped.matched) == blue);

    request.faces.front().preferred_slot.reset();
    const auto ambiguous = match_beauty_workbench_colors(request);
    CHECK_FALSE(ambiguous.compatible());
    CHECK(ambiguous.missing_colors.empty());
    CHECK(ambiguous.ambiguous_colors == std::vector<std::string>{"#AA0011"});
    CHECK_FALSE(ambiguous.error.empty());
    request.faces.front().preferred_slot = 7;

    request.subfaces.push_back({{PrinterFilamentPreview::rgb8_color(0x010203), {}}, 0, 1, 1});
    const auto incomplete = match_beauty_workbench_colors(request);
    CHECK_FALSE(incomplete.compatible());
    CHECK(incomplete.error.empty());
    CHECK(incomplete.missing_colors == std::vector<std::string>{"#010203"});
}

TEST_CASE("Beauty color gate rejects unavailable and stale inputs without publishing a partial match",
          "[BeautyWorkbench][BeautyColorGate][PostGenerationWorkbench]")
{
    BeautyColorGateRequest request;
    request.source_sha256 = std::string(64, 'a');
    request.geometry_id = std::string(64, 'b');
    request.material_fingerprint = std::string(64, 'c');
    request.process_fingerprint = std::string(64, 'd');
    request.configuration_signature = "printer-A";
    request.palette = {{2, "#AA0011", "PLA", false}};
    request.faces = {{PrinterFilamentPreview::rgb8_color(0xAA0011), {}}};

    const auto no_compatible_slot = match_beauty_workbench_colors(request, nullptr, true);
    CHECK_FALSE(no_compatible_slot.compatible());
    CHECK_FALSE(no_compatible_slot.can_show_import_comparison());
    CHECK(no_compatible_slot.error == "当前没有可用于模型配色的兼容耗材槽。");
    CHECK_FALSE(no_compatible_slot.matched.has_value());

    request.unavailable_reason = "当前没有可用的打印机耗材配置。";
    const auto unavailable = match_beauty_workbench_colors(request, nullptr, true);
    CHECK_FALSE(unavailable.compatible());
    CHECK(unavailable.error == request.unavailable_reason);
    CHECK_FALSE(unavailable.matched.has_value());
    CHECK_FALSE(unavailable.can_show_import_comparison());

    request.unavailable_reason.clear();
    request.palette.front().compatible = true;
    std::atomic<bool> canceled {true};
    const auto stopped = match_beauty_workbench_colors(request, &canceled, true);
    CHECK(stopped.canceled);
    CHECK_FALSE(stopped.compatible());
    CHECK_FALSE(stopped.matched.has_value());
    CHECK_FALSE(stopped.can_show_import_comparison());
}

TEST_CASE("Import color comparison reports exact slots and keeps distinct swatches with one name",
          "[PostGenerationWorkbench][BeautyColorGate][WorkbenchImportColorComparison]")
{
    BeautyColorGateRequest request;
    request.source_sha256 = std::string(64, 'a');
    request.geometry_id = std::string(64, 'b');
    request.material_fingerprint = std::string(64, 'c');
    request.process_fingerprint = std::string(64, 'd');
    request.palette = {{3, "#D52833", "PLA", true}, {0, "#D52833", "PLA", true},
                       {8, "#F2DE3D", "PLA", true}, {6, "#777777", "PLA", false}};
    request.mixed_recipes = {{"#219990", {{0, .5}, {8, .5}}, 9}};
    const auto rgb = PrinterFilamentPreview::rgb8_color;
    request.faces = {{rgb(0xD62934), {}}, {rgb(0xD52833), 3}};
    request.subfaces = {{{rgb(0xD62934), {}}, 0, 2, 0},
                        {{rgb(0xD82A36), {}}, 0, 2, 1},
                        {{rgb(0x219990), 9}, 0, 2, 2}};

    const auto result = match_beauty_workbench_colors(request, nullptr, true);
    REQUIRE(result.can_show_import_comparison());
    const auto& comparison = result.import_comparison;
    REQUIRE(comparison.missing == std::vector<uint32_t>{0xD62934, 0xD82A36});
    CHECK(std::string(workbench_import_color_name(comparison.missing[0])) == u8"红色");
    CHECK(std::string(workbench_import_color_name(comparison.missing[1])) == u8"红色");
    REQUIRE(comparison.matched.size() == 2);
    CHECK(comparison.matched[0].slot == 3);
    CHECK_FALSE(comparison.matched[0].mixed);
    CHECK(comparison.matched[1].slot == 9);
    CHECK(comparison.matched[1].mixed);
    CHECK(PrinterFilamentPreview::rgb8(comparison.matched[1].color) == 0x219990);
    REQUIRE(comparison.unused.size() == 2);
    CHECK(comparison.unused[0].slot == 0);
    CHECK(comparison.unused[1].slot == 8);

    const auto match_only = match_beauty_workbench_colors(request);
    CHECK(match_only.missing_colors == result.missing_colors);
    CHECK_FALSE(match_only.can_show_import_comparison());
    request.faces[1].preferred_slot.reset();
    const auto ambiguous = match_beauty_workbench_colors(request, nullptr, true);
    REQUIRE(ambiguous.can_show_import_comparison());
    CHECK(ambiguous.ambiguous_colors == std::vector<std::string>{"#D52833"});
    CHECK(ambiguous.import_comparison.ambiguous == std::vector<uint32_t>{0xD52833});
    REQUIRE(ambiguous.import_comparison.unused.size() == 3);
    CHECK(ambiguous.import_comparison.unused[0].slot == 0);
    CHECK(ambiguous.import_comparison.unused[1].slot == 3);
}

TEST_CASE("Import comparison with superseded results stays hidden",
          "[PostGenerationWorkbench][BeautyColorGate][WorkbenchImportColorComparison]")
{
    BeautyColorGateResult result;
    result.import_comparison.missing = {0x282A29, 0xBA9D9F};
    REQUIRE(result.can_show_import_comparison());
    result.error = "模型或耗材已变化";
    CHECK_FALSE(result.can_show_import_comparison());
    result.error.clear();
    result.canceled = true;
    CHECK_FALSE(result.can_show_import_comparison());
    CHECK(std::string(workbench_import_color_name(0x282A29)) == u8"深灰色");
    CHECK(std::string(workbench_import_color_name(0xBA9D9F)) == u8"灰粉色");
}

TEST_CASE("Beauty color gate cache identity changes with model colors and filament configuration",
          "[BeautyWorkbench][BeautyColorGate][PostGenerationWorkbench]")
{
    BeautyColorGateRequest request;
    request.source_sha256 = std::string(64, 'a');
    request.geometry_id = std::string(64, 'b');
    request.material_fingerprint = std::string(64, 'c');
    request.process_fingerprint = std::string(64, 'd');
    request.configuration_signature = "printer-A";
    request.faces = {{PrinterFilamentPreview::rgb8_color(0xAA0011), 2}};
    request.subfaces = {{{PrinterFilamentPreview::rgb8_color(0x0000FF), 9}, 0, 1, 1}};
    const std::string original = request.cache_key();

    auto changed = request;
    changed.source_sha256 = std::string(64, 'e');
    CHECK(changed.cache_key() != original);
    changed = request;
    changed.geometry_id = std::string(64, 'f');
    CHECK(changed.cache_key() != original);
    changed = request;
    changed.faces.front().color = PrinterFilamentPreview::rgb8_color(0xAA0012);
    CHECK(changed.cache_key() != original);
    changed = request;
    changed.subfaces.front().preferred_slot = 7;
    CHECK(changed.cache_key() != original);
    changed = request;
    changed.configuration_signature = "printer-B";
    CHECK(changed.cache_key() != original);
}

TEST_CASE("Beauty sampling retains distinct slot identities on nested surface leaves", "[BeautyColorGate]")
{
    Slic3r::AI::ModelMatchedColors matched;
    matched.face_slots = {1, 4};
    matched.subface_slots = {{0, 1, 2, 4}, {0, 2, 9, 6}, {1, 1, 0, 6}};

    CHECK(beauty_surface_slot(matched, 0) == 1);
    CHECK(beauty_surface_slot(matched, 0, 2, 9) == 6);
    CHECK(beauty_surface_slot(matched, 0, 2, 8) == 4);
    CHECK(beauty_surface_slot(matched, 0, 2, 0) == 1);
    CHECK(beauty_surface_slot(matched, 1, 1, 0) == 6);
    CHECK_FALSE(beauty_surface_slot(matched, 2));
    CHECK_FALSE(beauty_surface_slot(matched, 0, 1, 4));
    auto restored = matched;
    CHECK(same_beauty_surface_slots(matched, restored));
    restored.subface_slots[1].slot = 4;
    CHECK_FALSE(same_beauty_surface_slots(matched, restored));
}

TEST_CASE("Beauty paint slot changes update roots and leaves atomically",
          "[BeautyWorkbench][BeautyColorGate][PostGenerationWorkbench]")
{
    Slic3r::AI::ModelMatchedColors matched;
    matched.source_sha256 = std::string(64, 'a');
    matched.geometry_id = std::string(64, 'b');
    matched.material_fingerprint = std::string(64, 'c');
    matched.process_fingerprint = std::string(64, 'd');
    matched.palette = {{2, "#AA0011", "PLA", true}, {7, "#AA0011", "PLA", true},
                       {9, "#0000FF", "PLA", true}};
    matched.face_slots = {2, 2, 9};
    matched.subface_slots = {{1, 1, 0, 2}};
    REQUIRE(matched.valid());
    const auto baseline = matched;

    BeautyPaintSlotChanges changes;
    changes.faces = {0};
    changes.subfaces = {{1, 1, 0, 0}, {2, 2, 3, 0}};
    REQUIRE(apply_beauty_paint_slot(matched, changes, 7));
    CHECK(matched.face_slots == std::vector<size_t>{7, 2, 9});
    REQUIRE(matched.subface_slots.size() == 2);
    CHECK(matched.subface_slots[0].face_id == 1);
    CHECK(matched.subface_slots[0].depth == 1);
    CHECK(matched.subface_slots[0].path == 0);
    CHECK(matched.subface_slots[0].slot == 7);
    CHECK(matched.subface_slots[1].face_id == 2);
    CHECK(matched.subface_slots[1].depth == 2);
    CHECK(matched.subface_slots[1].path == 3);
    CHECK(matched.subface_slots[1].slot == 7);

    const auto painted = matched;
    CHECK_FALSE(apply_beauty_paint_slot(matched, BeautyPaintSlotChanges{{99}, {}}, 2));
    CHECK(Slic3r::AI::encode_model_matched_colors(matched) ==
          Slic3r::AI::encode_model_matched_colors(painted));
    CHECK_FALSE(apply_beauty_paint_slot(matched, changes, 42));
    CHECK(Slic3r::AI::encode_model_matched_colors(matched) ==
          Slic3r::AI::encode_model_matched_colors(painted));

    REQUIRE(restore_beauty_paint_slots(matched, baseline, changes));
    CHECK(Slic3r::AI::encode_model_matched_colors(matched) ==
          Slic3r::AI::encode_model_matched_colors(baseline));
}

TEST_CASE("Beauty sidebar freezes edits on a stale filament match while preserving escape actions",
          "[BeautyWorkbench][BeautySidebar][PostGenerationWorkbench]")
{
    BeautyWorkbenchSidebarInput input;
    input.model_editable = true;
    input.color_gate = BeautyColorGateState::Compatible;
    input.can_undo = input.can_redo = input.dirty = true;
    auto state = derive_beauty_workbench_sidebar_state(input);
    CHECK(state.can_start_edit);
    CHECK(state.can_save);
    CHECK(state.can_undo);
    CHECK(state.can_redo);
    CHECK(state.show_recolor);
    CHECK(state.show_region_shortcuts);
    CHECK_FALSE(state.show_more_repairs);
    CHECK_FALSE(state.show_repair_actions);

    input.more_tools = true;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK(state.show_more_repairs);
    CHECK_FALSE(state.show_repair_actions);
    input.more_repairs = true;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK(state.show_repair_actions);

    input.task = BeautyWorkbenchTask::Soften;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK(state.show_soften);
    CHECK_FALSE(state.show_region_shortcuts);
    input.task = BeautyWorkbenchTask::Recolor;

    input.candidate_ready = true;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK_FALSE(state.can_start_edit);
    CHECK(state.can_accept_candidate);
    CHECK(state.can_compare);
    input.candidate_ready = false;

    input.color_gate = BeautyColorGateState::Checking;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK_FALSE(state.can_start_edit);
    CHECK_FALSE(state.can_save);
    CHECK_FALSE(state.can_leave);
    CHECK_FALSE(state.can_undo);
    CHECK_FALSE(state.can_redo);
    CHECK(state.show_progress);

    input.color_gate = BeautyColorGateState::Blocked;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK_FALSE(state.can_start_edit);
    CHECK_FALSE(state.can_save);
    CHECK(state.can_leave);
    CHECK(state.can_undo);
    CHECK_FALSE(state.can_redo);

    input.processing = true;
    state = derive_beauty_workbench_sidebar_state(input);
    CHECK_FALSE(state.can_leave);
    CHECK_FALSE(state.can_undo);
    CHECK(state.show_progress);
}

TEST_CASE("Beauty local operations exclude protected faces without falling back to the whole model",
          "[BeautyWorkbench][BeautySidebar][PostGenerationWorkbench]")
{
    CHECK(beauty_unprotected_selected_faces({0, 1, 3, 4}, {0, 1, 0, 1}) ==
          std::vector<size_t>{0, 4});
    CHECK(beauty_unprotected_selected_faces({1, 3}, {0, 1, 0, 1}).empty());
    CHECK(derive_beauty_workbench_leave_state(false, false) == BeautyWorkbenchLeaveState::Ready);
    CHECK(derive_beauty_workbench_leave_state(false, true) == BeautyWorkbenchLeaveState::ConfirmChanges);
    CHECK(derive_beauty_workbench_leave_state(true, false) == BeautyWorkbenchLeaveState::Processing);

    CHECK_FALSE(beauty_workbench_has_unsaved_changes(false, false, false, false));
    CHECK(beauty_workbench_has_unsaved_changes(false, false, false, true));
    CHECK(beauty_workbench_compare_available(true, false, BeautyColorGateState::Compatible,
                                             false, true));
    CHECK_FALSE(beauty_workbench_compare_available(true, true, BeautyColorGateState::Compatible,
                                                   false, true));
    CHECK_FALSE(beauty_workbench_compare_available(true, false, BeautyColorGateState::Blocked,
                                                   false, true));
}

TEST_CASE("Beauty smoothing keeps a filament match only while face correspondence is stable",
          "[BeautyWorkbench][BeautyColorGate][PostGenerationWorkbench]")
{
    CHECK_FALSE(beauty_candidate_requires_filament_rematch(false, 10, 10, 0, 0));
    CHECK_FALSE(beauty_candidate_requires_filament_rematch(true, 10, 10, 0, 0));
    CHECK(beauty_candidate_requires_filament_rematch(true, 10, 9, 0, 0));
    CHECK(beauty_candidate_requires_filament_rematch(true, 10, 10, 1, 0));
    CHECK(beauty_candidate_requires_filament_rematch(true, 10, 10, 0, 1));
}

TEST_CASE("Printer filament application bakes portrait color-block models",
          "[BeautyWorkbench][BeautyColorGate][PostGenerationWorkbench]")
{
    CHECK(beauty_preserve_color_block_artifact(true, false));
    CHECK_FALSE(beauty_preserve_color_block_artifact(true, true));
    CHECK_FALSE(beauty_preserve_color_block_artifact(false, false));
    CHECK_FALSE(beauty_preserve_color_block_artifact(false, true));
}

TEST_CASE("Printer color basis retains every native logical slot without inventing model regions",
          "[PrinterFilamentPreview][ModelPreviewPalette][PostGenerationWorkbench]")
{
    using Color = PreviewPalette::Color;
    for (const size_t count : {size_t(1), size_t(4), size_t(9), size_t(32)}) {
        INFO("native slot count = " << count);
        PreviewPalette::AutomaticColorBasis basis;
        basis.geometry_id = "geometry";
        basis.source_color_signature = "source";
        basis.requested_count = count;
        basis.source_palette = count == 1
            ? std::vector<Color>{{1.f, 0.f, 0.f}}
            : std::vector<Color>{{1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}};
        basis.source_area.assign(basis.source_palette.size(), 1.0);
        basis.basis_signature = PreviewPalette::automatic_basis_signature(basis);
        REQUIRE(basis.valid());

        std::vector<Color> native_colors;
        std::vector<size_t> native_slots;
        native_colors.reserve(count);
        native_slots.reserve(count);
        for (size_t index = 0; index < count; ++index) {
            const float value = count == 1 ? 0.f : float(index) / float(count - 1);
            native_colors.push_back({value, 1.f - value, float((index * 37) % count) / float(count)});
            native_slots.push_back(index);
        }

        Slic3r::AI::ColorTrialPersistence::State state;
        state.colors = basis.source_palette;
        state.mapping_colors = basis.source_palette;
        state.count = int(basis.source_palette.size());
        state.source = 2;
        REQUIRE(PrinterFilamentPreview::apply_automatic_basis(
            state, basis, native_slots, native_colors, "printer-layout"));
        CHECK(state.source == 1);
        CHECK(state.enabled);
        CHECK(state.count == int(count));
        CHECK(state.project_count == int(count));
        CHECK(state.colors.size() == basis.source_palette.size());
        CHECK(state.mapping_colors == basis.source_palette);
        CHECK(state.project_color_slots.size() == basis.source_palette.size());
        CHECK(state.semantic_palette == state.colors);
        CHECK(state.semantic_mapping_palette == state.mapping_colors);
        CHECK(state.project_semantic_slots == state.project_color_slots);
        CHECK(state.color_card_target_palette.size() == count);
        CHECK(state.color_card_target_slot_ids == native_slots);
        CHECK(Slic3r::AI::ColorTrialPersistence::detail::valid_state(state));

        auto changed_colors = native_colors;
        changed_colors.front() = {0.25f, 0.5f, 0.75f};
        REQUIRE(Slic3r::AI::ColorTrialPersistence::synchronize_project_targets(
            state, native_slots, changed_colors, "printer-layout"));
        CHECK(state.enabled);
        CHECK(state.color_card_target_palette.front() == changed_colors.front());
        CHECK(Slic3r::AI::ColorTrialPersistence::detail::valid_state(state));
    }
}

TEST_CASE("Printer mappings bind implicit semantic colors to the same native slots",
          "[PrinterFilamentPreview][PrinterFilamentImport][PostGenerationWorkbench]")
{
    using Color = PreviewPalette::Color;
    const std::vector<Color> source {{0.9f, 0.1f, 0.1f}, {0.1f, 0.1f, 0.9f}};
    const std::vector<Color> targets {{0.8f, 0.2f, 0.2f}, {0.2f, 0.2f, 0.8f}};
    const std::vector<size_t> slots {3, 7};

    for (const bool explicit_binding : {false, true}) {
        INFO("explicit binding = " << explicit_binding);
        Slic3r::AI::ColorTrialPersistence::State state;
        state.colors = source;
        state.mapping_colors = source;
        state.count = 2;
        state.source = 2;
        const bool applied = explicit_binding
            ? PrinterFilamentPreview::apply_bound(state, slots, targets, "printer-layout")
            : PrinterFilamentPreview::apply(state, slots, targets, "printer-layout");
        REQUIRE(applied);
        CHECK(state.semantic_palette == state.colors);
        CHECK(state.semantic_mapping_palette == state.mapping_colors);
        CHECK(state.project_semantic_slots == state.project_color_slots);
        CHECK(Slic3r::AI::ColorTrialPersistence::detail::valid_state(state));
    }
}

TEST_CASE("Legacy printer previews repair missing implicit semantic slot bindings",
          "[PrinterFilamentPreview][ModelPreviewState][PostGenerationWorkbench]")
{
    Slic3r::AI::ColorTrialPersistence::State state;
    state.source = 1;
    state.enabled = true;
    state.count = 2;
    state.colors = {{0.8f, 0.1f, 0.1f}, {0.1f, 0.1f, 0.8f}};
    state.mapping_colors = {{0.7f, 0.2f, 0.2f}, {0.2f, 0.2f, 0.7f}};
    state.semantic_palette = state.colors;
    state.semantic_mapping_palette = state.mapping_colors;
    state.project_slot_identity = "printer-layout";
    state.project_color_slots = {2, 6};
    REQUIRE_FALSE(Slic3r::AI::ColorTrialPersistence::detail::valid_state(state));

    PrinterFilamentPreview::bind_implicit_semantic_palette(state);

    CHECK(state.project_semantic_slots == state.project_color_slots);
    CHECK(Slic3r::AI::ColorTrialPersistence::detail::valid_state(state));
}

TEST_CASE("Baked printer candidates keep slot identity without applying their mapping twice",
          "[PrinterFilamentPreview][ModelPreviewPalette][PostGenerationWorkbench]")
{
    using Color = PreviewPalette::Color;
    PreviewPalette::AutomaticColorBasis basis;
    basis.geometry_id = "geometry";
    basis.source_color_signature = "source";
    basis.requested_count = 9;
    basis.source_palette = {{0.15f, 0.20f, 0.25f}, {0.70f, 0.55f, 0.40f},
                            {0.85f, 0.75f, 0.65f}, {0.10f, 0.05f, 0.02f}};
    basis.source_area.assign(basis.source_palette.size(), 1.0);
    basis.basis_signature = PreviewPalette::automatic_basis_signature(basis);
    REQUIRE(basis.valid());

    std::vector<Color> native_colors;
    std::vector<size_t> native_slots;
    for (size_t index = 0; index < 9; ++index) {
        native_colors.push_back({float(index) / 9.f, float(8 - index) / 9.f,
                                 float((index * 5) % 9) / 9.f});
        native_slots.push_back(index);
    }
    ModelPreviewColorState state;
    state.colors = basis.source_palette;
    state.mapping_colors = basis.source_palette;
    state.count = int(basis.source_palette.size());
    state.source = 2;
    REQUIRE(PrinterFilamentPreview::apply_automatic_basis(
        state, basis, native_slots, native_colors, "printer-layout"));
    REQUIRE(state.mapping_colors != state.colors);

    const auto baked = PrinterFilamentPreview::normalize_baked_candidate_state(state);
    STATIC_REQUIRE((std::is_same_v<std::decay_t<decltype(baked)>, ModelPreviewColorState>));
    CHECK(baked.mapping_colors == baked.colors);
    CHECK(baked.project_color_slots == state.project_color_slots);
    CHECK(baked.project_slot_identity == state.project_slot_identity);
    CHECK(baked.color_card_target_palette == state.color_card_target_palette);
    CHECK(baked.color_card_target_slot_ids == native_slots);
    CHECK(baked.count == 9);
    CHECK(Slic3r::AI::ColorTrialPersistence::detail::valid_state(baked));
    CHECK(PrinterFilamentPreview::can_restore_baked_candidate_without_histogram(baked));
    CHECK_FALSE(PrinterFilamentPreview::can_restore_baked_candidate_without_histogram(state));

    auto ordinary = state;
    ordinary.source = 2;
    ordinary.project_color_slots.clear();
    ordinary.project_slot_identity.clear();
    ordinary.color_card_target_palette.clear();
    ordinary.color_card_target_slot_ids.clear();
    ordinary.source_to_target_slot.clear();
    ordinary.color_card_weighted_error = 0.0;
    CHECK(PrinterFilamentPreview::normalize_baked_candidate_state(ordinary).mapping_colors ==
        ordinary.mapping_colors);
    CHECK_FALSE(PrinterFilamentPreview::can_restore_baked_candidate_without_histogram(ordinary));

    auto disabled = baked;
    disabled.enabled = false;
    CHECK_FALSE(PrinterFilamentPreview::can_restore_baked_candidate_without_histogram(disabled));

    auto unbound = baked;
    unbound.project_slot_identity.clear();
    unbound.project_color_slots.clear();
    unbound.project_semantic_slots.clear();
    CHECK_FALSE(PrinterFilamentPreview::can_restore_baked_candidate_without_histogram(unbound));
}

TEST_CASE("deleting a filament remaps object support painting and layer references without moving geometry", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const int target=GENERATE(0,3);
    Model live;auto* object=live.add_object();auto* volume=object->add_volume(TriangleMesh(its_make_cube(10,10,10)));
    object->config.set("extruder",3);object->config.set("support_filament",3);object->config.set("support_interface_filament",0);
    volume->config.set("extruder",4);object->layer_config_ranges[{0.,1.}].set("extruder",3);
    TriangleSelector selector(volume->mesh());selector.set_facet(0,EnforcerBlockerType::Extruder3);selector.set_facet(1,EnforcerBlockerType::Extruder4);
    volume->mmu_segmentation_facets.set(selector);
    const auto geometry=volume->mesh().its.vertices;
    Model draft(live);PrinterFilamentSlotRemap::prepare(draft,{{},2,target},3,{});
    PrinterFilamentSlotRemap::commit(live,draft);
    const int expected=target==0?1:3;
    CHECK(object->config.opt_int("extruder")==expected);CHECK(object->config.opt_int("support_filament")==expected);
    CHECK(object->config.opt_int("support_interface_filament")==0);CHECK(volume->config.opt_int("extruder")==3);
    CHECK(object->layer_config_ranges.begin()->second.opt_int("extruder")==expected);
    TriangleSelector painted(volume->mesh());painted.deserialize(volume->mmu_segmentation_facets.get_data());
    CHECK(painted.get_facets(EnforcerBlockerType(expected)).indices.size()>=1);CHECK(painted.get_facets(EnforcerBlockerType::Extruder4).indices.empty());
    CHECK(volume->mesh().its.vertices==geometry);
}

TEST_CASE("plate sequences and routes follow inserted and substituted filament identities", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    DynamicPrintConfig config;
    config.set_key_value("filament_map",new ConfigOptionInts({1,2,3,4}));
    config.set_key_value("first_layer_print_sequence",new ConfigOptionInts({1,2,3,4}));
    config.set_key_value("other_layers_print_sequence_nums",new ConfigOptionInt(1));
    config.set_key_value("other_layers_print_sequence",new ConfigOptionInts({1,10,4,3,2,1}));
    PrinterFilamentSlotRemap::plate_config(config,{{},2,0});
    CHECK(config.option<ConfigOptionInts>("filament_map")->values==std::vector<int>{1,2,4});
    CHECK(config.option<ConfigOptionInts>("first_layer_print_sequence")->values==std::vector<int>{1,2,3});
    CHECK(config.option<ConfigOptionInts>("other_layers_print_sequence")->values==std::vector<int>{1,10,3,1,2});
    PrinterFilamentSlotRemap::plate_config(config,{{2},-1,-1});
    CHECK(config.option<ConfigOptionInts>("filament_map")->values==std::vector<int>{1,2,1,4});
    CHECK(config.option<ConfigOptionInts>("first_layer_print_sequence")->values==std::vector<int>{1,2,4,3});
}


TEST_CASE("new filament sequence entries follow later insertions before mixed slots", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    DynamicPrintConfig config;
    config.set_key_value("first_layer_print_sequence", new ConfigOptionInts({1,2,3,4}));
    config.set_key_value("other_layers_print_sequence_nums", new ConfigOptionInt(1));
    config.set_key_value("other_layers_print_sequence", new ConfigOptionInts({1,10,4,3,2,1}));
    // A pending nozzle slot was appended, then another physical slot was
    // inserted ahead of an existing virtual recipe. Both new identities survive.
    PrinterFilamentSlotRemap::plate_config(config, {{4,2},-1,-1});
    CHECK(config.option<ConfigOptionInts>("first_layer_print_sequence")->values == std::vector<int>{1,2,4,5,6,3});
    CHECK(config.option<ConfigOptionInts>("other_layers_print_sequence")->values == std::vector<int>{1,10,5,4,2,1,6,3});
}

TEST_CASE("short native filament tables leave nozzles idle and reject incompatible or oversized configurations", "[PrinterFilaments][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const size_t nozzles=GENERATE(4u,6u);
    auto bundle=printer_filament_fixture(nozzles,nozzles);
    bundle.filament_presets.resize(1);
    bundle.project_config.option<ConfigOptionStrings>("filament_colour")->values.resize(1);
    auto state=PrinterFilamentConfig::capture(bundle);
    CHECK(state.ready); CHECK(state.physical_count==1); REQUIRE(state.slots.size()==1);
    CHECK(state.idle_nozzles == nozzles - 1);
    bundle=printer_filament_fixture(1,33);
    state=PrinterFilamentConfig::capture(bundle);CHECK_FALSE(state.ready);CHECK(state.slots.size()==33);
    bundle=printer_filament_fixture(1,2);
    auto& bad=bundle.filaments.find_preset("Loaded PLA",false)->config;
    bad.option<ConfigOptionInts>("nozzle_temperature")->values={260};
    CHECK_FALSE(PrinterFilamentConfig::capture(bundle).ready);
}

static FilamentColorPack filament_import_card(size_t count)
{
    FilamentColorPack pack {"test import", {"#112233", "#445566", "#778899", "#AA1122", "#33BB44", "#5566CC"},
        {"one", "two", "three", "four", "five", "six"}};
    pack.colors.resize(count, "#123456");
    pack.labels.resize(count, "extra spool");
    return pack;
}

TEST_CASE("Honor people suite separates five model colors from its support spool",
          "[HonorFilamentSuite][PrinterFilaments][ModelPreviewPalette][PostGenerationWorkbench]")
{
    const auto& suite = honor_people_suite();
    REQUIRE(suite.valid());
    CHECK(suite.id == "honor.people.six");
    CHECK(suite.revision == "1");
    CHECK(suite.category == u8"人物");
    CHECK(suite.name == u8"人物六色");
    REQUIRE(suite.physical_slots.size() == 6);
    CHECK(suite.color_pack().colors == std::vector<std::string>{
        "#000000", "#AF6E5E", "#ECC3B2", "#FFFFFF", "#A7A5A4", "#FFFFFF"});
    CHECK(suite.color_pack().colors == honor_people_color_pack().colors);
    CHECK(suite.semantic_role_slots == std::map<std::string, std::string>{
        {"Skin", "skin-light"}, {"Hair", "charcoal"}, {"Iris", "charcoal"},
        {"Eyebrow", "charcoal"}, {"EyeSclera", "milk-white"},
        {"Teeth", "milk-white"}, {"Lips", "peach"}, {"MouthInterior", "peach"}});
    CHECK(suite.semantic_role_slot_indices() == std::map<std::string, size_t>{
        {"Skin", 2}, {"Hair", 0}, {"Iris", 0}, {"Eyebrow", 0},
        {"EyeSclera", 3}, {"Teeth", 3}, {"Lips", 1}, {"MouthInterior", 1}});
    CHECK(find_honor_filament_suite(suite.id, "2") == nullptr);
    const auto* catalog_suite = find_honor_filament_suite(suite.id, suite.revision);
    REQUIRE(catalog_suite);
    CHECK(catalog_suite->physical_slots.size() == suite.physical_slots.size());
    CHECK(catalog_suite->semantic_role_slots == suite.semantic_role_slots);
    std::set<std::string> identities;
    for (const auto& slot : suite.physical_slots) identities.insert(slot.id);
    CHECK(identities.size() == 6);
}

TEST_CASE("Honor suite stages six real slots without creating mixed recipes",
          "[PrinterFilamentImport][PrinterFilaments][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(6, 4);
    const auto config_before = live.project_config;
    const auto presets_before = live.filament_presets;
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;

    INFO(error);
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error));
    REQUIRE(staged.configuration);
    REQUIRE(staged.bindings.size() == 6);
    CHECK(std::set<size_t>(staged.bindings.begin(), staged.bindings.end()).size() == 6);
    CHECK(staged.physical_count == 6);
    CHECK(staged.mixed_count == 0);
    const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(imported.ready);
    CHECK(imported.physical_count == 6);
    CHECK(imported.mixed.empty());
    for (size_t index = 0; index < staged.bindings.size(); ++index) {
        const size_t slot = staged.bindings[index];
        CHECK_FALSE(staged.configuration->is_mixed_filament(slot));
        CHECK(staged.configuration->project_config.opt_string("filament_colour", unsigned(slot)) ==
            honor_people_suite().physical_slots[index].color);
    }
    CHECK(live.project_config == config_before);
    CHECK(live.filament_presets == presets_before);
}

TEST_CASE("Honor people and pet cards keep model white separate from support through undo",
          "[HonorFilamentSuite][PrinterFilamentImport][ProjectConfigUndo]")
{
    using namespace Slic3r;
    const size_t index = GENERATE(size_t(0), size_t(1));
    const auto& suite = honor_filament_suites().at(index);
    REQUIRE(suite.valid());
    REQUIRE(suite.model_slot_count == 5);
    REQUIRE(suite.support_slot_index() == size_t(5));
    CHECK(suite.portrait_palette_roles().size() == (index == 0 ? 5 : 0));
    CHECK(suite.semantic_coloring() == (index == 0));
    CHECK(find_honor_filament_suite("honor.people.young-six") == nullptr);
    const auto white = std::find_if(suite.physical_slots.begin(), suite.physical_slots.begin() + 5,
        [](const auto& slot) { return slot.color == "#FFFFFF"; });
    REQUIRE(white != suite.physical_slots.begin() + 5);
    CHECK(white->id != suite.physical_slots[5].id);
    auto live = honor_suite_with_old_recipes(4);
    live.prints.get_edited_preset().config.set_key_value("enable_support", new ConfigOptionBool(false));
    live.project_config.set_key_value("support_filament", new ConfigOptionInt(2));
    live.project_config.set_key_value("support_interface_filament", new ConfigOptionInt(3));
    const auto original = live.project_config;
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    const std::set<size_t> references;
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(live, suite, staged, error, &references));
    REQUIRE(staged.bindings.size() == 6);
    CHECK(staged.mixed_count == 0);
    const auto& config = staged.configuration->project_config;
    CHECK(config.opt_int("support_filament") == int(staged.bindings[5] + 1));
    CHECK(config.opt_int("support_interface_filament") == int(staged.bindings[5] + 1));
    CHECK(staged.configuration->full_config().opt_int("support_filament") == int(staged.bindings[5] + 1));
    CHECK_FALSE(staged.configuration->full_config().opt_bool("enable_support"));
    CHECK(staged.bindings[size_t(white - suite.physical_slots.begin())] != staged.bindings[5]);
    CHECK(live.project_config == original);
    auto undo = UndoRedo::ProjectConfigUndo::Change::capture(original, live.filament_presets,
        config, staged.configuration->filament_presets);
    REQUIRE(undo);
    auto restored = config;
    auto presets = staged.configuration->filament_presets;
    REQUIRE(undo->apply(restored, presets, false, error));
    CHECK(restored == original);
    CHECK(presets == live.filament_presets);
    REQUIRE(undo->apply(restored, presets, true, error));
    CHECK(restored == config);

    Model model;
    model.add_object()->add_volume(TriangleMesh(its_make_cube(2., 2., 2.)));
    ScopedTemporaryDir directory("honor-suite-archive"), backup("honor-suite-backup");
    model.set_backup_path(backup.string());
    const std::string archive = (boost::filesystem::path(directory.string()) / "suite.3mf").string();
    auto full = staged.configuration->full_config();
    PlateData plate; plate.plate_index = 0;
    StoreParams params; params.path = archive.c_str(); params.model = &model; params.config = &full;
    params.strategy = SaveStrategy::Zip64 | SaveStrategy::Silence;
    params.plate_data_list.push_back(&plate);
    REQUIRE(store_bbs_3mf(params));
    Model reopened;
    ScopedTemporaryDir reopened_backup("honor-suite-reopened"); reopened.set_backup_path(reopened_backup.string());
    DynamicPrintConfig reopened_config;
    ConfigSubstitutionContext substitutions {ForwardCompatibilitySubstitutionRule::Enable};
    PlateDataPtrs plates; std::vector<Preset*> archived_presets; bool bbl = false, orca = false; Semver version;
    const bool loaded = load_bbs_3mf(archive.c_str(), &reopened_config, &substitutions, &reopened, &plates,
        &archived_presets, &bbl, &orca, &version, nullptr, LoadStrategy::LoadModel | LoadStrategy::LoadConfig);
    release_PlateData_list(plates); for (auto* preset : archived_presets) delete preset;
    REQUIRE(loaded);
    CHECK(reopened_config.opt_int("support_filament") == 6);
    CHECK(reopened_config.opt_int("support_interface_filament") == 6);
    CHECK_FALSE(reopened_config.opt_bool("enable_support"));
    REQUIRE(reopened_config.option<ConfigOptionStrings>("filament_colour"));
    CHECK(reopened_config.option<ConfigOptionStrings>("filament_colour")->values ==
        config.option<ConfigOptionStrings>("filament_colour")->values);
    CHECK(reopened_config.option<ConfigOptionBools>("filament_is_mixed")->values ==
        config.option<ConfigOptionBools>("filament_is_mixed")->values);
}

TEST_CASE("Bound Honor cards persist five model bindings and never alias support white",
          "[HonorFilamentSuite][ColorTrialState][PrinterFilamentPreview]")
{
    using namespace Slic3r;
    const size_t index = GENERATE(size_t(0), size_t(1));
    const auto& suite = honor_filament_suites().at(index);
    AI::ColorTrialPersistence::State state;
    state.source = 2; state.enabled = true; state.count = 5; state.manual_count = 5;
    state.suite_id = suite.id; state.suite_revision = suite.revision;
    for (size_t i = 0; i < suite.model_slot_count; ++i)
        state.colors.push_back(PrinterFilamentPreview::rgb8_color(*PrinterFilamentPreview::rgb8(suite.physical_slots[i].color)));
    if (index == 1) state.colors[4] = state.colors[2];
    state.mapping_colors = state.colors;
    state.semantic_palette = state.colors;
    state.semantic_mapping_palette = state.colors;
    const std::vector<size_t> bindings {0, 1, 2, 3, index == 0 ? size_t(4) : size_t(2)};
    REQUIRE(PrinterFilamentPreview::apply_bound(state, bindings, state.colors, "six-physical-slots"));
    CHECK(state.source == 1);
    CHECK(state.suite_id == suite.id);
    REQUIRE(state.project_color_slots.size() == 5);
    CHECK(std::find(state.project_color_slots.begin(), state.project_color_slots.end(), 5) == state.project_color_slots.end());
    AI::ColorTrialPersistence::normalize_for_persistence(state);
    const std::string geometry(64, 'a');
    const auto document = AI::ColorTrialPersistence::encode(state, 20, geometry);
    AI::ColorTrialPersistence::State restored;
    std::string error;
    REQUIRE(AI::ColorTrialPersistence::decode(document, 20, geometry, restored, error));
    CHECK(restored.suite_id == suite.id);
    CHECK(restored.project_color_slots == bindings);
    CHECK(restored.colors == state.colors);
}

TEST_CASE("Honor suite preserves extra physical slots and independent duplicate identities",
          "[PrinterFilamentImport][PrinterFilaments][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(8, 7);
    auto suite = honor_people_suite();
    suite.physical_slots[5].color = suite.physical_slots[4].color;
    const auto seventh_color = live.project_config.opt_string("filament_colour", unsigned(6));
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;

    INFO(error);
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(live, suite, staged, error));
    REQUIRE(staged.configuration);
    CHECK(staged.configuration->filament_presets.size() == live.filament_presets.size());
    CHECK(staged.configuration->project_config.opt_string("filament_colour", unsigned(6)) == seventh_color);
    REQUIRE(staged.bindings.size() == 6);
    CHECK(staged.bindings[4] != staged.bindings[5]);
    CHECK(staged.physical_count == 7);
    CHECK(staged.mixed_count == 0);
}

TEST_CASE("Honor suite without reference context preserves recipes and reports their actual count",
          "[PrinterFilamentImport][PrinterFilaments][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(6, 5);
    live.project_config.option<Slic3r::ConfigOptionBools>("filament_is_mixed")->values[4] = true;
    live.project_config.option<Slic3r::ConfigOptionStrings>("filament_mixed_components")->values[4] = "1,2";
    live.project_config.option<Slic3r::ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[4] = "0.5,0.5";
    const auto config_before = live.project_config;
    const auto presets_before = live.filament_presets;
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;

    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error));
    REQUIRE(staged.configuration);
    const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(imported.ready);
    CHECK(imported.physical_count == 6);
    REQUIRE(imported.mixed.size() == 1);
    CHECK(imported.mixed.front().slot == 6);
    CHECK(imported.mixed.front().valid);
    CHECK(staged.configuration->project_config.option<Slic3r::ConfigOptionStrings>(
        "filament_mixed_components")->values[6] == "1,2");
    CHECK(staged.bindings == std::vector<size_t>{0, 1, 2, 3, 4, 5});
    CHECK(staged.mixed_count == imported.mixed.size());
    CHECK(live.project_config == config_before);
    CHECK(live.filament_presets == presets_before);
}

TEST_CASE("Honor people application removes unused old recipes and is idempotent",
          "[HonorFilamentSuite][PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = honor_suite_with_old_recipes(GENERATE(size_t(4), size_t(6)));
    const auto before = live.project_config;
    const auto presets_before = live.filament_presets;
    Model model;
    auto* object = model.add_object();
    object->config.set("extruder", 1);
    auto* volume = object->add_volume(TriangleMesh(its_make_cube(2., 2., 2.)));
    TriangleSelector selector(volume->mesh());
    selector.set_facet(0, EnforcerBlockerType::Extruder3);
    volume->mmu_segmentation_facets.set(selector);
    const auto geometry = volume->mesh().its.vertices;
    const auto paint = volume->mmu_segmentation_facets.get_data();
    const auto references = PrinterFilamentConfig::honor_suite_referenced_slots(model);
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    INFO(error);
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error, &references));
    const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(imported.ready);
    CHECK(imported.physical_count == 6);
    CHECK(imported.mixed.empty());
    CHECK(staged.mixed_count == imported.mixed.size());
    CHECK(staged.configuration->filament_presets.size() == 6);
    CHECK(staged.bindings == std::vector<size_t>{0, 1, 2, 3, 4, 5});
    REQUIRE(PrinterFilamentSlotRemap::validate(staged.changes, presets_before.size(), 6));
    PrinterFilamentSlotRemap::prepare(model, staged.changes, presets_before.size(),
        before.option<ConfigOptionBools>("filament_is_mixed")->values);
    CHECK(object->config.opt_int("extruder") == 1);
    CHECK(volume->mmu_segmentation_facets.get_data() == paint);
    CHECK(volume->mesh().its.vertices == geometry);
    CHECK(live.project_config == before);
    CHECK(live.filament_presets == presets_before);

    PrinterFilamentConfig::StagedColorPackImport repeated;
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        *staged.configuration, honor_people_suite(), repeated, error, &references));
    CHECK(repeated.changes.empty());
    CHECK(repeated.configuration->project_config == staged.configuration->project_config);
}

TEST_CASE("Honor people cleanup retains referenced recipes and remaps their native identities",
          "[HonorFilamentSuite][PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const int reference_kind = GENERATE(0, 1, 2, 3, 4, 5);
    auto live = honor_suite_with_old_recipes(GENERATE(size_t(4), size_t(6)));
    const int recipe_id = int(live.filament_presets.size());
    Model model;
    auto* object = model.add_object();
    auto* volume = object->add_volume(TriangleMesh(its_make_cube(2., 2., 2.)));
    DynamicPrintConfig plate;
    if (reference_kind == 0) volume->config.set("extruder", recipe_id);
    if (reference_kind == 1) object->config.set("support_filament", recipe_id);
    if (reference_kind == 2) object->layer_config_ranges[{0., 1.}].set("extruder", recipe_id);
    if (reference_kind == 3) {
        TriangleSelector selector(volume->mesh());
        selector.set_facet(0, EnforcerBlockerType(recipe_id));
        volume->mmu_segmentation_facets.set(selector);
        auto stale = volume->mmu_segmentation_facets.get_data();
        stale.reset_used_states();
        volume->mmu_segmentation_facets.set_data(std::move(stale));
    }
    if (reference_kind == 4) {
        CustomGCode::Item code{};
        code.type = CustomGCode::Type::ToolChange;
        code.extruder = recipe_id;
        model.plates_custom_gcodes[0].gcodes.push_back(code);
    }
    if (reference_kind == 5) plate.set_key_value("support_interface_filament", new ConfigOptionInt(recipe_id));
    const auto references = PrinterFilamentConfig::honor_suite_referenced_slots(model, {&plate});
    REQUIRE(references.count(size_t(recipe_id - 1)) == 1);
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    INFO(error);
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error, &references));
    const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(imported.ready);
    REQUIRE(imported.mixed.size() == 1);
    CHECK(imported.mixed.front().slot == 6);
    CHECK(imported.mixed.front().valid);
    CHECK(staged.mixed_count == 1);
    CHECK(staged.configuration->project_config.opt_string("filament_mixed_components", 6u) == "1,3");
    CHECK(staged.configuration->project_config.opt_string("filament_mixed_sublayer_ratios", 6u) == "0.8,0.2");
    REQUIRE(PrinterFilamentSlotRemap::validate(staged.changes, live.filament_presets.size(), 7));
    PrinterFilamentSlotRemap::prepare(model, staged.changes, live.filament_presets.size(),
        live.project_config.option<ConfigOptionBools>("filament_is_mixed")->values);
    for (const auto& change : staged.changes) PrinterFilamentSlotRemap::plate_config(plate, change);
    const auto remapped = PrinterFilamentConfig::honor_suite_referenced_slots(model, {&plate});
    CHECK(remapped.count(6) == 1);
    CHECK(remapped.count(7) == 0);
    CHECK(staged.bindings == std::vector<size_t>{0, 1, 2, 3, 4, 5});
}

TEST_CASE("Honor people cleanup rejects invalid references without staging partial changes",
          "[HonorFilamentSuite][PrinterFilamentImport][PostGenerationWorkbench]")
{
    auto live = honor_suite_with_old_recipes(4);
    const auto before = live.project_config;
    const auto presets_before = live.filament_presets;
    const std::set<size_t> references {99};
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    CHECK_FALSE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error, &references));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(staged.configuration);
    CHECK(staged.changes.empty());
    CHECK(live.project_config == before);
    CHECK(live.filament_presets == presets_before);
}

TEST_CASE("Four-head and single-nozzle printers cannot apply a six-physical Honor suite",
          "[PrinterFilamentImport][PrinterFilaments][PostGenerationWorkbench]")
{
    const auto& suite = honor_people_suite();
    auto four = printer_filament_fixture(4, 4);
    const auto four_before = four.project_config;
    const auto four_presets = four.filament_presets;
    auto compatibility = PrinterFilamentConfig::honor_suite_compatibility(four, suite);
    CHECK_FALSE(compatibility.compatible);
    CHECK(compatibility.reason == u8"当前打印机为 4 头，此套装需要 6 个实体耗材");
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    CHECK_FALSE(PrinterFilamentConfig::stage_honor_physical_suite_import(four, suite, staged, error));
    CHECK_FALSE(staged.configuration);
    CHECK(four.project_config == four_before);
    CHECK(four.filament_presets == four_presets);

    auto semm = printer_filament_fixture(6, 4);
    semm.printers.get_edited_preset().config.option<Slic3r::ConfigOptionBool>(
        "single_extruder_multi_material")->value = true;
    compatibility = PrinterFilamentConfig::honor_suite_compatibility(semm, suite);
    CHECK_FALSE(compatibility.compatible);
    CHECK(compatibility.reason.find(u8"单喷嘴多材料") != std::string::npos);
}

TEST_CASE("Honor suite reuses compatible PLA in physical nozzle order without changing the live project",
          "[HonorFilamentSuite][PrinterFilamentImport][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    const size_t other_slot = GENERATE(size_t(1), size_t(5));
    const size_t nozzle_count = GENERATE(size_t(6), size_t(7));
    auto live = printer_filament_fixture(nozzle_count, nozzle_count);
    auto abs = live.filaments.find_preset("Loaded PLA", false)->config;
    abs.option<ConfigOptionStrings>("filament_type")->values = {"ABS"};
    live.filaments.load_preset("", "Loaded ABS", abs, false);
    live.filament_presets[other_slot] = "Loaded ABS";
    const auto before = live.project_config;
    const auto presets_before = live.filament_presets;
    const auto& suite = honor_filament_suites().at(GENERATE(size_t(0), size_t(1)));
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    REQUIRE(PrinterFilamentConfig::stage_honor_physical_suite_import(live, suite, staged, error));
    REQUIRE(staged.configuration);
    CHECK(staged.bindings == std::vector<size_t>{0, 1, 2, 3, 4, 5});
    const auto state = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(state.ready);
    REQUIRE(state.slots.size() == nozzle_count);
    for (size_t i = 0; i < 6; ++i) {
        CHECK(state.slots[i].material == "PLA");
        CHECK(state.slots[i].color == suite.physical_slots[i].color);
    }
    if (nozzle_count > 6) {
        CHECK(staged.configuration->project_config.opt_string("filament_colour", 6u) == before.opt_string("filament_colour", 6u));
        CHECK(staged.configuration->filament_presets[6] == presets_before[6]);
    }
    CHECK(live.project_config == before);
    CHECK(live.filament_presets == presets_before);
}

TEST_CASE("Honor suite staging rejects incompatible material without touching the live project",
          "[PrinterFilamentImport][PrinterFilaments][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(6, 4);
    live.filaments.find_preset("Loaded PLA", false)->is_compatible = false;
    const auto config_before = live.project_config;
    const auto presets_before = live.filament_presets;
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    CHECK_FALSE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(staged.configuration);
    CHECK(live.project_config == config_before);
    CHECK(live.filament_presets == presets_before);

    live = printer_filament_fixture(6, 6);
    auto petg = live.filaments.find_preset("Loaded PLA", false)->config;
    petg.option<Slic3r::ConfigOptionStrings>("filament_type")->values = {"PETG"};
    live.filaments.load_preset("", "Loaded PETG", petg, false);
    live.filament_presets.assign(6, "Loaded PETG");
    REQUIRE(PrinterFilamentConfig::capture(live).ready);
    const auto petg_config_before = live.project_config;
    const auto petg_presets_before = live.filament_presets;
    CHECK_FALSE(PrinterFilamentConfig::stage_honor_physical_suite_import(
        live, honor_people_suite(), staged, error));
    CHECK(error.find("PLA") != std::string::npos);
    CHECK_FALSE(staged.configuration);
    CHECK(live.project_config == petg_config_before);
    CHECK(live.filament_presets == petg_presets_before);
}

TEST_CASE("workbench cards accept up to thirty two colors without widening legacy saved cards",
          "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    const size_t count = GENERATE(1u, 6u, 7u, 9u, 12u, 32u);
    const auto pack = filament_import_card(count);
    INFO(count);
    CHECK(pack.valid_for_workbench_import());
    CHECK(pack.valid() == (count <= 6));

    const auto oversized = filament_import_card(33);
    CHECK_FALSE(oversized.valid_for_workbench_import());
}

TEST_CASE("model color import recovers the pre-printer palette without importing printer state",
          "[PrinterFilamentImport][PrinterFilamentPreview][PostGenerationWorkbench]")
{
    Slic3r::AI::ColorTrialPersistence::State state;
    state.source = 0;
    state.count = 3;
    state.colors = {{{1.f, 0.f, 0.f}}, {{0.f, 1.f, 0.f}}, {{1.f, 0.f, 0.f}}};
    state.mapping_colors = state.colors;

    const auto card = PrinterFilamentPreview::model_color_pack(state);
    REQUIRE(card);
    CHECK(card->colors == std::vector<std::string>{"#FF0000", "#00FF00", "#FF0000"});
    CHECK(card->labels.size() == 3);

    state.source = 1;
    CHECK_FALSE(PrinterFilamentPreview::model_color_pack(state));

    state.source = 2;
    state.mapping_colors.pop_back();
    CHECK_FALSE(PrinterFilamentPreview::model_color_pack(state));

    state.mapping_colors = state.colors;
    state.colors.front()[0] = std::numeric_limits<float>::quiet_NaN();
    CHECK_FALSE(PrinterFilamentPreview::model_color_pack(state));
}

TEST_CASE("direct workbench card import creates one unique native identity per color",
          "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    const size_t count = GENERATE(6u, 7u, 9u, 12u, 32u);
    auto live = printer_filament_fixture(4, 4);
    const auto project_before = live.project_config;
    const auto presets_before = live.filament_presets;
    const auto pack = filament_import_card(count);
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;

    INFO(count);
    const bool staged_ok = PrinterFilamentConfig::stage_workbench_color_pack_import(live, pack, staged, error);
    INFO(error);
    REQUIRE(staged_ok);
    REQUIRE(staged.configuration);
    const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(imported.ready);
    CHECK(staged.physical_count == 4);
    CHECK(staged.mixed_count == count - 4);
    CHECK(imported.physical_count == 4);
    CHECK(imported.mixed.size() == count - 4);
    REQUIRE(staged.bindings.size() == count);
    CHECK(std::set<size_t>(staged.bindings.begin(), staged.bindings.end()).size() == count);
    for (const size_t slot : staged.bindings) CHECK(slot < count);
    CHECK(PrinterFilamentSlotRemap::validate(staged.changes, 4, count));

    // The extended card deliberately repeats #123456. Equal RGB entries must
    // still retain separate native identities rather than collapsing together.
    if (count >= 9) {
        CHECK(pack.colors[6] == pack.colors[7]);
        CHECK(pack.colors[7] == pack.colors[8]);
        CHECK(staged.bindings[6] != staged.bindings[7]);
        CHECK(staged.bindings[7] != staged.bindings[8]);
        CHECK(staged.bindings[6] != staged.bindings[8]);
    }
    CHECK(live.project_config == project_before);
    CHECK(live.filament_presets == presets_before);
}

TEST_CASE("External 3MF stages original spools and executable mixes on six heads", "[External3mfFilaments]")
{
    using namespace Slic3r;
    const size_t count = GENERATE(1u, 5u, 6u, 7u);
    auto live = printer_filament_fixture(6, 1);
    live.printers.get_edited_preset().config.set_key_value("printer_model", new ConfigOptionString("Honor Forge"));
    const auto before = live.full_config();
    const auto card = filament_import_card(count);
    std::vector<External3mfSourceFilament> source;
    for (size_t i = 0; i < count; ++i) source.push_back({int(i), card.colors[i], "PLA"});
    const auto draft = stage_external_3mf_filaments(live, source, {});
    INFO(draft.error);
    REQUIRE(draft.configuration);
    REQUIRE(draft.source_slots.size() == count);
    CHECK(draft.physical_colors == std::min(size_t(6), count));
    CHECK(live.full_config() == before);
    CHECK(live.filament_presets == std::vector<std::string>{"Loaded PLA"});
    const auto state = PrinterFilamentConfig::capture(*draft.configuration);
    REQUIRE(state.ready);
    CHECK(state.slots.size() == std::min(size_t(6), count));
    CHECK(state.mixed.size() == count - state.slots.size());
    for (size_t i = 0; i < count; ++i) {
        const auto slot = draft.source_slots.at(int(i));
        if (draft.configuration->is_mixed_filament(slot)) {
            CHECK(WorkbenchFilamentRecipes::valid_recipe(*draft.configuration, slot));
            const auto ids = parse_mixed_components(draft.configuration->project_config.opt_string("filament_mixed_components", slot));
            REQUIRE(ids.size() >= 2);
            for (const unsigned id : ids) CHECK(id <= 6);
        } else {
            CHECK(draft.configuration->project_config.opt_string("filament_colour", slot) == source[i].color);
            CHECK(draft.configuration->filament_presets[slot] == "Loaded PLA");
        }
    }
}

TEST_CASE("External 3MF drafts preserve occupied spools and require compatible materials", "[External3mfFilaments]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(6, 6);
    auto draft = stage_external_3mf_filaments(live, {{0, "#FF8000", "PLA"}}, {});
    CHECK_FALSE(draft.configuration);
    live.printers.get_edited_preset().config.set_key_value("printer_model", new ConfigOptionString("Honor Forge"));
    draft = stage_external_3mf_filaments(live, {{0, "#FF8000", "Unavailable test material"}}, {});
    CHECK_FALSE(draft.configuration);
    CHECK(draft.unmatched_material == "Unavailable test material");
    draft = stage_external_3mf_filaments(live, {{0, "#FF8000", "PLA"}}, {0, 1, 2, 3, 4, 5});
    CHECK_FALSE(draft.configuration);
    CHECK(draft.affected_slots.size() == 6);
    draft = stage_external_3mf_filaments(live, {{0, "#FF8000", "PLA"}, {2, "#ff8000", "PLA"}}, {0, 1, 2, 3, 4});
    REQUIRE(draft.configuration);
    CHECK(draft.source_slots.at(0) == 5);
    CHECK(draft.source_slots.at(2) == 5);
    CHECK(draft.affected_slots == std::set<size_t>{5});
}

TEST_CASE("External 3MF mixtures use the matched source material on every component", "[External3mfFilaments]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(6, 1);
    live.printers.get_edited_preset().config.set_key_value("printer_model", new ConfigOptionString("Honor Forge"));
    auto petg = live.filaments.find_preset("Loaded PLA", false)->config;
    petg.option<ConfigOptionStrings>("filament_type")->values = {"PETG"};
    live.filaments.load_preset("", "Loaded PETG", petg, false);
    const auto card = filament_import_card(7);
    std::vector<External3mfSourceFilament> source;
    for (size_t i = 0; i < card.colors.size(); ++i)
        source.push_back({int(i), card.colors[i], i < 4 ? "PLA" : "PETG"});

    const auto draft = stage_external_3mf_filaments(live, source, {});
    INFO(draft.error);
    REQUIRE(draft.configuration);
    const auto& staged = *draft.configuration;
    const auto materials = staged.full_config();
    size_t mixtures = 0;
    for (const auto& entry : source) {
        const auto slot = draft.source_slots.at(entry.slot);
        CHECK(materials.opt_string("filament_type", slot) == entry.material);
        if (!staged.is_mixed_filament(slot)) continue;
        ++mixtures;
        const auto ids = parse_mixed_components(staged.project_config.opt_string("filament_mixed_components", slot));
        REQUIRE(ids.size() >= 2);
        for (const auto id : ids)
            CHECK(materials.opt_string("filament_type", id - 1) == entry.material);
    }
    CHECK(mixtures == 1);
}

TEST_CASE("direct workbench card staging supports repeated expansion and compression",
          "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(4, 4);
    for (const size_t count : {9u, 6u, 9u, 4u}) {
        INFO("stage " << count << " colors");
        PrinterFilamentConfig::StagedColorPackImport staged;
        std::string error;
        const bool staged_ok = PrinterFilamentConfig::stage_workbench_color_pack_import(
            live, filament_import_card(count), staged, error);
        INFO(error);
        REQUIRE(staged_ok);
        REQUIRE(staged.configuration);
        const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
        REQUIRE(imported.ready);
        CHECK(imported.physical_count == std::min(size_t(4), count));
        CHECK(imported.mixed.size() == count - std::min(size_t(4), count));
        CHECK(staged.bindings.size() == count);
        CHECK(std::set<size_t>(staged.bindings.begin(), staged.bindings.end()).size() == count);
        live = *staged.configuration;
    }
}

TEST_CASE("single nozzle direct import keeps four configured spools and creates five mixtures",
          "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(1, 4);
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    const bool staged_ok = PrinterFilamentConfig::stage_workbench_color_pack_import(
        live, filament_import_card(9), staged, error);
    INFO(error);
    REQUIRE(staged_ok);
    REQUIRE(staged.configuration);
    const auto imported = PrinterFilamentConfig::capture(*staged.configuration);
    REQUIRE(imported.ready);
    CHECK(staged.physical_count == 4);
    CHECK(staged.mixed_count == 5);
    CHECK(imported.physical_count == 4);
    CHECK(imported.mixed.size() == 5);
    CHECK(staged.bindings.size() == 9);
    CHECK(std::set<size_t>(staged.bindings.begin(), staged.bindings.end()).size() == 9);
}

TEST_CASE("automatic slot replacement uses nearest Lab color and stable native slot ties",
          "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    auto target = [](size_t slot, const std::string& color) {
        WorkbenchFilamentSlot item;
        item.slot = slot;
        item.color = color;
        item.exists = item.configured = item.compatible = true;
        return item;
    };
    auto nearest = PrinterFilamentConfig::nearest_replacement_slot("#101010",
        {target(5, "#FFFFFF"), target(3, "#000000")});
    REQUIRE(nearest);
    CHECK(*nearest == 3);

    nearest = PrinterFilamentConfig::nearest_replacement_slot("#808080",
        {target(7, "#808080"), target(2, "#808080")});
    REQUIRE(nearest);
    CHECK(*nearest == 2);
}

TEST_CASE("failed direct workbench staging leaves the live preset bundle unchanged",
          "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    auto live = printer_filament_fixture(4, 4);
    live.filaments.find_preset("Loaded PLA", false)->is_compatible = false;
    const auto project_before = live.project_config;
    const auto presets_before = live.filament_presets;
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;

    CHECK_FALSE(PrinterFilamentConfig::stage_workbench_color_pack_import(
        live, filament_import_card(9), staged, error));
    CHECK_FALSE(error.empty());
    CHECK_FALSE(staged.configuration);
    CHECK(staged.bindings.empty());
    CHECK(staged.changes.empty());
    CHECK(live.project_config == project_before);
    CHECK(live.filament_presets == presets_before);
}

TEST_CASE("partially loaded printers retain their spools through native purge normalization", "[PrinterFilamentRecipes][PrinterFilaments]")
{
    const size_t nozzles = GENERATE(4u, 6u);
    const size_t spools = nozzles - 2;
    auto bundle = printer_filament_fixture(nozzles, spools);
    // Purge normalization follows actual loaded spools, independently of
    // available nozzles or the selection-restoration entry point.
    bundle.update_multi_material_filament_presets();
    const auto state = PrinterFilamentConfig::capture(bundle);
    CHECK(state.ready);
    CHECK(state.physical_count == spools);
    CHECK(state.idle_nozzles == 2);
    CHECK(bundle.filament_presets.size() == spools);
    CHECK(bundle.get_printer_extruder_count() == nozzles);
    std::string error;
    const bool valid = ProjectConfigRestore::validate(bundle.project_config, bundle.filament_presets, bundle, error);
    INFO(error);
    CHECK(valid);
}

TEST_CASE("restoring a short preset selection aligns project arrays without loading idle nozzles", "[PrinterFilamentRecipes][PrinterFilaments]")
{
    const size_t nozzles = GENERATE(4u, 6u);
    const size_t spools = nozzles - 2;
    auto bundle = printer_filament_fixture(nozzles, nozzles);
    bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_multi_colour")->values[0] = "#123456 #654321";
    bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour_type")->values[0] = "2";
    bundle.project_config.option<Slic3r::ConfigOptionInts>("filament_map")->values[0] = 2;
    bundle.project_config.option<Slic3r::ConfigOptionFloats>("flush_volumes_matrix")->values[1] = 321.;
    bundle.filament_presets.resize(spools);
    const auto selected = bundle.filament_presets;
    bundle.update_filament_count();
    CHECK(bundle.filament_presets == selected);
    CHECK(bundle.filament_presets.size() == spools);
    CHECK(bundle.get_printer_extruder_count() == nozzles);
    const auto state = PrinterFilamentConfig::capture(bundle);
    CHECK(state.ready);
    CHECK(state.physical_count == spools);
    CHECK(state.idle_nozzles == 2);
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_multi_colour")->values[0] == "#123456 #654321");
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_colour_type")->values[0] == "2");
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionInts>("filament_map")->values[0] == 2);
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionFloats>("flush_volumes_matrix")->values[1] == 321.);
    std::string error;
    const bool valid = ProjectConfigRestore::validate(bundle.project_config, bundle.filament_presets, bundle, error);
    INFO(error);
    CHECK(valid);
    const auto normalized = bundle.project_config;
    bundle.update_filament_count();
    CHECK(bundle.project_config == normalized);
}

TEST_CASE("restoring material selections preserves valid retained mixed recipes", "[PrinterFilamentRecipes][PrinterFilaments]")
{
    auto bundle = printer_filament_fixture(6, 6);
    bundle.project_config.option<Slic3r::ConfigOptionBools>("filament_is_mixed")->values[3] = true;
    bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_mixed_components")->values[3] = "1,2";
    bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[3] = "0.4,0.6";
    bundle.filament_presets.resize(4);
    bundle.update_filament_count();
    CHECK(bundle.filament_presets.size() == 4);
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionBools>("filament_is_mixed")->values[3]);
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_mixed_components")->values[3] == "1,2");
    CHECK(bundle.project_config.option<Slic3r::ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[3] == "0.4,0.6");
    std::string error;
    const bool valid = ProjectConfigRestore::validate(bundle.project_config, bundle.filament_presets, bundle, error);
    INFO(error);
    CHECK(valid);
}

TEST_CASE("Honor suite increments use only model spools and reuse native recipes",
    "[HonorFilamentSuite][PrinterFilamentRecipes][Regression]")
{
    using namespace Slic3r;
    const auto& suite = honor_filament_suites()[GENERATE(0u, 1u)];
    auto live = printer_filament_fixture(6, 6);
    auto& colors = live.project_config.option<ConfigOptionStrings>("filament_colour")->values;
    colors = suite.color_pack().colors;
    live.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values = colors;
    const auto snapshot = live.project_config;
    const std::vector<size_t> bases {0, 1, 2, 3, 4};
    const auto blend = blend_color_multi({colors[0], colors[1]}, {50, 50});
    const std::vector<PreviewPalette::Color> targets {WorkbenchFilamentRecipes::color(blend),
        WorkbenchFilamentRecipes::color(colors[0])};
    std::string error;
    const auto stage = WorkbenchFilamentRecipes::stage_honor_mix_targets(live, bases, targets, {1., 1.}, 1, error);
    INFO(error);
    REQUIRE(stage);
    CHECK(live.project_config == snapshot);
    CHECK(live.filament_presets.size() == 6);
    REQUIRE(stage->bindings[0]);
    CHECK_FALSE(stage->bindings[1]);
    const auto slot = *stage->bindings[0];
    CHECK(slot == 6);
    const auto& staged = *stage->configuration;
    CHECK(staged.filament_presets.size() == 7);
    REQUIRE(WorkbenchFilamentRecipes::valid_recipe(staged, slot));
    for (const auto id : parse_mixed_components(staged.project_config.opt_string("filament_mixed_components", unsigned(slot)))) {
        CHECK(id >= 1);
        CHECK(id <= 5);
    }
    const auto replay = WorkbenchFilamentRecipes::stage_honor_mix_targets(staged, bases, targets, {1., 1.}, 1, error);
    REQUIRE(replay);
    CHECK(replay->bindings == stage->bindings);
    CHECK(replay->configuration->project_config == staged.project_config);
    CHECK(WorkbenchFilamentRecipes::changed_project_slots(live, staged, stage->changes).empty());
    CHECK(WorkbenchFilamentRecipes::changed_project_slots(staged, *replay->configuration,
        replay->changes).empty());

    const auto protected_only = WorkbenchFilamentRecipes::stage_honor_mix_targets(live, bases, targets, {0., 1.}, 1, error);
    REQUIRE(protected_only);
    CHECK_FALSE(protected_only->bindings[0]);
    CHECK(protected_only->configuration->project_config == snapshot);
}

TEST_CASE("Honor suite leaves a target on its base color when all native slots are used",
    "[HonorFilamentSuite][PrinterFilamentRecipes][Regression]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(6, 32);
    auto& colors = live.project_config.option<ConfigOptionStrings>("filament_colour")->values;
    colors[0] = "#FFFFFF";
    colors[1] = "#000000";
    std::set<size_t> referenced;
    for (size_t slot = 6; slot < colors.size(); ++slot) {
        live.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[slot] = true;
        live.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[slot] = "2,6";
        live.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[slot] = "0.5,0.5";
        referenced.insert(slot);
    }
    WorkbenchFilamentRecipes::refresh_mixed_colors(live);
    const bool all_referenced = GENERATE(true, false);
    if (!all_referenced) referenced.erase(6);
    std::string error;
    const auto blend = blend_color_multi({colors[0], colors[1]}, {50, 50});
    const auto stage = WorkbenchFilamentRecipes::stage_honor_mix_targets(live,
        {0, 1, 2, 3, 4}, {WorkbenchFilamentRecipes::color(blend)}, {1.}, 1, error, referenced);
    INFO(error);
    REQUIRE(stage);
    REQUIRE(stage->configuration->filament_presets.size() == 32);
    if (all_referenced) {
        CHECK_FALSE(stage->bindings.front());
        CHECK(stage->configuration->project_config == live.project_config);
        CHECK(stage->changes.empty());
    } else {
        REQUIRE(stage->bindings.front() == 31);
        CHECK(PrinterFilamentSlotRemap::validate(stage->changes, 32, 32));
        CHECK(stage->configuration->project_config.opt_string("filament_mixed_components", 6u) == "2,6");
        CHECK(stage->configuration->project_config.opt_string("filament_colour", 31u) == blend);
    }
}

TEST_CASE("Honor refresh estimates a retained recipe from the current spool colors and clears unused mixes at five",
    "[HonorFilamentSuite][PrinterFilamentRecipes][Regression]")
{
    using namespace Slic3r;
    auto live = honor_suite_with_old_recipes(6);
    const auto before = live.project_config;
    const std::set<size_t> referenced {7};
    const std::vector<size_t> bases {0, 1, 2, 3, 4};
    std::string error;
    auto stage = WorkbenchFilamentRecipes::stage_honor_mix_targets(live, bases, {}, {}, 0, error, referenced);
    INFO(error);
    REQUIRE(stage);
    CHECK(live.project_config == before);
    REQUIRE(stage->configuration->filament_presets.size() == 7);
    const auto& config = stage->configuration->project_config;
    CHECK(config.opt_string("filament_mixed_components", 6u) == "1,3");
    CHECK(config.opt_string("filament_mixed_sublayer_ratios", 6u) == "0.8,0.2");
    const auto expected = blend_color_multi(
        {config.opt_string("filament_colour", 0u), config.opt_string("filament_colour", 2u)}, {80, 20});
    CHECK(config.opt_string("filament_colour", 6u) == expected);

    auto edited = *stage->configuration;
    edited.project_config.option<ConfigOptionStrings>("filament_colour")->values[0] = "#FF0000";
    const auto updated = WorkbenchFilamentRecipes::stage_honor_mix_targets(edited, bases, {}, {}, 0, error, {6});
    REQUIRE(updated);
    CHECK(updated->changes.empty());
    CHECK(updated->configuration->project_config.opt_string("filament_colour", 6u) ==
        blend_color_multi({"#FF0000", config.opt_string("filament_colour", 2u)}, {80, 20}));
}

TEST_CASE("Workbench AI import removes only unused mixes and retains their referenced physical spools",
    "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = honor_suite_with_old_recipes(6);
    auto card = filament_import_card(2);
    card.colors = {"#1000FF", "#000000"};
    live.prints.get_edited_preset().config.set_key_value("sparse_infill_filament_id", new ConfigOptionInt(8));
    DynamicPrintConfig plate;
    plate.set_key_value("top_surface_filament_id", new ConfigOptionInt(8));
    const auto original_config = live.full_config();
    const auto referenced = PrinterFilamentConfig::honor_suite_referenced_slots(Model{}, {&plate}, &original_config);
    REQUIRE(referenced == std::set<size_t>{7});
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    INFO(error);
    REQUIRE(PrinterFilamentConfig::stage_workbench_color_pack_import(live, card, staged, error, &referenced));
    REQUIRE(staged.configuration);
    CHECK(staged.bindings == std::vector<size_t>{0, 1});
    CHECK(staged.physical_count == 3);
    CHECK(staged.mixed_count == 1);
    const auto& config = staged.configuration->project_config;
    CHECK(config.opt_string("filament_mixed_components", 3u) == "1,3");
    CHECK(config.opt_string("filament_mixed_sublayer_ratios", 3u) == "0.8,0.2");
    CHECK(config.opt_string("filament_colour", 3u) ==
        blend_color_multi({card.colors[0], config.opt_string("filament_colour", 2u)}, {80, 20}));
    for (const auto& change : staged.changes)
        PrinterFilamentSlotRemap::plate_config(plate, change);
    CHECK(plate.opt_int("top_surface_filament_id") == 4);
    CHECK(staged.configuration->full_config().opt_int("sparse_infill_filament_id") == 4);
    CHECK(live.full_config().opt_int("sparse_infill_filament_id") == 8);
}

TEST_CASE("Moving a retained mixed slot preserves its identity unless a component or recipe changes",
    "[HonorFilamentSuite][PrinterFilamentRecipes][Regression]")
{
    using namespace Slic3r;
    const auto live = honor_suite_with_old_recipes(6);
    std::string error;
    const auto stage = WorkbenchFilamentRecipes::stage_honor_mix_targets(
        live, {0, 1, 2, 3, 4}, {}, {}, 0, error, {7});
    INFO(error);
    REQUIRE(stage);
    REQUIRE(stage->configuration->filament_presets.size() == 7);
    CHECK(WorkbenchFilamentRecipes::changed_project_slots(live, *stage->configuration,
        stage->changes) == std::set<size_t>{6});

    auto draft = *stage->configuration;
    draft.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[6] = "0.5,0.5";
    CHECK(WorkbenchFilamentRecipes::changed_project_slots(live, draft, stage->changes) ==
        std::set<size_t>{6, 7});

    draft = *stage->configuration;
    draft.project_config.option<ConfigOptionStrings>("filament_colour")->values[2] = "#ABCDEF";
    CHECK(WorkbenchFilamentRecipes::slots_affected_by_spool(live, 2) == std::set<size_t>{2, 7});
    CHECK(WorkbenchFilamentRecipes::changed_project_slots(live, draft, stage->changes) ==
        std::set<size_t>{2, 6, 7});
}

TEST_CASE("Workbench cleanup drafts remove old mixes and identify blocking paint and tool changes",
    "[HonorFilamentSuite][PrinterFilamentImport][PrinterFilamentRecipes][Regression]")
{
    using namespace Slic3r;
    const auto live = honor_suite_with_old_recipes(6);
    const auto config = live.project_config;
    auto card = filament_import_card(6);
    card.colors.assign(6, "#123456");
    const std::set<size_t> no_reserved_slots;
    std::string error;
    const bool honor = GENERATE(false, true);
    PrinterFilamentConfig::StagedColorPackImport staged;
    const bool ready = honor
        ? PrinterFilamentConfig::stage_honor_physical_suite_import(
            live, honor_people_suite(), staged, error, &no_reserved_slots)
        : PrinterFilamentConfig::stage_workbench_color_pack_import(
            live, card, staged, error, &no_reserved_slots);
    INFO(error);
    REQUIRE(ready);
    CHECK(staged.configuration->filament_presets.size() == 6);
    CHECK(staged.mixed_count == 0);
    const auto affected = WorkbenchFilamentRecipes::changed_project_slots(live, *staged.configuration, staged.changes);
    CHECK(affected.count(6) == 1);
    CHECK(affected.count(7) == 1);

    Model model;
    auto* object = model.add_object();
    auto* volume = object->add_volume(TriangleMesh(its_make_cube(2., 2., 2.)));
    TriangleSelector selector(volume->mesh());
    selector.set_facet(0, EnforcerBlockerType::Extruder8);
    volume->mmu_segmentation_facets.set(selector);
    CHECK(PrinterFilamentConfig::object_filament_references(*object).count(7) == 1);
    model.plates_custom_gcodes[1].gcodes.push_back({1., CustomGCode::Type::ToolChange, 7, {}, {}});
    const auto references = PrinterFilamentConfig::honor_suite_referenced_slots(model);
    CHECK(references.count(6) == 1);
    CHECK(references.count(7) == 1);
    CHECK(live.project_config == config);
    CHECK(live.filament_presets.size() == 8);
}

TEST_CASE("over capacity color packs choose native reconstruction bases and create only virtual extras", "[PrinterFilamentRecipes][PrinterFilamentImport]")
{
    const size_t nozzles = GENERATE(4u, 6u);
    auto live = printer_filament_fixture(nozzles, 2);
    auto staged = live;
    auto pack = filament_import_card(nozzles + 2);
    pack.colors = {"#FFFFFF", "#000000", "#FF0000", "#FFFF00", "#FF8080", "#FF8000", "#0000FF", "#8080FF"};
    pack.colors.resize(nozzles + 2);
    const auto bases = WorkbenchFilamentRecipes::select_bases(pack.colors, nozzles);
    REQUIRE(bases.size() == nozzles);
    CHECK(std::is_sorted(bases.begin(), bases.end()));
    CHECK(WorkbenchFilamentRecipes::select_bases(pack.colors, nozzles) == bases);
    std::vector<size_t> first(nozzles); std::iota(first.begin(), first.end(), 0);
    CHECK(WorkbenchFilamentRecipes::reconstruction_error(pack.colors, bases) <=
        WorkbenchFilamentRecipes::reconstruction_error(pack.colors, first) + 1e-6);
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::import_color_pack(staged, pack, changes, error));
    const auto state = PrinterFilamentConfig::capture(staged);
    INFO(error);
    REQUIRE(state.ready);
    CHECK(state.physical_count == nozzles);
    for (size_t i = 0; i < nozzles; ++i) CHECK(state.slots[i].color == pack.colors[bases[i]]);
    REQUIRE_FALSE(state.mixed.empty());
    for (const auto& recipe : state.mixed) CHECK(recipe.valid);
    CHECK(PrinterFilamentSlotRemap::validate(changes, live.filament_presets.size(), staged.filament_presets.size()));
    CHECK(live.filament_presets.size() == 2);
    auto before = staged.project_config;
    auto names = staged.filament_presets;
    std::vector<size_t> bindings;
    REQUIRE(WorkbenchFilamentRecipes::stage_targets(staged, pack.colors, bindings, error));
    CHECK(staged.project_config == before);
    CHECK(staged.filament_presets == names); // Repeated application reuses recipes.
}

TEST_CASE("large packs select deterministic bases without losing duplicate slot identities", "[PrinterFilamentRecipes]")
{
    auto colors = filament_import_card(12).colors;
    const auto bases = WorkbenchFilamentRecipes::select_bases(colors, 4);
    CHECK(bases.size() == 4);
    CHECK(WorkbenchFilamentRecipes::select_bases(colors, 4) == bases);
    std::vector<std::string> same(9, "#123456");
    CHECK(WorkbenchFilamentRecipes::select_bases(same, 6) == std::vector<size_t>{0,1,2,3,4,5});
    auto staged = printer_filament_fixture(4, 2);
    std::vector<size_t> bindings;
    std::string error;
    const bool valid = WorkbenchFilamentRecipes::stage_targets(staged, {"#123456", "#123456"}, bindings, error, {1,0});
    INFO(error);
    REQUIRE(valid);
    CHECK(bindings == std::vector<size_t>{1,0});
    CHECK(staged.filament_presets.size() == 2);
}

TEST_CASE("automatic recipes fail atomically for incompatible material or temperature", "[PrinterFilamentRecipes]")
{
    using namespace Slic3r;
    const bool different_type = GENERATE(false, true);
    auto staged = printer_filament_fixture(4, 2);
    auto material = staged.filaments.find_preset("Loaded PLA", false)->config;
    if (different_type) material.option<ConfigOptionStrings>("filament_type")->values = {"PETG"};
    else material.option<ConfigOptionInts>("nozzle_temperature")->values = {260};
    staged.filaments.load_preset("", "Other material", material, false);
    staged.filament_presets[1] = "Other material";
    const auto before = staged.project_config;
    const auto names = staged.filament_presets;
    std::vector<size_t> bindings {31};
    std::string error;
    CHECK_FALSE(WorkbenchFilamentRecipes::stage_targets(staged, {"#777777"}, bindings, error));
    CHECK_FALSE(error.empty());
    CHECK(staged.project_config == before);
    CHECK(staged.filament_presets == names);
    CHECK(bindings == std::vector<size_t>{31});
}

TEST_CASE("explicit mixed slot matching preserves groups and survives color trial persistence", "[PrinterFilamentRecipes]")
{
    Slic3r::AI::ColorTrialPersistence::State state;
    state.colors = {{1,0,0}, {0,0,1}};
    state.mapping_colors = state.colors;
    state.semantic_palette = state.colors;
    state.semantic_mapping_palette = state.colors;
    state.count = 2; state.source = 2;
    const auto before = state;
    const std::vector<PreviewPalette::Color> targets {{1,0,0}, {.5f,0,.5f}, {1,0,0}, {.5f,0,.5f}};
    REQUIRE(PrinterFilamentPreview::apply_bound(state, {1,7,1,7}, targets, "printer-with-recipe"));
    CHECK(state.mapping_colors == before.mapping_colors);
    CHECK(state.project_color_slots == std::vector<size_t>{1,7});
    CHECK(state.project_semantic_slots == std::vector<size_t>{1,7});
    Slic3r::AI::ColorTrialPersistence::State restored;
    std::string error;
    REQUIRE(Slic3r::AI::ColorTrialPersistence::decode(Slic3r::AI::ColorTrialPersistence::encode(state, 12, std::string(64,'a')),
        12, std::string(64,'a'), restored, error));
    CHECK(restored.project_color_slots == state.project_color_slots);
    CHECK_FALSE(PrinterFilamentPreview::apply_bound(state, {1}, targets, "stale"));
    CHECK(state.project_color_slots == restored.project_color_slots);
}

TEST_CASE("portrait semantic palette shares one printer slot binding per logical color", "[PrinterFilamentPreview][PostGenerationWorkbench]")
{
    Slic3r::AI::ColorTrialPersistence::State state;
    state.colors = {{1,0,0}, {0,1,0}, {0,0,1}, {1,1,0}, {1,0,1}, {0,1,1}};
    state.mapping_colors = state.colors;
    state.semantic_palette = {{.9f,0,0}, {0,.9f,0}, {0,0,.9f}, {.9f,.9f,0}, {.9f,0,.9f}, {0,.9f,.9f}};
    state.semantic_mapping_palette = state.semantic_palette;
    state.count = 6; state.source = 1; state.enabled = true;
    const std::vector<size_t> bindings {0, 1, 2, 3, 4, 5};
    REQUIRE(PrinterFilamentPreview::apply_bound(state, bindings, state.colors, "four-nozzle-printer"));
    CHECK(state.project_color_slots == bindings);
    CHECK(state.project_semantic_slots == bindings);
    CHECK(state.colors.size() == 6);
    CHECK(state.semantic_palette.size() == 6);
    CHECK(state.semantic_palette == state.colors);
}

TEST_CASE("publication accepts only the checked closed candidate and binds its own hash", "[WorkbenchCandidateAcceptance]")
{
    using namespace Slic3r;
    ScopedTemporaryFile source(".obj"), candidate(".obj");
    auto cube = its_make_cube(10,10,10);
    std::vector<std::array<float,4>> colors(cube.vertices.size(), {1,0,0,1});
    std::string error;
    REQUIRE(AI::write_model_artifact(source.path(), cube, colors, error));
    REQUIRE(AI::write_model_artifact(candidate.path(), cube, colors, error));
    auto repair = inspect_workbench_model(candidate.path());
    repair.source_sha256 = AI::model_artifact_sha256(source.path());
    repair.candidate_sha256 = repair.model_sha256;
    repair.candidate_status = RepairCandidateStatus::Ready;
    repair.before_faces += 2;
    repair.removed_faces = 2;
    repair.reversed_faces = 1;
    auto accepted = inspect_workbench_publication(candidate.path(), source.path(), &repair);
    CHECK(accepted.candidate_status == RepairCandidateStatus::Accepted);
    CHECK(accepted.status == WorkbenchCheckStatus::Normal);
    CHECK(accepted.model_sha256 == repair.candidate_sha256);
    CHECK(accepted.before_faces == repair.before_faces);
    CHECK(accepted.after_faces == cube.indices.size());
    CHECK(accepted.after_vertices == cube.vertices.size());
    CHECK(accepted.removed_faces == 2);
    CHECK(accepted.reversed_faces == 1);
    CHECK_THROWS(inspect_workbench_publication(candidate.path(), source.path(), &repair, [] { return true; }));
    auto stale = repair; stale.source_sha256 = std::string(64,'b');
    CHECK_THROWS(inspect_workbench_publication(candidate.path(), source.path(), &stale));
    { boost::filesystem::ofstream out(candidate.path(), std::ios::app); out << "\n# changed\n"; }
    CHECK_THROWS(inspect_workbench_publication(candidate.path(), source.path(), &repair));
}

namespace {
WorkbenchNativeTopologyCertificate native_publication_proof_fixture(
    const boost::filesystem::path& source, const WorkbenchCheckResult& check)
{
    namespace PP = Slic3r::GUI::WorkbenchArtifacts;
    const auto sha = [](char digit) { return std::string(64, digit); };
    WorkbenchNativeTopologyCertificate proof;
    proof.partition_metadata_path = "native-partition-fixture.json";
    proof.candidate_sha256 = proof.carrier_sha256 = check.model_sha256;
    proof.geometry_id = "native-cube-geometry";
    proof.appearance_id = "original-cube-appearance";
    proof.partition_digest = sha('2');
    proof.face_count = check.before_faces;
    const nlohmann::json bounds {{"minimum", {0.0, 0.0, 0.0}},
        {"maximum", {10.0, 10.0, 10.0}}};
    const nlohmann::json topology {{"open_edges", check.boundary_edges},
        {"nonmanifold_edges", check.nonmanifold_edges},
        {"nonmanifold_vertices", check.nonmanifold_vertices},
        {"degenerate_faces", check.degenerate_faces},
        {"duplicate_faces", check.duplicate_faces},
        {"inconsistent_edges", check.inconsistent_edges},
        {"self_intersections_checked", check.self_intersections_checked},
        {"self_intersects", check.self_intersections != 0}};
    const nlohmann::json native {{"schema", "orca.native-workbench-topology-certificate/v1"},
        {"geometry_id", proof.geometry_id}, {"carrier_sha256", proof.carrier_sha256},
        {"native_mesh_sha256", sha('7')},
        {"partition_digest", proof.partition_digest}, {"coordinate_units", "mm"},
        {"source_bounds_mm", bounds}, {"carrier_bounds_mm", bounds},
        {"topology", topology}, {"sampled_deviation_ratio", 0.0}, {"area_change_ratio", 0.0}};
    proof.topology_hash = Slic3r::AI::beauty_leaf_digest(native.dump());
    proof.native_reference = {{"schema", "orca.native-workbench-partition-reference/v2"},
        {"algorithm", 12}, {"partition_digest", proof.partition_digest},
        {"topology_hash", proof.topology_hash},
        {"source_path", "immutable-source.glb"}, {"source_sha256", sha('1')},
        {"carrier_path", source.generic_string()}, {"carrier_sha256", proof.carrier_sha256},
        {"appearance_path", "original-appearance.obj"}, {"appearance_sha256", sha('5')},
        {"cache_path", "native-workbench-partitions/cache.json"}, {"cache_sha256", sha('6')},
        {"metadata_path", proof.partition_metadata_path},
        {"geometry_id", proof.geometry_id}, {"appearance_id", proof.appearance_id},
        {"coordinate_units", "mm"}, {"source_bounds_mm", bounds}, {"carrier_bounds_mm", bounds},
        {"cache_reference", {{"schema", "orca.native-workbench-partition-cache-reference/v1"},
            {"content_id", sha('6')}, {"partition_digest", proof.partition_digest},
            {"native_mesh_sha256", sha('7')},
            {"geometry_id", proof.geometry_id}, {"face_count", proof.face_count}}}};
    proof.partition_metadata = {{"schema", "orca.native-workbench-partition-commit/v1"},
        {"schema_version", 6}, {"source", "native_workbench_partition"},
        {"transaction_status", "committed"},
        {"source_model", "immutable-source.glb"}, {"source_sha256", sha('1')},
        {"model_path", source.generic_string()}, {"model_sha256", proof.carrier_sha256},
        {"native_portrait_partition", proof.native_reference},
        {"native_portrait_topology_certificate", native},
        {"partition_build_report", {{"schema", "orca.native-workbench-partition-build-report/v1"},
            {"success", true}, {"strict_repair", {{"success", true}, {"canceled", false},
                {"geometry_verified", true}, {"sampled_deviation_ratio", 0.0},
                {"area_change_ratio", 0.0}, {"output_topology", topology}}}}}};
    proof.partition_metadata["workbench_check_certificate"] = PP::encode_workbench_check_certificate(
        check, WorkbenchCheckPurpose::PortraitPostColorReadOnly,
        proof.geometry_id, proof.appearance_id, proof.partition_metadata_path,
        proof.partition_metadata, proof.partition_digest, proof.topology_hash);
    return proof;
}
}

TEST_CASE("Native portrait publication reuses only the complete bound strict certificate",
          "[WorkbenchNativeCertificate][WorkbenchCandidateAcceptance]")
{
    using namespace Slic3r;
    ScopedTemporaryFile source(".obj"), candidate(".obj");
    const auto cube = its_make_cube(10, 10, 10);
    const std::vector<std::array<float, 4>> colors(cube.vertices.size(), {1, 0, 0, 1});
    std::string error;
    REQUIRE(AI::write_model_artifact(source.path(), cube, colors, error));
    REQUIRE(AI::write_model_artifact(candidate.path(), cube, colors, error));
    auto original = inspect_workbench_model(source.path());
    REQUIRE(workbench_topology_safe(original));
    REQUIRE(AI::model_artifact_sha256(candidate.path()) == original.model_sha256);
    original.summary = "Strict native certificate fixture";
    const auto proof = native_publication_proof_fixture(source.path(), original);
    WorkbenchCheckResult decoded;
    std::string rejection;
    const bool valid = decode_native_publication_certificate(
        candidate.path(), source.path(), proof, decoded, rejection);
    INFO(rejection);
    REQUIRE(valid);
    CHECK(rejection.empty());
    CHECK(decoded.before_faces == cube.indices.size());
    CHECK(decoded.before_vertices == cube.vertices.size());
    CHECK(decoded.model_sha256 == original.model_sha256);
    CHECK(workbench_topology_safe(decoded));
    const auto accepted = inspect_workbench_publication(
        candidate.path(), source.path(), nullptr, {}, &proof);
    CHECK(accepted.purpose == WorkbenchCheckPurpose::PortraitPostColorReadOnly);
    CHECK(accepted.summary == original.summary);
    CHECK(accepted.candidate_status == RepairCandidateStatus::None);
    CHECK(accepted.source_sha256 == original.model_sha256);
    CHECK_THROWS(inspect_workbench_publication(
        candidate.path(), source.path(), nullptr, [] { return true; }, &proof));
}

TEST_CASE("Native portrait publication rejects tampering even when full geometry remains safe",
          "[WorkbenchNativeCertificate][WorkbenchCandidateAcceptance]")
{
    using namespace Slic3r;
    ScopedTemporaryFile source(".obj"), candidate(".obj");
    const auto cube = its_make_cube(10, 10, 10);
    const std::vector<std::array<float, 4>> colors(cube.vertices.size(), {1, 0, 0, 1});
    std::string error;
    REQUIRE(AI::write_model_artifact(source.path(), cube, colors, error));
    REQUIRE(AI::write_model_artifact(candidate.path(), cube, colors, error));
    const auto original = inspect_workbench_model(source.path());
    REQUIRE(workbench_topology_safe(original));
    auto proof = native_publication_proof_fixture(source.path(), original);
    WorkbenchCheckResult baseline;
    std::string baseline_rejection;
    const bool baseline_valid = decode_native_publication_certificate(
        candidate.path(), source.path(), proof, baseline, baseline_rejection);
    INFO(baseline_rejection);
    REQUIRE(baseline_valid);
    const auto resign_metadata = [&] {
        proof.partition_metadata["workbench_check_certificate"] =
            WorkbenchArtifacts::encode_workbench_check_certificate(original,
                WorkbenchCheckPurpose::PortraitPostColorReadOnly,
                proof.geometry_id, proof.appearance_id, proof.partition_metadata_path,
                proof.partition_metadata, proof.partition_digest, proof.topology_hash);
    };
    SECTION("one appended byte changes candidate identity") {
        boost::filesystem::ofstream output(candidate.path(), std::ios::binary | std::ios::app);
        output.put('\n'); output.close();
        REQUIRE(output.good());
        CHECK(AI::model_artifact_sha256(candidate.path()) != proof.candidate_sha256);
    }
    SECTION("expected candidate digest changes") {
        proof.candidate_sha256 = std::string(64, 'a');
    }
    SECTION("expected partition digest changes") {
        proof.partition_digest = std::string(64, 'a');
    }
    SECTION("expected topology identity changes") {
        proof.topology_hash = std::string(64, 'a');
    }
    SECTION("expected geometry changes") {
        proof.geometry_id = "foreign-geometry";
    }
    SECTION("expected original appearance changes") {
        proof.appearance_id = "foreign-appearance";
    }
    SECTION("commit partition differs from the trusted native reference") {
        proof.partition_metadata["native_portrait_partition"]["partition_digest"] = std::string(64, 'a');
    }
    SECTION("metadata changes after the workbench certificate is issued") {
        proof.partition_metadata["extra_after_signing"] = true;
    }
    SECTION("native topology certificate changes") {
        proof.partition_metadata["native_portrait_topology_certificate"]["topology"]["open_edges"] = 1;
    }
    SECTION("strict output disagrees despite a valid workbench metadata certificate") {
        proof.partition_metadata["partition_build_report"]["strict_repair"]["output_topology"]["open_edges"] = 1;
        resign_metadata();
    }
    SECTION("strict geometry is unverified despite a valid workbench metadata certificate") {
        proof.partition_metadata["partition_build_report"]["strict_repair"]["geometry_verified"] = false;
        resign_metadata();
    }
    WorkbenchCheckResult decoded;
    std::string rejection;
    CHECK_FALSE(decode_native_publication_certificate(
        candidate.path(), source.path(), proof, decoded, rejection));
    CHECK_FALSE(rejection.empty());
    // Identity rejection must survive the fallback's successful geometry check.
    REQUIRE(workbench_topology_safe(inspect_workbench_model(candidate.path())));
    CHECK_THROWS(inspect_workbench_publication(
        candidate.path(), source.path(), nullptr, {}, &proof));
}

TEST_CASE("Ordinary publication without a native certificate still blocks self intersections",
          "[WorkbenchNativeCertificate][WorkbenchCandidateAcceptance]")
{
    using namespace Slic3r;
    ScopedTemporaryFile artifact(".obj");
    auto crossing = its_make_cube(10, 10, 10);
    auto second = its_make_cube(10, 10, 10);
    for (auto& vertex : second.vertices) vertex += Vec3f(5, 4, 3);
    its_merge(crossing, second);
    const std::vector<std::array<float, 4>> colors(crossing.vertices.size(), {1, 0, 0, 1});
    std::string error;
    REQUIRE(AI::write_model_artifact(artifact.path(), crossing, colors, error));
    const auto checked = inspect_workbench_model(artifact.path());
    CHECK(checked.boundary_edges == 0);
    CHECK(checked.nonmanifold_edges == 0);
    REQUIRE(checked.self_intersections_checked);
    CHECK(checked.self_intersections > 0);
    CHECK_FALSE(workbench_topology_safe(checked));
    CHECK_THROWS(inspect_workbench_publication(artifact.path(), artifact.path(), nullptr));
}

TEST_CASE("A real native portrait carrier replays its original strict publication certificate",
          "[.PortraitNativeCertificateReplay]")
{
    using namespace Slic3r;
    const char* metadata_name = std::getenv("ORCASLICER_PORTRAIT_NATIVE_METADATA");
    REQUIRE(metadata_name);
    boost::filesystem::ifstream input(boost::filesystem::path(metadata_name), std::ios::binary);
    REQUIRE(input.good());
    WorkbenchNativeTopologyCertificate proof;
    proof.partition_metadata = nlohmann::json::parse(input);
    proof.native_reference = proof.partition_metadata.at("native_portrait_partition");
    const auto& reference = proof.native_reference;
    proof.partition_metadata_path = reference.at("metadata_path").get<std::string>();
    CHECK(WorkbenchArtifacts::same_model_path(proof.partition_metadata_path, metadata_name));
    const boost::filesystem::path source(reference.at("carrier_path").get<std::string>());
    const char* candidate_name = std::getenv("ORCASLICER_PORTRAIT_NATIVE_CANDIDATE");
    const auto candidate = candidate_name ? boost::filesystem::path(candidate_name) : source;
    proof.candidate_sha256 = AI::model_artifact_sha256(candidate);
    proof.carrier_sha256 = reference.at("carrier_sha256").get<std::string>();
    proof.geometry_id = reference.at("geometry_id").get<std::string>();
    proof.appearance_id = reference.at("appearance_id").get<std::string>();
    proof.partition_digest = reference.at("partition_digest").get<std::string>();
    proof.topology_hash = reference.at("topology_hash").get<std::string>();
    proof.face_count = reference.at("cache_reference").at("face_count").get<size_t>();
    const auto accepted = inspect_workbench_publication(candidate, source, nullptr, {}, &proof);
    CHECK(workbench_topology_safe(accepted));
    CHECK(accepted.purpose == WorkbenchCheckPurpose::PortraitPostColorReadOnly);
    CHECK(accepted.before_faces == proof.face_count);
    CHECK(accepted.model_sha256 == proof.carrier_sha256);
    WorkbenchCheckResult rejected;
    std::string rejection;
    auto changed_proof = proof;
    changed_proof.partition_digest = std::string(64, 'a');
    CHECK_FALSE(decode_native_publication_certificate(candidate, source, changed_proof, rejected, rejection));
    changed_proof = proof;
    changed_proof.candidate_sha256 = std::string(64, 'a');
    CHECK_FALSE(decode_native_publication_certificate(candidate, source, changed_proof, rejected, rejection));
    ScopedTemporaryFile changed_bytes(".obj");
    boost::filesystem::copy_file(candidate, changed_bytes.path());
    {
        boost::filesystem::ofstream output(changed_bytes.path(), std::ios::binary | std::ios::app);
        output.put('\n'); output.close();
        REQUIRE(output.good());
    }
    CHECK_FALSE(decode_native_publication_certificate(changed_bytes.path(), source, proof, rejected, rejection));
    CHECK_THROWS(inspect_workbench_publication(changed_bytes.path(), source, nullptr, {}, &proof));
}

TEST_CASE("existing legal recipes refresh estimated colors and retain slot identities", "[PrinterFilamentRecipes]")
{
    using namespace Slic3r;
    auto draft = printer_filament_fixture(4, 4);
    const auto estimated = blend_color_multi({"#FF0000", "#0000FF"}, {50,50});
    draft.project_config.option<ConfigOptionStrings>("filament_colour")->values = {"#FF0000", "#0000FF", "#876543", estimated};
    for (size_t i : {2u, 3u}) {
        draft.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[i] = true;
        draft.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[i] = "1,2";
        draft.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[i] = "0.5,0.5";
    }
    REQUIRE(WorkbenchFilamentRecipes::valid_recipe(draft, 2));
    auto expected = draft.project_config;
    expected.option<ConfigOptionStrings>("filament_colour")->values[2] = estimated;
    expected.option<ConfigOptionStrings>("filament_multi_colour")->values[2] = estimated;
    std::vector<size_t> bindings;
    std::string error;
    REQUIRE(WorkbenchFilamentRecipes::stage_targets(draft, {estimated, estimated}, bindings, error, {2,3}));
    CHECK(bindings == std::vector<size_t>{2,3});
    CHECK(draft.project_config == expected);
    CHECK(draft.filament_presets.size() == 4);
}

TEST_CASE("color card imports grow physical slots to the entire ordered palette", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    const size_t nozzles = 1u;
    const size_t before = GENERATE(4u, 5u, 6u);
    const size_t colors = GENERATE(6u, 8u, 32u);
    auto live = printer_filament_fixture(nozzles, std::max(nozzles, before));
    const auto names = live.filament_presets;
    const auto project = live.project_config;
    auto draft = live;
    auto pack = filament_import_card(colors);
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, pack, changes, error));
    const auto state = PrinterFilamentConfig::capture(draft);
    REQUIRE(state.ready);
    REQUIRE(state.physical_count == colors);
    REQUIRE(state.slots.size() == colors);
    for (size_t i = 0; i < colors; ++i) {
        CHECK(state.slots[i].slot == i);
        CHECK(state.slots[i].color == pack.colors[i]);
        CHECK(state.slots[i].preset == "Loaded PLA");
    }
    CHECK(PrinterFilamentSlotRemap::validate(changes, names.size(), colors));
    CHECK(live.project_config == project);
    CHECK(live.filament_presets == names);
}

TEST_CASE("color card imports normalize restored appearance arrays without changing the live project", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(6, 6);
    const char* key = GENERATE("filament_multi_colour", "filament_colour_type");
    const size_t retained = GENERATE(0u, 1u, 3u);
    live.project_config.option<ConfigOptionStrings>(key)->values.resize(retained);
    const auto project = live.project_config;
    const auto names = live.filament_presets;
    const auto pack = filament_import_card(6);
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    INFO(key);
    INFO(retained);
    INFO(error);
    REQUIRE(PrinterFilamentConfig::stage_workbench_color_pack_import(live, pack, staged, error));
    REQUIRE(staged.configuration);
    CHECK(staged.bindings == std::vector<size_t>{0, 1, 2, 3, 4, 5});
    CHECK(staged.changes.empty());
    CHECK(staged.configuration->project_config.option<ConfigOptionStrings>("filament_multi_colour")->values == pack.colors);
    CHECK(staged.configuration->project_config.option<ConfigOptionStrings>("filament_colour_type")->values ==
        std::vector<std::string>(6, "1"));
    CHECK(ProjectConfigRestore::validate(staged.configuration->project_config,
        staged.configuration->filament_presets, *staged.configuration, error));
    CHECK(live.project_config == project);
    CHECK(live.filament_presets == names);
}

TEST_CASE("color card imports shrink extra slots and allow idle nozzles", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    const size_t nozzles = GENERATE(1u, 4u, 6u);
    const size_t colors = GENERATE(2u, 4u, 6u);
    auto live = printer_filament_fixture(nozzles, 8);
    auto draft = live;
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    size_t choices = 0;
    INFO(error);
    INFO(nozzles);
    INFO(colors);
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(colors), changes, error,
        [&](const auto& source, const auto& targets) -> std::optional<size_t> {
            CHECK(source.removable);
            ++choices;
            return targets.front().slot;
        }));
    const auto state = PrinterFilamentConfig::capture(draft);
    CHECK(state.ready);
    CHECK(state.physical_count == std::min(nozzles > 1 ? nozzles : size_t(32), colors));
    CHECK(choices == 8 - std::min(nozzles > 1 ? nozzles : size_t(32), colors));
    CHECK(PrinterFilamentSlotRemap::validate(changes, 8, draft.filament_presets.size()));
    CHECK(live.filament_presets.size() == 8);
}

TEST_CASE("switching an over-capacity color card keeps total slots equal to card colors", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    auto draft = printer_filament_fixture(4, 4);
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(6), changes, error));
    auto state = PrinterFilamentConfig::capture(draft);
    INFO(error);
    REQUIRE(state.ready);
    CHECK(state.physical_count == 4);
    CHECK(state.mixed.size() == 2);
    CHECK(draft.filament_presets.size() == 6);

    changes.clear();
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(4), changes, error));
    state = PrinterFilamentConfig::capture(draft);
    INFO(error);
    REQUIRE(state.ready);
    CHECK(state.physical_count == 4);
    CHECK(state.mixed.empty());
    CHECK(draft.filament_presets.size() == 4);
    CHECK(PrinterFilamentSlotRemap::validate(changes, 6, 4));
}

TEST_CASE("color card cleanup compacts retained mixed recipes in their native order", "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto draft = printer_filament_fixture(4, 7);
    for (size_t slot = 4; slot < 7; ++slot) {
        draft.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[slot] = true;
        draft.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[slot] = "1,2";
        draft.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[slot] = "0.5,0.5";
        draft.project_config.option<ConfigOptionStrings>("filament_colour")->values[slot] = "#8A6A5A";
        draft.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values[slot] = "#8A6A5A";
    }
    std::vector<size_t> bindings {0, 1, 2, 3, 6};
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::trim_unused_mixed_slots(draft, bindings, 5, changes, error));
    INFO(error);
    REQUIRE(draft.filament_presets.size() == 5);
    CHECK(draft.is_mixed_filament(4));
    CHECK(std::find(bindings.begin(), bindings.end(), 4) != bindings.end());
    REQUIRE(changes.size() == 2);
    CHECK(changes.front().removed == 5);
    CHECK(changes.back().removed == 4);
    CHECK(PrinterFilamentSlotRemap::validate(changes, 7, 5));
}

TEST_CASE("printer palette cleanup retains a mixed binding in addition to all physical slots", "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto draft = printer_filament_fixture(4, 6);
    for (size_t slot = 4; slot < 6; ++slot) {
        draft.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[slot] = true;
        draft.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[slot] = "1,2";
        draft.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[slot] = "0.5,0.5";
        draft.project_config.option<ConfigOptionStrings>("filament_colour")->values[slot] = "#8A6A5A";
        draft.project_config.option<ConfigOptionStrings>("filament_multi_colour")->values[slot] = "#8A6A5A";
    }
    std::vector<size_t> bindings {0, 1, 2, 5};
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::trim_unused_mixed_slots(draft, bindings, 4, changes, error));
    INFO(error);
    const auto state = PrinterFilamentConfig::capture(draft);
    CHECK(state.physical_count == 4);
    REQUIRE(state.mixed.size() == 1);
    CHECK(state.mixed.front().slot == 4);
    CHECK(draft.filament_presets.size() == 5);
    CHECK(bindings == std::vector<size_t>{0, 1, 2, 4});
    REQUIRE(changes.size() == 1);
    CHECK(changes.front().removed == 4);
    CHECK(PrinterFilamentSlotRemap::validate(changes, 6, 5));
}

TEST_CASE("printer palette application trims surplus physical slots before mixed cleanup", "[PrinterFilamentImport][PrinterFilamentRecipes][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto draft = printer_filament_fixture(4, 6);
    std::vector<size_t> bindings {0, 1, 2, 3};
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::trim_unused_physical_slots(draft, bindings, 4, changes, error));
    INFO(error);
    CHECK(PrinterFilamentConfig::capture(draft).physical_count == 4);
    CHECK(draft.filament_presets.size() == 4);
    CHECK(PrinterFilamentSlotRemap::validate(changes, 6, 4));
}

TEST_CASE("cancelled or invalid card reductions preserve the entire draft and its pending changes", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    auto draft = printer_filament_fixture(4, 8);
    const auto project = draft.project_config;
    const auto names = draft.filament_presets;
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    size_t choices = 0;
    CHECK_FALSE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(4), changes, error,
        [&](const auto&, const auto& targets) -> std::optional<size_t> {
            if (++choices == 2) return std::nullopt;
            return targets.front().slot;
        }));
    CHECK(choices == 2);
    CHECK(draft.project_config == project);
    CHECK(draft.filament_presets == names);
    CHECK(changes.empty());
    CHECK_FALSE(error.empty());
    CHECK_FALSE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(4), changes, error,
        [](const auto&, const auto&) -> std::optional<size_t> { return 999; }));
    CHECK(draft.project_config == project);
    CHECK(draft.filament_presets == names);
}

TEST_CASE("virtual mixtures keep their identities and do not consume card colors", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(1, 6);
    live.project_config.option<ConfigOptionBools>("filament_is_mixed")->values.back() = true;
    live.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values.back() = "1,5";
    live.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values.back() = "0.5,0.5";
    auto draft = live;
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(8), changes, error));
    CHECK(PrinterFilamentConfig::capture(draft).physical_count == 8);
    CHECK(draft.filament_presets.size() == 8);
    CHECK_FALSE(draft.is_mixed_filament(7));
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(4), changes, error,
        [](const auto&, const auto& targets) -> std::optional<size_t> { return targets.back().slot; }));
    CHECK(PrinterFilamentConfig::capture(draft).physical_count == 4);
    CHECK(draft.filament_presets.size() == 4);
    CHECK_FALSE(draft.is_mixed_filament(3));
    CHECK(PrinterFilamentSlotRemap::validate(changes, 6, 4));

    draft = live;
    changes.clear();
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(32), changes, error));
    const auto full = PrinterFilamentConfig::capture(draft);
    REQUIRE(full.ready);
    CHECK(full.physical_count == 32);
    CHECK(full.mixed.empty());
    CHECK(draft.filament_presets.size() == 32);
    CHECK(PrinterFilamentSlotRemap::validate(changes, 6, 32));
}

TEST_CASE("card import leaves missing or incompatible material choices pending without dropping colors", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto draft = printer_filament_fixture(1, 5);
    auto incompatible = draft.filaments.find_preset("Loaded PLA", false)->config;
    draft.filaments.load_preset("", "Incompatible PLA", incompatible, false);
    draft.filaments.find_preset("Incompatible PLA", false)->is_compatible = false;
    auto pack = filament_import_card(6);
    pack.presets = {"Loaded PLA", "missing", "Incompatible PLA", "Loaded PLA", "Loaded PLA", "Loaded PLA"};
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, pack, changes, error));
    const auto state = PrinterFilamentConfig::capture(draft);
    CHECK_FALSE(state.ready);
    CHECK(state.physical_count == 6);
    for (size_t i = 0; i < 6; ++i) CHECK(state.slots[i].color == pack.colors[i]);
    CHECK(state.slots[1].preset.empty());
    CHECK(state.slots[2].preset.empty());
    draft.filament_presets[1] = "Loaded PLA";
    draft.filament_presets[2] = "Loaded PLA";
    CHECK(PrinterFilamentConfig::capture(draft).ready);
}

TEST_CASE("successive card imports replay additions and deletions through object painting and plate references", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto draft = printer_filament_fixture(1, 8);
    draft.project_config.option<ConfigOptionBools>("filament_is_mixed")->values[7] = true;
    draft.project_config.option<ConfigOptionStrings>("filament_mixed_components")->values[7] = "1,7";
    draft.project_config.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values[7] = "0.5,0.5";
    const auto mixed = draft.project_config.option<ConfigOptionBools>("filament_is_mixed")->values;
    Model model;
    auto* object = model.add_object();
    auto* volume = object->add_volume(TriangleMesh(its_make_cube(10,10,10)));
    object->config.set("extruder", 7);
    volume->config.set("extruder", 8);
    TriangleSelector selector(volume->mesh());
    selector.set_facet(0, EnforcerBlockerType::Extruder7);
    selector.set_facet(1, EnforcerBlockerType::Extruder8);
    volume->mmu_segmentation_facets.set(selector);
    const auto vertices = volume->mesh().its.vertices;
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    auto choose = [](const auto&, const auto& targets) -> std::optional<size_t> { return targets.back().slot; };
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(4), changes, error, choose));
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(8), changes, error, choose));
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, filament_import_card(6), changes, error, choose));
    REQUIRE(PrinterFilamentSlotRemap::validate(changes, 8, 6));
    PrinterFilamentSlotRemap::prepare(model, changes, 8, mixed);
    CHECK(object->config.opt_int("extruder") == 4);
    CHECK(volume->config.opt_int("extruder") == 1);
    TriangleSelector painted(volume->mesh());
    painted.deserialize(volume->mmu_segmentation_facets.get_data());
    CHECK_FALSE(painted.get_facets(EnforcerBlockerType::Extruder4).indices.empty());
    CHECK_FALSE(painted.get_facets(EnforcerBlockerType::Extruder1).indices.empty());
    CHECK(painted.get_facets(EnforcerBlockerType::Extruder8).indices.empty());
    CHECK(volume->mesh().its.vertices == vertices);
    DynamicPrintConfig plate;
    plate.set_key_value("first_layer_print_sequence", new ConfigOptionInts({1,2,3,4,5,6,7,8}));
    for (const auto& change : changes) PrinterFilamentSlotRemap::plate_config(plate, change);
    auto sequence = plate.option<ConfigOptionInts>("first_layer_print_sequence")->values;
    std::sort(sequence.begin(), sequence.end());
    CHECK(sequence == std::vector<int>{1,2,3,4,5,6});
}

TEST_CASE("returning to an identical filament card can still change model references", "[PrinterFilamentImport][PostGenerationWorkbench]")
{
    using namespace Slic3r;
    auto live = printer_filament_fixture(1, 8);
    const auto full_card = capture_current_filament_color_pack(live);
    auto shorter = full_card;
    shorter.colors.resize(4); shorter.labels.resize(4); shorter.presets.resize(4);
    shorter.multi_colors.resize(4); shorter.color_types.resize(4);
    auto draft = live;
    std::vector<PrinterFilamentConfig::SlotChange> changes;
    std::string error;
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, shorter, changes, error,
        [](const auto&, const auto& targets) -> std::optional<size_t> { return targets.back().slot; }));
    REQUIRE(PrinterFilamentConfig::import_color_pack(draft, full_card, changes, error));
    REQUIRE(draft.project_config == live.project_config);
    REQUIRE(draft.filament_presets == live.filament_presets);
    CHECK_FALSE(UndoRedo::ProjectConfigUndo::Change::capture(live.project_config, live.filament_presets,
        draft.project_config, draft.filament_presets));
    Model model;
    auto* object = model.add_object();
    object->add_volume(TriangleMesh(its_make_cube(10,10,10)));
    object->config.set("extruder", 7);
    REQUIRE(PrinterFilamentSlotRemap::validate(changes, 8, 8));
    PrinterFilamentSlotRemap::prepare(model, changes, 8, {});
    CHECK(object->config.opt_int("extruder") == 4);
}

namespace {
struct NativeImportTestDirectory {
    boost::filesystem::path path = boost::filesystem::temp_directory_path() /
        boost::filesystem::unique_path("orca-native-import-%%%%-%%%%");
    NativeImportTestDirectory() { boost::filesystem::create_directories(path); }
    ~NativeImportTestDirectory() {
        boost::system::error_code ignored;
        boost::filesystem::remove_all(path, ignored);
    }
};

struct NativeImportFixture {
    NativeImportTestDirectory directory;
    boost::filesystem::path source = directory.path / "immutable-source.obj";
    boost::filesystem::path appearance = directory.path / "original-appearance.obj";
    boost::filesystem::path carrier = directory.path / "native-carrier.obj";
    boost::filesystem::path metadata = directory.path / "native-carrier.json";
    boost::filesystem::path cache = directory.path / "cache";
    indexed_triangle_set original = Slic3r::its_make_cube(10, 10, 10);
    Slic3r::TriangleMesh carrier_mesh;
    Slic3r::AI::ModelImportRequest request;
    nlohmann::json reference, commit, cache_reference, saved_color_contracts;
    std::shared_ptr<PortraitColorBlocks::Result> color_blocks;

    explicit NativeImportFixture(bool original_color_seams = false)
    {
        using namespace Slic3r;
        namespace NP = NativePortrait;
        PaintedMesh painted;
        for (const auto& vertex : original.vertices)
            painted.vertices.push_back({vertex.x(), vertex.y(), vertex.z()});
        for (const auto& face : original.indices)
            painted.indices.push_back({face[0], face[1], face[2]});
        painted.cluster_colors = {{220,160,120}, {35,30,25}};
        for (size_t face = 0; face < painted.indices.size(); ++face)
            painted.face_colors.push_back(painted.cluster_colors[face % 2]);
        const auto partition = NP::finalize_native_portrait_partition(std::move(painted));
        REQUIRE(partition.valid());
        REQUIRE(partition.painted.indices.size() == original.indices.size());
        for (size_t face = 0; face < original.indices.size(); ++face)
            for (size_t corner = 0; corner < 3; ++corner)
                REQUIRE(partition.painted.indices[face][corner] == original.indices[face][corner]);
        REQUIRE(partition.painted.vertices.size() == original.vertices.size());
        for (size_t vertex = 0; vertex < original.vertices.size(); ++vertex)
            REQUIRE(std::memcmp(partition.painted.vertices[vertex].data(),
                original.vertices[vertex].data(), 3 * sizeof(float)) == 0);
        const auto bounds = NP::native_workbench_bounds(original);
        std::string error, carrier_sha256;
        const std::vector<std::array<float, 4>> colors(original.vertices.size(), {1, 0, 0, 1});
        if (original_color_seams) {
            indexed_triangle_set original_with_seams;
            std::vector<RGBA> original_colors;
            for (size_t face = 0; face < original.indices.size(); ++face) {
                const int first = int(original_with_seams.vertices.size());
                for (int vertex : original.indices[face]) {
                    original_with_seams.vertices.push_back(original.vertices[vertex]);
                    original_colors.push_back({float(face) / float(original.indices.size()), 0.f, 1.f, 1.f});
                }
                original_with_seams.indices.emplace_back(first, first + 1, first + 2);
            }
            REQUIRE(AI::write_model_artifact(source, original_with_seams, original_colors, error));
            const auto hash = AI::model_artifact_sha256(source);
            const OriginalAppearanceReference inherited {AI::canonical_model_path(source), hash,
                AI::SurfaceSelectionPersistence::topology_fingerprint(original_with_seams), AI::canonical_model_path(source), hash};
            WorkbenchRepairStaging staging(directory.path);
            indexed_triangle_set palette_mesh;
            std::vector<RGBA> palette_colors;
            REQUIRE(NP::native_portrait_color_carrier(partition, palette_mesh, palette_colors, error));
            const auto mapped = stage_workbench_candidate_appearance(staging, palette_mesh, palette_colors,
                inherited, appearance, directory.path, carrier_sha256);
            REQUIRE(palette_mesh.vertices.size() == original_with_seams.vertices.size());
            staging.publish(staging.appearance(), appearance, mapped.carrier_sha256, {});
            staging.publish(staging.model(), carrier, carrier_sha256, {});
            staging.keep_published();
        } else {
            REQUIRE(AI::write_model_artifact(source, original, colors, error));
            REQUIRE(AI::write_model_artifact(appearance, original, colors, error));
            REQUIRE(NP::write_native_portrait_carrier(carrier, partition, bounds, carrier_sha256, error));
        }
        ObjInfo obj;
        REQUIRE(AI::load_model_artifact(carrier, carrier_mesh, obj, error));
        REQUIRE(its_num_open_edges(carrier_mesh.its) > 0);
        REQUIRE(carrier_mesh.its.indices.size() == original.indices.size());
        cache_reference = NP::save_native_portrait_partition_cache(partition, cache);

        auto strict = inspect_workbench_mesh(TriangleMesh(original));
        REQUIRE(workbench_topology_safe(strict));
        strict.model_sha256 = strict.source_sha256 = carrier_sha256;
        auto proof = native_publication_proof_fixture(carrier, strict);
        proof.partition_metadata_path = metadata.generic_string();
        proof.geometry_id = partition.geometry_id;
        proof.appearance_id = AI::beauty_leaf_digest("native import appearance fixture");
        // Generate the same v12 contracts that a real saved workbench version
        // publishes. A hand-written empty contract would bypass this regression.
        namespace SC = AI::SemanticColoring;
        namespace PC = PortraitColorBlocks;
        SC::MeshSnapshot semantic_source;
        semantic_source.mesh = original;
        semantic_source.geometry_id = partition.geometry_id;
        semantic_source.content_id = proof.appearance_id;
        for (const auto& color : partition.painted.face_colors)
            semantic_source.face_colors.push_back({float(color[0]) / 255.f,
                float(color[1]) / 255.f, float(color[2]) / 255.f, 1.f});
        SC::Analysis analysis;
        analysis.geometry_id = semantic_source.geometry_id;
        analysis.content_id = semantic_source.content_id;
        analysis.signature = AI::beauty_leaf_digest("native reopen semantic fixture");
        analysis.face_labels.assign(original.indices.size(), SC::Label::Unknown);
        analysis.face_confidence.assign(original.indices.size(), .95f);
        PC::Input color_input {semantic_source, analysis};
        color_input.strategy = PC::Strategy::ColorRegionMajorityV2;
        color_input.native_partition = &partition;
        color_input.targets = {{220.f / 255.f, 160.f / 255.f, 120.f / 255.f},
            {35.f / 255.f, 30.f / 255.f, 25.f / 255.f},
            {.94f, .94f, .91f}, {.67f, .18f, .22f}, {.20f, .40f, .80f}};
        color_input.intermediate_palette = color_input.mapping = color_input.targets;
        color_input.final_color_count = color_input.targets.size();
        const auto blocks = PC::build(color_input);
        REQUIRE(blocks);
        color_blocks = blocks;
        saved_color_contracts = PC::encode(*blocks);
        for (size_t face = 0; face < original.indices.size(); ++face)
            REQUIRE(saved_color_contracts.at("final_slot_binding").at("regions")
                .at(partition.face_region_ids[face]).at("slot").get<size_t>() == face % 2);
        proof.partition_digest = partition.partition_digest;
        auto topology = proof.partition_metadata.at("native_portrait_topology_certificate");
        topology["geometry_id"] = proof.geometry_id;
        topology["partition_digest"] = proof.partition_digest;
        topology["native_mesh_sha256"] = cache_reference.at("native_mesh_sha256");
        topology["source_bounds_mm"] = topology["carrier_bounds_mm"] = NP::encode_native_workbench_bounds(bounds);
        proof.topology_hash = AI::beauty_leaf_digest(topology.dump());
        reference = proof.native_reference;
        reference["partition_digest"] = proof.partition_digest;
        reference["topology_hash"] = proof.topology_hash;
        reference["geometry_id"] = proof.geometry_id;
        reference["appearance_id"] = proof.appearance_id;
        reference["source_path"] = source.generic_string();
        reference["source_sha256"] = AI::model_artifact_sha256(source);
        reference["appearance_path"] = appearance.generic_string();
        reference["appearance_sha256"] = AI::model_artifact_sha256(appearance);
        reference["cache_reference"] = cache_reference;
        reference["cache_sha256"] = cache_reference.at("content_id");
        reference["cache_path"] = (cache /
            (cache_reference.at("content_id").get<std::string>() + ".json")).generic_string();
        reference["metadata_path"] = metadata.generic_string();
        reference["source_bounds_mm"] = reference["carrier_bounds_mm"] = NP::encode_native_workbench_bounds(bounds);
        commit = proof.partition_metadata;
        commit["schema_version"] = 6;
        commit["source"] = "native_workbench_partition";
        commit["source_model"] = source.generic_string();
        commit["source_sha256"] = reference.at("source_sha256");
        commit["native_portrait_partition"] = reference;
        commit["native_portrait_topology_certificate"] = topology;
        commit["workbench_check_certificate"] = WorkbenchArtifacts::encode_workbench_check_certificate(
            strict, WorkbenchCheckPurpose::PortraitPostColorReadOnly, proof.geometry_id,
            proof.appearance_id, metadata.generic_string(), commit, proof.partition_digest, proof.topology_hash);
        { boost::filesystem::ofstream output(metadata, std::ios::binary); output << commit.dump(); }
        request.artifact.local_path = carrier;
        request.artifact.format = "obj";
        request.color_mode = AI::ImportColorMode::NativeMatch;
        request.face_color_geometry_id = proof.geometry_id;
        request.topology_check_sha256 = carrier_sha256;
        AI::ModelMatchedColors matched;
        matched.source_sha256 = carrier_sha256;
        matched.geometry_id = proof.geometry_id;
        matched.palette = {{0, "#DCA078", "PLA", true}, {1, "#231E19", "PLA", true}};
        for (size_t face = 0; face < original.indices.size(); ++face) matched.face_slots.push_back(face % 2);
        REQUIRE(matched.valid());
        request.matched_colors = std::move(matched);
        request.native_portrait_partition_references = {cache_reference};
        freeze_native_import_topology_proof(request, reference, commit.at("workbench_check_certificate"));
        REQUIRE(request.native_portrait_partition_references.front().contains("import_topology_proof"));
    }

    void save_and_reopen(bool restore_archived_cache)
    {
        using namespace Slic3r;
        namespace NP = NativePortrait;
        const auto library = directory.path / "models";
        const auto downloads = library / "downloads";
        boost::filesystem::create_directories(downloads);
        const auto saved_source = downloads / "partition-source.obj";
        boost::filesystem::copy_file(carrier, saved_source);
        const auto saved_carrier = downloads / "saved-native.obj";
        boost::filesystem::copy_file(carrier, saved_carrier);
        carrier = saved_carrier;
        metadata = downloads / "saved-native.json";
        reference["carrier_path"] = carrier.generic_string();
        reference["metadata_path"] = metadata.generic_string();
        if (restore_archived_cache) {
            const auto auxiliaries = directory.path / "project-auxiliaries";
            NP::archive_native_portrait_partitions({cache_reference}, cache, auxiliaries);
            const auto previous_cache_file = cache /
                (cache_reference.at("content_id").get<std::string>() + ".json");
            cache = directory.path / "reopened-project" / "native-cache";
            REQUIRE(NP::restore_native_portrait_partition_archive(auxiliaries, cache) == 1);
            // All files belong to this temporary fixture. Making the prior
            // address unavailable proves reopen uses the newly restored cache.
            boost::filesystem::rename(previous_cache_file,
                previous_cache_file.parent_path() / "previous-cache-evidence.json");
            reference["cache_path"] = (cache /
                (cache_reference.at("content_id").get<std::string>() + ".json")).generic_string();
        }
        WorkbenchCheckResult strict;
        REQUIRE(WorkbenchArtifacts::decode_workbench_check_certificate(commit.at("workbench_check_certificate"), strict));
        commit.erase("schema");
        commit.erase("transaction_status");
        commit.erase("portrait_print_id");
        commit["schema_version"] = 4;
        commit["source"] = "local_finishing";
        commit["job_id"] = "finish-native-saved-fixture";
        commit["model_path"] = carrier.lexically_relative(library).generic_string();
        commit["source_model"] = saved_source.lexically_relative(library).generic_string();
        commit["source_sha256"] = AI::model_artifact_sha256(saved_source);
        commit["native_portrait_partition"] = reference;
        commit["applied_printer_filament_match"] = AI::encode_model_matched_colors(*request.matched_colors);
        for (const auto* contract : {"region_semantics", "native_color_reduction", "final_slot_binding"})
            commit[contract] = saved_color_contracts.at(contract);
        commit["post_color_check"] = {{"schema", "orca.portrait-post-color-check/v1"},
            {"status", "normal"}, {"model_sha256", reference.at("carrier_sha256")},
            {"geometry_id", reference.at("geometry_id")},
            {"partition_digest", reference.at("partition_digest")},
            {"topology_hash", reference.at("topology_hash")},
            {"faces", strict.before_faces}, {"vertices", strict.before_vertices},
            {"boundary_edges", strict.boundary_edges}, {"boundary_loops", strict.boundary_loops},
            {"boundary_loop_sizes", strict.boundary_loop_sizes},
            {"nonmanifold_edges", strict.nonmanifold_edges},
            {"nonmanifold_vertices", strict.nonmanifold_vertices},
            {"degenerate_faces", strict.degenerate_faces}, {"duplicate_faces", strict.duplicate_faces},
            {"inconsistent_edges", strict.inconsistent_edges},
            {"isolated_components", strict.isolated_components}, {"small_faces", strict.small_faces},
            {"self_intersections_checked", strict.self_intersections_checked},
            {"self_intersections", strict.self_intersections}, {"issue_faces", nlohmann::json::array()}};
        commit["workbench_check_certificate"] = WorkbenchArtifacts::encode_workbench_check_certificate(
            strict, WorkbenchCheckPurpose::PortraitPostColorReadOnly,
            reference.at("geometry_id").get<std::string>(), reference.at("appearance_id").get<std::string>(),
            metadata.generic_string(), commit, reference.at("partition_digest").get<std::string>(),
            reference.at("topology_hash").get<std::string>());
        { boost::filesystem::ofstream output(metadata, std::ios::binary); output << commit.dump(); }
        request = reopened_request();
    }

    Slic3r::AI::ModelImportRequest reopened_request() const
    {
        using namespace Slic3r;
        nlohmann::json saved;
        { boost::filesystem::ifstream input(metadata, std::ios::binary);
          REQUIRE(input.good()); saved = nlohmann::json::parse(input); }
        // Match the panel checkpoint restoration before authorizing import.
        // The current preview's identity and file path are independent inputs;
        // reading a saved reference alone must not confer native authority.
        nlohmann::json native;
        REQUIRE(restorable_native_partition_metadata_matches(saved, metadata, carrier,
            AI::model_artifact_sha256(carrier), reference.at("geometry_id").get<std::string>(),
            reference.at("appearance_id").get<std::string>(), native));
        REQUIRE(native == reference);
        AI::ModelImportRequest reopened;
        reopened.artifact.local_path = native.at("carrier_path").get<std::string>();
        reopened.artifact.format = "obj";
        reopened.color_mode = AI::ImportColorMode::NativeMatch;
        reopened.face_color_geometry_id = native.at("geometry_id").get<std::string>();
        reopened.topology_check_sha256 = native.at("carrier_sha256").get<std::string>();
        reopened.native_repair_before_slice = false;
        reopened.use_saved_printer_match = true;
        AI::ModelMatchedColors matched;
        std::string error;
        INFO(error);
        REQUIRE(AI::decode_model_matched_colors(saved.at("applied_printer_filament_match"), matched, error));
        REQUIRE(matched.valid());
        REQUIRE(matched.source_sha256 == reopened.topology_check_sha256);
        REQUIRE(matched.geometry_id == reopened.face_color_geometry_id);
        reopened.matched_colors = std::move(matched);
        reopened.native_portrait_partition_references = {native.at("cache_reference")};
        freeze_native_import_topology_proof(reopened, native, saved.at("workbench_check_certificate"));
        REQUIRE(reopened.native_portrait_partition_references.front().contains("import_topology_proof"));
        return reopened;
    }
};
}

TEST_CASE("Manual native color publication can be saved again with content bound evidence",
          "[WorkbenchNativeImport][WorkbenchSavedReopen][WorkbenchArtifactValidation]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    if (GENERATE(false, true)) fixture.save_and_reopen(false);
    for (int version = 0; version < 2; ++version) {
        CAPTURE(version);
        const auto candidate = fixture.directory.path / ("manual-" + std::to_string(version) + ".obj");
        const auto metadata_path = fixture.directory.path / ("manual-" + std::to_string(version) + ".json");
        boost::filesystem::copy_file(fixture.carrier, candidate);
        WorkbenchNativeTopologyCertificate proof;
        proof.partition_metadata = fixture.commit;
        proof.partition_metadata_path = fixture.metadata.generic_string();
        proof.native_reference = fixture.reference;
        proof.candidate_sha256 = AI::model_artifact_sha256(candidate);
        proof.carrier_sha256 = AI::model_artifact_sha256(fixture.carrier);
        proof.geometry_id = fixture.reference.at("geometry_id");
        proof.appearance_id = fixture.reference.at("appearance_id");
        proof.partition_digest = fixture.reference.at("partition_digest");
        proof.topology_hash = fixture.reference.at("topology_hash");
        proof.face_count = fixture.original.indices.size();
        WorkbenchCheckResult checked;
        std::string error;
        REQUIRE(decode_native_publication_certificate(candidate, fixture.carrier, proof, checked, error));
        auto saved = fixture.commit;
        saved.erase("schema");
        saved.erase("transaction_status");
        saved.erase("workbench_check_certificate");
        saved["schema_version"] = 4;
        saved["source"] = "local_finishing";
        saved["model_sha256"] = proof.candidate_sha256;
        saved["model_path"] = candidate.generic_string();
        prepare_native_workbench_publication(saved, metadata_path, candidate, *fixture.color_blocks, proof);
        saved["beauty_workbench"] = {{"model_sha256", proof.candidate_sha256}};
        certify_native_workbench_publication(saved, metadata_path, checked);
        nlohmann::json restored;
        REQUIRE(restorable_native_partition_metadata_matches(saved, metadata_path, candidate,
            proof.candidate_sha256, proof.geometry_id, proof.appearance_id, restored));
        const auto certificate = saved.at("workbench_check_certificate");
        REQUIRE(WorkbenchArtifacts::valid_workbench_check_certificate(certificate,
            WorkbenchCheckPurpose::PortraitPostColorReadOnly, proof.candidate_sha256,
            proof.geometry_id, proof.appearance_id, metadata_path.generic_string(), saved,
            proof.partition_digest, proof.topology_hash));
        auto changed = saved;
        changed["beauty_workbench"]["model_sha256"] = std::string(64, 'f');
        CHECK_FALSE(WorkbenchArtifacts::valid_workbench_check_certificate(certificate,
            WorkbenchCheckPurpose::PortraitPostColorReadOnly, proof.candidate_sha256,
            proof.geometry_id, proof.appearance_id, metadata_path.generic_string(), changed,
            proof.partition_digest, proof.topology_hash));
        fixture.carrier = candidate;
        fixture.metadata = metadata_path;
        fixture.reference = restored;
        fixture.commit = saved;
    }
}

TEST_CASE("Native corner comparison accepts color seams but binds every ordered coordinate bit",
          "[WorkbenchNativeImport][PortraitNativePartition]")
{
    using namespace Slic3r;
    auto original = its_make_cube(10, 10, 10);
    original.vertices.front().x() = -0.f;
    indexed_triangle_set split;
    for (const auto& face : original.indices) {
        const int first = int(split.vertices.size());
        for (int vertex : face) split.vertices.push_back(original.vertices.at(vertex));
        split.indices.emplace_back(first, first + 1, first + 2);
    }
    REQUIRE(NativePortrait::same_native_triangle_corners(original, split));
    REQUIRE(split.vertices.size() != original.vertices.size());
    CHECK_FALSE(NativePortrait::same_native_triangle_corners(original, split, [] { return true; }));
    SECTION("face order is part of the native identity") {
        std::swap(split.indices[0], split.indices[1]);
    }
    SECTION("corner order is part of the native identity") {
        auto& face = split.indices.front();
        const int first = face[0]; face[0] = face[1]; face[1] = face[2]; face[2] = first;
    }
    SECTION("a single float bit is part of the native identity") {
        auto& vertex = split.vertices[split.indices.front()[0]];
        vertex.x() = std::nextafter(vertex.x(), 100.f);
    }
    CHECK_FALSE(NativePortrait::same_native_triangle_corners(original, split));
}

TEST_CASE("Native portrait import restores original closed indices and preserves painted face identities",
          "[WorkbenchNativeImport][WorkbenchTopology][PortraitNativePartition]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    const auto carrier_hash = AI::model_artifact_sha256(fixture.carrier);
    Model model;
    auto* volume = model.add_object()->add_volume(fixture.carrier_mesh, false);
    REQUIRE(NativePortrait::same_native_triangle_corners(volume->mesh().its, fixture.carrier_mesh.its));
    TriangleSelector selector(volume->mesh());
    for (size_t face = 0; face < fixture.original.indices.size(); ++face)
        selector.set_facet(int(face), face % 2 ? EnforcerBlockerType::Extruder1 : EnforcerBlockerType::Extruder2);
    volume->mmu_segmentation_facets.set(selector);
    const auto painting = volume->mmu_segmentation_facets.get_data();
    auto candidate = volume->mesh();
    AI::ModelImportResult result;
    std::string error;
    const bool restored = prepare_workbench_import_topology(candidate, false, result, error, {}, &fixture.request);
    INFO(error);
    REQUIRE(restored);
    CHECK_FALSE(result.topology_risk);
    CHECK_FALSE(result.manual_repair_required);
    CHECK(its_num_open_edges(candidate.its) == 0);
    CHECK(candidate.its.indices == fixture.original.indices);
    REQUIRE(candidate.its.vertices.size() == fixture.original.vertices.size());
    for (size_t vertex = 0; vertex < fixture.original.vertices.size(); ++vertex)
        CHECK(std::memcmp(candidate.its.vertices[vertex].data(),
            fixture.original.vertices[vertex].data(), 3 * sizeof(float)) == 0);
    REQUIRE(LocalPrintColorApplication::same_surface_partition(fixture.carrier_mesh.its, candidate.its, false));
    volume->set_mesh(std::move(candidate));
    CHECK(volume->mmu_segmentation_facets.get_data() == painting);
    CHECK(AI::model_artifact_sha256(fixture.carrier) == carrier_hash);
    CHECK(AI::model_artifact_sha256(fixture.reference.at("cache_path").get<std::string>()) ==
        fixture.cache_reference.at("content_id"));
    CHECK_FALSE(prepare_workbench_import_topology(
        fixture.carrier_mesh, false, result, error, [] { return true; }, &fixture.request));
}

TEST_CASE("Claimed native import proof rejects identity and ordered corner changes even with a risk exception",
          "[WorkbenchNativeImport][WorkbenchTopology][PortraitNativePartition]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    auto candidate = fixture.carrier_mesh;
    bool full_geometry_still_safe = true;
    const auto append_byte = [](const boost::filesystem::path& path) {
        boost::filesystem::ofstream output(path, std::ios::binary | std::ios::app);
        output.put('\n'); output.close();
        REQUIRE(output.good());
    };
    SECTION("one candidate byte changes the frozen carrier identity") { append_byte(fixture.carrier); }
    SECTION("one immutable source byte changes the frozen source identity") { append_byte(fixture.source); }
    SECTION("one original appearance byte changes its frozen identity") { append_byte(fixture.appearance); }
    SECTION("one metadata byte changes the frozen metadata identity") { append_byte(fixture.metadata); }
    SECTION("one cache byte changes the frozen cache identity") {
        append_byte(fixture.reference.at("cache_path").get<std::string>());
    }
    SECTION("the partition digest changes on the matching cache reference") {
        fixture.request.native_portrait_partition_references.front()["partition_digest"] = std::string(64, 'f');
    }
    SECTION("the exact mesh digest changes on the matching cache reference") {
        fixture.request.native_portrait_partition_references.front()["native_mesh_sha256"] = std::string(64, 'f');
    }
    SECTION("the requested geometry changes") { fixture.request.face_color_geometry_id = std::string(64, 'f'); }
    SECTION("the bound topology check digest changes") { fixture.request.topology_check_sha256 = std::string(64, 'f'); }
    SECTION("the matched color source digest changes") { fixture.request.matched_colors->source_sha256 = std::string(64, 'f'); }
    SECTION("the matched color geometry changes") { fixture.request.matched_colors->geometry_id = std::string(64, 'f'); }
    SECTION("the matched face count changes") { fixture.request.matched_colors->face_slots.pop_back(); }
    SECTION("a valid matched face assignment changes after the native proof freezes") {
        auto& matched = *fixture.request.matched_colors;
        matched.face_slots[0] = matched.face_slots[0] == 0 ? 1 : 0;
        REQUIRE(matched.valid());
    }
    SECTION("a valid matched palette color changes after the native proof freezes") {
        auto& matched = *fixture.request.matched_colors;
        matched.palette.front().display_color = "#AABBCC";
        REQUIRE(matched.valid());
    }
    SECTION("a matched material identity changes after the native proof freezes") {
        auto& matched = *fixture.request.matched_colors;
        matched.material_fingerprint = std::string(64, 'a');
        REQUIRE(matched.valid());
    }
    SECTION("a matched process identity changes after the native proof freezes") {
        auto& matched = *fixture.request.matched_colors;
        matched.process_fingerprint = std::string(64, 'b');
        REQUIRE(matched.valid());
    }
    SECTION("the import switches away from native matching") { fixture.request.color_mode = AI::ImportColorMode::AutoMap; }
    SECTION("a new repair would change native topology") { fixture.request.native_repair_before_slice = true; }
    SECTION("the matched color record introduces midpoint leaves") {
        fixture.request.matched_colors->subface_slots.push_back({0, 1, 0, 1});
    }
    SECTION("safe triangles change their ordered face IDs") {
        std::swap(candidate.its.indices[0], candidate.its.indices[1]);
    }
    SECTION("a safe triangle changes its ordered corner identity") {
        auto& face = candidate.its.indices.front();
        const int corner = face[0]; face[0] = face[1]; face[1] = face[2]; face[2] = corner;
    }
    SECTION("one triangle corner changes by one representable float") {
        auto& vertex = candidate.its.vertices[candidate.its.indices.front()[0]];
        vertex.x() = std::nextafter(vertex.x(), 1.f);
        full_geometry_still_safe = false;
    }
    SECTION("new midpoint subfaces are requested") {
        fixture.request.subface_color_overrides.push_back({0, 1, 0, {.1f, .2f, .3f}});
    }
    // A malformed claimed proof must never become an ordinary confirmed-risk
    // import, including the cases where a complete geometry check would pass.
    if (full_geometry_still_safe) {
        auto ordinary = candidate;
        AI::ModelImportResult ordinary_result;
        std::string ordinary_error;
        REQUIRE(prepare_workbench_import_topology(ordinary, false, ordinary_result, ordinary_error));
    }
    fixture.request.topology_risk_confirmed = true;
    AI::ModelImportResult result;
    std::string error;
    CHECK_FALSE(prepare_workbench_import_topology(candidate, true, result, error, {}, &fixture.request));
    CHECK_FALSE(error.empty());
}

TEST_CASE("Ordinary imports still reject closed self intersecting meshes without native proof",
          "[WorkbenchNativeImport][WorkbenchTopology]")
{
    using namespace Slic3r;
    auto crossing = its_make_cube(10, 10, 10);
    auto second = its_make_cube(10, 10, 10);
    for (auto& vertex : second.vertices) vertex += Vec3f(5, 4, 3);
    its_merge(crossing, second);
    TriangleMesh mesh(crossing);
    REQUIRE(its_num_open_edges(mesh.its) == 0);
    const auto check = inspect_workbench_mesh(mesh);
    REQUIRE(check.self_intersections_checked);
    REQUIRE(check.self_intersections > 0);
    AI::ModelImportResult result;
    std::string error;
    CHECK_FALSE(prepare_workbench_import_topology(mesh, false, result, error));
    CHECK(result.topology_risk);
    CHECK(result.manual_repair_required);
}

TEST_CASE("Saved native versions reopen and manually reimport with exact topology from their current cache",
          "[WorkbenchNativeImport][WorkbenchTopology][PortraitNativePartition][WorkbenchSavedReopen]")
{
    using namespace Slic3r;
    const bool restored_cache = GENERATE(false, true);
    const bool original_color_seams = GENERATE(false, true);
    CAPTURE(restored_cache, original_color_seams);
    NativeImportFixture fixture(original_color_seams);
    fixture.save_and_reopen(restored_cache);
    REQUIRE(fixture.commit.at("schema_version") == 4);
    REQUIRE(fixture.commit.at("source") == "local_finishing");
    REQUIRE_FALSE(fixture.commit.contains("colored_saved"));
    REQUIRE(fixture.commit.at("model_path") == "downloads/saved-native.obj");
    REQUIRE_FALSE(fixture.commit.contains("schema"));
    REQUIRE_FALSE(fixture.commit.contains("transaction_status"));
    REQUIRE_FALSE(fixture.commit.contains("portrait_print_id"));
    const auto carrier_sha256 = AI::model_artifact_sha256(fixture.carrier);
    const auto metadata_sha256 = AI::model_artifact_sha256(fixture.metadata);
    // Each pass starts with a new disk load and a new request. No automatic
    // flow stage or previously prepared candidate authorizes manual reimport.
    for (size_t attempt = 0; attempt < 2; ++attempt) {
        CAPTURE(attempt);
        auto request = fixture.reopened_request();
        REQUIRE(request.topology_check_sha256 == carrier_sha256);
        REQUIRE(request.matched_colors);
        REQUIRE(request.matched_colors->valid());
        REQUIRE_FALSE(request.native_repair_before_slice);
        TriangleMesh candidate;
        ObjInfo colors;
        std::string error;
        INFO(error);
        REQUIRE(AI::load_model_artifact(fixture.carrier, candidate, colors, error));
        REQUIRE(its_num_open_edges(candidate.its) > 0);
        Model model;
        auto* volume = model.add_object()->add_volume(candidate, false);
        REQUIRE(NativePortrait::same_native_triangle_corners(volume->mesh().its, candidate.its));
        TriangleSelector selector(volume->mesh());
        for (size_t face = 0; face < fixture.original.indices.size(); ++face)
            selector.set_facet(int(face), face % 2 ? EnforcerBlockerType::Extruder1 : EnforcerBlockerType::Extruder2);
        volume->mmu_segmentation_facets.set(selector);
        const auto painting = volume->mmu_segmentation_facets.get_data();
        candidate = volume->mesh();
        AI::ModelImportResult result;
        REQUIRE(prepare_workbench_import_topology(candidate, false, result, error, {}, &request));
        CHECK_FALSE(result.topology_risk);
        CHECK_FALSE(result.manual_repair_required);
        CHECK(its_num_open_edges(candidate.its) == 0);
        CHECK(candidate.its.indices == fixture.original.indices);
        REQUIRE(candidate.its.vertices.size() == fixture.original.vertices.size());
        for (size_t vertex = 0; vertex < fixture.original.vertices.size(); ++vertex)
            CHECK(std::memcmp(candidate.its.vertices[vertex].data(),
                fixture.original.vertices[vertex].data(), 3 * sizeof(float)) == 0);
        volume->set_mesh(std::move(candidate));
        CHECK(volume->mmu_segmentation_facets.get_data() == painting);
    }
    CHECK(AI::model_artifact_sha256(fixture.carrier) == carrier_sha256);
    CHECK(AI::model_artifact_sha256(fixture.metadata) == metadata_sha256);
    CHECK(AI::model_artifact_sha256(fixture.reference.at("cache_path").get<std::string>()) ==
        fixture.cache_reference.at("content_id"));
}

TEST_CASE("Native checkpoint restoration retains committed partitions without saved color contracts",
          "[WorkbenchNativeImport][PortraitNativePartition][WorkbenchSavedReopen]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    nlohmann::json restored;
    REQUIRE_FALSE(fixture.commit.contains("post_color_check"));
    REQUIRE(restorable_native_partition_metadata_matches(fixture.commit, fixture.metadata, fixture.carrier,
        AI::model_artifact_sha256(fixture.carrier), fixture.reference.at("geometry_id").get<std::string>(),
        fixture.reference.at("appearance_id").get<std::string>(), restored));
    CHECK(restored == fixture.reference);
    SECTION("uncommitted native partition cannot restore") {
        fixture.commit["transaction_status"] = "pending";
    }
    SECTION("stale committed format version cannot restore") {
        fixture.commit["schema_version"] = 4;
    }
    SECTION("foreign committed source cannot restore") {
        fixture.commit["source"] = "external_import";
    }
    SECTION("unrecognized partition schema cannot restore") {
        fixture.commit["schema"] = "orca.native-workbench-partition-commit/unknown";
    }
    CHECK_FALSE(restorable_native_partition_metadata_matches(fixture.commit, fixture.metadata, fixture.carrier,
        AI::model_artifact_sha256(fixture.carrier), fixture.reference.at("geometry_id").get<std::string>(),
        fixture.reference.at("appearance_id").get<std::string>(), restored));
}

TEST_CASE("Saved native checkpoint requires each complete final coloring contract",
          "[WorkbenchNativeImport][PortraitNativePartition][WorkbenchSavedReopen]")
{
    using namespace Slic3r;
    const std::string contract = GENERATE("region_semantics", "native_color_reduction",
        "final_slot_binding", "post_color_check");
    const bool missing = GENERATE(false, true);
    CAPTURE(contract, missing);
    NativeImportFixture fixture;
    fixture.save_and_reopen(false);
    auto saved = fixture.commit;
    if (missing) saved.erase(contract);
    else if (contract == "region_semantics")
        saved[contract]["partition_digest"] = std::string(64, 'f');
    else if (contract == "native_color_reduction")
        saved[contract]["mapping_digest"] = std::string(64, 'f');
    else if (contract == "final_slot_binding")
        saved[contract]["regions"][0]["slot"] = 5;
    else saved[contract]["self_intersections"] = 1;
    nlohmann::json restored;
    CHECK_FALSE(restorable_native_partition_metadata_matches(saved, fixture.metadata, fixture.carrier,
        AI::model_artifact_sha256(fixture.carrier), fixture.reference.at("geometry_id").get<std::string>(),
        fixture.reference.at("appearance_id").get<std::string>(), restored));
}

TEST_CASE("Saved native checkpoint restoration rejects stale formats paths and preview identities",
          "[WorkbenchNativeImport][PortraitNativePartition][WorkbenchSavedReopen]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    fixture.save_and_reopen(false);
    auto saved = fixture.commit;
    auto metadata_path = fixture.metadata;
    auto model_path = fixture.carrier;
    auto model_sha256 = AI::model_artifact_sha256(fixture.carrier);
    auto geometry_id = fixture.reference.at("geometry_id").get<std::string>();
    auto appearance_id = fixture.reference.at("appearance_id").get<std::string>();
    SECTION("saved and committed schemas cannot be combined") {
        saved["schema"] = "orca.native-workbench-partition-commit/v1";
        saved["transaction_status"] = "committed";
    }
    SECTION("saved metadata cannot downgrade missing post color proof to commit validation") {
        saved["schema"] = "orca.native-workbench-partition-commit/v1";
        saved["transaction_status"] = "committed";
        saved.erase("post_color_check");
    }
    SECTION("missing saved format version") { saved.erase("schema_version"); }
    SECTION("stale saved format version") { saved["schema_version"] = 3; }
    SECTION("foreign saved source") { saved["source"] = "external_import"; }
    SECTION("missing saved source") { saved.erase("source"); }
    SECTION("changed current model digest") { model_sha256 = std::string(64, 'f'); }
    SECTION("changed metadata model digest") { saved["model_sha256"] = std::string(64, 'f'); }
    SECTION("different current preview geometry") { geometry_id = std::string(64, 'f'); }
    SECTION("different current preview appearance") { appearance_id = std::string(64, 'f'); }
    SECTION("different current model path") { model_path = fixture.directory.path / "another.obj"; }
    SECTION("different current metadata path") { metadata_path = fixture.directory.path / "another.json"; }
    SECTION("changed partition identity") {
        saved["native_portrait_partition"]["partition_digest"] = std::string(64, 'f');
    }
    SECTION("changed topology identity") {
        saved["native_portrait_partition"]["topology_hash"] = std::string(64, 'f');
    }
    SECTION("unsafe strict topology cannot restore even with a matching topology hash") {
        auto& topology = saved["native_portrait_topology_certificate"];
        topology["topology"]["self_intersects"] = true;
        const auto hash = AI::beauty_leaf_digest(topology.dump());
        saved["native_portrait_partition"]["topology_hash"] = hash;
        saved["post_color_check"]["topology_hash"] = hash;
    }
    nlohmann::json restored;
    CHECK_FALSE(restorable_native_partition_metadata_matches(saved, metadata_path, model_path,
        model_sha256, geometry_id, appearance_id, restored));
}

TEST_CASE("Saved native metadata cannot replace a previously owned certificate with a new disk certificate",
          "[WorkbenchNativeImport][PortraitNativePartition][WorkbenchSavedReopen]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    fixture.save_and_reopen(false);
    const auto owned = fixture.commit.at("workbench_check_certificate");
    WorkbenchCheckResult strict;
    REQUIRE(WorkbenchArtifacts::decode_workbench_check_certificate(owned, strict));
    auto changed = fixture.commit;
    changed["externally_changed_metadata"] = true;
    changed["workbench_check_certificate"] = WorkbenchArtifacts::encode_workbench_check_certificate(
        strict, WorkbenchCheckPurpose::PortraitPostColorReadOnly,
        fixture.reference.at("geometry_id").get<std::string>(),
        fixture.reference.at("appearance_id").get<std::string>(), fixture.metadata.generic_string(), changed,
        fixture.reference.at("partition_digest").get<std::string>(),
        fixture.reference.at("topology_hash").get<std::string>());
    { boost::filesystem::ofstream output(fixture.metadata, std::ios::binary); output << changed.dump(); }
    auto new_request = fixture.request;
    new_request.native_portrait_partition_references = {fixture.cache_reference};
    CHECK_THROWS(freeze_native_import_topology_proof(new_request, fixture.reference, owned));
    auto candidate = fixture.carrier_mesh;
    AI::ModelImportResult result;
    std::string error;
    CHECK_FALSE(prepare_workbench_import_topology(candidate, false, result, error, {}, &fixture.request));
    CHECK_FALSE(error.empty());
}

TEST_CASE("Canceling native import preparation leaves its request and publication untouched",
          "[WorkbenchNativeImport][UiLifecycle]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    fixture.save_and_reopen(false);
    auto request = fixture.request;
    request.native_portrait_partition_references = {fixture.cache_reference};
    const auto references = request.native_portrait_partition_references;
    const auto model_hash = AI::model_artifact_sha256(fixture.carrier);
    const auto record_hash = AI::model_artifact_sha256(fixture.metadata);
    const size_t cancel_on = GENERATE(size_t(1), size_t(2));
    size_t polls = 0;
    CHECK_THROWS(freeze_native_import_topology_proof(request, fixture.reference,
        fixture.commit.at("workbench_check_certificate"), [&] { return ++polls >= cancel_on; }));
    CHECK(request.native_portrait_partition_references == references);
    CHECK_FALSE(has_native_import_topology_proof(request));
    CHECK(AI::model_artifact_sha256(fixture.carrier) == model_hash);
    CHECK(AI::model_artifact_sha256(fixture.metadata) == record_hash);
}

TEST_CASE("Copied repaired history restores its original proof only while both publications remain unchanged",
          "[WorkbenchSavedReopen][WorkbenchTopology][WorkbenchCheckLifecycle]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    auto metadata = fixture.commit;
    metadata["model_path"] = fixture.carrier.generic_string();
    WorkbenchCheckResult certified;
    REQUIRE(WorkbenchArtifacts::decode_workbench_check_certificate(
        metadata.at("workbench_check_certificate"), certified));
    const auto& reference = fixture.reference;
    metadata["workbench_check_certificate"] = WorkbenchArtifacts::encode_workbench_check_certificate(
        certified, WorkbenchCheckPurpose::PortraitPostColorReadOnly,
        reference.at("geometry_id").get<std::string>(), reference.at("appearance_id").get<std::string>(),
        fixture.metadata.generic_string(), metadata, reference.at("partition_digest").get<std::string>(),
        reference.at("topology_hash").get<std::string>());
    { boost::filesystem::ofstream output(fixture.metadata); output << metadata.dump(); }
    const auto copied = fixture.directory.path / "copied";
    boost::filesystem::create_directories(copied);
    const auto model = copied / fixture.carrier.filename();
    const auto record = copied / fixture.metadata.filename();
    boost::filesystem::copy_file(fixture.carrier, model);
    boost::filesystem::copy_file(fixture.metadata, record);
    TriangleMesh mesh; ObjInfo colors; std::string error;
    REQUIRE(AI::load_model_artifact(model, mesh, colors, error));
    const auto before = mesh.its;
    bool accepted = false;
    std::function<bool()> canceled;
    SECTION("unchanged proof restores the exact repaired geometry without a new inspection") {
        accepted = true;
    }
    SECTION("changed copied metadata cannot borrow the original proof") {
        boost::filesystem::ofstream output(record, std::ios::app); output << ' ';
    }
    SECTION("changed original metadata invalidates the copied publication") {
        boost::filesystem::ofstream output(fixture.metadata, std::ios::app); output << ' ';
    }
    SECTION("changed copied model cannot borrow the original proof") {
        boost::filesystem::ofstream output(model, std::ios::app); output << "\n# changed\n";
    }
    SECTION("changed original model invalidates the copied publication") {
        boost::filesystem::ofstream output(fixture.carrier, std::ios::app); output << "\n# changed\n";
    }
    SECTION("cancellation leaves the copied model untouched") { canceled = [] { return true; }; }
    WorkbenchCheckResult restored;
    CHECK(restore_workbench_appearance_topology(mesh, model, canceled, {}, &restored) == accepted);
    if (accepted) {
        CHECK(workbench_topology_safe(restored));
        CHECK(restored.model_sha256 == AI::model_artifact_sha256(model));
        CHECK(mesh.its.indices == fixture.original.indices);
        CHECK(mesh.its.vertices == fixture.original.vertices);
        CHECK(workbench_topology_safe(inspect_workbench_model(model)));
        auto request = fixture.request;
        request.artifact.local_path = model;
        request.native_portrait_partition_references = {fixture.cache_reference};
        freeze_native_import_topology_proof(request, fixture.reference, metadata.at("workbench_check_certificate"));
        REQUIRE(AI::load_model_artifact(model, mesh, colors, error));
        AI::ModelImportResult imported;
        REQUIRE(prepare_workbench_import_topology(mesh, false, imported, error, {}, &request));
        CHECK_FALSE(imported.topology_risk);
        CHECK(mesh.its.indices == fixture.original.indices);
    } else {
        CHECK(restored.status == WorkbenchCheckStatus::NotRun);
        CHECK(mesh.its.indices == before.indices);
        CHECK(mesh.its.vertices == before.vertices);
    }
}

TEST_CASE("Saved face coloring restores only its unchanged certified native geometry",
          "[WorkbenchSavedReopen][WorkbenchTopology][WorkbenchCheckLifecycle]")
{
    using namespace Slic3r;
    NativeImportFixture fixture;
    const auto candidate = fixture.directory.path / "orcaslicer-ai-finish-recolor.obj";
    const auto metadata_path = fixture.directory.path / "orcaslicer-ai-finish-recolor.json";
    AI::BeautyDocument document;
    document.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(fixture.carrier_mesh.its);
    document.face_count = fixture.carrier_mesh.its.indices.size();
    document.face_patch.assign(document.face_count, 0);
    AI::ModelFinishingOptions options;
    options.smooth_surface = false;
    options.repair_mesh = false;
    options.beauty_appearance = true;
    options.beauty_document = document.encode();
    options.appearance.face_weights.assign(document.face_count, 1.f);
    options.appearance.face_target_colors.assign(document.face_count, {.2f, .4f, .8f});
    for (size_t face = 0; face < document.face_count; ++face) options.selected_faces.push_back(face);
    const auto edited = AI::finish_model_artifact(fixture.carrier, candidate, options);
    INFO(edited.error);
    REQUIRE(edited.success);
    nlohmann::json metadata {{"source", "local_finishing"}, {"schema_version", 4},
        {"source_model", fixture.carrier.filename().generic_string()},
        {"source_sha256", AI::model_artifact_sha256(fixture.carrier)},
        {"model_sha256", AI::model_artifact_sha256(candidate)}, {"triangle_count", document.face_count}};
    SECTION("unchanged colors keep history and import topology") {
        { boost::filesystem::ofstream output(metadata_path); output << metadata.dump(); }
        TriangleMesh mesh; ObjInfo colors; std::string error;
        REQUIRE(AI::load_model_artifact(candidate, mesh, colors, error));
        const auto original_colors = colors.vertex_colors;
        REQUIRE(restore_workbench_appearance_topology(mesh, candidate));
        CHECK(mesh.its.indices == fixture.original.indices);
        CHECK(mesh.its.vertices == fixture.original.vertices);
        CHECK(workbench_topology_safe(inspect_workbench_model(candidate)));
        CHECK(workbench_topology_safe(inspect_workbench_publication(candidate, fixture.carrier, nullptr)));
        REQUIRE(AI::load_model_artifact(candidate, mesh, colors, error));
        AI::ModelImportRequest request; request.artifact.local_path = candidate;
        AI::ModelImportResult imported;
        REQUIRE(prepare_workbench_import_topology(mesh, false, imported, error, {}, &request));
        CHECK_FALSE(imported.topology_risk);
        CHECK(mesh.its.indices == fixture.original.indices);
        REQUIRE(AI::load_model_artifact(candidate, mesh, colors, error));
        CHECK(colors.vertex_colors == original_colors);
        CHECK(AI::model_artifact_sha256(candidate) == edited.output_sha256);
    }
    SECTION("changed source hash cannot reuse the original geometry") {
        metadata["source_sha256"] = std::string(64, 'a');
        { boost::filesystem::ofstream output(metadata_path); output << metadata.dump(); }
        TriangleMesh mesh; ObjInfo colors; std::string error;
        REQUIRE(AI::load_model_artifact(candidate, mesh, colors, error));
        CHECK_FALSE(restore_workbench_appearance_topology(mesh, candidate));
    }
    SECTION("changed triangle corners cannot acquire the source certificate") {
        TriangleMesh mesh; ObjInfo colors; std::string error;
        REQUIRE(AI::load_model_artifact(candidate, mesh, colors, error));
        mesh.its.vertices.front().x() += .01f;
        CHECK_FALSE(restore_workbench_appearance_topology(mesh, candidate, {}, fixture.carrier));
    }
    SECTION("cancel does not replace the candidate geometry") {
        TriangleMesh mesh; ObjInfo colors; std::string error;
        REQUIRE(AI::load_model_artifact(candidate, mesh, colors, error));
        const auto before = mesh.its;
        CHECK_FALSE(restore_workbench_appearance_topology(mesh, candidate, [] { return true; }, fixture.carrier));
        CHECK(mesh.its.vertices == before.vertices);
        CHECK(mesh.its.indices == before.indices);
    }
}

TEST_CASE("A real saved recolor retains its native geometry through publication and import",
          "[.WorkbenchRecolorQA]")
{
    using namespace Slic3r;
    const char* fixture = std::getenv("ORCASLICER_MODEL_ARTIFACT_FIXTURE");
    REQUIRE(fixture);
    const boost::filesystem::path source(fixture);
    const auto source_hash = AI::model_artifact_sha256(source);
    const auto root = source.parent_path().filename() == "downloads"
        ? source.parent_path().parent_path() : source.parent_path();
    nlohmann::json record;
    { boost::filesystem::ifstream input(AI::beauty_metadata_path(source, root)); input >> record; }
    const auto native_path = root / record.at("source_model").get<std::string>();
    const auto native_metadata_path = AI::beauty_metadata_path(native_path, root);
    WorkbenchNativeTopologyCertificate proof;
    { boost::filesystem::ifstream input(native_metadata_path); input >> proof.partition_metadata; }
    proof.partition_metadata_path = native_metadata_path.string();
    proof.native_reference = proof.partition_metadata.at("native_portrait_partition");
    proof.candidate_sha256 = proof.carrier_sha256 = AI::model_artifact_sha256(native_path);
    proof.geometry_id = proof.native_reference.at("geometry_id").get<std::string>();
    proof.appearance_id = proof.native_reference.at("appearance_id").get<std::string>();
    proof.partition_digest = proof.native_reference.at("partition_digest").get<std::string>();
    proof.topology_hash = proof.native_reference.at("topology_hash").get<std::string>();
    proof.face_count = proof.native_reference.at("cache_reference").at("face_count").get<size_t>();
    WorkbenchCheckResult certified;
    std::string rejection;
    const bool certified_source = decode_native_publication_certificate(
        native_path, native_path, proof, certified, rejection);
    INFO(rejection);
    REQUIRE(certified_source);
    TriangleMesh native_mesh, source_mesh;
    ObjInfo source_colors;
    std::string source_error;
    NativePortrait::NativePortraitPartitionIdentity native_identity;
    REQUIRE(NativePortrait::load_native_portrait_partition_cache(
        proof.native_reference.at("cache_reference"),
        boost::filesystem::path(proof.native_reference.at("cache_path").get<std::string>()).parent_path(),
        native_identity, source_error, &native_mesh));
    REQUIRE(AI::load_model_artifact(source, source_mesh, source_colors, source_error));
    const bool corners_match = NativePortrait::same_native_triangle_corners(source_mesh.its, native_mesh.its);
    INFO("saved corners match native cache: " << corners_match);
    const bool restored_source = restore_workbench_appearance_topology(source_mesh, source);
    INFO("saved topology restored: " << restored_source);
    REQUIRE(corners_match);
    REQUIRE(restored_source);
    ScopedTemporaryFile candidate(".obj");
    boost::filesystem::copy_file(source, candidate.path());
    const auto saved_check = inspect_workbench_publication(candidate.path(), source, nullptr);
    INFO(saved_check.summary);
    REQUIRE(workbench_topology_safe(saved_check));
    CHECK(saved_check.model_sha256 == source_hash);
    TriangleMesh mesh; ObjInfo colors; std::string error;
    REQUIRE(AI::load_model_artifact(candidate.path(), mesh, colors, error));
    REQUIRE(restore_workbench_appearance_topology(mesh, candidate.path(), {}, source));
    CHECK(its_num_open_edges(mesh.its) == 0);
    CHECK(workbench_topology_safe(inspect_workbench_model(source)));
    const auto identity = mesh.its;
    REQUIRE(AI::load_model_artifact(candidate.path(), mesh, colors, error));
    AI::ModelImportRequest request; request.artifact.local_path = source;
    AI::ModelImportResult imported;
    REQUIRE(prepare_workbench_import_topology(mesh, false, imported, error, {}, &request));
    CHECK_FALSE(imported.topology_risk);
    CHECK(mesh.its.indices == identity.indices);
    CHECK(mesh.its.vertices == identity.vertices);
    CHECK(AI::model_artifact_sha256(source) == source_hash);
    if (const char* report = std::getenv("ORCASLICER_RECOLOR_QA_REPORT")) {
        boost::filesystem::ofstream output(report);
        output << nlohmann::json {{"source_sha256", source_hash}, {"faces", saved_check.before_faces},
            {"vertices", saved_check.before_vertices}, {"summary", saved_check.summary},
            {"publication_safe", true}, {"native_import_safe", true}, {"source_unchanged", true}}.dump(2);
    }
}

TEST_CASE("A rebuilt real native portrait imports with exact closed topology and unchanged face painting",
          "[.PortraitNativeImportReplay]")
{
    using namespace Slic3r;
    namespace NP = NativePortrait;
    const char* metadata_name = std::getenv("ORCASLICER_PORTRAIT_NATIVE_IMPORT_METADATA");
    REQUIRE(metadata_name);
    const boost::filesystem::path metadata_path(metadata_name);
    nlohmann::json metadata;
    { boost::filesystem::ifstream input(metadata_path, std::ios::binary);
      REQUIRE(input.good()); metadata = nlohmann::json::parse(input); }
    const auto reference = metadata.at("native_portrait_partition");
    REQUIRE(WorkbenchArtifacts::native_partition_has_exact_mesh(reference));
    const boost::filesystem::path carrier(reference.at("carrier_path").get<std::string>());
    const auto carrier_sha256 = AI::model_artifact_sha256(carrier);
    REQUIRE(carrier_sha256 == reference.at("carrier_sha256"));
    NP::NativePortraitPartitionIdentity identity;
    TriangleMesh exact, candidate;
    ObjInfo colors;
    std::string error;
    INFO(error);
    const boost::filesystem::path cache_file(reference.at("cache_path").get<std::string>());
    REQUIRE(NP::load_native_portrait_partition_cache(
        reference.at("cache_reference"), cache_file.parent_path(), identity, error, &exact));
    REQUIRE(its_num_open_edges(exact.its) == 0);
    REQUIRE(AI::load_model_artifact(carrier, candidate, colors, error));
    REQUIRE(candidate.its.indices.size() == identity.face_count);
    const auto incoming = candidate.its;
    AI::ModelImportRequest request;
    request.artifact.local_path = carrier;
    request.artifact.format = "obj";
    request.color_mode = AI::ImportColorMode::NativeMatch;
    request.face_color_geometry_id = identity.geometry_id;
    request.topology_check_sha256 = carrier_sha256;
    request.native_portrait_partition_references = {reference.at("cache_reference")};
    Model model;
    auto* volume = model.add_object()->add_volume(candidate, false);
    TriangleSelector selector(volume->mesh());
    std::vector<size_t> face_slots(identity.face_count);
    for (size_t face = 0; face < identity.face_count; ++face)
        face_slots[face] = identity.face_cluster_ids.at(face) % 5;
    if (metadata.contains("final_slot_binding")) {
        const auto& binding = metadata.at("final_slot_binding");
        REQUIRE(binding.at("face_count").get<size_t>() == identity.face_count);
        for (size_t face = 0; face < identity.face_count; ++face)
            face_slots[face] = binding.at("regions").at(identity.face_region_ids.at(face)).at("slot").get<size_t>();
        for (const auto& overlay : binding.at("face_overrides"))
            face_slots.at(overlay.at(0).get<size_t>()) = overlay.at(2).get<size_t>();
    }
    AI::ModelMatchedColors matched;
    if (metadata.contains("applied_printer_filament_match")) {
        std::string match_error;
        INFO(match_error);
        REQUIRE(AI::decode_model_matched_colors(
            metadata.at("applied_printer_filament_match"), matched, match_error));
        REQUIRE(matched.source_sha256 == carrier_sha256);
        REQUIRE(matched.geometry_id == identity.geometry_id);
        REQUIRE(matched.face_slots == face_slots);
        REQUIRE(matched.subface_slots.empty());
    } else {
        // A portrait may use any five of the six physical channels. This
        // topology-only fallback must retain slot 5 as a valid identity.
        matched.source_sha256 = carrier_sha256;
        matched.geometry_id = identity.geometry_id;
        const std::array<const char*, 6> palette {{"#231E19", "#DCA078", "#EBEBE6", "#AA2D37", "#D0B090", "#F0E6D2"}};
        for (size_t slot = 0; slot < palette.size(); ++slot)
            matched.palette.push_back({slot, palette[slot], "PLA", true});
        matched.face_slots = face_slots;
    }
    REQUIRE(matched.valid());
    request.matched_colors = std::move(matched);
    freeze_native_import_topology_proof(request, reference, metadata.at("workbench_check_certificate"));
    for (size_t face = 0; face < identity.face_count; ++face) {
        const size_t slot = face_slots.at(face);
        selector.set_facet(int(face), static_cast<EnforcerBlockerType>(int(EnforcerBlockerType::Extruder1) + int(slot)));
    }
    volume->mmu_segmentation_facets.set(selector);
    const auto painting = volume->mmu_segmentation_facets.get_data();
    candidate = volume->mesh();
    AI::ModelImportResult result;
    REQUIRE(prepare_workbench_import_topology(candidate, false, result, error, {}, &request));
    CHECK_FALSE(result.topology_risk);
    CHECK(its_num_open_edges(candidate.its) == 0);
    CHECK(candidate.its.indices == exact.its.indices);
    REQUIRE(candidate.its.vertices.size() == exact.its.vertices.size());
    for (size_t vertex = 0; vertex < exact.its.vertices.size(); ++vertex)
        REQUIRE(std::memcmp(candidate.its.vertices[vertex].data(),
            exact.its.vertices[vertex].data(), 3 * sizeof(float)) == 0);
    CHECK(LocalPrintColorApplication::same_surface_partition(incoming, candidate.its, false));
    volume->set_mesh(std::move(candidate));
    CHECK(volume->mmu_segmentation_facets.get_data() == painting);
    CHECK(AI::model_artifact_sha256(carrier) == carrier_sha256);
}

TEST_CASE("Legacy risk and deferred repair requests cannot bypass current strict evidence", "[WorkbenchImportEligibility][PortraitNativeRepair]")
{
    PostGenerationWorkbenchState state;
    state.actions.can_import = true;
    state.can_import_for_slicing = true;
    state.model_path = "generated/current.glb";
    state.check.status = WorkbenchCheckStatus::Normal;
    state.check.self_intersections_checked = true;
    state.check.model_sha256 = std::string(64, 'a');
    Slic3r::AI::ModelImportRequest request;
    request.artifact.local_path = state.model_path;
    request.topology_check_sha256 = state.check.model_sha256;
    REQUIRE(workbench_import_request_allowed(state, request));
    const int blocker = GENERATE(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11);
    if (blocker == 0) request.native_repair_before_slice = true;
    if (blocker == 1) request.topology_risk_confirmed = true;
    if (blocker == 2) request.topology_check_sha256 = std::string(64, 'b');
    if (blocker == 3) request.artifact.local_path = "other.glb";
    if (blocker == 4) state.dirty = true;
    if (blocker == 5) state.candidate_path = "candidate.glb";
    if (blocker == 6) state.check.candidate_status = RepairCandidateStatus::Ready;
    if (blocker == 7) state.check.status = WorkbenchCheckStatus::Attention;
    if (blocker == 8) state.check.self_intersections_checked = false;
    if (blocker == 9) state.actions.can_import = false;
    if (blocker == 10) state.can_import_for_slicing = false;
    if (blocker == 11) state.check.model_sha256.clear();
    CHECK_FALSE(workbench_import_request_allowed(state, request));
}

TEST_CASE("External geometry can be handed off while topology inspection is advisory", "[PostGenerationWorkbench][ExternalModelImport]")
{
    using namespace Slic3r::GUI;
    PostGenerationWorkbenchState state;
    state.actions.can_import = true;
    state.can_import_for_slicing = true;
    state.model_path = "preview.glb";
    state.external_model = true;
    state.check.status = GENERATE(WorkbenchCheckStatus::Running, WorkbenchCheckStatus::Attention, WorkbenchCheckStatus::Failed);
    Slic3r::AI::ModelImportRequest request;
    request.artifact.local_path = state.model_path;
    request.external_workbench_source = nlohmann::json::object();
    CHECK(workbench_import_request_allowed(state, request));
    request.native_repair_before_slice = true;
    CHECK_FALSE(workbench_import_request_allowed(state, request));
}

TEST_CASE("A workbench handoff resumes when each accepted instance is on its original plate",
          "[PostGenerationWorkbench][WorkbenchImportUiGuard]")
{
    using namespace Slic3r::GUI;
    const WorkbenchSlicingProjectMembers accepted{42, {{11, 21, 101}, {13, 22, 101}, {13, 23, 102}}};
    CHECK(can_reuse_workbench_handoff(accepted, accepted));
    CHECK_FALSE(can_reuse_workbench_handoff({}, {}));
    CHECK_FALSE(can_reuse_workbench_handoff({42, {}}, accepted));
    const WorkbenchSlicingProjectMembers unassigned{42, {{11, 21, 0}}};
    CHECK_FALSE(can_reuse_workbench_handoff(unassigned, unassigned));
    const WorkbenchSlicingProjectMembers missing_instance{42, {{11, 0, 0}}};
    CHECK_FALSE(can_reuse_workbench_handoff(missing_instance, missing_instance));

    auto current = accepted;
    current.instances.insert({12, 24, 103});
    CHECK(can_reuse_workbench_handoff(accepted, current));
    current.instances.erase({12, 24, 103});
    CHECK(can_reuse_workbench_handoff(accepted, current));

    SECTION("A non-final object was removed while the final object survived") { current.instances.erase({11, 21, 101}); }
    SECTION("One of several instances was removed") { current.instances.erase({13, 23, 102}); }
    SECTION("An original instance moved to a different plate") {
        current.instances.erase({13, 23, 102});
        current.instances.insert({13, 23, 101});
    }
    SECTION("The position of an original instance is no longer associated with a plate") {
        current.instances.erase({13, 23, 102});
        current.instances.insert({13, 23, 0});
    }
    SECTION("A different project was loaded") { ++current.project_id; }
    CHECK_FALSE(can_reuse_workbench_handoff(accepted, current));
}
