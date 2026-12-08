#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_message.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/generators/catch_generators.hpp>

#include "libslic3r/Format/ExternalModelFileTypes.hpp"
#include "slic3r/GUI/AI/ModelGeneration/ExternalWorkbenchModel.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionState.hpp"
#include "slic3r/AI/Contracts/IModelArtifactConsumer.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/Semver.hpp"
#include "libslic3r/Model.hpp"
#include <boost/filesystem/fstream.hpp>
#include "slic3r/GUI/GeometryImportDialog.hpp"
#include "libslic3r/AppConfig.hpp"
#include "libslic3r/Zipper.hpp"
#include "test_utils.hpp"

#include <string>
#include <boost/nowide/cstdlib.hpp>

using namespace Slic3r;
using namespace Slic3r::GUI;

TEST_CASE("CAD 3MF routing recognizes project markers without reading geometry", "[GeometryImport]")
{
    const std::string marker = GENERATE(std::string(), std::string("Metadata/model_settings.config"),
        std::string("Metadata/project_settings.config"), std::string("Metadata/Slic3r_PE.config"),
        std::string("Metadata/Slic3r_PE_model.config"));
    CAPTURE(marker);
    ScopedTemporaryFile file(".3mf");
    Zipper archive(file.string());
    // Directory-only classification must not triangulate or parse this placeholder mesh.
    archive.add_entry("3D/3dmodel.model");
    archive << "<model/>";
    if (!marker.empty()) {
        archive.add_entry(marker);
        archive << "{}";
    }
    archive.finalize();
    CHECK(is_geometry_only_3mf(file.string()) == marker.empty());
}

TEST_CASE("Geometry import choices distinguish remembering from suppressing questions", "[GeometryImport]")
{
    const std::string format = GENERATE(std::string("step"), std::string("amf"), std::string("3mf"));
    const bool remember = GENERATE(false, true);
    const bool dont_ask = GENERATE(false, true);
    CAPTURE(format, remember, dont_ask);
    AppConfig config;
    const std::string prefix = "import_names_" + format + "_";
    const std::string show = format == "step" ? "enable_step_mesh_setting" : prefix + "show_dialog";
    config.set_bool(prefix + "keep", false);
    config.set_bool(prefix + "sort", false);
    config.set_bool(prefix + "assembly", false);
    config.set_bool("is_split_compound", false);
    config.set_bool(show, true);
    GeometryImportOptions options;
    options.keep_names = true;
    options.sort_names = true;
    options.load_as_assembly = true;
    options.split_compound = true;
    options.chosen = true;
    options.remember = remember;
    options.dont_ask = dont_ask;
    save_geometry_import_options(config, format, options);
    // Suppression must persist the action even with Remember my choice unchecked.
    const bool persisted = remember || dont_ask;
    CHECK(config.get_bool(prefix + "keep") == persisted);
    CHECK(config.get_bool(prefix + "sort") == persisted);
    // A 3MF keeps its own structure, so it has no presentation choice to remember.
    CHECK(config.get_bool(prefix + "assembly") == (persisted && format != "3mf"));
    // Reading side: a 3MF keeps the structure written in it whatever the stored key says.
    CHECK(geometry_import_options(config, format).load_as_assembly == (format == "3mf" || persisted));
    CHECK(config.get_bool("is_split_compound") == (persisted && format == "step"));
    CHECK(config.get_bool(show) == !dont_ask);
}

TEST_CASE("Sorting disabled by Keep original names keeps its remembered value", "[GeometryImport]")
{
    const std::string format = GENERATE(std::string("step"), std::string("amf"), std::string("3mf"));
    CAPTURE(format);
    AppConfig config;
    const std::string prefix = "import_names_" + format + "_";
    config.set_bool(prefix + "sort", true);
    GeometryImportOptions options;
    options.keep_names = false;
    options.sort_names = false;
    options.chosen = true;
    options.remember = true;
    save_geometry_import_options(config, format, options);
    CHECK_FALSE(config.get_bool(prefix + "keep"));
    CHECK(config.get_bool(prefix + "sort"));
}

