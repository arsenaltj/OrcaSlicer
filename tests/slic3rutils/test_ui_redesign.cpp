#include "slic3r/GUI/Redesign/RedesignCommand.hpp"
#include "slic3r/GUI/Redesign/NativeSlicingControls.hpp"
#include "slic3r/GUI/Redesign/RedesignShell.hpp"
#include "slic3r/GUI/Redesign/RedesignFeatureFlags.hpp"
#include "slic3r/GUI/Redesign/OrcaBusinessAdapter.hpp"
#include "slic3r/GUI/Redesign/RedesignState.hpp"
#include "slic3r/GUI/Redesign/ImageHistoryPagination.hpp"
#include "slic3r/GUI/Redesign/ImageWorkspaceLayout.hpp"
#include "slic3r/GUI/Redesign/AssetsWorkspacePolicy.hpp"
#include "slic3r/GUI/Redesign/ModelFaceLimitChoice.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ModelGenerationHost.hpp"
#include "slic3r/GUI/Redesign/RedesignModelRoute.hpp"
#include "slic3r/GUI/Redesign/ImageDesignDraft.hpp"
#include "slic3r/GUI/AI/ModelGeneration/DesignGenerationAvailability.hpp"
#include "slic3r/GUI/AI/ModelGeneration/GenerationActionFeedback.hpp"
#include "slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchState.hpp"
#include "slic3r/GUI/AIModelGenerationClient.hpp"
#include "slic3r/GUI/Redesign/RedesignMessageDialog.hpp"
#include "slic3r/GUI/AI/SmartSlicing/SmartSlicingWorkbenchState.hpp"
#include "slic3r/GUI/Redesign/RedesignSlicingDetails.hpp"
#include "slic3r/GUI/Redesign/RedesignPageTransition.hpp"
#include "slic3r/GUI/Redesign/RedesignPresentationDeadline.hpp"
#include "slic3r/GUI/Redesign/RedesignPreviewPresentation.hpp"
#include "slic3r/GUI/Redesign/RedesignWorkspaceNavigation.hpp"
#include "slic3r/GUI/Redesign/ModelGenerationStarfield.hpp"
#include "slic3r/GUI/Redesign/GenerationCompletionToast.hpp"
#include "slic3r/GUI/Redesign/PrinterWorkspaceState.hpp"
#include "slic3r/GUI/Redesign/RedesignPageCoordinator.hpp"
#include "slic3r/GUI/CanvasNotificationLayout.hpp"
#include "slic3r/GUI/AI/ModelGeneration/WorkbenchImportPresentation.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstdlib>
#include <limits>
#include <string>

using namespace Slic3r::GUI;

TEST_CASE("Smart creation submits only the input selected by its tab", "[UiRedesign][SmartCreationInput]")
{
    ModelGenerationUIInput draft;
    draft.image_path = "reference.png";
    draft.prompt = "a small cat";
    draft.style = "custom";
    draft.custom_style = "smooth surface";

    const auto picture = smart_creation_submission_input(draft, SmartCreationInputMode::Image, true);
    CHECK(picture.image_path == draft.image_path);
    CHECK(picture.prompt.empty());
    CHECK(picture.style == draft.style);
    CHECK(picture.custom_style == draft.custom_style);
    CHECK(smart_creation_missing_input(picture, SmartCreationInputMode::Image) == nullptr);
    CHECK_FALSE(smart_creation_has_mixed_input(picture));

    const auto words = smart_creation_submission_input(draft, SmartCreationInputMode::Text, true);
    CHECK(words.image_path.empty());
    CHECK(words.prompt == draft.prompt);
    CHECK(words.style == draft.style);
    CHECK(words.custom_style == draft.custom_style);
    CHECK(smart_creation_missing_input(words, SmartCreationInputMode::Text) == nullptr);
    CHECK_FALSE(smart_creation_has_mixed_input(words));
    CHECK(smart_creation_has_mixed_input(draft));
    CHECK(smart_creation_submission_input(draft, SmartCreationInputMode::Image, true) == picture);
    CHECK(draft.image_path == "reference.png");
    CHECK(draft.prompt == "a small cat");
}

TEST_CASE("Smart creation validates the selected draft even if the other tab has content", "[UiRedesign][SmartCreationInput]")
{
    ModelGenerationUIInput draft;
    draft.image_path = "missing.png";
    draft.prompt = std::string(" \t\r\n") + "\xE3\x80\x80";
    const auto picture = smart_creation_submission_input(draft, SmartCreationInputMode::Image, false);
    const auto* picture_error = smart_creation_missing_input(picture, SmartCreationInputMode::Image);
    REQUIRE(picture_error != nullptr);
    CHECK(std::string(picture_error) == "smart_missing_image");
    const auto words = smart_creation_submission_input(draft, SmartCreationInputMode::Text, true);
    const auto* text_error = smart_creation_missing_input(words, SmartCreationInputMode::Text);
    REQUIRE(text_error != nullptr);
    CHECK(std::string(text_error) == "smart_missing_description");
    CHECK(smart_creation_has_description(" \tcat "));
    CHECK(smart_creation_has_description("\xE3\x80\x80" "cat"));

    const auto max_bytes = ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES;
    for (const auto bytes : {max_bytes - 1, max_bytes, max_bytes + 1}) {
        draft.prompt = "\xE7\x8C\xAB" + std::string(bytes - 3, 'x');
        const auto with_image = smart_creation_submission_input(draft, SmartCreationInputMode::Image, true);
        const auto text_only = smart_creation_submission_input(draft, SmartCreationInputMode::Text, true);
        CHECK(smart_creation_missing_input(with_image, SmartCreationInputMode::Image) == nullptr);
        CHECK(with_image.prompt.empty());
        CHECK(text_only.prompt == draft.prompt);
        CHECK(design_generation_rejection(text_only, true, false, {}, true) ==
            (bytes > max_bytes ? "prompt_too_long" : ""));
    }
}

TEST_CASE("Smart creation selects the original input on opening history", "[UiRedesign][SmartCreationInput]")
{
    ModelGenerationUIInput record;
    CHECK(smart_creation_history_mode(record, false) == SmartCreationInputMode::Image);
    record.image_path = "reference.png";
    CHECK(smart_creation_history_mode(record, true) == SmartCreationInputMode::Image);
    record.prompt = "old description";
    CHECK(smart_creation_history_mode(record, true) == SmartCreationInputMode::Image);
    CHECK(smart_creation_history_mode(record, false) == SmartCreationInputMode::Text);
    record.image_path.clear();
    CHECK(smart_creation_history_mode(record, false) == SmartCreationInputMode::Text);
}

TEST_CASE("Creation bitmaps invalidate on content size and DPI instead of file paths", "[UiRedesign][CreationPreview]")
{
    CreationBitmapCache cache;
    const wxSize bounds(503, 671);
    CHECK_FALSE(cache.current(1, bounds, 1.0));
    cache.installed(1, bounds, 1.0);
    CHECK(cache.current(1, bounds, 1.0));
    // A successful reload gets a new content generation even for the same path.
    CHECK_FALSE(cache.current(2, bounds, 1.0));
    CHECK_FALSE(cache.current(1, wxSize(402, 536), 1.0));
    CHECK_FALSE(cache.current(1, bounds, 1.25));
    cache.installed(2, wxSize(402, 536), 1.25);
    CHECK(cache.current(2, wxSize(402, 536), 1.25));
    cache.reset();
    CHECK_FALSE(cache.has_bitmap());
    CHECK_FALSE(cache.current(2, wxSize(402, 536), 1.25));
}

TEST_CASE("An uninstalled creation bitmap stays dirty until its actual handoff", "[UiRedesign][CreationPreview]")
{
    CreationBitmapCache cache;
    cache.installed(7, wxSize(100, 100), 1.0);
    // Preparing a replacement, hiding, or rejecting its result must not cache it.
    for (int update = 0; update < 100; ++update) {
        CHECK(cache.current(7, wxSize(100, 100), 1.0));
        CHECK_FALSE(cache.current(8, wxSize(100, 100), 1.0));
    }
    cache.installed(8, wxSize(100, 100), 1.0);
    CHECK_FALSE(cache.current(7, wxSize(100, 100), 1.0));
    CHECK(cache.current(8, wxSize(100, 100), 1.0));
}

TEST_CASE("AI history retains the settings and content together without covering fixed navigation", "[UiRedesign][WorkbenchPresentation]")
{
    // These are already screen pixels, including a non-integer DPI conversion
    // and the real gap between sibling containers. No second DIP conversion.
    const wxRect settings(111, 55, 401, 720), content(528, 55, 992, 720);
    const auto cover = workbench_retained_page_bounds(content, settings);
    CHECK(cover == wxRect(111, 55, 1409, 720));
    CHECK_FALSE(cover.Contains(wxPoint(90, 100)));
    const wxRect expanded_content(111, 55, 1409, 720);
    CHECK(workbench_retained_page_bounds(expanded_content, {}) == cover);
    CHECK(workbench_retained_page_bounds(content, {}) == content);
    const auto card = workbench_import_card_bounds(cover, wxRect(0, 0, 1600, 900), wxSize(410, 240));
    CHECK(cover.Contains(card));
    CHECK(card.width < cover.width);
    CHECK(card.height < cover.height);
}

TEST_CASE("A workbench result batch publishes the final state once and commands remain immediate",
          "[UiRedesign][SlicingRefresh]")
{
    WorkbenchPublicationBatch batch;
    int state = 0;
    std::vector<int> observed;
    const auto publish = [&] { if (batch.request()) observed.push_back(state); };
    batch.begin();
    for (int next : {1, 2, 3}) { state = next; publish(); }
    CHECK(observed.empty());
    if (batch.finish()) publish();
    REQUIRE(observed.size() == 1);
    CHECK(observed.back() == 3);
    state = 4;
    publish();
    REQUIRE(observed.size() == 2);
    CHECK(observed.back() == 4);
}

TEST_CASE("Nested workbench result drains do not publish an intermediate state",
          "[UiRedesign][SlicingRefresh]")
{
    WorkbenchPublicationBatch batch;
    batch.begin();
    batch.begin();
    CHECK_FALSE(batch.request());
    CHECK_FALSE(batch.finish());
    CHECK_FALSE(batch.request());
    CHECK(batch.finish());
    CHECK(batch.request());
    batch.begin();
    CHECK_FALSE(batch.finish());
}

TEST_CASE("Repeated parameter visibility preserves layout while hiding and restoring rows changes it",
          "[UiRedesign][SlicingRefresh]")
{
    wxBoxSizer rows(wxVERTICAL);
    auto* first = rows.Add(10, 12);
    auto* second = rows.Add(10, 18);
    CHECK(rows.GetMinSize().y == 30);
    for (int tick = 0; tick < 60; ++tick) {
        CHECK_FALSE(set_slicing_detail_visible(*first, true));
        CHECK_FALSE(set_slicing_detail_visible(*second, true));
    }
    CHECK(set_slicing_detail_visible(*second, false));
    CHECK(rows.GetMinSize().y == 12);
    CHECK_FALSE(set_slicing_detail_visible(*second, false));
    CHECK(set_slicing_detail_visible(*second, true));
    CHECK(rows.GetMinSize().y == 30);
}

TEST_CASE("Unchanged slicing notifications neither assign parameter rows nor request a page repaint",
          "[UiRedesign][SlicingRefresh]")
{
    SmartSlicingWorkbenchState state;
    state.sidebar_scope = "plate-a";
    SliceParameterGroup ready{{"0.20 mm", "0.28 mm", "0.12 mm"}, {{"time", "60 min", "native", true}, {"material", "20 g", "native", true}}};
    SlicingParameterPresentation display;
    REQUIRE(display.submit(state, state.selected_goal, ready, true, SliceStatistics::Estimate));
    int assignments = 0, page_paints = 0;
    for (int tick = 0; tick < 60; ++tick) {
        if (display.submit(state, state.selected_goal, ready, true, SliceStatistics::Estimate)) ++assignments;
        if (slicing_surface_paint_required(Presentation::Dirty::Content | Presentation::Dirty::Overlay)) ++page_paints;
    }
    CHECK(assignments == 0);
    CHECK(page_paints == 0);
    CHECK(slicing_surface_paint_required(Presentation::Dirty::Layout));
    CHECK(slicing_surface_paint_required(Presentation::Dirty::Barrier));
    CHECK(slicing_surface_paint_required(Presentation::Dirty::Paint));
}

TEST_CASE("After moving a model the sidebar retains its values and updates each result in place",
          "[UiRedesign][SlicingRefresh]")
{
    SmartSlicingWorkbenchState state;
    state.sidebar_scope = "plate-a";
    state.session.workspace_revision = {1, 2, 3, "before-move"};
    SlicingParameterPresentation display;
    const SliceParameterGroup old{{"0.20", "0.28", "0.12"},
        {{"time", "60", {}, true}, {"material", "20", {}, true}, {"layer", "0.20", {}}, {"manual", "preserved", {}}}};
    const auto initial = GENERATE(SliceStatistics::Pending, SliceStatistics::Estimate, SliceStatistics::Official);
    REQUIRE(display.submit(state, state.selected_goal, old, true, initial));
    state.session.workspace_revision = {2, 2, 3, "after-move"};
    state.analyzing = true;
    CHECK_FALSE(display.submit(state, state.selected_goal, {}, false, SliceStatistics::Pending));
    CHECK(display.group() == old);
    CHECK(display.retaining_previous());
    CHECK(display.retaining_official() == (initial == SliceStatistics::Official));

    auto recommendation = old;
    recommendation.layers[0] = "0.22";
    recommendation.details[2].value = "0.22";
    REQUIRE(display.submit(state, state.selected_goal, recommendation, true, SliceStatistics::Pending));
    CHECK(display.group() == recommendation);

    auto estimate = recommendation;
    estimate.details[0].value = "55";
    estimate.details[1].value = "18";
    state.analyzing = false;
    REQUIRE(display.submit(state, state.selected_goal, estimate, true, SliceStatistics::Estimate));
    CHECK(display.group() == estimate);
    CHECK_FALSE(display.retaining_previous());
    CHECK_FALSE(display.retaining_official());
}

TEST_CASE("Sidebar values are scoped to the plate, model, presets, source and selected goal",
          "[UiRedesign][SlicingRefresh]")
{
    using namespace Slic3r::AI::SmartSlicing;
    SmartSlicingWorkbenchState state;
    state.sidebar_scope = "original";
    const SliceParameterGroup ready{{"0.20", "0.28", "0.12"}, {{"time", "60", {}, true}}};
    const SliceParameterGroup pending{{"waiting", "waiting", "waiting"}, {{"time", "waiting", {}, true}}};
    for (int identity = 0; identity < 3; ++identity) {
        SlicingParameterPresentation display;
        auto current = state;
        REQUIRE(display.submit(current, current.selected_goal, ready, true, SliceStatistics::Estimate));
        if (identity == 0) current.sidebar_scope = "replacement";
        if (identity == 1) current.recommendation_source = SlicingRecommendationSource::Cloud;
        if (identity == 2) current.selected_goal = RecommendationGoal::Quality;
        CHECK(display.submit(current, current.selected_goal, pending, false, SliceStatistics::Pending));
        CHECK(display.group() == pending);
        CHECK_FALSE(display.retaining_previous());
    }
}

TEST_CASE("Failed and canceled sidebar refreshes keep the last usable statistics",
          "[UiRedesign][SlicingRefresh]")
{
    using namespace Slic3r::AI::SmartSlicing;
    SmartSlicingWorkbenchState state;
    state.sidebar_scope = "plate-a";
    state.session.workspace_revision = {1, 2, 3, "plate-a"};
    const SliceParameterGroup ready{{"0.20", "0.28", "0.12"}, {{"time", "60", {}, true}, {"material", "20", {}, true}}};
    const SliceParameterGroup fallback = {{"0.20", "0.28", "0.12"}, {{"time", "70", "AI", true}, {"material", "19", "AI", true}}};
    for (int failure = 0; failure < 4; ++failure) {
        SlicingParameterPresentation display;
        auto current = state;
        REQUIRE(display.submit(current, current.selected_goal, ready, true, SliceStatistics::Estimate));
        if (failure == 0) current.session.state = RecommendationSessionState::Canceled;
        if (failure == 1) current.cloud_recommendation.status = CloudRecommendationStatus::Failed;
        if (failure == 2) current.diagnostic = "estimate_unavailable";
        if (failure == 3) {
            current.exact_estimate.status = ExactEstimateStatus::Failed;
            current.exact_estimate.revision = current.session.workspace_revision;
            current.exact_estimate.goal = current.selected_goal;
        }
        REQUIRE(slicing_parameter_group_terminal(current, current.selected_goal));
        CHECK_FALSE(display.submit(current, current.selected_goal, fallback, true, SliceStatistics::Approximation));
        CHECK(display.group() == ready);
    }
}

