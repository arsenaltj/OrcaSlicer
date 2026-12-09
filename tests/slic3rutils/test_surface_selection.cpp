#include <catch2/catch_all.hpp>

#include "slic3r/GUI/AI/Model/SurfaceSelection.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionRefinement.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/AI/Contracts/ColorIntent.hpp"
#include "slic3r/GUI/AI/ModelGeneration/BeautyPaintVersion.hpp"
#include "test_utils.hpp"
#include "slic3r/GUI/AI/Model/VertexColorRegionEditor.hpp"

#include <nlohmann/json.hpp>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <unordered_map>
#include <unordered_set>

using namespace Slic3r;
namespace selection = Slic3r::AI::SurfaceSelection;

namespace {
void add_triangle(indexed_triangle_set& mesh, const Vec3f& a, const Vec3f& b, const Vec3f& c)
{
    const int first = int(mesh.vertices.size());
    mesh.vertices.insert(mesh.vertices.end(), {a, b, c});
    mesh.indices.emplace_back(first, first + 1, first + 2);
}

struct PickSurfaceFixture {
    AI::VertexColorRegionEditor editor;
    double scale {1.0};
    explicit PickSurfaceFixture(indexed_triangle_set mesh, double scale_ = 1.0) : scale(scale_)
    {
        std::string error;
        for (auto& v : mesh.vertices) v *= float(scale);
        std::vector<RGBA> colors(mesh.vertices.size(), RGBA {0.1f, 0.3f, 0.2f, 1.0f});
        REQUIRE(editor.initialize(std::move(mesh), std::move(colors), error));
    }
    auto project() const {
        return [this](const Vec3f& p) -> std::optional<Vec2d> { return Vec2d(p.x() / scale, p.y() / scale); };
    }
    auto pick() const {
        return [this](const Vec2d& p) {
            return editor.pick_face(Vec3d(p.x() * scale, p.y() * scale, 100.0 * scale), Vec3d(0.0, 0.0, -1.0));
        };
    }
};
}

TEST_CASE("A screen brush selects the front surface without painting an occluded rear surface", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {10, 0, 0}, {0, 10, 0});
    add_triangle(mesh, {0, 0, 1}, {10, 0, 1}, {0, 10, 1});
    PickSurfaceFixture surface(std::move(mesh));
    const auto result = selection::visible_brush_faces(surface.editor.mesh(), {{2, 2}}, 0.2, surface.project(), surface.pick());
    REQUIRE(result.faces == std::vector<size_t> {1});
    REQUIRE_FALSE(result.canceled);
    REQUIRE(result.visibility_queries > 0);
}

TEST_CASE("A small lasso selects an intersected large triangle even when its center lies outside", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {10, 0, 0}, {0, 10, 0});
    PickSurfaceFixture surface(std::move(mesh));
    const auto result = selection::visible_polygon_faces(surface.editor.mesh(), {{1, 1}, {2, 1}, {2, 2}, {1, 2}},
                                                          surface.project(), surface.pick());
    REQUIRE(result.faces == std::vector<size_t> {0});
}

TEST_CASE("A crossing lasso selects faces whose vertices and center are outside the lasso", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {10, 0, 0}, {0, 10, 0});
    PickSurfaceFixture surface(std::move(mesh));
    const auto result = selection::visible_polygon_faces(surface.editor.mesh(), {{-1, 1}, {11, 1}, {11, 1.2}, {-1, 1.2}},
                                                          surface.project(), surface.pick());
    REQUIRE(result.faces == std::vector<size_t> {0});
}

TEST_CASE("A concave lasso excludes the open notch while selecting both arms", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0.2f, 2, 0}, {0.8f, 2, 0}, {0.2f, 2.6f, 0});
    add_triangle(mesh, {3.2f, 2, 0}, {3.8f, 2, 0}, {3.2f, 2.6f, 0});
    add_triangle(mesh, {1.2f, 2, 0}, {1.8f, 2, 0}, {1.2f, 2.6f, 0});
    PickSurfaceFixture surface(std::move(mesh));
    const std::vector<Vec2d> polygon {{0, 0}, {4, 0}, {4, 4}, {3, 4}, {3, 1}, {1, 1}, {1, 4}, {0, 4}};
    const auto result = selection::visible_polygon_faces(surface.editor.mesh(), polygon, surface.project(), surface.pick());
    REQUIRE(result.faces == std::vector<size_t> {0, 1});
}

