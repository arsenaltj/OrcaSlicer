#include "ExternalWorkbenchModel.hpp"

#include "ModelGenerationPresentation.hpp"
#include "slic3r/GUI/AI/Model/BeautyMetadata.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/AI/Model/ModelFilePath.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionState.hpp"
#include "slic3r/GUI/AI/Orca/OrcaModelPreparation.hpp"
#include "slic3r/AI/Contracts/IModelArtifactConsumer.hpp"
#include "libslic3r/Format/ExternalModelFileTypes.hpp"
#include "libslic3r/Format/ResourcePathUtils.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "libslic3r/Model.hpp"
#include "libslic3r/MeshResourceBudget.hpp"
#include "libslic3r/Utils.hpp"
#include "libslic3r/AABBTreeIndirect.hpp"
#include "libslic3r/TexturePainting.hpp"

#include <boost/filesystem/fstream.hpp>
#include <cmath>
#include <limits>
#include <optional>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace Slic3r::GUI {
namespace fs = boost::filesystem;
using Json = nlohmann::json;

namespace {

constexpr size_t max_faces = 4'000'000;
constexpr size_t max_vertices = 8'000'000;

void check_canceled(const std::function<bool()>& canceled)
{
    if (canceled && canceled()) throw std::runtime_error("Model import canceled.");
}

fs::path utf8_path(const std::string& path)
{
#ifdef _WIN32
    return fs::path(boost::nowide::widen(path));
#else
    return fs::path(path);
#endif
}

std::string relative_name(const fs::path& path, const fs::path& root)
{
#ifdef _WIN32
    return boost::nowide::narrow(path.lexically_relative(root).generic_wstring());
#else
    return path.lexically_relative(root).generic_string();
#endif
}

using PlateMembers = std::vector<std::pair<int, int>>;

struct NativePlate {
    int index = 0;
    PlateMembers members;
};
struct NativeSource {
    Model model;
    std::vector<NativePlate> plates;
    std::vector<std::string> colors;
    std::vector<std::string> materials;
    bool project = false;
};

NativeSource read_source(const fs::path& path, Desktop3mfIdentity identity, const std::function<bool()>& canceled)
{
    NativeSource result;
    const auto name = AI::model_io_string(path);
    const auto strategy = LoadStrategy::LoadModel | LoadStrategy::AddDefaultInstances |
        LoadStrategy::KeepOriginalNames | LoadStrategy::PreserveMesh;
    if (boost::iends_with(name, ".3mf")) {
        PlateDataPtrs plates;
        ScopeGuard release([&] { release_PlateData_list(plates); });
        DynamicPrintConfig config;
        result.project = identity == Desktop3mfIdentity::Supported;
        ConfigSubstitutionContext substitutions(result.project ? ForwardCompatibilitySubstitutionRule::EnableSilent :
            ForwardCompatibilitySubstitutionRule::Disable);
        En3mfType type = En3mfType::From_BBS;
        const auto policy = result.project ? LoadStrategy::LoadConfig | LoadStrategy::DesktopProject : LoadStrategy::External3mfGeometry;
        result.model = Model::read_from_archive(name, &config, &substitutions, type, strategy | policy, &plates, nullptr, nullptr,
            [&](int, int, int, bool& stop) { stop = canceled && canceled(); });
        if (const auto* colors = config.option<ConfigOptionStrings>("filament_colour"))
            result.colors = colors->values;
        if (const auto* materials = config.option<ConfigOptionStrings>("filament_type"))
            result.materials = materials->values;
        for (const auto* plate : plates)
            if (plate && !plate->objects_and_instances.empty())
                result.plates.push_back({plate->plate_index, plate->objects_and_instances});
    } else if (boost::iends_with(name, ".stp") || boost::iends_with(name, ".step")) {
        result.model = Model::read_from_step(name, strategy,
            [&](int, int, int, bool& stop) { stop = canceled && canceled(); }, nullptr, nullptr,
            0.003, 0.5, true);
    } else {
        bool inches = false;
        result.model = Model::read_from_file(name, nullptr, nullptr, strategy,
            nullptr, nullptr, &inches, nullptr, nullptr,
            [&](int, int, bool& stop, std::string&, std::string&) { stop = canceled && canceled(); });
        if (inches)
            for (auto* object : result.model.objects) object->scale(Vec3d::Constant(25.4));
    }
    check_canceled(canceled);
    if (result.plates.empty()) {
        PlateMembers members;
        for (size_t object = 0; object < result.model.objects.size(); ++object)
            for (size_t instance = 0; instance < result.model.objects[object]->instances.size(); ++instance)
                members.emplace_back(int(object), int(instance));
        result.plates.push_back({0, std::move(members)});
    }
    return result;
}

bool valid_members(const Model& model, const PlateMembers& members)
{
    return !members.empty() && std::all_of(members.begin(), members.end(), [&](const auto& item) {
        const auto [object, instance] = item;
        return object >= 0 && size_t(object) < model.objects.size() &&
            instance >= 0 && size_t(instance) < model.objects[object]->instances.size();
    });
}

RGBA parse_color(const std::string& color)
{
    RGBA rgba{0.72f, 0.74f, 0.78f, 1.f};
    if (color.size() != 7 || color.front() != '#') return rgba;
    for (size_t component = 0; component < 3; ++component) {
        const auto offset = 1 + component * 2;
        const auto value = color.substr(offset, 2);
        if (value.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
            return {0.72f, 0.74f, 0.78f, 1.f};
        rgba[component] = float(std::stoi(value, nullptr, 16)) / 255.f;
    }
    return rgba;
}

int face_slot(const ModelVolume& volume, size_t face)
{
    const auto bits = volume.mmu_segmentation_facets.get_triangle_as_string(int(face));
    // Whole-face states occupy one nibble, or two following the extended code.
    // Subdivided native paint remains in the native source.
    if (bits.size() == 1 || bits.size() == 2) {
        const auto digit = [](char c) { return c <= '9' ? c - '0' : c - 'A' + 10; };
        const int code = digit(bits.back());
        if ((code & 3) == 0) {
            const int slot = bits.size() == 1 ? (code >> 2) : digit(bits.front()) + 3;
            if (slot > 0) return slot;
        }
    }
    return std::max(1, volume.extruder_id());
}

struct FaceRange {
    size_t object, instance, volume, first, count;
    Transform3d placement;
};

struct PlatePreview {
    indexed_triangle_set mesh;
    std::vector<FaceRange> ranges;
    std::vector<int> slots;
    std::vector<int> native_faces;
};

PlatePreview preview_plate(const Model& model, const PlateMembers& members, bool carry_slots,
    bool expand_native_paint, const std::function<bool()>& canceled)
{
    if (!valid_members(model, members)) throw std::runtime_error("Invalid model plate membership.");
    PlatePreview preview;
    auto& mesh = preview.mesh;
    for (const auto& [object_id, instance_id] : members) {
        const auto& object = *model.objects[object_id];
        const auto& instance = *object.instances[instance_id];
        for (size_t volume_id = 0; volume_id < object.volumes.size(); ++volume_id) {
            check_canceled(canceled);
            const auto& volume = *object.volumes[volume_id];
            if (!volume.is_model_part()) continue;
            const auto& source = volume.mesh().its;
            if (source.indices.empty()) continue;
            indexed_triangle_set painted;
            std::vector<int> roots;
            std::vector<EnforcerBlockerType> states;
            const auto& paint = volume.mmu_segmentation_facets.get_data();
            if (expand_native_paint && !paint.triangles_to_split.empty()) {
                TriangleSelector selector(volume.mesh());
                selector.deserialize(paint);
                painted = selector.get_facets_strict(std::nullopt, &roots, &states);
            }
            const auto& part = roots.empty() ? source : painted;
            if (part.indices.size() > max_faces - mesh.indices.size() ||
                part.vertices.size() > max_vertices - mesh.vertices.size())
                throw std::runtime_error("The model exceeds the workbench geometry budget.");
            const int offset = int(mesh.vertices.size());
            const Transform3d placement = instance.get_matrix() * volume.get_matrix();
            const bool mirrored = placement.linear().determinant() < 0.0;
            for (size_t vertex = 0; vertex < part.vertices.size(); ++vertex) {
                if ((vertex & 4095) == 0) check_canceled(canceled);
                mesh.vertices.push_back((placement * part.vertices[vertex].cast<double>()).cast<float>());
            }
            preview.ranges.push_back({size_t(object_id), size_t(instance_id), volume_id, mesh.indices.size(),
                part.indices.size(), placement});
            for (size_t face_id = 0; face_id < part.indices.size(); ++face_id) {
                if ((face_id & 4095) == 0) check_canceled(canceled);
                Vec3i32 face = part.indices[face_id];
                if (mirrored) std::swap(face[1], face[2]);
                mesh.indices.push_back(face + Vec3i32::Constant(offset));
                const int native_face = roots.empty() ? int(face_id) : roots[face_id];
                if (carry_slots) {
                    const int slot = roots.empty() ? face_slot(volume, face_id) :
                        states[face_id] != EnforcerBlockerType::NONE ? int(states[face_id]) : std::max(1, volume.extruder_id());
                    preview.slots.push_back(slot);
                }
                if (expand_native_paint) preview.native_faces.push_back(native_face);
            }
        }
    }
    if (mesh.indices.empty()) throw std::runtime_error("The file does not contain printable geometry.");
    return preview;
}

bool same_ordered_faces(const indexed_triangle_set& lhs, const indexed_triangle_set& rhs,
    const std::function<bool()>& canceled)
{
    if (lhs.indices.size() != rhs.indices.size()) return false;
    for (size_t face = 0; face < lhs.indices.size(); ++face) {
        if ((face & 4095) == 0) check_canceled(canceled);
        for (int corner = 0; corner < 3; ++corner)
            if (!lhs.vertices[lhs.indices[face][corner]].isApprox(rhs.vertices[rhs.indices[face][corner]], 0.00001f)) {
                const Vec3f diff = lhs.vertices[lhs.indices[face][corner]] - rhs.vertices[rhs.indices[face][corner]];
                if (diff.cwiseAbs().maxCoeff() > 0.00001f) return false;
            }
    }
    return true;
}

// Saved faces are ordered by their source triangle. Only record triangles
// that emitted more than one face so untouched regions need no metadata.
std::vector<uint32_t> expand_paint_face_map(const Json& map, size_t edited_faces,
    const std::function<bool()>& canceled = {})
{
    const size_t source_faces = map.at("source_faces").get<size_t>();
    const auto& additional = map.at("extra_triangles");
    if (source_faces == 0 || source_faces > edited_faces || edited_faces > max_faces ||
        !additional.is_array() || additional.size() > source_faces)
        throw std::runtime_error("Invalid saved workbench paint face map.");
    std::vector<uint32_t> faces;
    faces.reserve(edited_faces);
    size_t source_face = 0;
    for (const auto& entry : additional) {
        check_canceled(canceled);
        const auto [face, extra] = entry.get<std::pair<size_t, size_t>>();
        if (face < source_face || face >= source_faces || extra == 0 ||
            face - source_face + 1 > edited_faces - faces.size() ||
            extra > edited_faces - faces.size() - (face - source_face + 1))
            throw std::runtime_error("Invalid saved workbench paint face map.");
        for (; source_face <= face; ++source_face) faces.push_back(uint32_t(source_face));
        faces.insert(faces.end(), extra, uint32_t(face));
    }
    if (source_faces - source_face != edited_faces - faces.size())
        throw std::runtime_error("The saved workbench paint face map does not match its model.");
    for (; source_face < source_faces; ++source_face) {
        if ((source_face & 4095) == 0) check_canceled(canceled);
        faces.push_back(uint32_t(source_face));
    }
    return faces;
}

void add_dependency(std::vector<fs::path>& dependencies, const std::string& name)
{
    if (name.empty() || name.find(':') != std::string::npos || name.find('\0') != std::string::npos)
        return;
    const auto relative = utf8_path(name).lexically_normal();
    if (!relative.has_root_path()) dependencies.push_back(relative);
}

fs::path archive_source_files(const fs::path& source, const fs::path& directory)
{
    std::vector<fs::path> dependencies;
    const auto name = AI::model_io_string(source);
    if (boost::iends_with(name, ".gltf")) {
        fs::ifstream input(AI::model_io_path(source), std::ios::binary);
        const auto document = Json::parse(input);
        for (const char* table : {"buffers", "images"})
            for (const auto& item : document.value(table, Json::array()))
                add_dependency(dependencies, resource_path::percent_decode_copy(item.value("uri", std::string())));
    } else if (boost::iends_with(name, ".obj")) {
        fs::ifstream input(AI::model_io_path(source));
        std::string line;
        while (std::getline(input, line)) {
            std::istringstream row(line);
            std::string key, value;
            if (!(row >> key) || key != "mtllib") continue;
            std::getline(row >> std::ws, value);
            const auto end = value.find_last_not_of(" \t\r\n");
            if (end == std::string::npos) continue;
            value.resize(end + 1);
            add_dependency(dependencies, value);
            const auto material = source.parent_path() / utf8_path(value);
            fs::ifstream mtl(AI::model_io_path(material));
            std::string map;
            while (std::getline(mtl, map)) {
                std::istringstream property(map);
                std::string kind, file;
                if (!(property >> kind) || (kind.rfind("map_", 0) != 0 && kind != "bump")) continue;
                std::getline(property >> std::ws, file);
                const auto last = file.find_last_not_of(" \t\r\n");
                if (last != std::string::npos) {
                    file.resize(last + 1);
                    add_dependency(dependencies, file);
                }
            }
        }
    }

    // Preserve the original relative references, including buffers and textures
    // shared from an enclosing folder. All copied files stay inside this asset.
    size_t parent_levels = 0;
    for (const auto& dependency : dependencies) {
        size_t levels = 0;
        for (const auto& part : dependency) {
            if (part != "..") break;
            ++levels;
        }
        parent_levels = std::max(parent_levels, levels);
    }
    auto model_directory = directory;
    for (size_t level = 0; level < parent_levels; ++level)
        model_directory /= "source";
    fs::create_directories(AI::model_io_path(model_directory));
    const auto archived = model_directory / source.filename();
    fs::copy_file(AI::model_io_path(source), AI::model_io_path(archived));
    for (const auto& dependency : dependencies) {
        const auto from = source.parent_path() / dependency;
        const auto to = (model_directory / dependency).lexically_normal();
        boost::system::error_code error;
        if (!fs::is_regular_file(AI::model_io_path(from), error) || fs::exists(AI::model_io_path(to), error))
            continue;
        fs::create_directories(AI::model_io_path(to.parent_path()));
        fs::copy_file(AI::model_io_path(from), AI::model_io_path(to));
    }
    return archived;
}

TexturedMesh textured_preview(const TexturedMesh& source, const indexed_triangle_set& mesh,
    std::vector<RGBA>& colors)
{
    TexturedMesh result = source;
    // Native decoders have already supplied the shared face order and UVs.
    result.vertices.clear();
    for (const auto& vertex : mesh.vertices) result.vertices.push_back({vertex.x(), vertex.y(), vertex.z()});
    result.indices.clear();
    for (const auto& face : mesh.indices) result.indices.push_back({face[0], face[1], face[2]});
    if (source.precomputed_vertex_colors.size() == mesh.vertices.size())
        colors = source.precomputed_vertex_colors;
    if (source.precomputed_face_colors.size() == mesh.indices.size() && colors.empty()) {
        result.material_ids.clear();
        result.material_colors.clear();
        result.material_texture_map.clear();
        std::map<std::array<size_t, 3>, int> materials;
        for (const auto& rgb : source.precomputed_face_colors) {
            const auto entry = materials.emplace(rgb, int(materials.size()));
            if (entry.second)
                result.material_colors.push_back({float(rgb[0]) / 255.f, float(rgb[1]) / 255.f,
                    float(rgb[2]) / 255.f, 1.f});
            result.material_ids.push_back(entry.first->second);
        }
    }
    return result;
}

void write_preview(const NativeSource& source, const PlatePreview& preview, const fs::path& path,
    const std::string& default_color, const std::function<bool()>& canceled)
{
    std::string error;
    std::vector<RGBA> colors;
    if (source.model.texture_mesh && preview.ranges.size() == 1) {
        auto texture = textured_preview(*source.model.texture_mesh, preview.mesh, colors);
        if (!AI::write_textured_model_artifact(path, std::move(texture), std::move(colors), error, true))
            throw std::runtime_error(error);
        return;
    }
    if (!preview.slots.empty() && !source.colors.empty()) {
        if (!MeshResourceBudget::editable(preview.mesh.vertices.size(), preview.mesh.indices.size()))
            throw std::runtime_error("The model exceeds the workbench geometry budget.");
        auto texture = textured_preview(TexturedMesh{}, preview.mesh, colors);
        std::vector<RGBA> palette;
        for (const auto& color : source.colors) palette.push_back(parse_color(color));
        colors.assign(texture.vertices.size(), RGBA{1.f, 1.f, 1.f, 1.f});
        std::vector<int> primary_slots(texture.vertices.size(), -1);
        std::unordered_map<uint64_t, int> seam_vertices;
        // A native painted model can alternate slots on every face. Encode
        // those colors in one primitive, splitting vertices at slot boundaries.
        // Keep face order and store actual slot identities in native_slot_runs.
        for (size_t face = 0; face < texture.indices.size(); ++face) {
            if ((face & 4095) == 0) check_canceled(canceled);
            const int slot = preview.slots[face];
            const RGBA color = slot > 0 && size_t(slot) <= palette.size()
                ? palette[slot - 1] : RGBA{1.f, 1.f, 1.f, 1.f};
            for (int& index : texture.indices[face]) {
                if (index < 0 || size_t(index) >= primary_slots.size())
                    throw std::runtime_error("The model contains an invalid triangle index.");
                auto& primary = primary_slots[index];
                if (primary == -1) {
                    primary = slot;
                    colors[index] = color;
                } else if (primary != slot) {
                    const uint64_t key = (uint64_t(index) << 32) | uint32_t(slot);
                    const auto [entry, inserted] = seam_vertices.try_emplace(key, int(texture.vertices.size()));
                    if (inserted) {
                        if (!MeshResourceBudget::editable(texture.vertices.size() + 1, texture.indices.size()))
                            throw std::runtime_error("The painted model exceeds the workbench geometry budget.");
                        texture.vertices.push_back(texture.vertices[index]);
                        colors.push_back(color);
                    }
                    index = entry->second;
                }
            }
        }
        check_canceled(canceled);
        if (!AI::write_textured_model_artifact(path, std::move(texture), std::move(colors), error, true))
            throw std::runtime_error(error);
        return;
    }
    TexturedMesh texture;
    colors.assign(preview.mesh.vertices.size(), parse_color(default_color));
    texture = textured_preview(texture, preview.mesh, colors);
    if (!AI::write_textured_model_artifact(path, std::move(texture), std::move(colors), error, true))
        throw std::runtime_error(error);
}

bool referenced_texture(const AI::ModelArtifactTextureSurface& surface)
{
    return std::any_of(surface.faces.begin(), surface.faces.end(), [&](const auto& face) {
        return face.image >= 0 && size_t(face.image) < surface.images.size() && !surface.images[face.image].rgba.empty();
    });
}

} // namespace

fs::path external_workbench_archive(const fs::path& preview)
{
    return preview.parent_path() / (preview.stem().string() + ".external");
}

fs::path external_workbench_path(const fs::path& root, const std::string& relative)
{
    const auto path = root / utf8_path(relative);
    if (relative.empty() || !ModelGenerationPresentation::path_is_inside(root, path))
        throw std::runtime_error("Invalid external model archive reference.");
    return path;
}

bool external_workbench_model(const Json& document)
{
    return document.is_object() && document.contains("source") && document["source"].is_string() &&
        document.contains("sha256") && document["sha256"].is_string() &&
        document.contains("plates") && document["plates"].is_array() && !document["plates"].empty() &&
        std::all_of(document["plates"].begin(), document["plates"].end(), [](const auto& plate) {
            return plate.is_object() && plate.contains("members") && plate["members"].is_array() &&
                plate.contains("preview") && plate["preview"].is_string() &&
                plate.contains("sha256") && plate["sha256"].is_string();
        });
}

bool external_workbench_has_texture(const Json& document, size_t plate)
{
    return external_workbench_model(document) && plate < document["plates"].size() &&
        document["plates"][plate].value("has_texture", false);
}

bool external_workbench_is_3mf(const Json& document)
{
    if (!document.is_object()) return false;
    const auto source = document.find("source");
    return source != document.end() && source->is_string() &&
        boost::iends_with(source->get_ref<const std::string&>(), ".3mf");
}

std::vector<External3mfSourceFilament> external_workbench_source_filaments(const Json& document,
    const fs::path& root, const std::function<bool()>& canceled)
{
    std::vector<External3mfSourceFilament> result;
    if (!external_workbench_is_3mf(document) || document.value("project", false)) return result;
    if (const auto entries = document.find("source_filaments"); entries != document.end() && entries->is_array()) {
        for (const auto& entry : *entries)
            if (entry.is_object() && entry.contains("slot") && entry["slot"].is_number_integer() &&
                entry.contains("color") && entry["color"].is_string() &&
                entry.contains("material") && entry["material"].is_string())
                result.push_back({entry["slot"].get<int>(), entry["color"].get<std::string>(),
                    entry["material"].get<std::string>()});
        return result;
    }

    // Older archives did not store source material types. The original is
    // still available and can be decoded on the same background path.
    const auto path = external_workbench_path(root, document.at("source").get<std::string>());
    const auto expected = document.at("sha256").get<std::string>();
    if (expected.empty() || AI::model_artifact_sha256(path, canceled) != expected)
        throw std::runtime_error("The archived 3MF changed or could not be read.");
    const auto native = read_source(path, Desktop3mfIdentity::External, canceled);
    if (native.colors.empty()) return result;
    std::set<int> slots;
    for (const auto& plate : native.plates) {
        const auto geometry = preview_plate(native.model, plate.members, true, true, canceled);
        slots.insert(geometry.slots.begin(), geometry.slots.end());
    }
    for (const auto* object : native.model.objects)
        for (const auto* volume : object->volumes) if (volume->is_model_part()) {
            const auto referenced = volume->get_extruders();
            slots.insert(referenced.begin(), referenced.end());
        }
    for (const auto slot : slots) {
        if (slot < 1) continue;
        const auto index = size_t(slot - 1);
        result.push_back({slot - 1, index < native.colors.size() ? native.colors[index] : std::string(),
            index < native.materials.size() ? native.materials[index] : std::string()});
    }
    return result;
}

void bind_external_workbench_paint(Json& plate, const std::string& source_hash,
    size_t source_face_count, const std::map<size_t, size_t>& source_face_extra_triangles)
{
    if (source_hash == plate.at("sha256")) {
        plate["paint_face_map"] = {{"source_faces", source_face_count}, {"extra_triangles", source_face_extra_triangles}};
    } else if (source_hash == plate.value("edited_sha256", std::string()) && plate.contains("paint_face_map")) {
        auto& map = plate["paint_face_map"];
        const auto parents = expand_paint_face_map(map, source_face_count);
        auto additional = map.at("extra_triangles").get<std::map<size_t, size_t>>();
        for (const auto& [face, extra] : source_face_extra_triangles) additional[parents.at(face)] += extra;
        map["extra_triangles"] = std::move(additional);
    } else {
        plate.erase("paint_face_map");
    }
}

size_t external_workbench_plate(const Json& document, const fs::path& root, const fs::path& preview)
{
    if (external_workbench_model(document)) {
        const auto relative = relative_name(preview, root);
        const auto& plates = document["plates"];
        for (size_t i = 0; i < plates.size(); ++i)
            if (plates[i].value("preview", std::string()) == relative ||
                plates[i].value("edited", std::string()) == relative)
                return i;
    }
    return 0;
}

bool external_workbench_supports_base(const Json& document, size_t plate)
{
    if (!external_workbench_model(document) || plate >= document["plates"].size()) return false;
    const auto& entry = document["plates"][plate];
    const auto supported = entry.find("round_base_supported");
    return entry.at("members").size() == 1 && supported != entry.end() &&
        supported->is_boolean() && supported->get<bool>();
}

Json archive_external_workbench_model(const fs::path& source, const fs::path& preview,
    const fs::path& root, const std::function<bool()>& canceled, const std::string& default_color,
    std::optional<Desktop3mfIdentity> confirmed_geometry_fallback)
{
    const auto name = AI::model_io_string(source);
    if (!is_external_model_file(name) || !fs::is_regular_file(AI::model_io_path(source)))
        throw std::runtime_error("The model file cannot be read.");
    const auto directory = external_workbench_archive(preview);
    if (fs::exists(AI::model_io_path(preview)) || !fs::create_directory(AI::model_io_path(directory)))
        throw std::runtime_error("The model archive already exists.");

    bool published = false;
    ScopeGuard rollback([&] {
        if (published) return;
        boost::system::error_code ignored;
        fs::remove(AI::model_io_path(preview), ignored);
        fs::remove_all(AI::model_io_path(directory), ignored);
    });
    const auto archived = archive_source_files(source, directory);
    // Decode the original so absolute or parent-relative color textures can be
    // embedded in the preview, while the source file itself remains byte exact.
    const bool is_3mf = boost::iends_with(name, ".3mf");
    const auto identity = is_3mf ? probe_desktop_3mf_identity(AI::model_io_string(archived)) :
        Desktop3mfIdentity::External;
    const bool needs_confirmation = identity == Desktop3mfIdentity::Unsupported || identity == Desktop3mfIdentity::Conflicting;
    if (needs_confirmation && confirmed_geometry_fallback != identity)
        throw std::runtime_error("The 3MF project version changed before model import.");
    const auto native = read_source(is_3mf ? archived : source, identity, canceled);
    const bool expand_native_paint = is_3mf && !native.colors.empty();
    Json plates = Json::array();
    std::set<int> source_slots;
    for (size_t i = 0; i < native.plates.size(); ++i) {
        const auto& plate = native.plates[i];
        const auto geometry = preview_plate(native.model, plate.members, !native.colors.empty(), expand_native_paint, canceled);
        const auto path = i == 0 ? preview : directory / ("preview-" + std::to_string(i) + ".glb");
        std::string error;
        // Keep the original sampler, material and texture data when the
        // original GLB already provides the verified native face order.
        TriangleMesh verified;
        ObjInfo sampled;
        AI::ModelArtifactTextureSurface appearance;
        const bool use_original = boost::iends_with(name, ".glb") &&
            AI::load_model_artifact(source, verified, sampled, error, canceled, &appearance) &&
            same_ordered_faces(geometry.mesh, verified.its, canceled);
        if (use_original)
            fs::copy_file(AI::model_io_path(archived), AI::model_io_path(path));
        else {
            write_preview(native, geometry, path, default_color, canceled);
            if (!AI::load_model_artifact(path, verified, sampled, error, canceled, &appearance) ||
                !same_ordered_faces(geometry.mesh, verified.its, canceled))
                throw std::runtime_error(error.empty() ? "The preview face order could not be verified." : error);
        }
        const auto digest = AI::model_artifact_sha256(path, canceled);
        check_canceled(canceled);
        if (digest.empty()) throw std::runtime_error("The model preview could not be verified.");
        Json entry = {{"index", plate.index}, {"members", plate.members}, {"preview", relative_name(path, root)},
            {"sha256", digest}, {"has_texture", referenced_texture(appearance)},
            {"has_colors", bool(native.model.texture_mesh) || !native.colors.empty()}};
        if (plate.members.size() == 1) {
            const auto& object = *native.model.objects[plate.members.front().first];
            entry["round_base_supported"] = !object.is_cut() &&
                std::none_of(object.volumes.begin(), object.volumes.end(), [](const ModelVolume* volume) {
                    return volume->name == "AI round base" || volume->name == "AI oval base" || volume->name == "AI rectangle base";
                });
        }
        if (expand_native_paint && !geometry.slots.empty()) {
            std::vector<std::pair<size_t, int>> slot_runs;
            for (int slot : geometry.slots) {
                if (!slot_runs.empty() && slot_runs.back().second == slot) ++slot_runs.back().first;
                else slot_runs.emplace_back(1, slot);
            }
            entry["native_slot_runs"] = std::move(slot_runs);
            source_slots.insert(geometry.slots.begin(), geometry.slots.end());
        }
        plates.push_back(std::move(entry));
    }
    check_canceled(canceled);
    const auto hash = AI::model_artifact_sha256(archived, canceled);
    const auto original_hash = AI::model_artifact_sha256(source, canceled);
    check_canceled(canceled);
    if (hash.empty() || hash != original_hash)
        throw std::runtime_error("The model changed during archival.");
    published = true;
    Json document = {{"source", relative_name(archived, root)}, {"sha256", hash},
        {"project", native.project}, {"native_paint_preview", expand_native_paint}, {"plates", std::move(plates)}};
    if (is_3mf && !native.project) {
        auto& filaments = document["source_filaments"] = Json::array();
        if (expand_native_paint)
            for (const auto* object : native.model.objects)
                for (const auto* volume : object->volumes) if (volume->is_model_part()) {
                    const auto referenced = volume->get_extruders();
                    source_slots.insert(referenced.begin(), referenced.end());
                }
        for (const auto slot : source_slots) {
            if (slot < 1) continue;
            const auto index = size_t(slot - 1);
            filaments.push_back({{"slot", slot - 1},
                {"color", index < native.colors.size() ? native.colors[index] : std::string()},
                {"material", index < native.materials.size() ? native.materials[index] : std::string()}});
        }
    }
    if (needs_confirmation)
        document["geometry_fallback_confirmed"] = true;
    return document;
}


namespace {

RGBA preview_face_color(const indexed_triangle_set& mesh, const ObjInfo& appearance, size_t face)
{
    if (appearance.face_colors.size() == mesh.indices.size()) return appearance.face_colors[face];
    RGBA average{0.f, 0.f, 0.f, 1.f};
    if (appearance.vertex_colors.size() != mesh.vertices.size()) return parse_color({});
    for (const int index : mesh.indices[face])
        for (size_t channel = 0; channel < 3; ++channel)
            average[channel] += appearance.vertex_colors[index][channel] / 3.f;
    return average;
}

using PaintPartition = std::vector<TriangleSelector::PaintedFacet>;
using FacePaint = std::map<size_t, PaintPartition>;
using InstanceAddress = std::pair<size_t, size_t>;
struct VolumeEdit {
    TriangleSelector::TriangleSplittingData annotation;
    int project_slot = 0;