TEST_CASE("Sidebar statistics require a complete estimate bound to the displayed recommendation",
          "[UiRedesign][SlicingRefresh]")
{
    using namespace Slic3r::AI::SmartSlicing;
    SmartSlicingWorkbenchState state;
    state.session.workspace_revision = {1, 2, 3, "plate-a"};
    SliceRecommendation plan;
    plan.mode = SliceMode::BALANCED;
    plan.layer_height_mm = 0.20;
    auto& estimate = state.exact_estimate;
    estimate.status = ExactEstimateStatus::Ready;
    estimate.revision = state.session.workspace_revision;
    estimate.goal = state.selected_goal;
    estimate.parameters = plan;
    estimate.estimated_time_seconds = 3600;
    const auto ready = [&] {
        return slicing_estimate_statistics_ready(estimate, state.session.workspace_revision, state.selected_goal, plan);
    };
    CHECK_FALSE(ready());
    estimate.material_grams = 20;
    REQUIRE(ready());
    SECTION("the trial is running") { estimate.status = ExactEstimateStatus::Running; }
    SECTION("the result belongs to a previous placement") { ++estimate.revision.model_revision; }
    SECTION("the result used a different process") { estimate.parameters->layer_height_mm = 0.12; }
    SECTION("the result used a different goal") { estimate.goal = RecommendationGoal::Speed; }
    CHECK_FALSE(ready());
}

TEST_CASE("Cancel and unavailable estimates immediately replace calculating text with the existing fallback",
          "[UiRedesign][SlicingRefresh]")
{
    using namespace Slic3r::AI::SmartSlicing;
    SmartSlicingWorkbenchState state;
    state.session.workspace_revision = {1, 2, 3, "plate-a"};
    SliceRecommendation parameters;
    state.session.state = RecommendationSessionState::Canceled;
    const auto estimate = slicing_display_estimate(state, state.selected_goal, parameters);
    CHECK(estimate.status == ExactEstimateStatus::Failed);
    const auto rows = exact_estimate_detail_rows(parameters, estimate);
    REQUIRE(rows.size() > 2);
    CHECK(rows[0].value != _L("计算中..."));
    // A ready result from a different revision or goal never replaces this fallback.
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    state.exact_estimate.parameters = parameters;
    state.exact_estimate.revision = {1, 9, 3, "old-plate"};
    CHECK(slicing_display_estimate(state, state.selected_goal, parameters).status == ExactEstimateStatus::Failed);
}

TEST_CASE("Image history yields space to the center in a narrow window", "[UiRedesign][ImageWorkspaceLayout]")
{
    ImageWorkspaceLayout layout;
    // A 1005 DIP frame leaves about 490 DIP after navigation and settings.
    layout.set_width(490);
    CHECK_FALSE(layout.expanded());
    CHECK_FALSE(layout.can_expand());
    layout.toggle();
    CHECK_FALSE(layout.expanded());
    CHECK(490 - layout.history_rail_width - layout.history_gap >= layout.center_min_width);
    layout.set_width(layout.center_min_width + layout.history_gap + layout.history_width);
    CHECK(layout.expanded());
}

TEST_CASE("Automatic image history collapse preserves the user's drawer preference", "[UiRedesign][ImageWorkspaceLayout]")
{
    ImageWorkspaceLayout layout;
    layout.set_width(1100);
    REQUIRE(layout.expanded());
    layout.set_width(490);
    CHECK_FALSE(layout.expanded());
    layout.set_width(1100);
    CHECK(layout.expanded());
    layout.toggle();
    CHECK_FALSE(layout.expanded());
    layout.set_width(490);
    layout.set_width(1100);
    CHECK_FALSE(layout.expanded());
    layout.toggle();
    CHECK(layout.expanded());
}

TEST_CASE("Transient zero image page sizes do not alter drawer layout", "[UiRedesign][ImageWorkspaceLayout]")
{
    ImageWorkspaceLayout layout;
    layout.set_width(1100);
    layout.set_width(0);
    CHECK(layout.expanded());
    layout.set_width(-1);
    CHECK(layout.expanded());
}

TEST_CASE("Slicing progress keeps its position until the notification column reaches it", "[UiRedesign][CanvasNotificationLayout]")
{
    const wxRect preferred(560, 700, 320, 46);
    const wxSize canvas(1000, 800);
    REQUIRE(progress_above_notifications(preferred, canvas, {}, 8, 10));
    CHECK(*progress_above_notifications(preferred, canvas, {}, 8, 10) == preferred);
    CHECK(*progress_above_notifications(preferred, canvas, {{{600, 770, 380, 20}}, {}}, 8, 10) == preferred);
    const auto moved = progress_above_notifications(preferred, canvas, {{{600, 720, 380, 60}}, {}}, 8, 10);
    REQUIRE(moved);
    CHECK(moved->GetBottom() + 8 < 720);
}

TEST_CASE("Slicing progress clears the full notification stack and ignores other columns", "[UiRedesign][CanvasNotificationLayout]")
{
    const wxRect preferred(560, 700, 320, 46);
    const auto moved = progress_above_notifications(preferred, {1000, 800},
        {{{600, 720, 380, 60}, {600, 630, 380, 80}, {0, 10, 100, 200}, {600, -200, 380, 80}}, {}}, 8, 10);
    REQUIRE(moved);
    CHECK(moved->GetBottom() + 8 < 630);
    CHECK(moved->x == preferred.x);
    CHECK(moved->GetSize() == preferred.GetSize());
    CHECK_FALSE(progress_above_notifications(preferred, {1000, 800}, {{{600, 20, 380, 760}}, {}}, 8, 10));
}

TEST_CASE("Slicing progress shares the object card's horizontal bounds while avoiding the warning stack",
          "[UiRedesign][CanvasNotificationLayout]")
{
    const wxRect preferred(560, 700, 320, 46);
    const wxRect object_info(600, 720, 380, 60);
    const wxRect warning(960, 650, 30, 60);
    const auto on_card = progress_above_notifications(preferred, {1000, 800},
        {{object_info, warning}, object_info}, 8, 10);
    REQUIRE(on_card);
    CHECK(on_card->GetLeft() == object_info.GetLeft());
    CHECK(on_card->GetWidth() == object_info.GetWidth());
    CHECK(on_card->GetBottom() + 8 < warning.GetTop());

    const auto without_card = progress_above_notifications(preferred, {1000, 800}, {{warning}, {}}, 8, 10);
    REQUIRE(without_card);
    CHECK(*without_card == preferred);
}

TEST_CASE("Slicing progress keeps its horizontal bounds inside a narrow canvas", "[UiRedesign][CanvasNotificationLayout]")
{
    const wxRect preferred(-190, 310, 320, 46);
    const wxRect clipped_card(-20, 325, 230, 60);
    const auto on_card = progress_above_notifications(preferred, {250, 400}, {{clipped_card}, clipped_card}, 8, 10);
    REQUIRE(on_card);
    CHECK(on_card->GetLeft() == 0);
    CHECK(on_card->GetRight() == clipped_card.GetRight());

    const auto fallback = progress_above_notifications(preferred, {250, 400}, {}, 8, 10);
    REQUIRE(fallback);
    CHECK(fallback->GetLeft() == 10);
    CHECK(fallback->GetRight() == 239);
    CHECK_FALSE(progress_above_notifications(preferred, {20, 400}, {}, 8, 10));
}

TEST_CASE("Notification occupancy expires on canvas or size changes and clears when closed", "[UiRedesign][CanvasNotificationLayout]")
{
    CanvasNotificationLayout layout;
    int prepare = 0, preview = 0;
    const wxRect object_info(600, 720, 380, 60);
    CHECK(layout.update(&prepare, {1000, 800}, {{object_info}, {}}));
    CHECK(layout.update(&prepare, {1000, 800}, {{object_info}, object_info}));
    CHECK_FALSE(layout.update(&prepare, {1000, 800}, {{object_info}, object_info}));
    CHECK(layout.bounds(&prepare, {1000, 800}).visible.size() == 1);
    CHECK(layout.bounds(&prepare, {1000, 800}).object_info == object_info);
    CHECK(layout.bounds(&preview, {1000, 800}).visible.empty());
    CHECK(layout.bounds(&preview, {1000, 800}).object_info.IsEmpty());
    CHECK(layout.bounds(&prepare, {1200, 900}).visible.empty());
    CHECK(layout.bounds(&prepare, {1200, 900}).object_info.IsEmpty());
    CHECK(layout.update(&prepare, {1000, 800}, {}));
    CHECK(layout.bounds(&prepare, {1000, 800}).visible.empty());
    CHECK(layout.bounds(&prepare, {1000, 800}).object_info.IsEmpty());
}

TEST_CASE("Generation animation continues across progress refreshes and pauses outside the visible page",
          "[UiRedesign][ModelGenerationStarfield]")
{
    ModelGenerationAnimationClock clock;
    clock.synchronize(true, true, 10.0);
    CHECK(clock.running());
    CHECK_THAT(clock.elapsed(14.0), Catch::Matchers::WithinAbs(4.0, 1e-9));
    clock.synchronize(true, true, 14.0); // A progress poll must not restart the animation.
    CHECK_THAT(clock.elapsed(15.0), Catch::Matchers::WithinAbs(5.0, 1e-9));
    clock.synchronize(true, false, 15.0); // Hidden page or minimized frame.
    CHECK_FALSE(clock.running());
    CHECK_THAT(clock.elapsed(100.0), Catch::Matchers::WithinAbs(5.0, 1e-9));
    clock.synchronize(true, true, 100.0);
    CHECK_THAT(clock.elapsed(102.0), Catch::Matchers::WithinAbs(7.0, 1e-9));
    clock.synchronize(false, false, 102.0); // Completion, failure or an explicit stop.
    CHECK_FALSE(clock.running());
    CHECK_THAT(clock.elapsed(200.0), Catch::Matchers::WithinAbs(0.0, 1e-9));
    clock.synchronize(true, true, 200.0); // Another task starts a fresh session.
    CHECK_THAT(clock.elapsed(201.0), Catch::Matchers::WithinAbs(1.0, 1e-9));
}

TEST_CASE("The starfield gathers toward the center and disperses without a loop boundary jump",
          "[UiRedesign][ModelGenerationStarfield]")
{
    ModelGenerationStarfield stars;
    double dispersed_radius = 0.0, gathered_radius = 0.0;
    for (std::size_t i = 0; i < ModelGenerationStarfield::particle_count; ++i) {
        const auto dispersed = stars.sample(i, 0.0);
        const auto gathered = stars.sample(i, ModelGenerationStarfield::cycle_seconds / 2.0);
        dispersed_radius += std::hypot(dispersed.x - 0.5, dispersed.y - 0.5);
        gathered_radius += std::hypot(gathered.x - 0.5, gathered.y - 0.5);
        const auto before = stars.sample(i, ModelGenerationStarfield::cycle_seconds - 0.00001);
        const auto after = stars.sample(i, ModelGenerationStarfield::cycle_seconds + 0.00001);
        CHECK(std::hypot(before.x - after.x, before.y - after.y) < 0.0001);
    }
    CHECK(gathered_radius < dispersed_radius * 0.6);
}

TEST_CASE("Star positions stay finite and inside the viewport during a long generation",
          "[UiRedesign][ModelGenerationStarfield]")
{
    ModelGenerationStarfield stars;
    for (double time : {0.0, 0.1, 4.49, 4.5, 8.99, 9.0, 60.0, 300.0, 1800.0}) {
        for (std::size_t i = 0; i < ModelGenerationStarfield::particle_count; ++i) {
            const auto point = stars.sample(i, time);
            CHECK(std::isfinite(point.x));
            CHECK(std::isfinite(point.y));
            CHECK(point.x > 0.0);
            CHECK(point.x < 1.0);
            CHECK(point.y > 0.0);
            CHECK(point.y < 1.0);
            CHECK(point.opacity > 0.0);
            CHECK(point.opacity <= 1.0);
        }
    }
}

TEST_CASE("Reviewed estimates survive trial cancellation only for their bound native input and goal", "[UiRedesign][SliceDetails]")
{
    using namespace Slic3r::AI::SmartSlicing;
    const WorkspaceRevision reviewed{1, 2, 3, "reviewed"};
    const WorkspaceRevision applied{1, 4, 5, "applied"};
    SliceRecommendation plan;
    plan.mode = SliceMode::SPEED;
    plan.layer_height_mm = 0.26;
    ExactEstimateView trial;
    trial.status = ExactEstimateStatus::Ready;
    trial.revision = reviewed;
    trial.goal = RecommendationGoal::Speed;
    trial.parameters = plan;
    trial.estimated_time_seconds = 7200.0;
    trial.material_grams = 110.42;
    WorkbenchSliceEstimate display;
    display.capture(trial, reviewed, applied, trial.goal, plan);
    trial = {}; // Cancellation clears the worker view, not the reviewed display.
    const auto retained = display.for_slice(applied, RecommendationGoal::Speed, plan);
    REQUIRE(retained);
    CHECK(retained->revision == reviewed);
    CHECK(retained->status == ExactEstimateStatus::Ready);
    REQUIRE(retained->estimated_time_seconds);
    CHECK_THAT(*retained->estimated_time_seconds, Catch::Matchers::WithinAbs(7200.0, 0.001));
    REQUIRE(retained->material_grams);
    CHECK_THAT(*retained->material_grams, Catch::Matchers::WithinAbs(110.42, 0.001));
    CHECK_FALSE(display.for_slice(reviewed, RecommendationGoal::Speed, plan));
    CHECK_FALSE(display.for_slice(applied, RecommendationGoal::Quality, plan));
    auto edited = applied;
    ++edited.model_revision;
    CHECK_FALSE(display.for_slice(edited, RecommendationGoal::Speed, plan));
    edited = applied;
    ++edited.config_revision;
    CHECK_FALSE(display.for_slice(edited, RecommendationGoal::Speed, plan));
    edited = applied;
    ++edited.plate_revision;
    CHECK_FALSE(display.for_slice(edited, RecommendationGoal::Speed, plan));
    plan.layer_height_mm = 0.12;
    CHECK_FALSE(display.for_slice(applied, RecommendationGoal::Speed, plan));
}

TEST_CASE("Committed slicing statistics follow the current native toolpath and input", "[UiRedesign][SliceDetails]")
{
    using namespace Slic3r::AI::SmartSlicing;
    const WorkspaceRevision first_plate{1, 2, 3, "first"};
    const WorkspaceRevision second_plate{1, 2, 4, "second"};
    const WorkspaceRevision moved_tower{1, 2, 3, "moved"};
    const unsigned int result_id = 17;
    ExactEstimateView estimate;
    estimate.status = ExactEstimateStatus::Ready;
    estimate.revision = first_plate;
    estimate.parameters = SliceRecommendation{};
    CHECK_FALSE(committed_estimate_matches(estimate, first_plate, result_id));

    estimate.official_result_id = result_id;
    CHECK(committed_estimate_matches(estimate, first_plate, result_id));
    CHECK_FALSE(committed_estimate_matches(estimate, second_plate, result_id));
    CHECK_FALSE(committed_estimate_matches(estimate, moved_tower, result_id));
    CHECK_FALSE(committed_estimate_matches(estimate, first_plate, result_id + 1));
    CHECK(committed_estimate_matches(estimate, first_plate, result_id));

    estimate.status = ExactEstimateStatus::PositionChanged;
    CHECK_FALSE(committed_estimate_matches(estimate, first_plate, result_id));
}

TEST_CASE("Only completed estimates for the reviewed recommendation can be retained", "[UiRedesign][SliceDetails]")
{
    using namespace Slic3r::AI::SmartSlicing;
    const WorkspaceRevision revision{1, 2, 3, "current"};
    SliceRecommendation plan;
    ExactEstimateView trial;
    trial.status = ExactEstimateStatus::Ready;
    trial.revision = revision;
    trial.parameters = plan;
    WorkbenchSliceEstimate display;
    display.capture(trial, revision, revision, trial.goal, plan);
    REQUIRE(display.for_slice(revision, trial.goal, plan));
    for (const auto status : {ExactEstimateStatus::None, ExactEstimateStatus::Running, ExactEstimateStatus::Failed}) {
        trial.status = status;
        display.capture(trial, revision, revision, trial.goal, plan);
        CHECK_FALSE(display.for_slice(revision, trial.goal, plan));
    }
    trial.status = ExactEstimateStatus::Ready;
    trial.revision.fingerprint = "stale";
    display.capture(trial, revision, revision, trial.goal, plan);
    CHECK_FALSE(display.for_slice(revision, trial.goal, plan));
    trial.revision = revision;
    plan.wall_loops += 1;
    display.capture(trial, revision, revision, trial.goal, plan);
    CHECK_FALSE(display.for_slice(revision, trial.goal, plan));
}

TEST_CASE("A tower moved during an unfinished trial keeps its latest coordinates visible", "[UiRedesign][SliceDetails]")
{
    Slic3r::AI::SmartSlicing::SliceRecommendation plan;
    ExactEstimateView estimate;
    estimate.status = ExactEstimateStatus::PositionChanged;
    estimate.moved_tower_position = std::array<double, 2>{122.5, 98.75};
    const auto rows = exact_estimate_detail_rows(plan, estimate);
    const auto tower = std::find_if(rows.begin(), rows.end(), [](const auto& row) {
        return row.label == _L("擦料塔坐标");
    });
    REQUIRE(tower != rows.end());
    CHECK(tower->value == wxString::Format(_L("X %.2f / Y %.2f mm"), 122.5, 98.75));
    CHECK(rows.front().value == _L("待更新"));
    CHECK_FALSE(exact_estimate_can_apply(estimate));
}