TEST_CASE("A continuous brush covers a fast drag without crossing to nearby same color parts", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {4, 0, 0}, {6, 0, 0}, {4, 2, 0});
    add_triangle(mesh, {4, 3, 0}, {6, 3, 0}, {4, 5, 0});
    PickSurfaceFixture surface(std::move(mesh));
    const auto result = selection::visible_brush_faces(surface.editor.mesh(), {{-10, 0.4}, {10, 0.4}}, 0.1,
                                                       surface.project(), surface.pick());
    REQUIRE(result.faces == std::vector<size_t> {0});
    REQUIRE(result.tested_faces == 1);
}

TEST_CASE("Screen brush coverage remains consistent when model dimensions change", "[SurfaceSelection]")
{
    const double scale = GENERATE(0.1, 1.0, 100.0);
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {10, 0, 0}, {0, 10, 0});
    add_triangle(mesh, {20, 0, 0}, {30, 0, 0}, {20, 10, 0});
    PickSurfaceFixture surface(std::move(mesh), scale);
    const auto result = selection::visible_brush_faces(surface.editor.mesh(), {{1, 1}}, 0.5, surface.project(), surface.pick());
    REQUIRE(result.faces == std::vector<size_t> {0});
}

TEST_CASE("Selection cancellation discards the partial selection", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    for (int i = 0; i < 300; ++i)
        add_triangle(mesh, {float(i), 0, 0}, {float(i) + 0.5f, 0, 0}, {float(i), 0.5f, 0});
    PickSurfaceFixture surface(std::move(mesh));
    size_t calls = 0;
    const auto result = selection::visible_brush_faces(surface.editor.mesh(), {{-1, 0.1}, {301, 0.1}}, 0.5,
        surface.project(), surface.pick(), [&]() { return ++calls >= 3; });
    REQUIRE(result.canceled);
    REQUIRE(result.faces.empty());
    REQUIRE(result.tested_faces > 0);
}

TEST_CASE("Invalid gestures and projections produce no selected faces", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {10, 0, 0}, {0, 10, 0});
    PickSurfaceFixture surface(std::move(mesh));
    const auto no_projection = [](const Vec3f&) -> std::optional<Vec2d> { return std::nullopt; };
    REQUIRE(selection::visible_brush_faces(surface.editor.mesh(), {{1, 1}}, 1.0, no_projection, surface.pick()).faces.empty());
    REQUIRE(selection::visible_brush_faces(surface.editor.mesh(), {{1, 1}}, -1.0, surface.project(), surface.pick()).faces.empty());
    REQUIRE(selection::visible_polygon_faces(surface.editor.mesh(), {{0, 0}, {1, 1}}, surface.project(), surface.pick()).faces.empty());
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    REQUIRE(selection::visible_polygon_faces(surface.editor.mesh(), {{0, 0}, {1, 1}, {nan, 2}}, surface.project(), surface.pick()).faces.empty());
}

TEST_CASE("Selection requires a successful visibility hit even when the lasso covers the model", "[SurfaceSelection]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {10, 0, 0}, {0, 10, 0});
    PickSurfaceFixture surface(std::move(mesh));
    const auto missed = [](const Vec2d&) -> std::optional<size_t> { return std::nullopt; };
    const auto result = selection::visible_polygon_faces(surface.editor.mesh(), {{-1, -1}, {11, -1}, {11, 11}, {-1, 11}},
                                                          surface.project(), missed);
    REQUIRE(result.faces.empty());
    REQUIRE(result.visibility_queries > 0);
}