TEST_CASE("Name cleanup remembers the complete replacement string", "[GeometryImport]")
{
    const bool remember = GENERATE(false, true);
    const bool dont_ask = GENERATE(false, true);
    AppConfig config;
    config.set("import_names_cleanup_replacement", "_");
    config.set_bool("import_names_cleanup_remove", true);
    config.set_bool("import_names_cleanup_show_dialog", true);
    GeometryImportNamePolicy policy;
    policy.used = true;
    policy.remove = false;
    policy.replacement = "_slash_";
    policy.remember = remember;
    policy.dont_ask = dont_ask;
    save_geometry_import_name_policy(config, policy);
    const bool persisted = remember || dont_ask;
    CHECK(config.get("import_names_cleanup_replacement") == (persisted ? "_slash_" : "_"));
    CHECK(config.get_bool("import_names_cleanup_remove") == !persisted);
    CHECK(config.get_bool("import_names_cleanup_show_dialog") == !dont_ask);
}

TEST_CASE("Geometry import treats STEP and STP extensions as the same format", "[GeometryImport]")
{
    CHECK(geometry_import_format("model.STEP") == "step");
    CHECK(geometry_import_format("model.sTp") == "step");
    CHECK(geometry_import_format("model.AMF") == "amf");
    CHECK(geometry_import_format("model.3MF") == "3mf");
    CHECK(geometry_import_format("model.stl").empty());
}

TEST_CASE("AMF loads separate objects unless an assembly mode was chosen", "[GeometryImport]")
{
    AppConfig config;
    // Files from other slicers hold a whole plate in one group, so the default keeps them apart.
    CHECK(geometry_import_options(config, "amf").separate_objects);
    CHECK_FALSE(geometry_import_options(config, "amf").single_object());
    CHECK_FALSE(geometry_import_options(config, "step").separate_objects);
    CHECK_FALSE(geometry_import_options(config, "3mf").separate_objects);

    const bool separate = GENERATE(false, true);
    const bool assembly = GENERATE(false, true);
    CAPTURE(separate, assembly);
    config.set_bool("import_names_amf_assembly", !assembly);
    GeometryImportOptions options;
    options.separate_objects = separate;
    options.load_as_assembly = assembly;
    options.chosen = true;
    options.remember = true;
    save_geometry_import_options(config, "amf", options);
    const GeometryImportOptions restored = geometry_import_options(config, "amf");
    CHECK(restored.separate_objects == separate);
    CHECK(restored.load_as_assembly == assembly);
    CHECK(restored.single_object() == (!separate && !assembly));
    // The STEP dialog has no separate mode and keeps its own key.
    CHECK_FALSE(config.has("import_names_step_separate"));
}

TEST_CASE("Workbench accepts each native model suffix and reserves compound G-code", "[GeometryImport][ExternalModelImport]")
{
    for (const auto suffix : external_model_extensions)
        CHECK(is_external_model_file(std::string("example") + std::string(suffix)));
    CHECK(is_external_model_file("DEMO.GLTF"));
    CHECK_FALSE(is_external_model_file("example.gcode.3MF"));
    CHECK(is_gcode_3mf("example.gcode.3MF"));
    CHECK_FALSE(is_external_model_file("example.obj.txt"));
}