TEST_CASE("A failed native trial shows hour and minute estimates in the existing time row", "[UiRedesign][SliceDetails]")
{
    Slic3r::AI::SmartSlicing::SliceRecommendation plan;
    plan.estimated_material_grams = 262.9;
    ExactEstimateView estimate;
    estimate.status = ExactEstimateStatus::Failed;
    const std::array examples {
        std::pair{51000.0, "14小时10分钟（AI估算）"},
        std::pair{2700.0, "45分钟（AI估算）"},
        std::pair{3599.0, "1小时0分钟（AI估算）"},
    };
    for (const auto& [seconds, expected] : examples) {
        plan.estimated_time_seconds = seconds;
        const auto rows = exact_estimate_detail_rows(plan, estimate);
        REQUIRE(rows.size() == 12);
        CHECK(rows[0].label == _L("预计打印时间"));
        CHECK(rows[0].value == wxString::FromUTF8(expected));
        CHECK(rows[0].section == _L("辅助参考"));
        CHECK(rows[1].label == _L("预计耗材"));
        CHECK(rows[1].value == _L("262.9 g（AI估算）"));
        CHECK(rows[2].label == _L("表面质量"));
    }
}

TEST_CASE("The time row keeps native progress and results without an AI estimate label", "[UiRedesign][SliceDetails]")
{
    Slic3r::AI::SmartSlicing::SliceRecommendation plan;
    ExactEstimateView estimate;
    estimate.status = ExactEstimateStatus::Failed;
    for (const double seconds : {0.0, -60.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
        plan.estimated_time_seconds = seconds;
        const auto rows = exact_estimate_detail_rows(plan, estimate);
        REQUIRE(rows.size() == 12);
        CHECK(rows[0].value == _L("暂无准确时间"));
        CHECK(rows[1].label == _L("预计耗材"));
    }

    plan.estimated_time_seconds = 51000.0;
    estimate.status = ExactEstimateStatus::Running;
    CHECK(exact_estimate_detail_rows(plan, estimate).front().value == _L("计算中..."));
    estimate.status = ExactEstimateStatus::PositionChanged;
    CHECK(exact_estimate_detail_rows(plan, estimate).front().value == _L("待更新"));
    estimate.status = ExactEstimateStatus::Ready;
    estimate.estimated_time_seconds = 7200.0;
    CHECK(exact_estimate_detail_rows(plan, estimate).front().value == _L("2 小时 0 分钟"));
}

TEST_CASE("Formal statistics update the metrics while every recommendation detail remains visible", "[UiRedesign][SliceDetails]")
{
    Slic3r::AI::SmartSlicing::SliceRecommendation plan;
    plan.estimated_time_seconds = 51000.0;
    plan.layer_height_mm = 0.26;
    plan.wall_loops = 2;
    plan.sparse_infill_density_percent = 10;
    plan.sparse_infill_pattern = "grid";
    plan.outer_wall_speed_mm_s = 200;
    plan.enable_support = true;
    plan.support_threshold_angle_deg = 60;
    plan.adaptive_layer_height = false;
    plan.arachne_wall_generator = true;
    ExactEstimateView estimate;
    estimate.status = ExactEstimateStatus::Ready;
    estimate.estimated_time_seconds = 7200;
    estimate.material_grams = 100;
    const auto before = exact_estimate_detail_rows(plan, estimate);
    const auto slicing = exact_estimate_detail_rows(plan, estimate, {}, true, true);
    const std::vector<SliceDetailRow> statistics{
        {_L("打印时间"), _L("6 小时 9 分钟"), _L("正式切片结果")},
        {_L("实际耗材"), "110.42 g", _L("正式切片结果")}};
    // Even a cancelled/missing trial must not add AI fallback rows to a formal result.
    estimate.status = ExactEstimateStatus::Failed;
    const auto completed = exact_estimate_detail_rows(plan, estimate, statistics);
    REQUIRE(before.size() == 12);
    REQUIRE(slicing.size() == before.size());
    REQUIRE(completed.size() == before.size());
    CHECK(slicing[0].value == before[0].value);
    CHECK(slicing[1].value == before[1].value);
    CHECK(slicing[0].label == _L("切片前预计时间"));
    for (size_t i = 0; i < statistics.size(); ++i) {
        CHECK(completed[i].label == statistics[i].label);
        CHECK(completed[i].value == statistics[i].value);
    }
    for (size_t i = 2; i < before.size(); ++i) {
        CHECK(slicing[i].label == before[i].label);
        CHECK(slicing[i].value == before[i].value);
        CHECK(completed[i].label == before[i].label);
        CHECK(completed[i].value == before[i].value);
        CHECK(completed[i].section == before[i].section);
    }
}

TEST_CASE("A native slice without completed estimates waits for its own result", "[UiRedesign][SliceDetails]")
{
    Slic3r::AI::SmartSlicing::SliceRecommendation plan;
    const auto rows = exact_estimate_detail_rows(plan, {}, {}, false, true);
    REQUIRE(rows.size() == 12);
    CHECK(rows[0].value == _L("等待切片结果"));
    CHECK(rows[1].value == _L("等待切片结果"));
}

TEST_CASE("Pending cloud recommendations do not inherit completion from local baselines", "[UiRedesign][CloudRecommendationPresentation]")
{
    SmartSlicingWorkbenchState state;
    state.lightweight_analysis.emplace();
    state.lightweight_analysis->completed = true;
    const auto goal = Slic3r::AI::SmartSlicing::RecommendationGoal::Balanced;
    using Stage = RecommendationPresentationStage;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingLocal);
    state.recommendation_source = SlicingRecommendationSource::Cloud;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::Idle);
    state.cloud_recommendation.status = CloudRecommendationStatus::Preparing;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::PreparingCloud);
    state.cloud_recommendation.status = CloudRecommendationStatus::Requesting;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::RequestingCloud);
    state.analyzing = true;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::RequestingCloud);
    state.cloud_recommendation.status = CloudRecommendationStatus::Ready;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::Analyzing);
    state.analyzing = false;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingCloud);
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    state.exact_estimate.parameters = state.lightweight_analysis->recommendations[0];
    CHECK(workbench_recommendation_stage(state, goal) == Stage::CloudReady);
    state.cloud_recommendation.status = CloudRecommendationStatus::Failed;
    state.recommendation_source = SlicingRecommendationSource::Local;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::CloudFailed);
}

TEST_CASE("Cloud readiness distinguishes the current exact estimate from unrelated trials", "[UiRedesign][CloudRecommendationPresentation]")
{
    SmartSlicingWorkbenchState state;
    state.recommendation_source = SlicingRecommendationSource::Cloud;
    state.cloud_recommendation.status = CloudRecommendationStatus::Ready;
    state.session.workspace_revision = {1, 2, 3, "current"};
    state.exact_estimate.revision = state.session.workspace_revision;
    state.exact_estimate.status = ExactEstimateStatus::Running;
    const auto goal = state.exact_estimate.goal;
    using Stage = RecommendationPresentationStage;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingCloud);
    state.exact_estimate.revision.fingerprint = "old";
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingCloud);
    state.exact_estimate.revision = state.session.workspace_revision;
    CHECK(workbench_recommendation_stage(state, Slic3r::AI::SmartSlicing::RecommendationGoal::Speed) == Stage::EstimatingCloud);
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::CloudReady);
    state.exact_estimate.status = ExactEstimateStatus::Failed;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::CloudReady);
}

TEST_CASE("Local recommendations remain estimating until their matching preview reaches a terminal state", "[UiRedesign][CloudRecommendationPresentation]")
{
    SmartSlicingWorkbenchState state;
    state.session.workspace_revision = {1, 2, 3, "current"};
    state.lightweight_analysis.emplace();
    state.lightweight_analysis->completed = true;
    const auto goal = state.selected_goal;
    using Stage = RecommendationPresentationStage;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingLocal);
    CHECK_FALSE(workbench_show_reanalyze(state));
    state.exact_estimate.status = ExactEstimateStatus::Running;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingLocal);
    state.exact_estimate.revision = state.session.workspace_revision;
    state.exact_estimate.parameters = state.lightweight_analysis->recommendations[0];
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::LocalReady);
    CHECK(workbench_show_reanalyze(state));
    state.exact_estimate.status = ExactEstimateStatus::Failed;
    CHECK(workbench_recommendation_stage(state, goal) == Stage::LocalReady);
    CHECK(workbench_show_reanalyze(state));
    state.exact_estimate.revision.fingerprint = "old";
    CHECK(workbench_recommendation_stage(state, goal) == Stage::EstimatingLocal);
}

TEST_CASE("Matching official statistics end preview busy state without waiting for a discarded trial", "[UiRedesign][CloudRecommendationPresentation]")
{
    SmartSlicingWorkbenchState state;
    state.lightweight_analysis.emplace();
    state.lightweight_analysis->completed = true;
    state.exact_estimate.status = ExactEstimateStatus::Running;
    state.official.phase = Slic3r::AI::SmartSlicing::OfficialSlicePhase::Completed;
    state.official_statistics_ready = true;
    CHECK_FALSE(workbench_estimate_pending(state, state.selected_goal));
    CHECK_FALSE(workbench_analysis_busy(state));
    CHECK(workbench_show_reanalyze(state));
    CHECK(workbench_recommendation_stage(state, state.selected_goal) == RecommendationPresentationStage::LocalReady);
    CHECK(workbench_estimate_pending(state, Slic3r::AI::SmartSlicing::RecommendationGoal::Quality));
    // The host clears this binding for changed input or a different recommendation.
    state.official_statistics_ready = false;
    CHECK(workbench_analysis_busy(state));
    CHECK_FALSE(workbench_show_reanalyze(state));
    CHECK(workbench_recommendation_stage(state, state.selected_goal) == RecommendationPresentationStage::EstimatingLocal);
}

TEST_CASE("Design inputs follow the selected provider catalog independently of other providers", "[UiRedesign][GenerationProviderAvailability]")
{
    AIModelGenerationClient::ProviderCatalog yoyo {"image", "yoyoclaw", "ready", "image-a",
        {{"image-a", "Image A", true}, {"image-b", "Image B", true}, {"disabled", "Disabled", false}}, "", "", false};
    AIModelGenerationClient::ProviderCatalog gpt {"image", "gpt", "not_configured", "", {}, "", "", false};
    yoyo.connection_state = "connected";
    gpt.connection_state = "not_configured";
    PostGenerationUiState workbench;
    ModelGenerationUIInput input;
    input.image_path = "reference.png";
    CHECK(design_generation_available(input, yoyo.supports_model("image-a"), false, workbench, true));
    CHECK_FALSE(design_generation_available(input, gpt.supports_model(""), false, workbench, true));
    CHECK(yoyo.supports_model("image-b"));
    CHECK_FALSE(yoyo.supports_model("disabled"));
    CHECK_FALSE(yoyo.supports_model("missing"));
    CHECK_FALSE(yoyo.supports_model(""));
    CHECK(yoyo.remotely_connected());
    input.image_path.clear();
    CHECK_FALSE(design_generation_available(input, yoyo.supports_model("image-a"), false, workbench, true));
    input.prompt = "a small sculpture";
    CHECK(design_generation_available(input, yoyo.supports_model("image-a"), false, workbench, true));
    CHECK_FALSE(design_generation_available(input, yoyo.supports_model("image-a"), true, workbench, true));
    gpt = {"image", "gpt", "ready", "gpt", {{"gpt", "GPT", true}}, "", "", false};
    gpt.connection_state = "configured";
    yoyo.state = "error";
    CHECK(design_generation_available(input, gpt.supports_model(""), false, workbench, true));
    CHECK(gpt.ready());
    CHECK_FALSE(gpt.remotely_connected());
    CHECK_FALSE(yoyo.supports_model("image-a"));
}

TEST_CASE("Geometry catalogs require an available model and remain independent of image catalogs", "[UiRedesign][GenerationProviderAvailability]")
{
    AIModelGenerationClient::ProviderCatalog geometry {"geometry", "yoyoclaw", "ready", "mesh",
        {{"mesh", "Mesh", true}}, "", "", false};
    AIModelGenerationClient::ProviderCatalog image {"image", "yoyoclaw", "empty", "", {}, "", "", false};
    geometry.connection_state = "connected";
    CHECK(geometry.supports_model("mesh"));
    CHECK_FALSE(geometry.supports_model("image-a"));
    CHECK_FALSE(image.ready());
    geometry.models[0].available = false;
    CHECK_FALSE(geometry.ready());
    CHECK_FALSE(geometry.supports_model("mesh"));
    geometry.state = "checking";
    geometry.models[0].available = true;
    CHECK_FALSE(geometry.supports_model("mesh"));
}

TEST_CASE("Preview auto-fit waits for a ready viewport and frames each result once", "[UiRedesign][PreviewAutoFit]")
{
    PreviewAutoFitState state;
    state.request();
    CHECK(state.pending());
    CHECK_FALSE(state.consume(41, false, true, true));
    CHECK_FALSE(state.consume(41, true, false, true));
    CHECK_FALSE(state.consume(41, true, true, false));
    CHECK(state.pending());

    CHECK(state.consume(41, true, true, true));
    CHECK_FALSE(state.pending());
    REQUIRE(state.last_result_id());
    CHECK(*state.last_result_id() == 41);

    state.request();
    CHECK_FALSE(state.consume(41, true, true, true));
    CHECK_FALSE(state.pending());

    state.request();
    CHECK(state.consume(42, true, true, true));
    CHECK(*state.last_result_id() == 42);
}

TEST_CASE("Slicing navigation waits for analysis and workspace operations to finish", "[UiRedesign][WorkbenchNavigation]")
{
    CHECK(workbench_mode_switch_allowed(false, false, false, false, false));
    CHECK_FALSE(workbench_mode_switch_allowed(false, false, false, false, true));
    CHECK_FALSE(workbench_mode_switch_allowed(true, false, false, false, false));
    CHECK_FALSE(workbench_mode_switch_allowed(false, true, false, false, false));
    CHECK_FALSE(workbench_mode_switch_allowed(false, false, true, false, false));
    CHECK_FALSE(workbench_mode_switch_allowed(false, false, false, true, false));
    CHECK(workbench_navigation_allowed(false, true));
    CHECK(workbench_navigation_allowed(true, false));
    CHECK_FALSE(workbench_navigation_allowed(true, true));
}

TEST_CASE("Redesign page transitions reject overlap and ignore late readiness callbacks",
          "[UiRedesign][WorkbenchNavigation]")
{
    RedesignPageTransition transition;
    const auto first = transition.begin({1, 0}, {2, 1});
    REQUIRE(first);
    CHECK(transition.active());
    CHECK(transition.phase() == RedesignPageTransition::Phase::Preparing);
    CHECK_FALSE(transition.begin({1, 0}, {3, 0}));
    CHECK_FALSE(transition.commit(*first));
    REQUIRE(transition.mark_ready(*first));
    CHECK(transition.phase() == RedesignPageTransition::Phase::Ready);
    REQUIRE(transition.begin_reveal(*first));
    CHECK(transition.phase() == RedesignPageTransition::Phase::Revealing);
    CHECK(transition.commit(*first));
    CHECK_FALSE(transition.active());
    CHECK(transition.phase() == RedesignPageTransition::Phase::Idle);

    const auto second = transition.begin({2, 1}, {3, 0});
    REQUIRE(second);
    CHECK(*second > *first);
    CHECK_FALSE(transition.mark_ready(*first));
    CHECK_FALSE(transition.rollback(*first));
    CHECK(transition.rollback(*second));
    CHECK_FALSE(transition.current(*second));
}

TEST_CASE("Redesign page reveal requires a ready current transition",
          "[UiRedesign][WorkbenchNavigation]")
{
    RedesignPageTransition transition;
    const auto token = transition.begin({1, 0}, {2, 0});
    REQUIRE(token);
    CHECK_FALSE(transition.begin_reveal(*token));
    CHECK_FALSE(transition.begin_reveal(*token + 1));
    REQUIRE(transition.mark_ready(*token));
    CHECK(transition.begin_reveal(*token));
    CHECK_FALSE(transition.begin_reveal(*token));
    CHECK(transition.rollback(*token));
}

TEST_CASE("Workbench import reveals only a new frame at the fitted layout",
          "[UiRedesign][WorkbenchNavigation][WorkbenchImportPresentation]")
{
    using Status = WorkbenchImportFrameGate::Status;
    WorkbenchImportFrameGate gate;
    Presentation::PresentationStamp layout {4, 1, 3, 1000, 700, 192};
    gate.reset(20);
    CHECK(gate.observe(layout, true, 20) == Status::Waiting);
    CHECK(gate.observe(layout, false, 21) == Status::Waiting);
    REQUIRE(gate.observe(layout, true, 22) == Status::FitCamera);
    gate.camera_fitted(layout, 22);
    CHECK(gate.observe(layout, true, 22) == Status::Waiting);

    SECTION("the viewport resizes") { ++layout.width; }
    SECTION("the scale changes at the same size") { layout.dpi = 120; }
    SECTION("the window is restored at the same size and DPI") { ++layout.layout; }

    CHECK(gate.observe(layout, true, 23) == Status::Waiting);
    CHECK(gate.observe(layout, true, 23) == Status::Waiting);
    REQUIRE(gate.observe(layout, true, 24) == Status::FitCamera);
    gate.camera_fitted(layout, 24);
    CHECK(gate.observe(layout, true, 24) == Status::Waiting);
    CHECK(gate.observe(layout, true, 25) == Status::Ready);
}