TEST_CASE("An explicitly supplied local artifact supports measured visible surface editing", "[SurfaceSelection][.LocalEditBenchmark]")
{
    const char* fixture = std::getenv("ORCASLICER_LOCAL_EDIT_FIXTURE");
    if (!fixture || !*fixture) SKIP("Set ORCASLICER_LOCAL_EDIT_FIXTURE to an existing local OBJ or GLB to run this opt-in benchmark.");
    using Clock = std::chrono::steady_clock;
    const auto elapsed_ms = [](Clock::time_point from) { return std::chrono::duration<double, std::milli>(Clock::now() - from).count(); };
    nlohmann::json metrics { {"kind", "offline-local-edit-benchmark"}, {"view", "+X orthographic"},
                             {"gui_acceptance", false}, {"pick_witness_instrumentation", true} };
    TriangleMesh loaded;
    ObjInfo colors;
    std::string error;
    auto started = Clock::now();
    // This adapter reads the explicitly supplied artifact; it has no provider
    // calls. The benchmark neither generates nor writes a model.
    INFO("Fixture: " << fixture);
    REQUIRE(AI::load_model_artifact(boost::filesystem::path(fixture), loaded, colors, error));
    metrics["load_ms"] = elapsed_ms(started);
    metrics["faces"] = loaded.its.indices.size();
    metrics["vertices"] = loaded.its.vertices.size();
    REQUIRE_FALSE(loaded.its.vertices.empty());
    Vec3d minimum = loaded.its.vertices.front().cast<double>(), maximum = minimum;
    for (const auto& v : loaded.its.vertices) { minimum = minimum.cwiseMin(v.cast<double>()); maximum = maximum.cwiseMax(v.cast<double>()); }
    const Vec3d center = (minimum + maximum) * 0.5;
    const double extent = std::max(maximum.y() - minimum.y(), maximum.z() - minimum.z());
    REQUIRE(extent > 0.0);
    const double scale = 800.0 / extent;
    const double origin_x = maximum.x() + std::max(1.0, (maximum - minimum).norm());
    AI::VertexColorRegionEditor editor;
    started = Clock::now();
    REQUIRE(editor.initialize(std::move(loaded.its), std::move(colors.vertex_colors), error));
    metrics["prepare_editor_ms"] = elapsed_ms(started);
    const auto project = [&](const Vec3f& point) -> std::optional<Vec2d> {
        return Vec2d(400.0 + (point.y() - center.y()) * scale, 400.0 - (point.z() - center.z()) * scale);
    };
    const auto ray_origin = [&](const Vec2d& point) { return Vec3d(origin_x, center.y() + (point.x() - 400.0) / scale,
                                                                 center.z() - (point.y() - 400.0) / scale); };
    std::unordered_map<size_t, Vec2d> visible_witnesses;
    const auto pick = [&](const Vec2d& point) {
        const auto hit = editor.pick_face(ray_origin(point), Vec3d(-1, 0, 0));
        if (hit) visible_witnesses.emplace(*hit, point);
        return hit;
    };
    const std::vector<Vec2d> polygon {{320, 320}, {480, 320}, {480, 480}, {320, 480}};
    started = Clock::now();
    const auto roi = selection::visible_polygon_faces(editor.mesh(), polygon, project, pick);
    metrics["lasso_ms"] = elapsed_ms(started);
    metrics["roi_faces"] = roi.faces.size();
    metrics["tested_faces"] = roi.tested_faces;
    metrics["visibility_queries"] = roi.visibility_queries;
    REQUIRE_FALSE(roi.canceled);
    REQUIRE_FALSE(roi.faces.empty());
    // Check an actual first-hit witness for every selected face. A face whose
    // center is hidden may still have a visible sliver, so do not assume that
    // center visibility alone defines the result.
    size_t invalid_witnesses = 0;
    for (size_t face : roi.faces) {
        const auto found = visible_witnesses.find(face);
        if (found == visible_witnesses.end()) { ++invalid_witnesses; continue; }
        const auto hit = editor.pick_face(ray_origin(found->second), Vec3d(-1, 0, 0));
        if (!hit || *hit != face) ++invalid_witnesses;
    }
    metrics["invalid_visibility_witnesses"] = invalid_witnesses;
    REQUIRE(invalid_witnesses == 0);
    if (roi.faces.size() >= 2 && roi.faces.size() <= AI::SurfaceSelectionRefinement::maximum_roi_faces) {
        // Use two far-apart actual visible witnesses, independent of portrait,
        // clothing, or color labels. Both brush masks are confined to the ROI.
        const Vec2d positive_point = visible_witnesses.at(roi.faces.front());
        size_t background_face = roi.faces.front();
        double farthest = -1;
        for (size_t face : roi.faces) {
            const double distance = (visible_witnesses.at(face) - positive_point).squaredNorm();
            if (distance > farthest) { farthest = distance; background_face = face; }
        }
        const Vec2d negative_point = visible_witnesses.at(background_face);
        std::unordered_set<size_t> roi_ids(roi.faces.begin(), roi.faces.end());
        started = Clock::now();
        const auto positive_brush = selection::visible_brush_faces(editor.mesh(), {positive_point}, 3.0, project, pick);
        metrics["foreground_brush_ms"] = elapsed_ms(started);
        started = Clock::now();
        const auto negative_brush = selection::visible_brush_faces(editor.mesh(), {negative_point}, 3.0, project, pick);
        metrics["protection_brush_ms"] = elapsed_ms(started);
        std::vector<size_t> foreground, background;
        std::unordered_set<size_t> foreground_ids;
        for (size_t face : positive_brush.faces) if (roi_ids.count(face)) { foreground.push_back(face); foreground_ids.insert(face); }
        for (size_t face : negative_brush.faces) if (roi_ids.count(face) && !foreground_ids.count(face)) background.push_back(face);
        if (foreground.empty()) { foreground.push_back(roi.faces.front()); foreground_ids.insert(roi.faces.front()); }
        if (background.empty() && !foreground_ids.count(background_face)) background.push_back(background_face);
        if (!background.empty()) {
            started = Clock::now();
            const auto refined = AI::SurfaceSelectionRefinement::refine(editor.mesh(), editor.vertex_colors(), roi.faces, foreground, background);
            metrics["refine_ms"] = elapsed_ms(started);
            metrics["refined_faces"] = refined.faces.size();
            metrics["foreground_seeds"] = foreground.size();
            metrics["protected_seeds"] = background.size();
            INFO(refined.error);
            REQUIRE(refined.error.empty());
            REQUIRE_FALSE(refined.canceled);
            std::unordered_set<size_t> selected(refined.faces.begin(), refined.faces.end());
            size_t seed_errors = 0, outside_roi = 0;
            for (size_t face : foreground) if (!selected.count(face)) ++seed_errors;
            for (size_t face : background) if (selected.count(face)) ++seed_errors;
            for (size_t face : refined.faces) if (!roi_ids.count(face)) ++outside_roi;
            metrics["hard_seed_errors"] = seed_errors;
            metrics["faces_outside_roi"] = outside_roi;
            REQUIRE(seed_errors == 0);
            REQUIRE(outside_roi == 0);
        } else metrics["refinement_skipped"] = "The two test brushes overlap every candidate face.";
    } else metrics["refinement_skipped"] = "The central ROI is outside the 2 to 150000 face benchmark range.";
    std::cout << "LOCAL_EDIT_BENCHMARK " << metrics.dump() << '\n';
}