TEST_CASE("Workbench archives readable STL risk geometry without repairing the original", "[GeometryImport][ExternalModelImport]")
{
    ScopedTemporaryDir folder;
    const auto source = folder.path() / "open.stl";
    const auto preview = folder.path() / "preview.glb";
    {
        boost::filesystem::ofstream out(source);
        out << R"(solid coarse
facet normal 0 0 1
 outer loop
  vertex 0 0 0
  vertex 10 0 0
  vertex 0 10 0
 endloop
endfacet
facet normal 0 0 1
 outer loop
  vertex 0 0 0
  vertex 10 0 0
  vertex 0 10 0
 endloop
endfacet
endsolid coarse
)";
    }
    const auto hash = AI::model_artifact_sha256(source);
    const auto asset = archive_external_workbench_model(source, preview, folder.path(), {});
    REQUIRE(external_workbench_model(asset));
    CHECK_FALSE(external_workbench_has_texture(asset, 0));
    const auto stored = external_workbench_path(folder.path(), asset["source"].get<std::string>());
    CHECK(AI::model_artifact_sha256(stored) == hash);
    CHECK(AI::model_artifact_sha256(source) == hash);
    const auto native = Model::read_from_file(stored.string(), nullptr, nullptr, LoadStrategy::PreserveMesh);
    REQUIRE(native.objects.size() == 1);
    CHECK(native.objects.front()->volumes.front()->mesh().its.indices.size() == 2);
    TriangleMesh mesh;
    ObjInfo appearance;
    std::string error;
    REQUIRE(AI::load_model_artifact(preview, mesh, appearance, error));
    CHECK(mesh.its.indices.size() == 2);
}

TEST_CASE("Workbench enables texture coloring from decoded face materials", "[GeometryImport][ExternalModelImport]")
{
    const bool texture = GENERATE(false, true);
    ScopedTemporaryDir folder;
    const auto source = boost::filesystem::path(TEST_DATA_DIR) /
        (texture ? "model_artifact/textured.glb" : "model_artifact/ushort-vertex-colors.glb");
    const auto preview = folder.path() / "preview.glb";
    const auto asset = archive_external_workbench_model(source, preview, folder.path(), {});
    CHECK(external_workbench_has_texture(asset, 0) == texture);
    CHECK(AI::model_artifact_sha256(source) == asset.at("sha256").get<std::string>());
}

TEST_CASE("Workbench discards a canceled or unreadable archive", "[GeometryImport][ExternalModelImport]")
{
    const bool canceled = GENERATE(false, true);
    ScopedTemporaryDir folder;
    const auto valid = boost::filesystem::path(TEST_DATA_DIR) / "model_artifact/baseline.glb";
    const auto broken = folder.path() / "broken.glb";
    boost::filesystem::ofstream(broken) << "bad geometry";
    const auto preview = folder.path() / "preview.glb";
    REQUIRE_THROWS(archive_external_workbench_model(canceled ? valid : broken,
        preview, folder.path(), [canceled] { return canceled; }));
    CHECK_FALSE(boost::filesystem::exists(preview));
    CHECK_FALSE(boost::filesystem::exists(external_workbench_archive(preview)));
}

TEST_CASE("Workbench archives a glTF buffer referenced from an enclosing folder", "[GeometryImport][ExternalModelImport]")
{
    namespace fs = boost::filesystem;
    ScopedTemporaryDir folder;
    const auto source = folder.path() / "models" / "part.gltf";
    fs::create_directories(source.parent_path());
    {
        fs::ofstream buffer(folder.path() / "shared vertices.bin", std::ios::binary);
        const float vertices[] = {0, 0, 0, 0.02f, 0, 0, 0, 0.02f, 0};
        buffer.write(reinterpret_cast<const char*>(vertices), sizeof(vertices));
        REQUIRE(buffer.good());
    }
    fs::ofstream(source) << R"({
        "asset":{"version":"2.0"},
        "buffers":[{"byteLength":36,"uri":"../shared%20vertices.bin"}],
        "bufferViews":[{"buffer":0,"byteLength":36,"target":34962}],
        "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3",
            "min":[0,0,0],"max":[0.02,0.02,0]}],
        "meshes":[{"primitives":[{"attributes":{"POSITION":0}}]}],
        "nodes":[{"mesh":0}],"scenes":[{"nodes":[0]}],"scene":0
    })";
    const auto asset = archive_external_workbench_model(source, folder.path() / "preview.glb", folder.path(), {});
    const auto archived = external_workbench_path(folder.path(), asset["source"].get<std::string>());
    CHECK(AI::model_artifact_sha256(source) == AI::model_artifact_sha256(archived));
    CHECK(fs::is_regular_file(archived.parent_path().parent_path() / "shared vertices.bin"));
    const auto model = Model::read_from_file(archived.string(), nullptr, nullptr, LoadStrategy::PreserveMesh);
    REQUIRE(model.objects.size() == 1);
    CHECK(model.objects.front()->volumes.front()->mesh().its.indices.size() == 1);
}