TEST_CASE("Leaving an import blocks late presentation and a view retry needs new frames",
          "[UiRedesign][WorkbenchNavigation][WorkbenchImportPresentation]")
{
    using Status = WorkbenchImportFrameGate::Status;
    RedesignPageTransition route;
    WorkbenchImportFrameGate gate;
    const auto initial = route.begin({2, 0}, {2, 1});
    REQUIRE(initial);
    CHECK_FALSE(route.begin({2, 0}, {2, 1}));
    const Presentation::PresentationStamp initial_layout {4, *initial, 3, 1000, 700, 192};
    gate.reset(10);
    REQUIRE(gate.observe(initial_layout, true, 11) == Status::FitCamera);
    gate.camera_fitted(initial_layout, 11);
    REQUIRE(route.rollback(*initial));

    const auto retry = route.begin({2, 0}, {2, 1});
    REQUIRE(retry);
    CHECK_FALSE(route.mark_ready(*initial));
    CHECK_FALSE(route.commit(*initial));
    const Presentation::PresentationStamp retry_layout {6, *retry, 3, 1000, 700, 192};
    gate.reset(12);
    CHECK(gate.observe(retry_layout, true, 12) == Status::Waiting);
    REQUIRE(gate.observe(retry_layout, true, 13) == Status::FitCamera);
    gate.camera_fitted(retry_layout, 13);
    REQUIRE(gate.observe(retry_layout, true, 14) == Status::Ready);
    REQUIRE(route.mark_ready(*retry));
    CHECK(route.commit(*retry));
}

TEST_CASE("Workspace navigation exposes Workbench, Slice and Print as separate tabs",
          "[UiRedesign][WorkbenchNavigation]")
{
    using Page = RedesignWorkspacePage;
    REQUIRE(redesign_navigation_items.size() == 5);
    CHECK(redesign_navigation_items[0].page == Page::Assets);
    CHECK(redesign_navigation_items[1].page == Page::Image);
    CHECK(redesign_navigation_items[2].page == Page::Model);
    CHECK(redesign_navigation_items[3].page == Page::Slice);
    CHECK(redesign_navigation_items[4].page == Page::Print);
}

TEST_CASE("Visiting Workbench and Print preserves the retained Slice view",
          "[UiRedesign][WorkbenchNavigation]")
{
    using Page = RedesignWorkspacePage;
    using View = RedesignModelView;
    RedesignPageCoordinator coordinator;
    CHECK(retained_slice_view(coordinator.slice_view(), false) == View::Slicing);
    coordinator.select_route(Page::Slice, View::Preview);
    coordinator.select_route(Page::Model);
    CHECK(coordinator.view() == View::Workbench);
    coordinator.select_route(Page::Print);
    CHECK(coordinator.navigation_page() == Page::Print);
    CHECK(retained_slice_view(coordinator.slice_view(), true) == View::Preview);
    CHECK(retained_slice_view(coordinator.slice_view(), false) == View::Slicing);
}

TEST_CASE("A staged slice handoff highlights Workbench until its first frame commits",
          "[UiRedesign][WorkbenchNavigation]")
{
    using Page = RedesignWorkspacePage;
    using View = RedesignModelView;
    RedesignPageCoordinator coordinator;
    coordinator.select_route(Page::Model);
    const RedesignPageRoute source {int(Page::Model), int(View::Workbench)};
    const RedesignPageRoute target {int(Page::Slice), int(View::Slicing)};
    auto pending = coordinator.transition().begin(source, target);
    REQUIRE(pending);
    coordinator.select_route(Page::Slice, View::Slicing);
    CHECK(coordinator.navigation_page() == Page::Model);
    coordinator.select_route(Page::Model);
    REQUIRE(coordinator.transition().rollback(*pending));
    CHECK(coordinator.navigation_page() == Page::Model);

    const auto retry = coordinator.transition().begin(source, target);
    REQUIRE(retry);
    coordinator.select_route(Page::Slice, View::Slicing);
    CHECK_FALSE(coordinator.transition().mark_ready(*pending));
    CHECK(coordinator.navigation_page() == Page::Model);
    REQUIRE(coordinator.transition().mark_ready(*retry));
    REQUIRE(coordinator.transition().commit(*retry));
    CHECK(coordinator.navigation_page() == Page::Slice);
}

TEST_CASE("A page transition dispatches only the last queued route after it settles",
          "[UiRedesign][WorkbenchNavigation]")
{
    using Page = RedesignWorkspacePage;
    using View = RedesignModelView;
    const bool ready = GENERATE(true, false);
    const bool last_route_fades = GENERATE(true, false);
    RedesignPageCoordinator coordinator;
    auto& transition = coordinator.transition();
    const auto token = transition.begin({int(Page::Assets), int(View::Workbench)},
                                        {int(Page::Image), int(View::Workbench)}, true);
    REQUIRE(token);
    CHECK(transition.fade_requested());
    transition.cancel_fade();
    CHECK_FALSE(transition.fade_requested());
    REQUIRE(transition.mark_ready(*token));
    REQUIRE(transition.begin_reveal(*token));
    coordinator.queue_navigation(Page::Print, View::Workbench, !last_route_fades);
    CHECK_FALSE(coordinator.take_queued_navigation());
    coordinator.queue_navigation(Page::Slice, View::Preview, last_route_fades);
    CHECK_FALSE(coordinator.take_queued_navigation());
    const bool settled = ready ? transition.commit(*token) : transition.rollback(*token);
    REQUIRE(settled);

    const auto next = coordinator.take_queued_navigation();
    REQUIRE(next);
    CHECK(next->page == Page::Slice);
    CHECK(next->view == View::Preview);
    CHECK(next->fade == last_route_fades);
    CHECK_FALSE(coordinator.take_queued_navigation());
}

TEST_CASE("Sidebar navigation cancels only a pending preview for a different page",
          "[UiRedesign][WorkbenchNavigation][PreviewPresentation]")
{
    using Page = RedesignWorkspacePage;
    using Intent = RedesignNavigationIntent;
    using Action = SlicePreviewNavigation;
    CHECK(slice_preview_navigation(Intent::Sidebar, Page::Slice, true) == Action::KeepWaiting);
    for (const auto page : {Page::Assets, Page::Image, Page::Model, Page::Print, Page::Account}) {
        CAPTURE(static_cast<int>(page));
        CHECK(slice_preview_navigation(Intent::Sidebar, page, true) == Action::CancelWait);
        CHECK(slice_preview_navigation(Intent::Sidebar, page, false) == Action::UseNormalRouting);
        CHECK(slice_preview_navigation(Intent::Programmatic, page, true) == Action::UseNormalRouting);
    }
}

TEST_CASE("Leaving a pending preview preserves the result for a new preview session",
          "[UiRedesign][WorkbenchNavigation][PreviewPresentation]")
{
    using Page = RedesignWorkspacePage;
    using View = RedesignModelView;
    using Status = RedesignPreviewFrameGate::Status;
    const SlicePreviewIdentity result {7, 42};
    const auto now = RedesignPreviewFrameGate::Clock::now();
    RedesignPageCoordinator coordinator;
    RedesignPreviewFrameGate gate;
    auto& transition = coordinator.transition();
    const RedesignPageRoute workbench {int(Page::Model), int(View::Workbench)};
    const RedesignPageRoute preview {int(Page::Slice), int(View::Preview)};
    const auto abandoned = transition.begin(workbench, preview);
    REQUIRE(abandoned);
    coordinator.select_route(Page::Slice, View::Preview);
    gate.begin(*abandoned, result, now);
    coordinator.queue_navigation(Page::Print, View::Workbench);

    REQUIRE(slice_preview_navigation(RedesignNavigationIntent::Sidebar, Page::Model,
                                    transition.current(*abandoned)) == SlicePreviewNavigation::CancelWait);
    coordinator.clear_queued_navigation();
    REQUIRE(transition.rollback(*abandoned));
    gate.finish();
    coordinator.select_route(Page::Model);
    CHECK_FALSE(coordinator.take_queued_navigation());
    CHECK_FALSE(transition.mark_ready(*abandoned));
    CHECK(gate.observe(*abandoned, result.result_id, true, true, 900, 600, 23,
                       now + std::chrono::seconds(15)) == Status::Stale);

    CHECK(retained_slice_view(coordinator.slice_view(), false) == View::Slicing);
    REQUIRE(retained_slice_view(coordinator.slice_view(), true) == View::Preview);
    const auto resumed = transition.begin(workbench, preview);
    REQUIRE(resumed);
    gate.begin(*resumed, result, now);
    CHECK(gate.result() == result);
    CHECK(gate.observe(*abandoned, result.result_id, true, true, 900, 600, 24, now) == Status::Stale);
    CHECK(gate.observe(*resumed, result.result_id, true, true, 1200, 700, 24, now) == Status::Waiting);
    CHECK(gate.observe(*resumed, result.result_id, true, true, 1200, 700, 25, now) == Status::Ready);
}

TEST_CASE("Print preparation requires a valid result and returns to the matching slicing stage",
          "[UiRedesign][WorkbenchNavigation]")
{
    CHECK(workbench_print_preparation_allowed(true, false, false));
    CHECK_FALSE(workbench_print_preparation_allowed(false, false, false));
    CHECK_FALSE(workbench_print_preparation_allowed(true, true, false));
    CHECK_FALSE(workbench_print_preparation_allowed(false, true, false));
    CHECK(workbench_return_view(true) == RedesignModelView::Preview);
    CHECK(workbench_return_view(false) == RedesignModelView::Slicing);
}

TEST_CASE("Print preparation waits for an active preview transition to commit or roll back",
          "[UiRedesign][WorkbenchNavigation]")
{
    RedesignPageTransition page;
    const RedesignPageRoute slicing {int(RedesignWorkspacePage::Slice), int(RedesignModelView::Slicing)};
    const RedesignPageRoute preview {int(RedesignWorkspacePage::Slice), int(RedesignModelView::Preview)};
    const auto pending = page.begin(slicing, preview);
    REQUIRE(pending);
    CHECK_FALSE(workbench_print_preparation_allowed(true, false, page.active()));
    REQUIRE(page.mark_ready(*pending));
    CHECK_FALSE(workbench_print_preparation_allowed(true, false, page.active()));
    REQUIRE(page.commit(*pending));
    CHECK(workbench_print_preparation_allowed(true, false, page.active()));

    const auto retry = page.begin(slicing, preview);
    REQUIRE(retry);
    CHECK_FALSE(workbench_print_preparation_allowed(true, false, page.active()));
    REQUIRE(page.rollback(*retry));
    CHECK(workbench_print_preparation_allowed(true, false, page.active()));
    CHECK_FALSE(workbench_print_preparation_allowed(false, false, page.active()));
}

TEST_CASE("Slicing completion presents each valid result once after Plater becomes idle",
          "[UiRedesign][PreviewPresentation]")
{
    SliceCompletionPresentation state;
    CHECK_FALSE(state.consume(false, true, false, 41));
    CHECK_FALSE(state.consume(true, true, true, 41));
    CHECK_FALSE(state.consume(true, false, false, 41));
    CHECK(state.consume(true, false, true, 41));
    CHECK_FALSE(state.consume(true, false, true, 41));
    CHECK_FALSE(state.consume(false, true, true, 42));
    CHECK(state.consume(true, false, true, 42));
    CHECK_FALSE(state.consume(true, false, true, 42));
}

TEST_CASE("Preview timeout shows the current problem or offers a retry for the same result",
          "[UiRedesign][PreviewPresentation]")
{
    const SlicePreviewIdentity expected{4, 41};
    using Action = SlicePreviewTimeoutAction;
    CHECK(slice_preview_timeout_action(expected, expected, false) == Action::RetryPreview);
    CHECK(slice_preview_timeout_action(expected, expected, true) == Action::AdjustSlicing);
    CHECK(slice_preview_timeout_action(expected, SlicePreviewIdentity{5, 41}, true) == Action::Ignore);
    CHECK(slice_preview_timeout_action(expected, SlicePreviewIdentity{4, 42}, false) == Action::Ignore);
    CHECK(slice_preview_timeout_action(expected, std::nullopt, false) == Action::Ignore);
}

TEST_CASE("Preview waits for its loaded result and a new frame at the final viewport size",
          "[UiRedesign][PreviewPresentation]")
{
    using Status = RedesignPreviewFrameGate::Status;
    RedesignPreviewFrameGate gate;
    const auto now = RedesignPreviewFrameGate::Clock::now();
    gate.begin(7, {1, 41}, now);
    CHECK(gate.observe(7, 40, true, true, 800, 600, 9, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, false, true, 800, 600, 10, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, false, 800, 600, 11, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 0, 600, 12, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 800, 0, 13, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 800, 600, 14, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 800, 600, 14, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 1200, 900, 15, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 1200, 900, 15, now) == Status::Waiting);
    CHECK(gate.observe(7, 41, true, true, 1200, 900, 16, now) == Status::Ready);
}

TEST_CASE("Preview camera fitting requires a later frame and old route callbacks cannot reveal a new page",
          "[UiRedesign][PreviewPresentation]")
{
    using Status = RedesignPreviewFrameGate::Status;
    RedesignPreviewFrameGate gate;
    RedesignPageTransition page;
    const auto now = RedesignPreviewFrameGate::Clock::now();
    const auto first = page.begin({2, 2}, {2, 3});
    REQUIRE(first);
    gate.begin(*first, {1, 41}, now);
    CHECK(gate.observe(*first, 41, true, true, 800, 600, 14, now) == Status::Waiting);
    gate.invalidate_frame();
    CHECK(gate.observe(*first, 41, true, true, 800, 600, 15, now) == Status::Waiting);
    REQUIRE(page.rollback(*first));
    gate.finish();
    const auto second = page.begin({2, 2}, {2, 3});
    REQUIRE(second);
    gate.begin(*second, {1, 42}, now);
    CHECK(gate.observe(*first, 41, true, true, 800, 600, 16, now) == Status::Stale);
    CHECK_FALSE(page.mark_ready(*first));
    CHECK(gate.observe(*second, 41, true, true, 800, 600, 16, now) == Status::Waiting);
    CHECK(gate.observe(*second, 42, true, true, 800, 600, 17, now) == Status::Waiting);
    CHECK(gate.observe(*second, 42, true, true, 800, 600, 18, now) == Status::Ready);
    REQUIRE(page.mark_ready(*second));
    CHECK(page.commit(*second));
}

TEST_CASE("Workbench first frames can commit after a slow load notice",
          "[UiRedesign][WorkbenchPresentation]")
{
    using namespace std::chrono_literals;
    for (const auto delay : {15s, 60s}) {
        RedesignWorkbenchFrameWait wait;
        RedesignPageTransition page;
        const auto token = page.begin({2, 2}, {2, 3});
        REQUIRE(token);
        const auto start = RedesignWorkbenchFrameWait::Clock::now();
        wait.begin(start);
        CHECK_FALSE(wait.show_slow_notice(start + 14s, false));
        CHECK(wait.show_slow_notice(start + 15s, false));
        CHECK_FALSE(wait.show_slow_notice(start + delay, false));
        CHECK(page.active());
        REQUIRE(page.mark_ready(*token));
        CHECK(page.commit(*token));
    }
}

TEST_CASE("Workbench first frame notice excludes time under a file dialog",
          "[UiRedesign][WorkbenchPresentation]")
{
    using namespace std::chrono_literals;
    RedesignWorkbenchFrameWait wait;
    const auto start = RedesignWorkbenchFrameWait::Clock::now();
    wait.begin(start);
    CHECK_FALSE(wait.show_slow_notice(start, true));
    CHECK_FALSE(wait.show_slow_notice(start + 60s, true));
    CHECK_FALSE(wait.show_slow_notice(start + 60s, false));
    CHECK_FALSE(wait.show_slow_notice(start + 74s, false));
    CHECK(wait.show_slow_notice(start + 75s, false));
}

TEST_CASE("Cancelling a slow workbench frame releases the page for the next model",
          "[UiRedesign][WorkbenchPresentation]")
{
    using namespace std::chrono_literals;
    RedesignWorkbenchFrameWait wait;
    RedesignPageTransition page;
    const auto old = page.begin({2, 2}, {2, 3});
    REQUIRE(old);
    const auto start = RedesignWorkbenchFrameWait::Clock::now();
    wait.begin(start);
    CHECK(wait.show_slow_notice(start + 20s, false));
    REQUIRE(page.rollback(*old));
    const auto next = page.begin({2, 2}, {2, 3});
    REQUIRE(next);
    wait.begin(start + 20s);
    CHECK_FALSE(wait.show_slow_notice(start + 21s, false));
    CHECK_FALSE(page.mark_ready(*old));
    REQUIRE(page.mark_ready(*next));
    CHECK(page.commit(*next));
}

TEST_CASE("A timed page transition counts visible time and resumes with its remaining budget",
          "[UiRedesign][WorkbenchPresentation]")
{
    using Deadline = Slic3r::GUI::RedesignPresentationDeadline;
    const auto start = Deadline::Clock::now();
    Deadline deadline;
    deadline.begin(start);
    CHECK_FALSE(deadline.observe(start + std::chrono::seconds(8), false));
    CHECK_FALSE(deadline.observe(start + std::chrono::seconds(8), true));
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(10), true));
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(10), false));
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(10) + std::chrono::seconds(6), false));
    CHECK(deadline.observe(start + std::chrono::minutes(10) + std::chrono::seconds(7), false));
    deadline.begin(start + std::chrono::minutes(11));
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(11) + std::chrono::seconds(1), false));

    // A slow parser does not spend the first-frame budget before it can
    // present anything. The full visible budget remains after parsing drains.
    deadline.begin(start);
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(2), true));
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(2), false));
    CHECK_FALSE(deadline.observe(start + std::chrono::minutes(2) + std::chrono::seconds(14), false));
    CHECK(deadline.observe(start + std::chrono::minutes(2) + std::chrono::seconds(15), false));
}