namespace {
AI::ModelMatchedColors paint_entry(const indexed_triangle_set& mesh, const std::vector<size_t>& slots)
{
    AI::ModelMatchedColors matched;
    matched.source_sha256.assign(64, 'a');
    matched.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(mesh);
    matched.palette = {{0, "#F0F0F0", "PLA", true}, {1, "#D03030", "PLA", true},
                       {2, "#D03030", "PLA", true}, {3, "#004FCC", "PLA", true}};
    matched.face_slots = slots;
    return matched;
}

GUI::BeautySurfacePaint::View paint_view(const PickSurfaceFixture& surface)
{
    return {surface.editor.mesh(), [](const Vec3f& p) { return Vec3d(p.x(), p.y(), p.z() - 100.0); }, 128, 128};
}
}

TEST_CASE("Fine paint records a continuous stroke and restores the entry slot", "[SurfaceSelection][BeautySurfacePaint]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {100, 0, 0}, {0, 100, 0});
    const PickSurfaceFixture surface(mesh);
    GUI::BeautySurfacePaint paint(mesh, paint_entry(mesh, {1}));
    const auto view = paint_view(surface);
    const auto baseline = paint.snapshot();
    REQUIRE(paint.paint(view, {{10, 12}, {10, 12}, 3}, 2, surface.pick(), 2));
    CHECK(paint.slot_at(0, {10, 12, 0}) == 2);
    CHECK(paint.slot_at(0, {21, 12, 0}) == 1);
    REQUIRE(paint.paint(view, {{10, 12}, {68, 12}, 3}, 2, surface.pick(), 2));
    for (float x : {10.f, 25.f, 38.f, 55.f, 68.f}) CHECK(paint.slot_at(0, {x, 12, 0}) == 2);
    CHECK(paint.slot_at(0, {38, 20, 0}) == 1);
    REQUIRE(paint.geometry().mesh.indices.size() > 1);
    const auto painted = paint.snapshot();
    paint.restore(baseline);
    CHECK_FALSE(paint.dirty());
    CHECK(paint.slot_at(0, {25, 12, 0}) == 1);
    paint.restore(painted);
    CHECK(paint.slot_at(0, {25, 12, 0}) == 2);
    REQUIRE(paint.paint(view, {{10, 12}, {68, 12}, 7}, 2, surface.pick(), std::nullopt));
    CHECK_FALSE(paint.dirty());
    CHECK(paint.snapshot() == baseline);
}