    bool operator==(const VolumeEdit& other) const
    {
        return project_slot == other.project_slot && annotation == other.annotation;
    }
};
using VolumePaint = std::map<size_t, VolumeEdit>;
using InstancePaint = std::map<InstanceAddress, VolumePaint>;

int nearest_filament(const RGBA& color, const std::vector<RGBA>& palette)
{
    size_t best = 0;
    float best_distance = std::numeric_limits<float>::max();
    for (size_t slot = 0; slot < palette.size(); ++slot) {
        const auto& candidate = palette[slot];
        const float r = candidate[0] - color[0], g = candidate[1] - color[1], b = candidate[2] - color[2];
        const float distance = r * r + g * g + b * b;
        if (distance < best_distance) {
            best_distance = distance;
            best = slot;
        }
    }
    return int(best + 1);
}

bool same_color(const RGBA& lhs, const RGBA& rhs)
{
    for (size_t channel = 0; channel < 3; ++channel)
        if (std::abs(lhs[channel] - rhs[channel]) > 1.5f / 255.f) return false;
    return true;
}

bool paintable_face(const indexed_triangle_set& mesh, size_t face)
{
    const auto& corners = mesh.indices[face];
    const Vec3d a = mesh.vertices[corners[0]].cast<double>();
    const Vec3d b = mesh.vertices[corners[1]].cast<double>();
    const Vec3d c = mesh.vertices[corners[2]].cast<double>();
    return (b - a).cross(c - a).squaredNorm() > 0.;
}

TriangleSelector::TriangleSplittingData encode_native_paint(const ModelVolume& volume, const FacePaint& faces,
    const Transform3d& placement, const std::function<bool()>& canceled)
{
    TriangleSelector selector(volume.mesh());
    selector.deserialize(volume.mmu_segmentation_facets.get_data());
    size_t processed = 0;
    for (const auto& [face, parts] : faces) {
        if ((processed++ & 4095) == 0) check_canceled(canceled);
        if (std::all_of(parts.begin(), parts.end(), [&](const auto& part) {
                return part.state == parts.front().state;
            })) {
            selector.set_facet(int(face), parts.front().state);
            continue;
        }
        const auto& mesh = volume.mesh().its;
        const auto& corners = mesh.indices[face];
        TriangleSelector::FacetVertices original;
        // The split instructions use corner order and midpoints. Rebuild in
        // the preview's coordinates so inversely transforming rounded OBJ
        // vertices cannot move a small facet past a native split edge.
        for (int corner = 0; corner < 3; ++corner)
            original[corner] = (placement * mesh.vertices[corners[corner]].cast<double>()).cast<float>();
        auto encoded = TriangleSelector::encode_facet_paint(original, parts);
        if (!encoded || encoded->triangles_to_split.size() != 1)
            throw std::runtime_error("The saved subface assignments do not form a native paint partition for face " +
                std::to_string(face + 1) + ".");
        encoded->triangles_to_split.front().triangle_idx = int(face);
        selector.set_facet(int(face), EnforcerBlockerType::NONE);
        selector.deserialize(*encoded, false);
    }
    return selector.serialize();
}

InstanceAddress base_instance(const Model& model, const Json& document, size_t plate)
{
    if (!external_workbench_supports_base(document, plate))
        throw std::runtime_error("当前预览盘需只有一个可用的模型实例才能添加圆形底座。");
    const auto members = document.at("plates").at(plate).at("members").get<PlateMembers>();
    if (!valid_members(model, members)) throw std::runtime_error("The base model no longer matches its preview plate.");
    return {size_t(members.front().first), size_t(members.front().second)};
}

std::set<const ModelObject*> apply_instance_edits(Model& model, InstancePaint& paint,
    std::optional<InstanceAddress> base, const PlateDataPtrs& plates, const std::function<bool()>& canceled)
{
    std::set<const ModelObject*> project_objects;
    struct Variant {
        VolumePaint paint;
        bool has_base;
        std::vector<size_t> instances;
    };
    struct InstanceChange {
        std::pair<int, int> member;
        bool changed;
    };
    std::map<std::pair<int, int>, InstanceChange> updated_instances;
    const size_t original_count = model.objects.size();
    for (size_t object_index = 0; object_index < original_count; ++object_index) {
        check_canceled(canceled);
        auto* object = model.objects[object_index];
        std::vector<Variant> variants;
        for (size_t instance_index = 0; instance_index < object->instances.size(); ++instance_index) {
            const InstanceAddress address{object_index, instance_index};
            auto found = paint.find(address);
            VolumePaint instance_paint;
            if (found != paint.end()) instance_paint = std::move(found->second);
            const bool has_base = base && *base == address;
            auto same = std::find_if(variants.begin(), variants.end(), [&](const Variant& variant) {
                return variant.has_base == has_base && variant.paint == instance_paint;
            });
            if (same != variants.end())
                same->instances.push_back(instance_index);
            else
                variants.push_back({std::move(instance_paint), has_base, {instance_index}});
        }
        // The original object keeps its first group. All copies start with the original geometry and settings.
        auto install = [&](ModelObject& target, size_t target_index, Variant& variant) {
            if (variants.size() > 1) {
                for (size_t i = target.instances.size(); i-- > 0;)
                    if (!std::binary_search(variant.instances.begin(), variant.instances.end(), i))
                        target.delete_instance(i);
            }
            const bool changed = !variant.paint.empty() || variant.has_base;
            if (changed || variants.size() > 1)
                for (size_t i = 0; i < variant.instances.size(); ++i)
                    updated_instances.emplace(std::make_pair(int(object_index), int(variant.instances[i])),
                        InstanceChange{{int(target_index), int(i)}, changed});
            for (auto& [volume, edit] : variant.paint) {
                target.volumes[volume]->mmu_segmentation_facets.set_data(std::move(edit.annotation));
                if (edit.project_slot > 0) {
                    if (project_objects.insert(&target).second)
                        target.config.set("extruder", edit.project_slot);
                    target.volumes[volume]->config.set("extruder", edit.project_slot);
                }
            }
            if (variant.has_base) {
                try {
                    apply_model_preparation(target, prepare_workbench_round_base(target));
                } catch (const std::invalid_argument&) {
                    throw std::runtime_error("无法为当前模型添加 3 mm 圆形底座。");
                }
            }
        };
        for (size_t i = 1; i < variants.size(); ++i) {
            check_canceled(canceled);
            const size_t target_index = model.objects.size();
            install(*model.add_object(*object), target_index, variants[i]);
        }
        if (!variants.empty()) install(*object, object_index, variants.front());
    }
    for (auto* plate : plates) {
        check_canceled(canceled);
        if (!plate) continue;
        bool changed = false;
        std::set<uint64_t> replaced_profiles, retained_profiles;
        for (auto& member : plate->objects_and_instances) {
            const auto edit = updated_instances.find(member);
            if (edit != updated_instances.end()) {
                const auto old_id = model.objects[member.first]->id().id;
                member = edit->second.member;
                const auto new_id = model.objects[member.first]->id().id;
                const auto profile = plate->workbench_layer_profiles.find(old_id);
                if (profile != plate->workbench_layer_profiles.end() && old_id != new_id) {
                    plate->workbench_layer_profiles.try_emplace(new_id, profile->second);
                    replaced_profiles.insert(old_id);
                }
                changed = changed || edit->second.changed;
            }
            if (member.first >= 0 && size_t(member.first) < model.objects.size())
                retained_profiles.insert(model.objects[member.first]->id().id);
        }
        for (const auto id : replaced_profiles)
            if (!retained_profiles.count(id))
                plate->workbench_layer_profiles.erase(id);
        if (changed) {
            // A saved toolpath and its statistics describe the pre-edit print.
            plate->is_sliced_valid = false;
            plate->gcode_file.clear();
            plate->gcode_file_md5.clear();
            plate->statistics.clear();
            plate->gcode_prediction.clear();
            plate->gcode_weight.clear();
            plate->first_layer_time.clear();
            plate->slice_filaments_info.clear();
            plate->mixed_filaments_info.clear();
            plate->filament_maps.clear();
            plate->filament_change_sequence.clear();
            plate->nozzle_change_sequence.clear();
            plate->optimal_assignment.clear();
            plate->warnings.clear();
            plate->toolpath_outside = false;
            plate->is_support_used = false;
            plate->is_label_object_enabled = false;
            plate->timelapse_warning_code = 0;
        }
    }
    return project_objects;
}

} // namespace

std::set<const ModelObject*> apply_external_workbench_edits(Model& model, const Json& document, const fs::path& root,
    const std::vector<std::string>& filament_colors, const std::function<bool()>& canceled,
    const PlateDataPtrs& plates, std::optional<size_t> base_plate, const AI::ModelMatchedColors* selected_match,
    const std::map<int, int>* source_slots)
{
    const bool project = document.value("project", false);
    const bool external_3mf = external_workbench_is_3mf(document);
    const bool rebind_to_project = external_3mf && !project;
    const bool expand_native_paint = document.value("native_paint_preview", false);
    std::vector<RGBA> palette;
    const auto limit = std::min(filament_colors.size(), size_t(EnforcerBlockerType::ExtruderMax));
    for (size_t slot = 0; slot < limit; ++slot) palette.push_back(parse_color(filament_colors[slot]));
    if (palette.empty()) palette.push_back(parse_color({}));

    InstancePaint paint;
    const auto& recorded_plates = document.at("plates");
    const auto selected_plate = document.value("selected_plate", size_t(0));
    if (selected_match && (selected_plate >= recorded_plates.size() || !selected_match->valid()))
        throw std::runtime_error("Invalid current workbench filament match.");
    for (size_t plate_index = 0; plate_index < recorded_plates.size(); ++plate_index) {
        const auto& plate = recorded_plates[plate_index];
        const auto* current_match = plate_index == selected_plate ? selected_match : nullptr;
        const auto edited = plate.value("edited", std::string());
        if (!current_match && edited.empty() && (project || external_3mf)) continue;
        check_canceled(canceled);
        const auto native = preview_plate(model, plate.at("members").get<PlateMembers>(), expand_native_paint,
            expand_native_paint, canceled);
        const auto base_path = external_workbench_path(root, plate.at("preview").get<std::string>());
        TriangleMesh base;
        ObjInfo base_appearance;
        std::string error;
        if (AI::model_artifact_sha256(base_path, canceled) != plate.at("sha256").get<std::string>() ||
            !AI::load_model_artifact(base_path, base, base_appearance, error, canceled) ||
            !same_ordered_faces(native.mesh, base.its, canceled))
            throw std::runtime_error("The archived source and workbench face order differ.");
        if (!current_match && edited.empty() && !plate.value("has_colors", false)) continue;

        TriangleMesh edited_mesh;
        ObjInfo edited_appearance;
        const indexed_triangle_set* geometry = &base.its;
        const ObjInfo* appearance = &base_appearance;
        std::optional<AI::ModelMatchedColors> binding;
        std::map<size_t, int> configured_slots;
        bool surface_paint = false;
        if (!edited.empty()) {
            const auto edit_path = external_workbench_path(root, edited);
            const auto hash = plate.at("edited_sha256").get<std::string>();
            const auto edit_job = plate.at("edit_job").get<std::string>();
            const auto record = root / "downloads" / ("orcaslicer-ai-" + edit_job + ".json");
            if (!ModelGenerationPresentation::path_is_inside(root, record))
                throw std::runtime_error("Invalid saved workbench version reference.");
            const auto metadata = ModelGenerationPresentation::read_json(record);
            surface_paint = AI::saved_surface_paint_matches(metadata, hash);
            if (AI::model_artifact_sha256(edit_path, canceled) != hash ||
                !AI::load_model_artifact(edit_path, edited_mesh, edited_appearance, error, canceled,
                    nullptr, nullptr, surface_paint))
                throw std::runtime_error("A saved workbench version could not be read.");
            geometry = &edited_mesh.its;
            appearance = &edited_appearance;
            AI::ModelMatchedColors match;
            if (metadata.contains("applied_printer_filament_match") &&
                AI::decode_model_matched_colors(metadata["applied_printer_filament_match"], match, error) &&
                match.source_sha256 == hash && match.face_slots.size() == geometry->indices.size()) {
                for (const auto& channel : match.palette) {
                    const auto rgb = parse_color(channel.display_color);
                    const size_t slot = channel.slot;
                    if (slot < palette.size() && same_color(rgb, palette[slot]))
                        configured_slots.emplace(slot, int(slot + 1));
                }
                binding = std::move(match);
            }
            if (surface_paint && (!binding ||
                AI::SurfaceSelectionPersistence::geometry_fingerprint(*geometry) != binding->geometry_id))
                throw std::runtime_error("The saved surface paint does not match its filament bindings.");
        }

        std::map<size_t, std::vector<AI::ModelSubfaceSlot>> current_leaves;
        if (current_match) {
            const auto hash = edited.empty() ? plate.at("sha256").get<std::string>() :
                plate.at("edited_sha256").get<std::string>();
            if (current_match->source_sha256 != hash || current_match->face_slots.size() != geometry->indices.size() ||
                current_match->geometry_id != AI::SurfaceSelectionPersistence::geometry_fingerprint(*geometry))
                throw std::runtime_error("The current filament match is for another workbench model.");
            configured_slots.clear();
            auto check_slot = [&](size_t slot, const std::string& color) {
                if (slot < palette.size() && same_color(parse_color(color), palette[slot]))
                    configured_slots.emplace(slot, int(slot + 1));
            };
            for (const auto& channel : current_match->palette) check_slot(channel.slot, channel.display_color);
            for (const auto& recipe : current_match->mixed_recipes)
                if (recipe.existing_virtual_slot) check_slot(*recipe.existing_virtual_slot, recipe.target_color);
            for (const auto slot : current_match->face_slots)
                if (!configured_slots.count(slot)) throw std::runtime_error("A workbench filament slot changed before import.");
            for (const auto& leaf : current_match->subface_slots) {
                if (!configured_slots.count(leaf.slot)) throw std::runtime_error("A workbench filament slot changed before import.");
                current_leaves[leaf.face_id].push_back(leaf);
            }
        }

        const bool ordered = same_ordered_faces(base.its, *geometry, canceled);
        std::vector<uint32_t> saved_parents;
        if (surface_paint && plate.contains("paint_face_map")) {
            const auto& map = plate["paint_face_map"];
            if (map.at("source_faces").get<size_t>() != base.its.indices.size())
                throw std::runtime_error("The saved paint face map no longer matches its source plate.");
            saved_parents = expand_paint_face_map(map, geometry->indices.size(), canceled);
        }
        const bool needs_surface_search = !ordered && saved_parents.empty();
        std::vector<stl_triangle_vertex_indices> searchable;
        std::vector<size_t> original_faces;
        if (needs_surface_search && surface_paint) {
            searchable.reserve(base.its.indices.size());
            original_faces.reserve(base.its.indices.size());
            for (size_t face = 0; face < base.its.indices.size(); ++face) {
                if ((face & 4095) == 0) check_canceled(canceled);
                if (paintable_face(base.its, face)) {
                    searchable.push_back(base.its.indices[face]);
                    original_faces.push_back(face);
                }
            }
        }
        const auto& search_faces = needs_surface_search && surface_paint ? searchable : base.its.indices;
        const auto tree = needs_surface_search ?
            AABBTreeIndirect::build_aabb_tree_over_indexed_triangle_set(base.its.vertices, search_faces) :
            AABBTreeIndirect::Tree<3, float>{};
        struct MappedFace {
            size_t range, native_face, edited_face;
            EnforcerBlockerType state;
        };
        std::vector<MappedFace> mapped;
        mapped.reserve(geometry->indices.size());
        std::vector<std::set<size_t>> changed(native.ranges.size());
        for (size_t face = 0; face < geometry->indices.size(); ++face) {
            if ((face & 4095) == 0) check_canceled(canceled);
            // Preserve the original native degenerate face without projecting paint onto it.
            if (surface_paint && !paintable_face(*geometry, face)) continue;
            size_t parent = face;
            if (!saved_parents.empty()) {
                parent = saved_parents[face];
            } else if (needs_surface_search) {
                Vec3d center = Vec3d::Zero();
                for (const auto index : geometry->indices[face]) center += geometry->vertices[index].cast<double>();
                center /= 3.;
                Vec3d hit;
                const double distance = AABBTreeIndirect::squared_distance_to_indexed_triangle_set(
                    base.its.vertices, search_faces, tree, center, parent, hit);
                if (!(distance >= 0. && distance <= 0.000001))
                    throw std::runtime_error("A saved edit is outside its original plate surface.");
                if (surface_paint) parent = original_faces[parent];
            }
            const auto range = std::upper_bound(native.ranges.begin(), native.ranges.end(), parent,
                [](size_t face, const FaceRange& item) { return face < item.first; });
            if (range == native.ranges.begin()) throw std::runtime_error("Unknown native source triangle.");
            const auto index = size_t(std::distance(native.ranges.begin(), range) - 1);
            const auto& address = native.ranges[index];
            if (parent >= address.first + address.count)
                throw std::runtime_error("Unknown native source triangle.");
            const auto native_face = expand_native_paint ? size_t(native.native_faces[parent]) : parent - address.first;
            const auto& volume = *model.objects[address.object]->volumes[address.volume];
            const int old_slot = expand_native_paint ? native.slots[parent] : face_slot(volume, native_face);
            const auto color = preview_face_color(*geometry, *appearance, face);
            int slot = nearest_filament(color, palette);
            const auto* match = current_match ? current_match : binding ? &*binding : nullptr;
            const auto configured = match ? configured_slots.find(match->face_slots[face]) : configured_slots.end();
            const auto base_color = preview_face_color(base.its, base_appearance, parent);
            const bool appearance_unchanged = same_color(color, base_color);
            if (configured != configured_slots.end())
                slot = configured->second;
            else if (project && appearance_unchanged)
                slot = old_slot;
            else if (source_slots && appearance_unchanged) {
                const auto target = source_slots->find(old_slot - 1);
                if (target == source_slots->end())
                    throw std::runtime_error("The 3MF material draft does not cover an original face.");
                slot = target->second + 1;
            }
            if (!project || slot != old_slot)
                changed[index].insert(native_face);
            mapped.push_back({index, native_face, face, EnforcerBlockerType(slot)});
        }
        // Native painting belongs to a volume shared by its instances.
        // A preview instance contributes its own full facet partition.
        std::vector<FacePaint> instance_paint(native.ranges.size());
        for (size_t face = 0; face < mapped.size(); ++face) {
            if ((face & 4095) == 0) check_canceled(canceled);
            const auto& item = mapped[face];
            if (!changed[item.range].count(item.native_face)) continue;
            TriangleSelector::PaintedFacet part;
            for (int corner = 0; corner < 3; ++corner)
                part.corners[corner] = geometry->vertices[geometry->indices[item.edited_face][corner]];
            part.state = item.state;
            auto& parts = instance_paint[item.range][item.native_face];
            const auto leaves = current_leaves.find(item.edited_face);
            if (leaves == current_leaves.end()) {
                parts.push_back(part);
                continue;
            }
            const auto project = [&](const auto& self, TriangleSelector::PaintedFacet facet, uint8_t depth, uint8_t path) -> void {
                bool split = false;
                for (const auto& leaf : leaves->second) if (leaf.depth >= depth &&
                    (leaf.path >> (2 * (leaf.depth - depth))) == path) {
                    if (leaf.depth == depth) facet.state = EnforcerBlockerType(leaf.slot + 1);
                    else split = true;
                }
                if (!split) {
                    parts.push_back(std::move(facet));
                    return;
                }
                const auto& p = facet.corners;
                const Vec3f ab = (p[0] + p[1]) * .5f, bc = (p[1] + p[2]) * .5f, ca = (p[2] + p[0]) * .5f;
                const std::array<TriangleSelector::FacetVertices, 4> children {{
                    {p[0], ab, ca}, {ab, p[1], bc}, {ca, bc, p[2]}, {ab, bc, ca}
                }};
                for (uint8_t i = 0; i < children.size(); ++i) {
                    facet.corners = children[i];
                    self(self, facet, uint8_t(depth + 1), uint8_t((path << 2u) | i));
                }
            };
            project(project, part, 0, 0);
        }
        for (size_t i = 0; i < instance_paint.size(); ++i) {
            if (instance_paint[i].empty()) continue;
            const auto& address = native.ranges[i];
            const auto& volume = *model.objects[address.object]->volumes[address.volume];
            auto annotation = encode_native_paint(volume, instance_paint[i], address.placement, canceled);
            // Identical numerical paint can refer to different colors in the
            // source and project palettes. Keep those instances independent.
            const int project_slot = rebind_to_project ? int(instance_paint[i].begin()->second.front().state) : 0;
            if (project_slot > 0 || annotation != volume.mmu_segmentation_facets.get_data())
                paint[{address.object, address.instance}].emplace(
                    address.volume, VolumeEdit{std::move(annotation), project_slot});
        }
    }
    const auto base = base_plate ? std::make_optional(base_instance(model, document, *base_plate)) : std::nullopt;
    return apply_instance_edits(model, paint, base, plates, canceled);
}

void apply_external_workbench_base(Model& model, const Json& document, size_t plate,
    const PlateDataPtrs& plates, const std::function<bool()>& canceled)
{
    InstancePaint paint;
    apply_instance_edits(model, paint, base_instance(model, document, plate), plates, canceled);
}

} // namespace Slic3r::GUI