TEST_CASE("A stalled preview times out without committing and can retry the same G-code result",
          "[UiRedesign][PreviewPresentation]")
{
    using Status = RedesignPreviewFrameGate::Status;
    RedesignPreviewFrameGate gate;
    RedesignPageTransition page;
    const auto now = RedesignPreviewFrameGate::Clock::now();
    const auto first = page.begin({2, 2}, {2, 3});
    REQUIRE(first);
    gate.begin(*first, {1, 41}, now);
    CHECK(gate.observe(*first, 41, true, false, 800, 600, 14,
        now + std::chrono::milliseconds(14999)) == Status::Waiting);
    CHECK(gate.observe(*first, 41, true, false, 800, 600, 14,
        now + std::chrono::seconds(15)) == Status::TimedOut);
    CHECK_FALSE(page.commit(*first));
    REQUIRE(page.rollback(*first));
    gate.finish();
    const auto retry = page.begin({2, 2}, {2, 3});
    REQUIRE(retry);
    gate.begin(*retry, {1, 41}, now + std::chrono::seconds(16));
    CHECK(gate.observe(*retry, 41, true, true, 800, 600, 14,
        now + std::chrono::seconds(16)) == Status::Waiting);
    CHECK(gate.observe(*retry, 41, true, true, 800, 600, 15,
        now + std::chrono::seconds(16)) == Status::Ready);
    REQUIRE(page.mark_ready(*retry));
    CHECK(page.commit(*retry));
}

TEST_CASE("Changing the model face target selects compatible geometry and retains other options", "[UiRedesign][ModelFaceLimitChoice]")
{
    ModelGenerationUIOptions options;
    CHECK(options.face_limit == 1000000);
    CHECK(options.geometry_quality == "standard");
    CHECK((model_face_limit_choices(options) == std::vector<int> {1000000, 2000000}));
    options.texture_quality = "detailed";
    options.output_format = "obj";
    const auto high = model_generation_options_for_face_limit(options, 2000000);
    CHECK(high.face_limit == 2000000);
    CHECK(high.geometry_quality == "detailed");
    CHECK(high.texture_quality == options.texture_quality);
    CHECK(high.output_format == options.output_format);
    CHECK(high.provider == options.provider);
    CHECK(model_generation_options_for_face_limit(high, 1000000) == options);
}

TEST_CASE("Primary action separates changed 2D inputs from changed 3D options", "[UiRedesign][ModelGenerationAction]")
{
    ModelGenerationUIState state;
    state.stage = ModelGenerationUIStage::ModelReady;
    state.design_ready = true;
    state.inputs_match_job = true;
    state.model_options_match = false;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Model);

    state.inputs_match_job = false;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Design);

    state.inputs_match_job = true;
    state.model_options_match = false;
    state.stage = ModelGenerationUIStage::DesignReady;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Model);

    state.model_options_match = true;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Model);

    state.stage = ModelGenerationUIStage::ModelReady;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Design);

    state.model_options_match = false;
    state.design_ready = false;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Design);

    state.stage = ModelGenerationUIStage::DesignReady;
    state.inputs_match_job = false;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Design);

    state.stage = ModelGenerationUIStage::Saving3DOptions;
    state.design_ready = true;
    state.inputs_match_job = true;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Model);

    state.inputs_match_job = false;
    CHECK(redesign_primary_action(state, state.stage) == RedesignPrimaryAction::Design);
}



TEST_CASE("Historical face targets are displayed without rewriting retained generation options", "[UiRedesign][ModelFaceLimitChoice]")
{
    ModelGenerationUIOptions historical;
    historical.face_limit = 300000;
    historical.geometry_quality = "detailed";
    const auto retained = historical;
    CHECK((model_face_limit_choices(historical) == std::vector<int> {1000000, 2000000, 300000}));
    CHECK(historical == retained);
    const auto new_options = model_generation_options_for_face_limit(historical, 1000000);
    CHECK(new_options.geometry_quality == "standard");
    CHECK((model_face_limit_choices(new_options) == std::vector<int> {1000000, 2000000}));
    historical.face_limit = 1000000;
    CHECK((model_face_limit_choices(historical) == std::vector<int> {1000000, 2000000}));
    CHECK(historical.geometry_quality == "detailed");
}

TEST_CASE("YOYOClaw face choices use supplier defaults and retain provider models", "[UiRedesign][ModelFaceLimitChoice]")
{
    ModelGenerationUIOptions options;
    options.provider = "yoyoclaw";
    options.design_provider = "yoyoclaw";
    options.design_model = "retained-image-model";
    options.geometry_model = "retained-geometry-model";
    options.output_format = "obj";
    CHECK(model_face_limit_choices(options) == std::vector<int> {0});
    options.texture_quality = "detailed";
    const auto compatible = model_generation_options_for_face_limit(options, 2000000);
    CHECK(compatible.face_limit == 0);
    CHECK(compatible.geometry_quality == "standard");
    CHECK(compatible.texture_quality == "standard");
    CHECK(compatible.provider == options.provider);
    CHECK(compatible.design_provider == options.design_provider);
    CHECK(compatible.design_model == options.design_model);
    CHECK(compatible.geometry_model == options.geometry_model);
    CHECK(compatible.output_format == options.output_format);
    options.face_limit = 300000;
    const auto retained = options;
    CHECK((model_face_limit_choices(options) == std::vector<int> {0}));
    CHECK(options == retained);
}

TEST_CASE("A retained model candidate permits a new design but active work and unavailable services do not", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIInput input;
    input.image_path = "reference.png";
    input.style = "sculpture";
    PostGenerationUiState workbench;
    for (auto status : {PostGenerationUiState::Status::Ready, PostGenerationUiState::Status::Editing,
                       PostGenerationUiState::Status::CandidateReady, PostGenerationUiState::Status::ComparingBefore}) {
        workbench.status = status;
        CHECK(design_generation_available(input, true, false, workbench, true));
        CHECK_FALSE(design_generation_available(input, false, false, workbench, true));
        CHECK_FALSE(design_generation_available(input, true, true, workbench, true));
    }
    for (auto status : {PostGenerationUiState::Status::Loading, PostGenerationUiState::Status::Processing}) {
        workbench.status = status;
        CHECK_FALSE(design_generation_available(input, true, false, workbench, true));
    }
    workbench.status = PostGenerationUiState::Status::Ready;
    input.image_path.clear();
    CHECK_FALSE(design_generation_available(input, true, false, workbench, true));
    input.prompt = "new design";
    CHECK(design_generation_available(input, true, false, workbench, true));
    input.style = "custom";
    CHECK_FALSE(design_generation_available(input, true, false, workbench, true));
    input.custom_style = "clay";
    CHECK(design_generation_available(input, true, false, workbench, true));
    CHECK_FALSE(design_generation_available(input, true, false, workbench, false));
}

TEST_CASE("Smart input and configuration errors accept clicks while workbench activity still blocks them",
          "[UiRedesign][GenerationClickFeedback]")
{
    ModelGenerationUIInput input;
    PostGenerationUiState workbench;
    REQUIRE(design_generation_clickable(false, workbench));
    CHECK_FALSE(design_generation_available(input, false, false, workbench, true));
    CHECK(design_generation_rejection(input, true, false, workbench, true) == "empty_input");
    input.prompt.assign(2000, 'a');
    REQUIRE(design_generation_available(input, true, false, workbench, true));
    input.prompt += "猫";
    CHECK(design_generation_rejection(input, true, false, workbench, true) == "prompt_too_long");
    CHECK(design_generation_clickable(false, workbench));
    input.prompt = "猫"; input.style = "custom";
    CHECK(design_generation_rejection(input, true, false, workbench, true) == "custom_style_empty");
    input.custom_style = "clay";
    CHECK(design_generation_rejection(input, true, false, workbench, false) == "palette_unavailable");
    CHECK(design_generation_available(input, true, false, workbench, true));
    CHECK_FALSE(design_generation_clickable(true, workbench));
    for (auto status : {PostGenerationUiState::Status::Loading, PostGenerationUiState::Status::Processing}) {
        workbench.status = status;
        CHECK_FALSE(design_generation_clickable(false, workbench));
        CHECK_FALSE(design_generation_available(input, false, false, workbench, false));
    }
}

TEST_CASE("Provider click feedback distinguishes cached configuration facts and hides raw diagnostics",
          "[UiRedesign][GenerationClickFeedback]")
{
    AIModelGenerationClient::ProviderCatalog catalog {"image", "gpt", "not_configured", "", {}, "", "secret/private/path", false};
    CHECK(generation_catalog_rejection(catalog, "") == "gpt_not_configured");
    catalog.role = "geometry";
    CHECK(generation_catalog_rejection(catalog, "") == "geometry_not_configured");
    catalog.state = "checking";
    CHECK(generation_catalog_rejection(catalog, "") == "provider_checking");
    catalog.state = "empty";
    CHECK(generation_catalog_rejection(catalog, "") == "provider_empty");
    catalog.state = "error";
    CHECK(generation_catalog_rejection(catalog, "") == "service_unavailable");
    catalog.state = "ready"; catalog.models = {{"supported", "supported", true}};
    CHECK(generation_catalog_rejection(catalog, "unsupported") == "geometry_model_unavailable");
    CHECK(generation_catalog_rejection(catalog, "supported").empty());
    const std::string fallback = generation_rejection_message("secret/private/path");
    CHECK_FALSE(fallback.empty());
    CHECK(fallback.find("secret") == std::string::npos);
    auto state = ModelGenerationUIState();
    auto changed = state; changed.can_click_generate_smart = true;
    CHECK_FALSE(state.same_content(changed));
    CHECK_FALSE(changed.can_generate_design);
    CHECK_FALSE(changed.can_generate_model);
}

TEST_CASE("Replacing a toast restarts its full interval and dismissing cancels queued events",
          "[UiRedesign][GenerationClickFeedback]")
{
    using namespace std::chrono;
    GenerationToastTiming timing;
    const GenerationToastTiming::Clock::time_point start {};
    CHECK(timing.remaining_ms(start) == 0);
    timing.restart(start);
    CHECK(timing.remaining_ms(start) == 3000);
    timing.restart(start + seconds(2));
    // This is the old timer's deadline, one second into the new presentation.
    CHECK(timing.remaining_ms(start + seconds(3)) == 2000);
    CHECK(timing.remaining_ms(start + seconds(5) - nanoseconds(1)) == 1);
    CHECK(timing.remaining_ms(start + seconds(5)) == 0);
    timing.restart(start + seconds(6)); timing.cancel();
    CHECK(timing.remaining_ms(start + seconds(7)) == 0);
}

TEST_CASE("Toast wrapping preserves complete Chinese and English text within narrow lines",
          "[UiRedesign][GenerationClickFeedback]")
{
    const wxString message = wxString::FromUTF8("图片或风格已修改PleaseRegenerate对应设计图。");
    const auto measure = [](const wxString& text) { return static_cast<int>(text.length()); };
    const auto lines = generation_toast_lines(message,5,measure);
    wxString restored;
    REQUIRE(lines.size() > 1);
    for (const auto& line : lines) {
        CHECK_FALSE(line.empty()); CHECK(measure(line) <= 5); restored += line;
    }
    CHECK(restored == message);
    const auto explicit_break = generation_toast_lines(wxString("one\r\ntwo"),20,measure);
    REQUIRE(explicit_break.size() == 2);
    CHECK(explicit_break[0] == "one"); CHECK(explicit_break[1] == "two");
}

TEST_CASE("Smart creator keeps rejected edits through workbench status changes and admits explicit restores",
          "[UiRedesign][ImageDesignDraft][CreationInputRegression]")
{
    ModelGenerationUIState current;
    current.job_id = "previous-task";
    current.model_generation_session = 12;
    current.revision = 5;
    auto incoming = current;
    incoming.revision++;
    CHECK(image_design_preserves_edit(incoming, current, true, false));
    CHECK_FALSE(image_design_preserves_edit(incoming, current, false, false));
    CHECK(image_design_preserves_edit(incoming, current, false, true));
    incoming.busy = true;
    CHECK(image_design_preserves_edit(incoming, current, true, false));
    CHECK_FALSE(image_design_preserves_edit(incoming, current, false, true));
    incoming.model_generation_session++;
    CHECK_FALSE(image_design_preserves_edit(incoming, current, true, false));
    CHECK(image_design_restores_input(incoming, current));
}

TEST_CASE("An oversized UTF-8 draft disables design generation even with an image and recovers after editing", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIInput input;
    input.style = "sculpture";
    PostGenerationUiState workbench;
    workbench.status = PostGenerationUiState::Status::Ready;
    const std::string character = "\xe7\x8c\xab";
    for (const auto& image : {"", "reference.png"}) {
        input.image_path = image;
        input.prompt.clear();
        for (int index = 0; index < 666; ++index) input.prompt += character;
        input.prompt += "ab";
        REQUIRE(input.prompt.size() == ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES);
        CHECK(design_generation_available(input, true, false, workbench, true));
        input.prompt += character;
        const auto retained = input.prompt;
        CHECK_FALSE(design_generation_available(input, true, false, workbench, true));
        CHECK(input.prompt == retained);
        input.prompt = character;
        CHECK(design_generation_available(input, true, false, workbench, true));
        input.prompt.assign(ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES + 1, 'a');
        CHECK_FALSE(design_generation_available(input, true, false, workbench, true));
    }
}

TEST_CASE("A new image design supplies a missing historical style without altering its source record", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIInput historical;
    historical.image_path = "history/reference.png";
    historical.prompt = "retained prompt";
    historical.style.clear();
    const auto editable = image_design_input_for_editing(historical);
    CHECK(editable.style == "sculpture");
    CHECK(editable.image_path == historical.image_path);
    CHECK(editable.prompt == historical.prompt);
    CHECK(historical.style.empty());

    for (const auto& style : {"sculpture", "realistic", "cartoon", "custom"}) {
        historical.style = style;
        historical.custom_style = "user's custom style";
        CHECK(image_design_input_for_editing(historical) == historical);
    }
    historical.style = "unknown-legacy-style";
    CHECK(image_design_input_for_editing(historical).style == "sculpture");
}

TEST_CASE("Finalizing an already visible preview refreshes image history once", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIState preview;
    preview.job_id = "design-job";
    preview.design_ready = true;
    preview.design_image_path = "design/preview.png";
    preview.stage = ModelGenerationUIStage::GeneratingDesign;
    auto ready = preview;
    ready.stage = ModelGenerationUIStage::DesignReady;
    CHECK(image_design_refreshes_history(ready, preview));
    ++ready.revision;
    CHECK_FALSE(image_design_refreshes_history(ready, ready));
    auto changed = ready;
    changed.design_image_path = "design/final.png";
    CHECK(image_design_refreshes_history(changed, ready));
    changed = ready;
    changed.job_id = "another-design";
    CHECK(image_design_refreshes_history(changed, ready));
    auto not_ready = ready;
    not_ready.design_ready = false;
    CHECK(image_design_refreshes_history(ready, not_ready));
    CHECK_FALSE(image_design_refreshes_history(not_ready, ready));
    auto model = ready;
    model.stage = ModelGenerationUIStage::GeneratingModel;
    CHECK_FALSE(image_design_refreshes_history(model, ready));
}

TEST_CASE("Explicit history switches restore both image inputs while refreshes retain a new draft", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIState current;
    current.revision = 10;
    current.model_generation_session = 1;
    current.input.image_path = "A/reference.png";
    current.design_image_path = "A/design.png";
    auto history = current;
    ++history.revision;
    ++history.model_generation_session;
    history.model_generation_context = true;
    history.model_asset_id = "model-B";
    history.stage = ModelGenerationUIStage::ModelReady;
    history.input.image_path = "B/reference.png";
    history.design_image_path = "B/design.png";
    CHECK(image_design_restores_input(history, current));
    CHECK(model_generation_route_action(history, current) == RedesignModelRouteAction::Refresh);

    ImageDesignDraft draft;
    draft.begin(history); // User uploads C after returning from B.
    auto refresh = history;
    ++refresh.revision;
    draft.observe(refresh);
    CHECK_FALSE(image_design_restores_input(refresh, history));
    CHECK(draft.pending());

    auto no_reference = history;
    ++no_reference.revision;
    ++no_reference.model_generation_session;
    no_reference.model_asset_id = "model-without-images";
    no_reference.input.image_path.clear();
    no_reference.design_image_path.clear();
    CHECK(image_design_restores_input(no_reference, history));
    draft.observe(no_reference);
    CHECK_FALSE(draft.pending());
}

TEST_CASE("Saving a local version and undoing or redoing it preserve the workbench and reject older context", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.revision = 10;
    current.model_generation_session = 1;
    current.model_generation_context = true;
    current.model_ready = true;
    current.model_asset_id = "original";
    current.stage = ModelGenerationUIStage::ModelReady;
    for (const auto& asset : {"saved-version", "original", "saved-version"}) {
        auto next = current;
        ++next.revision;
        ++next.model_generation_session;
        next.model_asset_id = asset;
        // Undo can restore the original generation job as well as its asset.
        next.job_id = next.model_asset_id == "original" ? "original-task" : "";
        const auto route = model_generation_route_action(next, current);
        CHECK(route == RedesignModelRouteAction::Refresh);
        auto delayed = current;
        delayed.revision = next.revision + 1;
        CHECK(model_generation_route_action(delayed, next) == RedesignModelRouteAction::Ignore);
        current = next;
    }
}