TEST_CASE("The paint palette exposes encodable bound slots and erases to legacy slots",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {100, 0, 0}, {0, 100, 0});
    const PickSurfaceFixture surface(mesh);
    const size_t last_slot = size_t(EnforcerBlockerType::ExtruderMax) - 1;
    const size_t legacy_slot = last_slot + 1;
    auto entry = paint_entry(mesh, {1});
    entry.palette.back().compatible = false;
    for (size_t slot = legacy_slot; slot < legacy_slot + size_t(EnforcerBlockerType::ExtruderMax); ++slot)
        entry.mixed_recipes.push_back({"#D03030", {{1, 0.5}, {2, 0.5}}, slot});
    entry.mixed_recipes.push_back({"#D03030", {{1, 0.5}, {2, 0.5}}, last_slot});
    entry.subface_slots = {{0, 1, 0, legacy_slot}};
    REQUIRE(entry.valid());
    const auto slots = GUI::BeautySurfacePaint::paintable_slots(entry);
    std::vector<size_t> ids;
    for (const auto& slot : slots) ids.push_back(slot.slot);
    REQUIRE(ids == std::vector<size_t>{0, 1, 2, last_slot});
    CHECK(slots.back().mixed);

    GUI::BeautySurfacePaint paint(mesh, entry);
    const auto view = paint_view(surface);
    const GUI::BeautySurfacePaint::Footprint stroke({10, 10}, {10, 10}, 7);
    CHECK(paint.slot_at(0, {10, 10, 0}) == legacy_slot);
    CHECK_THROWS_AS(paint.paint(view, stroke, 2, surface.pick(), legacy_slot), std::invalid_argument);
    CHECK_THROWS_AS(paint.paint(view, stroke, 2, surface.pick(), 3), std::invalid_argument);
    CHECK_FALSE(paint.dirty());
    REQUIRE(paint.paint(view, stroke, 2, surface.pick(), last_slot));
    CHECK(paint.slot_at(0, {10, 10, 0}) == last_slot);
    const auto painted = paint.geometry();
    CHECK(std::count(painted.slots.begin(), painted.slots.end(), last_slot) > 0);
    REQUIRE(paint.paint(view, {{10, 10}, {10, 10}, 10}, 2, surface.pick(), std::nullopt));
    CHECK(paint.slot_at(0, {10, 10, 0}) == legacy_slot);
    CHECK_FALSE(paint.dirty());
}

TEST_CASE("Fine lasso avoids a concave notch and a front surface obscuring part of a face",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {120, 0, 0}, {0, 120, 0});
    add_triangle(mesh, {12, 26, 3}, {20, 26, 3}, {12, 34, 3});
    const PickSurfaceFixture surface(mesh);
    GUI::BeautySurfacePaint paint(mesh, paint_entry(mesh, {0, 1}));
    const auto view = paint_view(surface);
    const std::vector<Vec2d> contour{{5, 5}, {55, 5}, {55, 50}, {42, 50},
        {42, 17}, {25, 17}, {25, 50}, {5, 50}};
    REQUIRE(paint.paint(view, GUI::BeautySurfacePaint::Footprint(contour), 2, surface.pick(), 3));
    CHECK(paint.slot_at(0, {13, 22, 0}) == 3);
    CHECK(paint.slot_at(0, {48, 29, 0}) == 3);
    CHECK(paint.slot_at(0, {32, 28, 0}) == 0);
    CHECK(paint.slot_at(0, {14, 28, 0}) == 0);
    CHECK(paint.slot_at(1, {14, 28, 3}) == 3);
}