TEST_CASE("Workbench retains OBJ vertex colors without enabling texture coloring", "[GeometryImport][ExternalModelImport]")
{
    ScopedTemporaryDir folder;
    const auto source = folder.path() / "vertex-colors.obj";
    boost::filesystem::ofstream(source) << "v 0 0 0 1 0 0\nv 10 0 0 0 1 0\nv 0 10 0 0 0 1\nf 1 2 3\n";
    const auto preview = folder.path() / "preview.glb";
    const auto asset = archive_external_workbench_model(source, preview, folder.path(), {});
    CHECK_FALSE(external_workbench_has_texture(asset, 0));
    TriangleMesh mesh;
    ObjInfo appearance;
    std::string error;
    REQUIRE(AI::load_model_artifact(preview, mesh, appearance, error));
    REQUIRE(appearance.vertex_colors.size() == 3);
    CHECK_THAT(appearance.vertex_colors[0][0], Catch::Matchers::WithinAbs(1.0, 0.001));
    CHECK_THAT(appearance.vertex_colors[0][1], Catch::Matchers::WithinAbs(0.0, 0.001));
}

TEST_CASE("Workbench 3MF previews distinguish marked projects from external archives with print settings", "[GeometryImport][ExternalModelImport]")
{
    const bool desktop_project = GENERATE(true, false);
    ScopedSlic3rTemporaryDir folder;
    Model source;
    auto* first = source.add_object();
    first->name = "First";
    auto* initial = first->add_volume(make_cube(10., 10., 10.));
    first->add_instance()->set_offset(Vec3d(12., 24., 0.));
    auto* second = source.add_object();
    second->name = "Second";
    second->add_volume(make_cube(12., 12., 12.));
    second->add_instance()->set_offset(Vec3d(110., 24., 0.));
    second->add_instance()->set_offset(Vec3d(138., 24., 0.));
    source.set_backup_path((folder.path() / "source_backup").string());
    TriangleSelector selector(initial->mesh());
    selector.set_facet(0, EnforcerBlockerType::Extruder2);
    REQUIRE(selector.set_facet_midpoint_subfaces(1, EnforcerBlockerType::Extruder1,
        {{1, 0, EnforcerBlockerType::Extruder2}}));
    initial->mmu_segmentation_facets.set(selector);

    DynamicPrintConfig project;
    project.set_deserialize_strict("layer_height", "0.24");
    const std::vector<std::string> project_palette{"#EEEEEE", "#FF8800", "#FF8800"};
    project.set_key_value("filament_colour", new ConfigOptionStrings(project_palette));
    PlateData plate_a, plate_b;
    plate_a.plate_index = 0;
    plate_b.plate_index = 1;
    plate_a.objects_and_instances.emplace_back(0, 0);
    plate_b.objects_and_instances.emplace_back(1, 0);
    plate_b.objects_and_instances.emplace_back(1, 1);
    const auto path = folder.path() / "project.3mf";
    const auto file = path.string();
    StoreParams store;
    store.path = file.c_str();
    store.model = &source;
    store.config = &project;
    store.plate_data_list = {&plate_a, &plate_b};
    store.strategy = SaveStrategy::Zip64 | SaveStrategy::Silence;
    if (desktop_project) store.strategy = store.strategy | SaveStrategy::DesktopProject;
    REQUIRE(store_bbs_3mf(store));

    auto asset = archive_external_workbench_model(path, folder.path() / "preview.glb", folder.path(), {});
    CHECK(asset["project"].get<bool>() == desktop_project);
    CHECK(external_workbench_is_3mf(asset));
    REQUIRE(asset["plates"].size() == 2);
    CHECK(asset["plates"][0]["members"] == nlohmann::json::array({nlohmann::json::array({0, 0})}));
    CHECK(asset["plates"][1]["members"] == nlohmann::json::array({{1, 0}, {1, 1}}));
    CHECK_FALSE(external_workbench_has_texture(asset, 0));
    CHECK(external_workbench_plate(asset, folder.path(),
        external_workbench_path(folder.path(), asset["plates"][1]["preview"].get<std::string>())) == 1);

    const auto original = external_workbench_path(folder.path(), asset["source"].get<std::string>());
    CHECK(AI::model_artifact_sha256(path) == AI::model_artifact_sha256(original));
    PlateDataPtrs plates;
    ScopeGuard release([&] { release_PlateData_list(plates); });
    DynamicPrintConfig settings;
    ConfigSubstitutionContext substitutions{ForwardCompatibilitySubstitutionRule::EnableSilent};
    En3mfType type = En3mfType::From_BBS;
    const auto policy = desktop_project ? LoadStrategy::LoadConfig | LoadStrategy::DesktopProject : LoadStrategy::External3mfGeometry;
    auto loaded = Model::read_from_archive(original.string(), &settings, &substitutions, type,
        LoadStrategy::LoadModel | LoadStrategy::AddDefaultInstances | policy, &plates);
    REQUIRE(loaded.objects.size() == 2);
    REQUIRE(plates.size() == 2);
    const auto first_paint = loaded.objects[0]->volumes[0]->mmu_segmentation_facets.get_data();
    TriangleMesh first_plate, second_plate;
    ObjInfo colors;
    std::string error;
    REQUIRE(AI::load_model_artifact(folder.path() / "preview.glb", first_plate, colors, error));
    CHECK(first_plate.its.indices.size() > loaded.objects[0]->volumes[0]->mesh().its.indices.size());
    const auto second_preview = external_workbench_path(folder.path(), asset["plates"][1]["preview"].get<std::string>());
    REQUIRE(AI::load_model_artifact(second_preview, second_plate, colors, error));
    const auto& original_face = second_plate.its.indices.front();
    const Vec3f a = second_plate.its.vertices[original_face[0]];
    const Vec3f b = second_plate.its.vertices[original_face[1]];
    const Vec3f c = second_plate.its.vertices[original_face[2]];
    const Vec3f mid = (b + c) / 2.0f;
    const Vec3f first_center = (a + b + mid) / 3.0f;
    const Vec3f second_center = (mid + c + a) / 3.0f;
    second_plate.its.indices.erase(second_plate.its.indices.begin());
    auto tint = std::vector<RGBA>(second_plate.its.vertices.size(), RGBA{238.f / 255.f, 238.f / 255.f, 238.f / 255.f, 1.f});
    for (const auto& [corners, color] : std::vector<std::pair<std::array<Vec3f, 3>, RGBA>>{
            {{a, b, mid}, tint.front()}, {{mid, c, a}, {1.f, 136.f / 255.f, 0.f, 1.f}}}) {
        const int first_vertex = int(second_plate.its.vertices.size());
        second_plate.its.vertices.insert(second_plate.its.vertices.end(), corners.begin(), corners.end());
        tint.insert(tint.end(), 3, color);
        second_plate.its.indices.emplace_back(first_vertex, first_vertex + 1, first_vertex + 2);
    }
    const auto edit_path = folder.path() / "beauty.obj";
    REQUIRE(AI::write_model_artifact(edit_path, second_plate.its, tint, error));
    auto& edit = asset["plates"][1];
    edit["edited"] = edit_path.filename().string();
    edit["edit_job"] = "beauty";
    edit["edited_sha256"] = AI::model_artifact_sha256(edit_path);
    // The brush used the third slot, which has the same RGB as the second.
    AI::ModelMatchedColors binding;
    binding.source_sha256 = edit["edited_sha256"].get<std::string>();
    binding.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(second_plate.its);
    for (size_t i = 0; i < project_palette.size(); ++i)
        binding.palette.push_back({i, project_palette[i], "PLA", true});
    binding.face_slots.assign(second_plate.its.indices.size(), 0);
    binding.face_slots.back() = 2;
    REQUIRE(binding.valid());
    boost::filesystem::create_directory(folder.path() / "downloads");
    boost::filesystem::ofstream metadata(folder.path() / "downloads/orcaslicer-ai-beauty.json");
    metadata << nlohmann::json{{"applied_printer_filament_match", AI::encode_model_matched_colors(binding)}}.dump();
    metadata.close();
    REQUIRE(metadata.good());
    const auto* target = loaded.objects[1]->volumes[0];
    const auto target_mesh = target->mesh().its;
    apply_external_workbench_edits(loaded, asset, folder.path(), project_palette, {});
    if (desktop_project) CHECK(loaded.objects[0]->volumes[0]->mmu_segmentation_facets.get_data() == first_paint);
    CHECK(target->mesh().its.indices == target_mesh.indices);
    CHECK(target->mesh().its.vertices == target_mesh.vertices);
    TriangleSelector refined(target->mesh());
    refined.deserialize(target->mmu_segmentation_facets.get_data());
    const Transform3d to_native = (loaded.objects[1]->instances[0]->get_matrix() * target->get_matrix()).inverse();
    CHECK(refined.facet_state_at(0, (to_native * first_center.cast<double>()).cast<float>()) == EnforcerBlockerType::Extruder1);
    CHECK(refined.facet_state_at(0, (to_native * second_center.cast<double>()).cast<float>()) == EnforcerBlockerType::Extruder3);
    auto* volume = loaded.objects.front()->volumes.front();
    TriangleSelector painted(volume->mesh());
    painted.deserialize(volume->mmu_segmentation_facets.get_data());
    EnforcerBlockerType color = EnforcerBlockerType::NONE;
    REQUIRE(painted.facet_state(0, color));
    CHECK(color == EnforcerBlockerType::Extruder2);
    if (desktop_project) {
        CHECK_THAT(settings.opt_float("layer_height"), Catch::Matchers::WithinAbs(0.24, 0.00001));
    } else {
        CHECK_FALSE(settings.has("layer_height"));
        CHECK_FALSE(settings.has("printer_settings_id"));
    }
}