TEST_CASE("Repeated returns to image editing do not depend on retaining the model route lock", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState state;
    state.revision = 10;
    state.model_generation_session = 1;
    state.model_generation_context = true;
    state.model_asset_id = "retained-model";
    state.stage = ModelGenerationUIStage::ModelReady;
    PostGenerationUiState workbench;
    workbench.status = PostGenerationUiState::Status::Ready;
    for (int visit = 0; visit < 2; ++visit) {
        CHECK(model_generation_return_to_design_allowed(state, workbench, false));
        auto refresh = state;
        ++refresh.revision;
        CHECK(model_generation_route_action(refresh, state) == RedesignModelRouteAction::Refresh);
        state = refresh;
    }
    state.busy = true;
    CHECK_FALSE(model_generation_return_to_design_allowed(state, workbench, false));
}

TEST_CASE("A successful upload starts an empty design draft without changing the retained model", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIState retained;
    retained.revision = 20;
    retained.model_generation_session = 3;
    retained.stage = ModelGenerationUIStage::ModelReady;
    retained.model_generation_context = true;
    retained.model_ready = true;
    retained.model_asset_id = "historical-model";
    retained.model_path = "history/model.glb";
    retained.design_ready = true;
    retained.design_image_path = "history/design.png";
    ImageDesignDraft draft;
    draft.begin(retained);
    CHECK(draft.stage(retained) == ModelGenerationUIStage::Input);
    CHECK(draft.pending());
    CHECK(retained.model_ready);
    CHECK(retained.model_path == "history/model.glb");
    CHECK(retained.design_image_path == "history/design.png");

    // Repeated selection of the same file is an upload event, not a path change.
    draft.begin(retained);
    for (auto stage : {ModelGenerationUIStage::ModelReady, ModelGenerationUIStage::DesignReady,
                       ModelGenerationUIStage::Failed, ModelGenerationUIStage::Stopped}) {
        auto refresh = retained;
        ++refresh.revision;
        refresh.stage = stage;
        draft.observe(refresh);
        CHECK(draft.pending());
        CHECK(draft.stage(refresh) == ModelGenerationUIStage::Input);
    }
}

TEST_CASE("Cancelling design confirmation keeps the new draft empty until a confirmed submission", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIState state;
    state.revision = 20;
    state.stage = ModelGenerationUIStage::DesignReady;
    ImageDesignDraft draft;
    draft.begin(state);
    // Cancelled confirmation and incidental option changes retain the old stage.
    draft.begin_submission();
    ++state.revision;
    draft.end_submission(state);
    CHECK(draft.pending());
    draft.begin_submission();
    state.stage = ModelGenerationUIStage::GeneratingDesign;
    ++state.revision;
    draft.end_submission(state);
    CHECK_FALSE(draft.pending());
    CHECK(draft.stage(state) == ModelGenerationUIStage::GeneratingDesign);
    state.stage = ModelGenerationUIStage::Failed;
    ++state.revision;
    draft.observe(state);
    CHECK(draft.stage(state) == ModelGenerationUIStage::Failed);
    state.stage = ModelGenerationUIStage::DesignReady;
    CHECK(draft.stage(state) == ModelGenerationUIStage::DesignReady);
}

TEST_CASE("Replacing a design retains regeneration intent when upload clears the old preview", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIState state;
    state.revision = 20;
    state.model_generation_session = 3;
    state.design_image_path = "history/design.png";
    ImageDesignDraft draft;
    draft.begin(state);
    state.design_image_path.clear();
    ++state.revision;
    draft.observe(state);
    CHECK(draft.replaces_design());

    // Another upload and a cancelled confirmation still replace that design.
    draft.begin(state);
    draft.begin_submission();
    ++state.revision;
    draft.end_submission(state);
    CHECK(draft.replaces_design());

    ++state.revision;
    ++state.model_generation_session;
    draft.observe(state);
    CHECK_FALSE(draft.replaces_design());
    draft.begin(state);
    CHECK_FALSE(draft.replaces_design());
}

TEST_CASE("A history selection replaces the draft while old notifications cannot restore its result", "[UiRedesign][ImageDesignDraft]")
{
    ModelGenerationUIState state;
    state.revision = 20;
    state.model_generation_session = 3;
    ImageDesignDraft draft;
    draft.begin(state);
    auto stale = state;
    stale.stage = ModelGenerationUIStage::GeneratingDesign;
    draft.observe(stale);
    CHECK(draft.pending());
    ++stale.revision;
    draft.observe(stale); // No explicit submission of this draft.
    CHECK(draft.pending());
    ++state.revision;
    ++state.model_generation_session;
    state.stage = ModelGenerationUIStage::DesignReady;
    draft.observe(state);
    CHECK_FALSE(draft.pending());
    CHECK(draft.stage(state) == ModelGenerationUIStage::DesignReady);
}

TEST_CASE("Closing a three-way model confirmation cancels instead of selecting its alternate action", "[UiRedesign][ConfirmationDialog]")
{
    // NO can mean restart with advice, add another model, or record a print
    // issue. Closing must not choose any of those operations.
    CHECK(redesign_dialog_dismiss_result(wxYES_NO | wxCANCEL) == wxID_CANCEL);
    CHECK(redesign_dialog_dismiss_result(wxOK | wxCANCEL) == wxID_CANCEL);
    CHECK(redesign_dialog_dismiss_result(wxYES_NO) == wxID_NO);
}

TEST_CASE("Confirmation defaults retain risk refusal and explicit cancellation", "[UiRedesign][ConfirmationDialog]")
{
    CHECK(redesign_dialog_default_result(wxYES_NO | wxNO_DEFAULT) == wxID_NO);
    CHECK(redesign_dialog_default_result(wxYES_NO) == wxID_YES);
    CHECK(redesign_dialog_default_result(wxYES_NO | wxCANCEL | wxCANCEL_DEFAULT) == wxID_CANCEL);
    CHECK(redesign_dialog_default_result(wxOK | wxCANCEL) == wxID_OK);
    CHECK(redesign_dialog_default_result(wxOK | wxCANCEL | wxCANCEL_DEFAULT) == wxID_CANCEL);
}

TEST_CASE("Confirmation message sizing expands before it enables scrolling", "[UiRedesign][ConfirmationDialog]")
{
    const auto short_message = redesign_dialog_message_heights(105, 84, 240);
    CHECK(short_message.content == 105);
    CHECK(short_message.viewport == 105);
    CHECK_FALSE(short_message.scrollable);

    const auto wrapped_message = redesign_dialog_message_heights(105, 156, 240);
    CHECK(wrapped_message.content == 156);
    CHECK(wrapped_message.viewport == 156);
    CHECK_FALSE(wrapped_message.scrollable);

    const auto long_message = redesign_dialog_message_heights(105, 312, 240);
    CHECK(long_message.content == 312);
    CHECK(long_message.viewport == 240);
    CHECK(long_message.scrollable);
}

TEST_CASE("The model gallery embeds only its installed page and delegates external links", "[UiRedesign][AssetsWorkspace]")
{
    CHECK(gallery_navigation("file", "", true) == GalleryNavigation::Embedded);
    CHECK(gallery_navigation("file", "localhost", true) == GalleryNavigation::Embedded);
    CHECK(gallery_navigation("file", "") == GalleryNavigation::Blocked);
    CHECK(gallery_navigation("file", "models.example.com", true) == GalleryNavigation::Blocked);
    CHECK(gallery_navigation("https", "arsenaltj.github.io") == GalleryNavigation::Browser);
    CHECK(gallery_navigation("https", "models.example.com") == GalleryNavigation::Browser);
    CHECK(gallery_navigation("https", "arsenaltj.github.io.example.com") == GalleryNavigation::Browser);
    for (const auto& scheme : {"file", "javascript", "bbl", "wxfs", "http", ""})
        CHECK(gallery_navigation(scheme, "arsenaltj.github.io") == GalleryNavigation::Blocked);
    CHECK(gallery_navigation("https", "") == GalleryNavigation::Blocked);
}

TEST_CASE("Saving the print project waits for import and unsaved model edits", "[UiRedesign][AssetsWorkspace]")
{
    using Status = PostGenerationUiState::Status;
    CHECK(print_project_save_available(true, false, false, false, Status::Ready));
    CHECK(print_project_save_available(true, false, false, false, Status::Empty));
    CHECK_FALSE(print_project_save_available(false, false, false, false, Status::Ready));
    CHECK_FALSE(print_project_save_available(true, true, false, false, Status::Ready));
    CHECK_FALSE(print_project_save_available(true, false, true, false, Status::Ready));
    CHECK_FALSE(print_project_save_available(true, false, false, true, Status::Ready));
    for (const auto status : {Status::Editing, Status::Processing, Status::CandidateReady, Status::ComparingBefore})
        CHECK_FALSE(print_project_save_available(true, false, false, false, status));
}

TEST_CASE("Image history pagination exposes each record exactly once", "[UiRedesign][ImageHistoryPagination]")
{
    ImageHistoryPagination pages;
    pages.set_count(23);
    REQUIRE(pages.pages() == 3);
    size_t next = 0;
    for (size_t page = 0; page < pages.pages(); ++page) {
        pages.go_to(page);
        CHECK(pages.begin() == next);
        for (size_t i = pages.begin(); i < pages.end(); ++i) {
            CHECK(pages.contains(i));
            ++next;
        }
        CHECK_FALSE(pages.contains(pages.end()));
    }
    CHECK(next == 23);
    pages.go_to(999);
    CHECK(pages.page() == 2);
    CHECK(pages.begin() == 20);
    CHECK_FALSE(pages.contains(0)); // Hit/keyboard actions must not target another page.
}

TEST_CASE("Removing the last image on the last page returns to a valid page", "[UiRedesign][ImageHistoryPagination]")
{
    ImageHistoryPagination pages;
    pages.set_count(21); pages.go_to(2);
    pages.set_count(20);
    CHECK(pages.page() == 1);
    CHECK(pages.begin() == 10);
    CHECK(pages.end() == 20);
    pages.set_count(0);
    CHECK(pages.pages() == 0);
    CHECK(pages.begin() == pages.end());
    CHECK_FALSE(pages.contains(0));
    pages.go_to(999);
    CHECK(pages.page() == 0);
}

TEST_CASE("Searching image history starts at the first matching page", "[UiRedesign][ImageHistoryPagination]")
{
    ImageHistoryPagination pages;
    pages.set_count(100); pages.go_to(8);
    pages.set_count(25, true);
    CHECK(pages.page() == 0);
    CHECK(pages.pages() == 3);
    pages.go_to(1);
    pages.set_count(25); // Reopening/refetching retains the user's page.
    CHECK(pages.page() == 1);
}

TEST_CASE("Resizing image history keeps the former first record on screen", "[UiRedesign][ImageHistoryPagination]")
{
    ImageHistoryPagination pages;
    pages.set_count(37); pages.go_to(2);
    pages.set_capacity(6);
    CHECK(pages.contains(20));
    CHECK(pages.pages() == 7);
    const size_t first = pages.begin();
    pages.set_capacity(10);
    CHECK(pages.contains(first));
    pages.set_capacity(0);
    CHECK(pages.capacity() == 1);
}

TEST_CASE("Image history fits whole square rows above the fixed pager", "[UiRedesign][ImageHistoryPagination]")
{
    const auto design = ImageHistoryGrid::fit(312, 798, 12);
    CHECK(design.rows == 5);
    CHECK(design.edge == 150);
    CHECK(ImageHistoryGrid::fit(312, 797, 12).rows == 4);
    for (int scale : {1, 2, 3}) {
        for (int height : {50, 150, 300, 620, 798, 1200}) {
            const auto grid = ImageHistoryGrid::fit(312 * scale, height * scale, 12 * scale);
            CHECK(grid.rows >= 1);
            CHECK(grid.rows <= 5);
            CHECK(grid.rows * grid.edge + (grid.rows - 1) * 12 * scale <= height * scale);
            CHECK(2 * grid.edge + 12 * scale <= 312 * scale);
        }
    }
}

namespace {

void set_environment(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

class ScopedEnvironment final
{
public:
    explicit ScopedEnvironment(const char* name) : m_name(name)
    {
        if (const char* value = std::getenv(name)) {
            m_had_value = true;
            m_value = value;
        }
    }

    ~ScopedEnvironment()
    {
        set_environment(m_name, m_had_value ? m_value.c_str() : nullptr);
    }

private:
    const char* m_name;
    bool m_had_value { false };
    std::string m_value;
};

}

TEST_CASE("Image home is the default surface with an explicit legacy fallback", "[UiRedesign]")
{
    ScopedEnvironment global("ORCASLICER_UI_REDESIGN");
    ScopedEnvironment image_home("ORCASLICER_UI_REDESIGN_IMAGE_HOME");
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", nullptr);
    CHECK(RedesignFeatureFlags::surface_enabled("IMAGE_HOME"));
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("OTHER"));

    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("IMAGE_HOME"));
    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("IMAGE_HOME"));
    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", "1");
    CHECK(RedesignFeatureFlags::surface_enabled("IMAGE_HOME"));
}

TEST_CASE("Image home startup respects explicit 3D routes", "[UiRedesign]")
{
    ScopedEnvironment global("ORCASLICER_UI_REDESIGN");
    ScopedEnvironment shell("ORCASLICER_UI_REDESIGN_SHELL");
    ScopedEnvironment image_home("ORCASLICER_UI_REDESIGN_IMAGE_HOME");
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_SHELL", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", nullptr);

    const bool shell_active = RedesignFeatureFlags::shell_on_startup(true);
    CHECK(shell_active);
    CHECK_FALSE(RedesignFeatureFlags::shell_on_startup(false));
    CHECK(RedesignFeatureFlags::image_home_on_startup(shell_active, false, false));
    CHECK_FALSE(RedesignFeatureFlags::image_home_on_startup(false, false, false));
    CHECK_FALSE(RedesignFeatureFlags::image_home_on_startup(shell_active, true, false));
    CHECK_FALSE(RedesignFeatureFlags::image_home_on_startup(shell_active, false, true));

    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", "0");
    CHECK(RedesignFeatureFlags::shell_on_startup(true));
    CHECK_FALSE(RedesignFeatureFlags::image_home_on_startup(true, false, false));
    set_environment("ORCASLICER_UI_REDESIGN_IMAGE_HOME", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK_FALSE(RedesignFeatureFlags::shell_on_startup(true));
    set_environment("ORCASLICER_UI_REDESIGN_SHELL", "1");
    CHECK(RedesignFeatureFlags::shell_on_startup(true));
}

TEST_CASE("Startup splash is enabled by default with an explicit override", "[UiRedesign]")
{
    ScopedEnvironment global("ORCASLICER_UI_REDESIGN");
    ScopedEnvironment splash("ORCASLICER_UI_REDESIGN_STARTUP_SPLASH");
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SPLASH", nullptr);
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));

    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);

    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SPLASH", "1");
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));
    CHECK(RedesignFeatureFlags::surface_enabled("IMAGE_HOME"));
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("OTHER"));

    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SPLASH", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));
}

TEST_CASE("Startup buffer defaults to the new layout and remains independently configurable", "[UiRedesign]")
{
    ScopedEnvironment global("ORCASLICER_UI_REDESIGN");
    ScopedEnvironment buffer("ORCASLICER_UI_REDESIGN_STARTUP_BUFFER");
    ScopedEnvironment splash("ORCASLICER_UI_REDESIGN_STARTUP_SPLASH");
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_BUFFER", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SPLASH", nullptr);
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_BUFFER"));
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_BUFFER", "1");
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_BUFFER"));
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));
    CHECK(RedesignFeatureFlags::surface_enabled("IMAGE_HOME"));
    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_BUFFER"));
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("STARTUP_SPLASH"));
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_BUFFER", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("STARTUP_BUFFER"));
}

TEST_CASE("First-use setup is enabled by default and respects startup compatibility overrides", "[UiRedesign]")
{
    ScopedEnvironment global("ORCASLICER_UI_REDESIGN");
    ScopedEnvironment setup("ORCASLICER_UI_REDESIGN_STARTUP_SETUP");
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SETUP", nullptr);
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_SETUP"));
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SETUP", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("STARTUP_SETUP"));
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SETUP", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK_FALSE(RedesignFeatureFlags::surface_enabled("STARTUP_SETUP"));
    set_environment("ORCASLICER_UI_REDESIGN_STARTUP_SETUP", "1");
    CHECK(RedesignFeatureFlags::surface_enabled("STARTUP_SETUP"));
}

TEST_CASE("The complete model workflow is enabled without a review launcher", "[UiRedesign]")
{
    ScopedEnvironment global("ORCASLICER_UI_REDESIGN");
    ScopedEnvironment workflow("ORCASLICER_UI_REDESIGN_MODEL_WORKFLOW");
    ScopedEnvironment review("ORCASLICER_MODEL_WORKFLOW_REVIEW");
    set_environment("ORCASLICER_UI_REDESIGN", nullptr);
    set_environment("ORCASLICER_UI_REDESIGN_MODEL_WORKFLOW", nullptr);
    set_environment("ORCASLICER_MODEL_WORKFLOW_REVIEW", nullptr);
    CHECK(RedesignFeatureFlags::model_workflow_review_enabled());
    set_environment("ORCASLICER_UI_REDESIGN", "0");
    CHECK_FALSE(RedesignFeatureFlags::model_workflow_review_enabled());
    set_environment("ORCASLICER_UI_REDESIGN_MODEL_WORKFLOW", "1");
    CHECK(RedesignFeatureFlags::model_workflow_review_enabled());
    set_environment("ORCASLICER_MODEL_WORKFLOW_REVIEW", "0");
    CHECK_FALSE(RedesignFeatureFlags::model_workflow_review_enabled());
    set_environment("ORCASLICER_UI_REDESIGN_MODEL_WORKFLOW", "0");
    set_environment("ORCASLICER_MODEL_WORKFLOW_REVIEW", "1");
    CHECK(RedesignFeatureFlags::model_workflow_review_enabled());
}