TEST_CASE("Fine paint restores and samples a previously saved midpoint subface",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {100, 0, 0}, {0, 100, 0});
    const PickSurfaceFixture surface(mesh);
    auto entry = paint_entry(mesh, {1});
    entry.subface_slots = {{0, 1, 0, 2}};
    GUI::BeautySurfacePaint paint(mesh, entry);
    const auto view = paint_view(surface);
    const auto previous = paint.slot_at(0, {10, 10, 0});
    REQUIRE(previous == 2);
    REQUIRE(paint.paint(view, {{10, 10}, {10, 10}, 7}, 2, surface.pick(), 3));
    CHECK(paint.slot_at(0, {10, 10, 0}) == 3);
    REQUIRE(paint.paint(view, {{10, 10}, {10, 10}, 10}, 2, surface.pick(), std::nullopt));
    CHECK(paint.slot_at(0, {10, 10, 0}) == previous);
    CHECK_FALSE(paint.dirty());
}

TEST_CASE("Fine paint saves the same geometry ordering and explicit same-color slots",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    const auto root = boost::filesystem::temp_directory_path();
    ScopedTemporaryFile source(".obj"), output(".obj"), carrier(".obj");
    indexed_triangle_set mesh;
    add_triangle(mesh, {0, 0, 0}, {100, 0, 0}, {0, 100, 0});
    std::string error;
    REQUIRE(AI::write_model_artifact(source.path(), mesh, std::vector<RGBA>(3, RGBA{1.f, 1.f, 1.f, 1.f}), error));
    const PickSurfaceFixture surface(mesh);
    auto entry = paint_entry(mesh, {1});
    entry.source_sha256 = AI::model_artifact_sha256(source.path());
    GUI::BeautySurfacePaint paint(mesh, entry);
    REQUIRE(paint.paint(paint_view(surface), {{12, 16}, {12, 16}, 4}, 2, surface.pick(), 2));
    const auto draft = paint.geometry();
    GUI::BeautyPaintVersionFiles files(output.path(), carrier.path());
    const auto result = GUI::write_beauty_paint_version(files, source.path(), root, {}, draft, entry);
    CHECK(AI::model_artifact_sha256(source.path()) == entry.source_sha256);
    CHECK(result.matched.face_slots == draft.slots);
    CHECK(result.matched.subface_slots.empty());
    CHECK(std::count(draft.slots.begin(), draft.slots.end(), size_t(1)) > 0);
    CHECK(std::count(draft.slots.begin(), draft.slots.end(), size_t(2)) > 0);
    TriangleMesh reopened;
    ObjInfo color;
    REQUIRE(AI::load_model_artifact(output.path(), reopened, color, error));
    REQUIRE(reopened.its.indices.size() == draft.mesh.indices.size());
    for (size_t i = 0; i < draft.mesh.indices.size(); ++i)
        for (int corner = 0; corner < 3; ++corner)
            CHECK(reopened.its.vertices[reopened.its.indices[i][corner]] == draft.mesh.vertices[draft.mesh.indices[i][corner]]);
    GUI::ResolvedOriginalAppearance original;
    REQUIRE(GUI::resolve_original_appearance_reference(result.appearance, reopened.its, root, original, error));
    CHECK(original.reference.origin_sha256 == entry.source_sha256);
    REQUIRE_FALSE(original.carrier_appearance.vertex_colors.empty());
    CHECK(original.carrier_appearance.vertex_colors.front() == RGBA{1.f, 1.f, 1.f, 1.f});
}

TEST_CASE("Fine paint triangulates shared boundaries without opening the solid", "[SurfaceSelection][BeautySurfacePaint]")
{
    const auto mesh = its_make_cube(100, 100, 30);
    const PickSurfaceFixture surface(mesh);
    std::vector<size_t> slots(mesh.indices.size(), 0);
    GUI::BeautySurfacePaint paint(mesh, paint_entry(mesh, slots));
    const auto view = paint_view(surface);
    REQUIRE(paint.paint(view, {{18, 23}, {82, 77}, 4}, 2, surface.pick(), 3));
    const auto geometry = paint.geometry();
    REQUIRE(geometry.mesh.indices.size() > mesh.indices.size());
    CHECK(geometry.slots.size() == geometry.mesh.indices.size());
    const auto neighbors = its_face_neighbors(geometry.mesh);
    for (const auto& face : neighbors) CHECK(face.minCoeff() >= 0);
}