TEST_CASE("Workbench preserves extensively alternating native paint in a compact preview", "[GeometryImport][ExternalModelImport]")
{
    ScopedSlic3rTemporaryDir folder;
    // Alternating slots on a shared mesh used to emit one GLB primitive per
    // triangle, exceeding the 32 MiB descriptor limit at this face count.
    constexpr int width = 320, height = 320;
    indexed_triangle_set mesh;
    for (int y = 0; y <= height; ++y)
        for (int x = 0; x <= width; ++x)
            mesh.vertices.emplace_back(x * .125f, y * .125f, 0.f);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const int a = y * (width + 1) + x;
            const int b = a + 1, c = a + width + 1, d = c + 1;
            mesh.indices.emplace_back(a, b, d);
            mesh.indices.emplace_back(a, d, c);
        }
    Model source;
    source.set_backup_path((folder.path() / "backup").string());
    auto* object = source.add_object();
    auto* volume = object->add_volume(TriangleMesh(std::move(mesh)));
    object->add_instance();
    TriangleSelector selector(volume->mesh());
    const size_t face_count = volume->mesh().its.indices.size();
    for (size_t face = 0; face < face_count; ++face)
        selector.set_facet(int(face), EnforcerBlockerType(1 + face % 3));
    volume->mmu_segmentation_facets.set(selector);

    DynamicPrintConfig config;
    config.set_key_value("filament_colour", new ConfigOptionStrings({"#00FF00", "#FF0000", "#FF0000"}));
    PlateData plate;
    plate.plate_index = 0;
    plate.objects_and_instances.emplace_back(0, 0);
    const auto source_path = folder.path() / "alternating.3mf";
    const auto source_name = source_path.string();
    StoreParams store;
    store.path = source_name.c_str();
    store.model = &source;
    store.config = &config;
    store.plate_data_list = {&plate};
    store.strategy = SaveStrategy::Zip64 | SaveStrategy::Silence;
    REQUIRE(store_bbs_3mf(store));

    const auto hash = AI::model_artifact_sha256(source_path);
    const auto preview_path = folder.path() / "preview.glb";
    const auto asset = archive_external_workbench_model(source_path, preview_path, folder.path(), {});
    CHECK_FALSE(asset["project"].get<bool>());
    CHECK_FALSE(external_workbench_has_texture(asset, 0));
    CHECK(AI::model_artifact_sha256(source_path) == hash);
    CHECK(AI::model_artifact_sha256(external_workbench_path(folder.path(), asset["source"].get<std::string>())) == hash);

    TriangleMesh preview;
    ObjInfo colors;
    std::string error;
    REQUIRE(AI::load_model_artifact(preview_path, preview, colors, error));
    REQUIRE(preview.its.indices.size() == face_count);
    REQUIRE(colors.vertex_colors.size() == preview.its.vertices.size());
    const auto& runs = asset["plates"][0]["native_slot_runs"];
    REQUIRE(runs.size() == face_count);
    const std::array<RGBA, 3> expected_colors{RGBA{0.f, 1.f, 0.f, 1.f}, RGBA{1.f, 0.f, 0.f, 1.f}, RGBA{1.f, 0.f, 0.f, 1.f}};
    bool slots_preserved = true;
    bool colors_preserved = true;
    for (size_t face = 0; face < face_count; ++face) {
        slots_preserved &= runs[face] == nlohmann::json::array({1, int(1 + face % 3)});
        for (const int index : preview.its.indices[face]) {
            const auto& expected = expected_colors[face % 3];
            const auto& actual = colors.vertex_colors[index];
            for (size_t component = 0; component < expected.size(); ++component)
                colors_preserved &= std::abs(actual[component] - expected[component]) < .001f;
        }
    }
    CHECK(slots_preserved);
    CHECK(colors_preserved);
}