TEST_CASE("Redesign command registry executes registered commands", "[UiRedesign]")
{
    RedesignCommandRegistry registry;
    bool executed = false;

    REQUIRE(registry.register_command(
        RedesignCommandId::NewProject,
        [] { return true; },
        [&executed] { executed = true; }));
    CHECK(registry.contains(RedesignCommandId::NewProject));
    CHECK(registry.can_execute(RedesignCommandId::NewProject));
    CHECK(registry.execute(RedesignCommandId::NewProject));
    CHECK(executed);
    CHECK_FALSE(registry.execute(RedesignCommandId::OpenProject));
    CHECK_FALSE(registry.register_command(
        RedesignCommandId::NewProject,
        [] { return true; },
        [] {}));
}

TEST_CASE("Redesign command registry blocks commands that cannot execute", "[UiRedesign]")
{
    RedesignCommandRegistry registry;
    bool executed = false;

    REQUIRE(registry.register_command(
        RedesignCommandId::StartSlice,
        [] { return false; },
        [&executed] { executed = true; }));
    CHECK_FALSE(registry.can_execute(RedesignCommandId::StartSlice));
    CHECK_FALSE(registry.execute(RedesignCommandId::StartSlice));
    CHECK_FALSE(executed);
}

TEST_CASE("Redesign state store publishes monotonic snapshots", "[UiRedesign]")
{
    RedesignStateStore store;
    RedesignStateSnapshot received;
    int notifications = 0;
    store.subscribe([&](const RedesignStateSnapshot& snapshot) {
        received = snapshot;
        ++notifications;
    });

    RedesignStateSnapshot first;
    first.project_open = true;
    first.project_dirty = true;
    store.publish(first);
    CHECK(store.snapshot().revision == 1);
    CHECK(received.project_dirty);

    RedesignStateSnapshot second;
    second.revision = 1;
    second.slice_status = RedesignSliceStatus::Slicing;
    store.publish(second);
    CHECK(store.snapshot().revision == 2);
    CHECK(store.snapshot().slice_status == RedesignSliceStatus::Slicing);
    CHECK(notifications == 2);
}

TEST_CASE("Orca business adapter stays inert before it is attached", "[UiRedesign]")
{
    OrcaBusinessAdapter adapter;
    RedesignCommandRegistry registry;

    CHECK_FALSE(adapter.attached());
    adapter.register_commands(registry);
    CHECK(registry.size() == 0);

    const RedesignStateSnapshot state = adapter.snapshot();
    CHECK_FALSE(state.project_open);
    CHECK_FALSE(state.project_dirty);
    CHECK_FALSE(state.has_selection);
    CHECK_FALSE(state.can_undo);
    CHECK_FALSE(state.can_redo);
    CHECK(state.slice_status == RedesignSliceStatus::Idle);
}

TEST_CASE("Model generation snapshots distinguish styles within the same family", "[UiRedesign]")
{
    ModelGenerationUIState current;
    current.input.style = "cartoon";
    current.input.prompt = "a small cat";
    for (const std::string style : {"portrait_sketch", "low_poly", "relief", "ink_relief", "diorama", "custom"}) {
        DYNAMIC_SECTION(style) {
            auto updated = current;
            updated.input.style = style;
            CHECK_FALSE(current.input == updated.input);
            CHECK_FALSE(current.same_content(updated));
            current = updated;
            CHECK(current.same_content(updated));
        }
    }
}

TEST_CASE("Design timing changes are published even when progress stays unchanged", "[UiRedesign][DesignGenerationTiming]")
{
    ModelGenerationUIState current;
    auto updated = current;
    updated.design_elapsed_seconds = 12;
    CHECK_FALSE(current.same_content(updated));
    current = updated;
    CHECK(current.same_content(updated));
    updated.design_estimated_seconds = 60;
    CHECK_FALSE(current.same_content(updated));
}

TEST_CASE("Model estimates refresh the view while service progress stays unchanged", "[UiRedesign][ModelGenerationPresentation]")
{
    ModelGenerationUIState current;
    auto updated = current;
    updated.model_progress_estimated = true;
    CHECK_FALSE(current.same_content(updated));
    current = updated;
    updated.model_elapsed_seconds = 30;
    CHECK_FALSE(current.same_content(updated));
    current = updated;
    CHECK(current.same_content(updated));
}

TEST_CASE("Displayed model asset changes are published without an active generation job", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    auto updated = current;
    updated.model_asset_id = "historical-model";
    CHECK_FALSE(current.same_content(updated));
    current = updated;
    CHECK(current.same_content(updated));
}

TEST_CASE("Workbench navigation remains available while model import is gated", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.model_ready = true;
    current.can_import = false; // An unaccepted check/Beauty candidate is pending.
    current.can_open_workbench = true;
    CHECK_FALSE(current.same_content(ModelGenerationUIState{}));

    auto updated = current;
    updated.can_open_workbench = false;
    CHECK_FALSE(current.same_content(updated));
}

TEST_CASE("Custom style edits publish new snapshots while preserving the unfinished draft", "[UiRedesign]")
{
    ModelGenerationUIState current;
    current.input.style = "custom";
    current.input.custom_style = "soft clay";
    for (const std::string draft : {"", "soft clay ", "soft clay\nwith broad shapes"}) {
        DYNAMIC_SECTION(draft) {
            auto updated = current;
            updated.input.custom_style = draft;
            CHECK_FALSE(current.input == updated.input);
            CHECK_FALSE(current.same_content(updated));
            // Leaving the custom family keeps its draft available when switching back.
            auto another_style = updated;
            another_style.input.style = "low_poly";
            CHECK_FALSE(updated.same_content(another_style));
            another_style.input.style = "custom";
            CHECK(updated.same_content(another_style));
            CHECK(another_style.input.custom_style == draft);
        }
    }
}

TEST_CASE("Provider failures publish alongside unchanged design timing", "[UiRedesign][ModelGenerationSubmissionState]")
{
    ModelGenerationUIState current;
    current.design_elapsed_seconds = 120;
    current.design_estimated_seconds = 60;
    auto failed = current;
    failed.provider_error_code = "image_connection_failed";
    failed.provider_error_category = "image_preprocessing";
    failed.provider_error_retryable = true;
    failed.provider_error_ambiguous = true;
    CHECK_FALSE(current.same_content(failed));
    CHECK(failed.design_elapsed_seconds == current.design_elapsed_seconds);
    current = failed;
    failed.provider_error_ambiguous = false;
    CHECK_FALSE(current.same_content(failed));
}