TEST_CASE("Painted OBJ versions retain inward winding, zero-area faces and slot identities",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    const auto root = boost::filesystem::temp_directory_path();
    ScopedTemporaryFile source(".obj"), output(".obj"), carrier(".obj"), next(".obj"), next_carrier(".obj");
    auto mesh = its_make_cube(30, 30, 30);
    REQUIRE(TriangleMesh(mesh).volume() > 0.f);
    for (auto& face : mesh.indices) std::swap(face[1], face[2]);
    add_triangle(mesh, {0, 0, 50}, {1, 0, 50}, {2, 0, 50});
    add_triangle(mesh, {0, 0, 50}, {0, 0, 50}, {2, 0, 50});
    std::string error;
    const std::vector<RGBA> white(mesh.vertices.size(), RGBA{1.f, 1.f, 1.f, 1.f});
    REQUIRE(AI::write_model_artifact(source.path(), mesh, white, error));
    auto entry = paint_entry(mesh, std::vector<size_t>(mesh.indices.size(), 1));
    entry.source_sha256 = AI::model_artifact_sha256(source.path());
    const GUI::BeautySurfacePaint paint(mesh, entry);
    auto draft = paint.geometry();
    draft.slots.front() = 2;
    GUI::BeautyPaintVersionFiles files(output.path(), carrier.path());
    const auto saved = GUI::write_beauty_paint_version(files, source.path(), root, {}, draft, entry, {}, true);
    REQUIRE(saved.matched.face_slots == draft.slots);

    TriangleMesh readback;
    ObjInfo colors;
    REQUIRE(AI::load_model_artifact(output.path(), readback, colors, error, {}, nullptr, nullptr, true));
    CHECK(readback.volume() < 0.f);
    CHECK(AI::SurfaceSelectionPersistence::geometry_fingerprint(readback.its) == entry.geometry_id);
    REQUIRE(readback.its.indices.size() == mesh.indices.size());
    GUI::ResolvedOriginalAppearance appearance;
    REQUIRE(GUI::resolve_original_appearance_reference(saved.appearance, readback.its, root, appearance, error));
    CHECK(appearance.carrier_mesh.its.indices == readback.its.indices);
    CHECK(appearance.carrier_appearance.vertex_colors.front() == white.front());
    CHECK(AI::model_artifact_sha256(source.path()) == entry.source_sha256);

    draft.mesh = readback.its;
    draft.slots[1] = 3;
    GUI::BeautyPaintVersionFiles next_files(next.path(), next_carrier.path());
    const auto saved_again = GUI::write_beauty_paint_version(next_files, output.path(), root,
        saved.appearance, draft, saved.matched, {}, true);
    CHECK(saved_again.matched.face_slots == draft.slots);
    CHECK(saved_again.matched.geometry_id == saved.matched.geometry_id);
    CHECK(saved_again.appearance.origin_sha256 == entry.source_sha256);
}

TEST_CASE("A canceled fine paint save removes unpublished files", "[SurfaceSelection][BeautySurfacePaint]")
{
    const auto root = boost::filesystem::temp_directory_path();
    ScopedTemporaryFile source(".obj"), output(".obj"), carrier(".obj");
    const auto mesh = its_make_cube(30, 30, 30);
    const PickSurfaceFixture surface(mesh);
    std::string error;
    REQUIRE(AI::write_model_artifact(source.path(), mesh, std::vector<RGBA>(mesh.vertices.size(),
        RGBA{1.f, 1.f, 1.f, 1.f}), error));
    auto entry = paint_entry(mesh, std::vector<size_t>(mesh.indices.size(), 0));
    entry.source_sha256 = AI::model_artifact_sha256(source.path());
    GUI::BeautySurfacePaint paint(mesh, entry);
    REQUIRE(paint.paint(paint_view(surface), {{11, 12}, {19, 13}, 3}, 2, surface.pick(), 3));
    {
        GUI::BeautyPaintVersionFiles files(output.path(), carrier.path());
        CHECK_THROWS(GUI::write_beauty_paint_version(files, source.path(), root, {}, paint.geometry(), entry,
            [&] { return files.owns_model; }));
    }
    CHECK_FALSE(boost::filesystem::exists(output.path()));
    CHECK_FALSE(boost::filesystem::exists(carrier.path()));
    CHECK(AI::model_artifact_sha256(source.path()) == entry.source_sha256);
}