TEST_CASE("A real external project can be archived and decoded for workbench presentation", "[GeometryImport][.ExternalModelImportQA]")
{
    const auto* filename = boost::nowide::getenv("ORCASLICER_EXTERNAL_MODEL_FIXTURE");
    REQUIRE(filename);
    const boost::filesystem::path source(filename);
    ScopedSlic3rTemporaryDir folder;
    const auto hash = AI::model_artifact_sha256(source);
    REQUIRE_FALSE(hash.empty());
    const auto asset = archive_external_workbench_model(source, folder.path() / "preview.glb", folder.path(), {});
    REQUIRE(external_workbench_model(asset));
    CHECK(AI::model_artifact_sha256(source) == hash);
    CHECK(AI::model_artifact_sha256(external_workbench_path(folder.path(), asset["source"].get<std::string>())) == hash);
    for (const auto& plate : asset["plates"]) {
        TriangleMesh model;
        ObjInfo colors;
        std::string error;
        const auto path = external_workbench_path(folder.path(), plate["preview"].get<std::string>());
        REQUIRE(AI::load_model_artifact(path, model, colors, error));
        INFO("Preview faces: " << model.its.indices.size());
        CHECK_FALSE(model.empty());
        CHECK(AI::model_artifact_sha256(path) == plate["sha256"].get<std::string>());
        if (plate.contains("native_slot_runs")) {
            size_t faces = 0;
            for (const auto& run : plate["native_slot_runs"])
                faces += run[0].get<size_t>();
            CHECK(faces == model.its.indices.size());
        }
    }
}