TEST_CASE("Local design history replaces a locked model session without reusing its task", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.revision = 10;
    current.model_generation_session = 3;
    current.model_generation_context = true;
    current.job_id = "previous-model";
    current.stage = ModelGenerationUIStage::ModelReady;
    auto design = current;
    ++design.revision;
    design.model_generation_context = false;
    design.stage = ModelGenerationUIStage::DesignReady;
    design.job_id = "selected-design";
    CHECK(model_generation_route_action(design, current) == RedesignModelRouteAction::Ignore);
    ++design.model_generation_session;
    CHECK(model_generation_route_action(design, current) == RedesignModelRouteAction::Refresh);
    CHECK(model_generation_route_action(current, design) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("A design stays on its page until a confirmed model submission starts", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState design;
    design.revision = 10;
    design.model_generation_session = 3;
    design.job_id = "current-design";
    design.stage = ModelGenerationUIStage::DesignReady;
    // Dismissing confirmation leaves the host state unchanged.
    CHECK(model_generation_route_action(design, design) == RedesignModelRouteAction::Refresh);

    auto submitted = design;
    ++submitted.revision;
    ++submitted.model_generation_session;
    submitted.model_generation_context = true;
    submitted.busy = true;
    submitted.stage = ModelGenerationUIStage::GeneratingModel;
    CHECK(model_generation_route_action(submitted, design) == RedesignModelRouteAction::Refresh);
    CHECK(model_generation_route_action(design, submitted) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("History preparation and its confirmed child task only refresh their source", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState design;
    design.revision = 10;
    design.model_generation_session = 3;
    design.job_id = "history-design";
    design.stage = ModelGenerationUIStage::DesignReady;
    auto preparing = design;
    ++preparing.revision;
    preparing.busy = true;
    CHECK(model_generation_route_action(preparing, design) == RedesignModelRouteAction::Refresh);

    auto failed = preparing;
    ++failed.revision;
    failed.busy = false;
    CHECK(model_generation_route_action(failed, preparing) == RedesignModelRouteAction::Refresh);

    auto submitted = preparing;
    ++submitted.revision;
    ++submitted.model_generation_session;
    submitted.job_id = "new-child-task";
    submitted.model_generation_context = true;
    submitted.stage = ModelGenerationUIStage::GeneratingModel;
    CHECK(model_generation_route_action(submitted, preparing) == RedesignModelRouteAction::Refresh);

    // A late preparation notification must not undo the child task's route.
    preparing.revision = submitted.revision + 1;
    CHECK(model_generation_route_action(preparing, submitted) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("A restored failed model refreshes state without automatic navigation", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.revision = 20;
    current.model_generation_session = 3;
    current.model_generation_context = true;
    current.job_id = "completed-model";
    current.stage = ModelGenerationUIStage::ModelReady;
    auto restored = current;
    restored.revision = 21;
    restored.model_generation_session = 4;
    restored.job_id = "failed-model";
    restored.stage = ModelGenerationUIStage::Failed;
    CHECK(model_generation_route_action(restored, current) == RedesignModelRouteAction::Refresh);

    restored.model_generation_context = false;
    restored.stage = ModelGenerationUIStage::DesignReady;
    CHECK(model_generation_route_action(restored, current) == RedesignModelRouteAction::Refresh);

    restored.job_id.clear();
    CHECK(model_generation_route_action(restored, current) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("A historical model routes by its asset identity without an active generation job", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.revision = 20;
    current.model_generation_session = 3;
    current.model_generation_context = true;
    current.job_id = "completed-model";
    current.model_asset_id = current.job_id;
    current.stage = ModelGenerationUIStage::ModelReady;

    auto restored = current;
    restored.revision = 21;
    restored.model_generation_session = 4;
    restored.job_id.clear();
    restored.model_asset_id = "historical-model";
    const auto restored_action = model_generation_route_action(restored, current);
    CHECK(restored_action == RedesignModelRouteAction::Refresh);

    auto stale = restored;
    ++stale.revision;
    stale.model_asset_id = "different-model";
    CHECK(model_generation_route_action(stale, restored) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("A newly submitted model refreshes its source without revoking the editing workbench", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState design;
    design.revision = 10;
    design.model_generation_session = 3;
    design.job_id = "design-task";
    design.stage = ModelGenerationUIStage::DesignReady;
    auto submitted = design;
    ++submitted.revision;
    ++submitted.model_generation_session;
    submitted.stage = ModelGenerationUIStage::GeneratingModel;
    submitted.model_generation_context = true;
    submitted.job_id = "new-model-task";
    const auto action = model_generation_route_action(
        submitted, design);
    CHECK(action == RedesignModelRouteAction::Refresh);

    WorkbenchCheckResult running_check;
    running_check.source = WorkbenchCheckSource::Automatic;
    running_check.status = WorkbenchCheckStatus::Running;
    running_check.phase = WorkbenchCheckPhase::Inspecting;
    CHECK_FALSE(workbench_automatic_check_should_start(true, false, true));
    CHECK_FALSE(workbench_check_card_should_show(
        true, false, true, true, false, running_check));

}

TEST_CASE("Saved model versions publish only a refresh", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState saved;
    saved.stage = ModelGenerationUIStage::ModelReady;
    saved.model_generation_context = true;
    saved.model_asset_id = "saved-version";
    saved.revision = 1;
    CHECK(model_generation_route_action(saved, {}) == RedesignModelRouteAction::Refresh);
}

TEST_CASE("Returning to image design is available only after model work is stable", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState state;
    state.stage = ModelGenerationUIStage::ModelReady;
    PostGenerationUiState workbench;
    workbench.status = PostGenerationUiState::Status::Ready;
    CHECK(model_generation_return_to_design_allowed(state, workbench, false));

    for (const auto stage : {ModelGenerationUIStage::Saving3DOptions,
                             ModelGenerationUIStage::GeneratingDesign,
                             ModelGenerationUIStage::Stopping,
                             ModelGenerationUIStage::GeneratingModel,
                             ModelGenerationUIStage::LoadingModel}) {
        state.stage = stage;
        CHECK_FALSE(model_generation_return_to_design_allowed(state, workbench, false));
    }

    state.stage = ModelGenerationUIStage::ModelReady;
    state.busy = true;
    CHECK_FALSE(model_generation_return_to_design_allowed(state, workbench, false));
    state.busy = false;
    workbench.status = PostGenerationUiState::Status::Processing;
    CHECK_FALSE(model_generation_return_to_design_allowed(state, workbench, false));
    workbench.status = PostGenerationUiState::Status::Loading;
    CHECK_FALSE(model_generation_return_to_design_allowed(state, workbench, false));
    workbench.status = PostGenerationUiState::Status::Ready;
    CHECK_FALSE(model_generation_return_to_design_allowed(state, workbench, true));
}

TEST_CASE("Advanced model presentation skips smart preparation and keeps advanced recovery actions", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState state;
    state.smart_mode = true;
    state.stage = ModelGenerationUIStage::GeneratingDesign;
    state.can_stop = false;
    auto presented = advanced_model_presentation_state(state, true, false);
    CHECK_FALSE(presented.smart_mode);
    CHECK(presented.stage == ModelGenerationUIStage::GeneratingModel);
    CHECK(presented.can_stop);

    state.stage = ModelGenerationUIStage::Stopped;
    state.can_retry_model = false;
    presented = advanced_model_presentation_state(state, false, true);
    CHECK(presented.stage == ModelGenerationUIStage::Stopped);
    CHECK_FALSE(presented.can_stop);
    CHECK(presented.can_retry_model);
}

TEST_CASE("An explicit return and a new model session both retain the selected page", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState model;
    model.revision = 20;
    model.model_generation_session = 3;
    model.model_generation_context = true;
    model.job_id = "completed-model";
    model.stage = ModelGenerationUIStage::ModelReady;

    auto same_session = model;
    ++same_session.revision;
    CHECK(model_generation_route_action(same_session, model) == RedesignModelRouteAction::Refresh);

    auto new_session = same_session;
    ++new_session.revision;
    ++new_session.model_generation_session;
    new_session.job_id = "new-model";
    new_session.stage = ModelGenerationUIStage::GeneratingModel;
    CHECK(model_generation_route_action(new_session, same_session) == RedesignModelRouteAction::Refresh);
}

TEST_CASE("Old revisions and task identities cannot replace the selected model route", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.revision = 20;
    current.model_generation_session = 3;
    current.model_generation_context = true;
    current.job_id = "active-model";
    auto stale = current;
    stale.revision = 19;
    CHECK(model_generation_route_action(stale, current) == RedesignModelRouteAction::Ignore);

    stale.revision = 21;
    stale.model_generation_session = 2;
    CHECK(model_generation_route_action(stale, current) == RedesignModelRouteAction::Ignore);

    stale.model_generation_session = 3;
    stale.job_id = "previous-model";
    CHECK(model_generation_route_action(stale, current) == RedesignModelRouteAction::Ignore);

    stale.job_id = current.job_id;
    stale.model_generation_context = false;
    CHECK(model_generation_route_action(stale, current) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("Task updates preserve the selected model view across failure and recovery", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.model_generation_session = 3;
    current.model_generation_context = true;
    current.job_id = "active-model";
    auto update = current;
    update.revision = 1;
    for (const auto stage : {ModelGenerationUIStage::GeneratingModel, ModelGenerationUIStage::Failed,
                            ModelGenerationUIStage::Stopped, ModelGenerationUIStage::ModelReady}) {
        update.stage = stage;
        CHECK(model_generation_route_action(update, current) == RedesignModelRouteAction::Refresh);
    }
}

TEST_CASE("An explicit idle reset clears the generation presentation in the same session", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState previous;
    previous.revision = 20; previous.model_generation_session = 3;
    previous.model_generation_context = true; previous.job_id = "stopped-task";
    previous.stage = ModelGenerationUIStage::Stopped;
    ModelGenerationUIState reset;
    reset.revision = previous.revision + 1; reset.model_generation_session = previous.model_generation_session;
    CHECK(model_generation_route_action(reset, previous) == RedesignModelRouteAction::Refresh);
    CHECK(model_generation_route_action(previous, reset) == RedesignModelRouteAction::Ignore);
}

TEST_CASE("Returning to the design page survives a new model session", "[UiRedesign][ModelGenerationRoute]")
{
    ModelGenerationUIState current;
    current.model_generation_session = 3;
    current.model_generation_context = true;
    current.job_id = "active-model";
    auto update = current;
    update.revision = 1;
    CHECK(model_generation_route_action(update, current) == RedesignModelRouteAction::Refresh);

    ++update.model_generation_session;
    CHECK(model_generation_route_action(update, current) == RedesignModelRouteAction::Refresh);
}

TEST_CASE("Reanalysis stays hidden until current analysis and estimate reach a terminal state", "[UiRedesign][CloudRecommendationPresentation]")
{
    SmartSlicingWorkbenchState state;
    state.lightweight_analysis.emplace();
    state.lightweight_analysis->completed = true;
    state.can_analyze = true;
    state.recommendation_source = SlicingRecommendationSource::Cloud;
    state.cloud_recommendation.status = CloudRecommendationStatus::Requesting;
    state.analyzing = true;
    CHECK_FALSE(workbench_recommendation_parameters_ready(state));
    CHECK_FALSE(workbench_show_reanalyze(state));
    state.cloud_recommendation.status = CloudRecommendationStatus::Ready;
    state.analyzing = false;
    CHECK(workbench_recommendation_parameters_ready(state));
    CHECK_FALSE(workbench_show_reanalyze(state));
    state.exact_estimate.status = ExactEstimateStatus::Running;
    CHECK_FALSE(workbench_show_reanalyze(state));
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    state.exact_estimate.parameters = state.lightweight_analysis->recommendations[0];
    CHECK(workbench_show_reanalyze(state));
    state.exact_estimate.status = ExactEstimateStatus::Failed;
    CHECK(workbench_show_reanalyze(state));
    state.cloud_recommendation.status = CloudRecommendationStatus::Failed;
    state.exact_estimate = {};
    CHECK(workbench_show_reanalyze(state));
    state.recommendation_source = SlicingRecommendationSource::Local;
    state.cloud_recommendation = {};
    CHECK_FALSE(workbench_show_reanalyze(state));
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    state.exact_estimate.parameters = state.lightweight_analysis->recommendations[0];
    CHECK(workbench_show_reanalyze(state));
}

TEST_CASE("Changed recommendation parameters hide reanalysis until their own estimate finishes", "[UiRedesign][CloudRecommendationPresentation]")
{
    SmartSlicingWorkbenchState state;
    state.session.workspace_revision = {1, 2, 3, "current"};
    state.lightweight_analysis.emplace();
    state.lightweight_analysis->completed = true;
    auto& parameters = state.lightweight_analysis->recommendations[0];
    state.exact_estimate.status = ExactEstimateStatus::Ready;
    state.exact_estimate.revision = state.session.workspace_revision;
    state.exact_estimate.parameters = parameters;
    CHECK(workbench_show_reanalyze(state));
    parameters.layer_height_mm += 0.04;
    CHECK_FALSE(workbench_show_reanalyze(state));
    state.exact_estimate.parameters = parameters;
    CHECK(workbench_show_reanalyze(state));
    state.lightweight_analyzing = true;
    state.analyzing = true;
    CHECK_FALSE(workbench_show_reanalyze(state));
}

TEST_CASE("Printer discovery keeps an empty accepted request active until timeout", "[UiRedesign][PrinterDiscovery]")
{
    PrinterDiscoveryState state;
    state.begin(1, PrinterDiscoveryTrigger::Picker, "bambu", 0);

    CHECK(state.request_id == 1);
    CHECK(state.phase == PrinterDiscoveryPhase::Discovering);
    CHECK(state.error == PrinterDiscoveryError::None);
    CHECK_FALSE(state.retryable());

    state.observe("bambu", 0, std::chrono::milliseconds(9999), std::chrono::seconds(10));
    CHECK(state.phase == PrinterDiscoveryPhase::Discovering);
    state.observe("bambu", 0, std::chrono::seconds(10), std::chrono::seconds(10));
    CHECK(state.phase == PrinterDiscoveryPhase::TimedOut);
    CHECK(state.retryable());
}

TEST_CASE("Printer discovery refreshes when devices arrive including after timeout", "[UiRedesign][PrinterDiscovery]")
{
    PrinterDiscoveryState state;
    state.begin(2, PrinterDiscoveryTrigger::Activation, "bambu", 0);
    state.observe("bambu", 2, std::chrono::milliseconds(250), std::chrono::seconds(10));
    CHECK(state.phase == PrinterDiscoveryPhase::DevicesAvailable);
    CHECK(state.current_count == 2);

    state.begin(3, PrinterDiscoveryTrigger::Retry, "bambu", 0);
    state.observe("bambu", 0, std::chrono::seconds(10), std::chrono::seconds(10));
    REQUIRE(state.phase == PrinterDiscoveryPhase::TimedOut);
    state.observe("bambu", 1, std::chrono::seconds(12), std::chrono::seconds(10));
    CHECK(state.phase == PrinterDiscoveryPhase::DevicesAvailable);
    CHECK(state.error == PrinterDiscoveryError::None);
    CHECK(state.current_count == 1);
}

TEST_CASE("Printer discovery failures and changed selections remain retryable", "[UiRedesign][PrinterDiscovery]")
{
    PrinterDiscoveryState state;
    state.begin(4, PrinterDiscoveryTrigger::Picker, "bambu", 0);
    state.reject(PrinterDiscoveryError::RequestRejected);
    CHECK(state.phase == PrinterDiscoveryPhase::Failed);
    CHECK(state.error == PrinterDiscoveryError::RequestRejected);
    CHECK(state.retryable());

    state.begin(5, PrinterDiscoveryTrigger::Retry, "bambu", 0);
    CHECK(state.phase == PrinterDiscoveryPhase::Discovering);
    CHECK(state.error == PrinterDiscoveryError::None);
    state.reject(PrinterDiscoveryError::SelectionChanged);
    CHECK(state.phase == PrinterDiscoveryPhase::Failed);
    CHECK(state.error == PrinterDiscoveryError::SelectionChanged);
}

TEST_CASE("Printer discovery rejects agent changes and never accepts an empty agent", "[UiRedesign][PrinterDiscovery]")
{
    CHECK(printer_discovery_agent_matches("bambu", "bambu"));
    CHECK_FALSE(printer_discovery_agent_matches("", ""));
    CHECK_FALSE(printer_discovery_agent_matches("bambu", "orca"));
    CHECK(printer_discovery_device_matches("bambu", "bambu", "bambu"));
    CHECK_FALSE(printer_discovery_device_matches("bambu", "orca", "orca"));
    CHECK_FALSE(printer_discovery_device_matches("bambu", "bambu", "orca"));

    PrinterDiscoveryState state;
    state.begin(6, PrinterDiscoveryTrigger::Picker, "bambu", 0);
    state.observe("orca", 3, std::chrono::milliseconds(100), std::chrono::seconds(10));
    CHECK(state.phase == PrinterDiscoveryPhase::Failed);
    CHECK(state.error == PrinterDiscoveryError::AgentChanged);
    CHECK(state.current_count == 3);

    state.begin(7, PrinterDiscoveryTrigger::Retry, "bambu", 0);
    state.observe("bambu", 0, std::chrono::seconds(10), std::chrono::seconds(10));
    REQUIRE(state.phase == PrinterDiscoveryPhase::TimedOut);
    state.observe("orca", 0, std::chrono::seconds(11), std::chrono::seconds(10));
    CHECK(state.phase == PrinterDiscoveryPhase::Failed);
    CHECK(state.error == PrinterDiscoveryError::AgentChanged);
}

TEST_CASE("Printer devices expose offline available connecting connected and ready states", "[UiRedesign][PrinterDiscovery]")
{
    CHECK(printer_device_connection_state(false, false, false, false) ==
          PrinterDeviceConnectionState::Offline);
    CHECK(printer_device_connection_state(true, false, false, false) ==
          PrinterDeviceConnectionState::Available);
    CHECK(printer_device_connection_state(true, true, false, false) ==
          PrinterDeviceConnectionState::Connecting);
    CHECK(printer_device_connection_state(true, false, true, false) ==
          PrinterDeviceConnectionState::Connected);
    CHECK(printer_device_connection_state(true, false, true, true) ==
          PrinterDeviceConnectionState::Ready);
}

TEST_CASE("Slice preview covers only the visible GL viewport", "[UiRedesign][PreviewPresentation]")
{
    const wxRect owner(100,70,1200,800), canvas(320,110,720,660);
    const auto bounds = preview_cover_bounds(canvas, owner);
    REQUIRE(bounds); CHECK(*bounds == canvas);
    const auto clipped = preview_cover_bounds(wxRect(-100,100,500,500), owner);
    REQUIRE(clipped); CHECK(*clipped == wxRect(100,100,300,500));
    CHECK_FALSE(preview_cover_bounds(wxRect(), owner));
    CHECK_FALSE(preview_cover_bounds(wxRect(-800,0,100,100), owner));
}

TEST_CASE("Minimized slice preview pauses its deadline and demands a new restored frame", "[UiRedesign][PreviewPresentation]")
{
    using Status = RedesignPreviewFrameGate::Status;
    RedesignPreviewFrameGate gate; const auto start = RedesignPreviewFrameGate::Clock::now();
    gate.begin(1, {1, 7}, start);
    CHECK(gate.observe(1,7,true,true,800,600,4,start) == Status::Waiting);
    gate.set_paused(true,start + std::chrono::seconds(1));
    CHECK(gate.observe(1,7,true,true,800,600,5,start + std::chrono::minutes(4)) == Status::Waiting);
    gate.set_paused(false,start + std::chrono::minutes(4));
    CHECK(gate.observe(1,7,true,true,800,600,5,start + std::chrono::minutes(4)) == Status::Waiting);
    CHECK(gate.observe(1,7,true,true,800,600,6,start + std::chrono::minutes(4)) == Status::Ready);
    gate.finish();
    CHECK(gate.observe(1,7,true,true,800,600,7,start + std::chrono::minutes(4)) == Status::Stale);
}

TEST_CASE("Workbench plate requests expire when their page, project or target changes", "[UiRedesign][WorkbenchPlate]")
{
    using namespace Slic3r::GUI;
    const WorkbenchPlateRequest request {30, 10, 3};
    CHECK(request.matches(30, 10, 3));
    CHECK_FALSE(request.matches(31, 10, 3));
    CHECK_FALSE(request.matches(30, 11, 3));
    CHECK_FALSE(request.matches(30, 10, 4));
}

TEST_CASE("Workbench plate switching requires a visible and idle workspace", "[UiRedesign][WorkbenchPlate]")
{
    using namespace Slic3r::GUI;
    CHECK(workbench_plate_switch_allowed(true, false, false, false));
    CHECK_FALSE(workbench_plate_switch_allowed(false, false, false, false));
    CHECK_FALSE(workbench_plate_switch_allowed(true, true, false, false));
    CHECK_FALSE(workbench_plate_switch_allowed(true, false, true, false));
    CHECK_FALSE(workbench_plate_switch_allowed(true, false, false, true));
}

TEST_CASE("Workbench thumbnails refresh new or dirty nonempty plates", "[UiRedesign][WorkbenchPlate]")
{
    using namespace Slic3r::GUI;
    CHECK(workbench_plate_thumbnail_needs_refresh(false, true, true, false));
    CHECK(workbench_plate_thumbnail_needs_refresh(false, false, false, false));
    CHECK(workbench_plate_thumbnail_needs_refresh(false, false, true, true));
    CHECK_FALSE(workbench_plate_thumbnail_needs_refresh(false, false, true, false));
    CHECK_FALSE(workbench_plate_thumbnail_needs_refresh(true, true, false, true));
}

TEST_CASE("Native slicing toolbars keep their groups accessible as the canvas narrows", "[UiRedesign][NativeSlicingControls]")
{
    using Slic3r::GUI::fit_native_slicing_toolbars;
    const auto wide = fit_native_slicing_toolbars(1000, 360, 610, 40, 50);
    CHECK_FALSE(wide.separate_rows);
    CHECK(wide.icon_scale == 1.0f);

    const auto wrapped = fit_native_slicing_toolbars(675, 360, 610, 40, 50);
    CHECK(wrapped.separate_rows);
    CHECK(wrapped.icon_scale == 1.0f);

    const auto narrow = fit_native_slicing_toolbars(470, 360, 610, 40, 50);
    CHECK(narrow.separate_rows);
    CHECK(50 + (610 - 50) * narrow.icon_scale <= 470);
    CHECK(40 + (360 - 40) * narrow.icon_scale <= 470);
}

TEST_CASE("Workbench exposes native slicing controls only on its native slicing pages", "[UiRedesign][NativeSlicingControls]")
{
    using Slic3r::GUI::workbench_slicing_controls;
    const auto hidden = workbench_slicing_controls(false, false, true, false);
    CHECK_FALSE(hidden.compact);
    CHECK_FALSE(hidden.native);
    CHECK_FALSE(hidden.gizmos);
    CHECK_FALSE(hidden.focus_plate);

    const auto printing = workbench_slicing_controls(false, true, true, false);
    CHECK(printing.compact);
    CHECK_FALSE(printing.native);
    CHECK_FALSE(printing.gizmos);
    CHECK_FALSE(printing.focus_plate);

    for (const bool preparing : {false, true}) {
        const auto native = workbench_slicing_controls(true, false, true, preparing);
        CHECK(native.compact);
        CHECK(native.native);
        CHECK(native.gizmos);
        CHECK_FALSE(native.focus_plate);

        const auto smart = workbench_slicing_controls(true, false, false, preparing);
        CHECK(smart.compact);
        CHECK_FALSE(smart.native);
        CHECK(smart.gizmos);
        CHECK(smart.focus_plate == preparing);
    }
}

TEST_CASE("Wrapped native toolbar hit areas follow their rendered rows", "[UiRedesign][NativeSlicingControls]")
{
    using Slic3r::GUI::fit_native_slicing_toolbars;
    using Slic3r::GUI::mouse_in_wrapped_native_slicing_toolbar;
    using Slic3r::GUI::native_slicing_toolbar_row;
    for (const float width : {675.0f, 470.0f}) {
        const auto fit = fit_native_slicing_toolbars(width, 360.0f, 610.0f, 40.0f, 50.0f);
        REQUIRE(fit.separate_rows);
        auto main = native_slicing_toolbar_row(width, 40.0f + 320.0f * fit.icon_scale, 42.0f, 0.0f);
        // The main toolbar uses integer offsets, while the gizmo toolbar draws with fractional coordinates.
        main.x = float(int(main.x));
        const auto gizmos = native_slicing_toolbar_row(width, 50.0f + 560.0f * fit.icon_scale, 40.0f, main.height);
        CHECK(main.x + main.width <= width);
        CHECK(gizmos.x + gizmos.width <= width);
        CHECK(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, main.x + 1.0f, 10.0f));
        CHECK(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, main.x + main.width - 1.0f, 10.0f));
        CHECK(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, gizmos.x + 1.0f, gizmos.y));
        CHECK(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, gizmos.x + gizmos.width - 1.0f, gizmos.y + 20.0f));
        CHECK_FALSE(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, main.x - 1.0f, 10.0f));
        CHECK_FALSE(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, gizmos.x + 1.0f, gizmos.y - 1.0f));
        CHECK_FALSE(mouse_in_wrapped_native_slicing_toolbar(main, gizmos, gizmos.x + 1.0f, gizmos.y + gizmos.height + 1.0f));
    }
}


TEST_CASE("The export menu separates the whole project from the current G-code", "[UiRedesign][SliceExport]")
{
    using Slic3r::GUI::slice_export_menu_state;
    auto state = slice_export_menu_state(false, true, true, false);
    CHECK_FALSE(state.visible);
    CHECK_FALSE(state.enabled());
    state = slice_export_menu_state(true, true, false, false);
    CHECK(state.visible);
    CHECK(state.project_available);
    CHECK_FALSE(state.gcode_available);
    state = slice_export_menu_state(true, true, true, false);
    CHECK(state.project_available);
    CHECK(state.gcode_available);
    state = slice_export_menu_state(true, false, true, false);
    CHECK_FALSE(state.project_available);
    CHECK(state.enabled());
    state = slice_export_menu_state(true, false, false, false);
    CHECK(state.visible);
    CHECK_FALSE(state.enabled());
    state = slice_export_menu_state(true, true, true, true);
    CHECK(state.visible);
    CHECK_FALSE(state.enabled());
}

TEST_CASE("An open export menu cannot dispatch against a different project, route or preview", "[UiRedesign][SliceExport]")
{
    using Slic3r::GUI::SliceExportMenuContext;
    using Slic3r::GUI::SlicePreviewIdentity;
    const SliceExportMenuContext opened{9, 11, SlicePreviewIdentity{4, 41}};
    CHECK(opened.same_preview(opened));
    CHECK_FALSE(opened.same_project({10, 11, SlicePreviewIdentity{4, 41}}));
    CHECK_FALSE(opened.same_project({9, 12, SlicePreviewIdentity{4, 41}}));
    CHECK(opened.same_project({9, 11, SlicePreviewIdentity{5, 42}}));
    CHECK_FALSE(opened.same_preview({9, 11, SlicePreviewIdentity{5, 41}}));
    CHECK_FALSE(opened.same_preview({9, 11, SlicePreviewIdentity{4, 42}}));
    CHECK_FALSE(opened.same_preview({9, 11, std::nullopt}));
    const SliceExportMenuContext without_preview{9, 11, std::nullopt};
    CHECK_FALSE(without_preview.same_preview(without_preview));
}