TEST_CASE("Painted sliver faces retain the selector midpoint within float precision",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    const auto root = boost::filesystem::temp_directory_path();
    ScopedTemporaryFile source(".obj"), output(".obj"), carrier(".obj"), rejected(".obj"), rejected_carrier(".obj");
    indexed_triangle_set mesh;
    const float high_middle = std::nextafter(std::nextafter(101.f, 102.f), 102.f);
    add_triangle(mesh, {100, 100, 0}, {101, high_middle, 0}, {102, std::nextafter(102.f, 103.f), 0});
    std::string error;
    REQUIRE(AI::write_model_artifact(source.path(), mesh, std::vector<RGBA>(3, RGBA{1.f, 1.f, 1.f, 1.f}), error));
    auto entry = paint_entry(mesh, {1});
    entry.source_sha256 = AI::model_artifact_sha256(source.path());

    GUI::BeautyPaintGeometry draft;
    draft.mesh.vertices = mesh.vertices;
    const Vec3f midpoint = (mesh.vertices[0] + mesh.vertices[2]) * 0.5f;
    draft.mesh.vertices.push_back(midpoint);
    draft.mesh.indices = {{0, 1, 3}, {3, 1, 2}};
    draft.slots = {1, 2};
    draft.original_face = {0, 0};

    GUI::BeautyPaintVersionFiles files(output.path(), carrier.path());
    const auto version = GUI::write_beauty_paint_version(files, source.path(), root, {}, draft, entry, {}, true);
    CHECK(version.matched.face_slots == draft.slots);
    TriangleMesh readback;
    ObjInfo colors;
    REQUIRE(AI::load_model_artifact(output.path(), readback, colors, error, {}, nullptr, nullptr, true));
    REQUIRE(readback.its.indices.size() == draft.mesh.indices.size());
    CHECK(readback.its.vertices[readback.its.indices[0][2]] == midpoint);
    CHECK(readback.its.vertices[readback.its.indices[1][0]] == midpoint);

    draft.mesh.vertices[3].y() -= 0.001f;
    GUI::BeautyPaintVersionFiles bad_files(rejected.path(), rejected_carrier.path());
    CHECK_THROWS_WITH(GUI::write_beauty_paint_version(bad_files, source.path(), root, {}, draft, entry, {}, true),
        "细分面超出原三角面。");
    CHECK_FALSE(boost::filesystem::exists(rejected.path()));
}

TEST_CASE("Native paint rebuilds mixed midpoint splits on small translated faces",
          "[SurfaceSelection][BeautySurfacePaint]")
{
    const std::array<Vec3f, 8> vertices {{
        {147.046768f, 157.983551f, 20.6528454f}, {147.029022f, 157.782684f, 20.7691669f},
        {146.852615f, 157.46405f, 20.6728935f}, {146.949692f, 157.723801f, 20.6628685f},
        {146.940826f, 157.623367f, 20.7210312f}, {146.993805f, 157.803467f, 20.6869392f},
        {146.99823f, 157.853668f, 20.657856f}, {146.969528f, 157.738525f, 20.6894436f}
    }};
    const TriangleSelector::FacetVertices original {vertices[0], vertices[1], vertices[2]};
    const std::array<Vec3i32, 8> indices {{
        {2, 3, 4}, {0, 5, 6}, {5, 4, 7}, {7, 6, 5}, {3, 6, 7}, {7, 4, 3}, {1, 4, 5}, {5, 0, 1}
    }};
    const std::array<int, 8> slots {1, 6, 1, 6, 6, 1, 1, 6};
    std::vector<TriangleSelector::PaintedFacet> parts;
    for (size_t i = 0; i < indices.size(); ++i)
        parts.push_back({{vertices[indices[i][0]], vertices[indices[i][1]], vertices[indices[i][2]]},
                         EnforcerBlockerType(slots[i])});

    const auto encoded = TriangleSelector::encode_facet_paint(original, parts);
    REQUIRE(encoded);
    indexed_triangle_set mesh;
    add_triangle(mesh, original[0], original[1], original[2]);
    TriangleMesh source(std::move(mesh));
    TriangleSelector selector(source);
    selector.deserialize(*encoded);
    for (const auto& part : parts) {
        const Vec3f center = (part.corners[0] + part.corners[1] + part.corners[2]) / 3.f;
        CHECK(selector.facet_state_at(0, center) == part.state);
    }
    parts.back().corners[0].x() += .01f;
    CHECK_FALSE(TriangleSelector::encode_facet_paint(original, parts));
}
