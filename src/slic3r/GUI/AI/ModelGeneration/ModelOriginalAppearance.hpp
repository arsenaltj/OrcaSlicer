#pragma once

#include "slic3r/GUI/AI/Model/ModelFilePath.hpp"

#include "slic3r/GUI/AI/Model/BeautyMetadata.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelectionState.hpp"
#include "WorkbenchRepairStaging.hpp"
#include "libslic3r/AABBTreeIndirect.hpp"
#include "libslic3r/MeshResourceBudget.hpp"
#include "libslic3r/Utils.hpp"

#include <boost/filesystem.hpp>
#include <boost/filesystem/fstream.hpp>
#include <nlohmann/json.hpp>

#include <atomic>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace Slic3r::GUI {

struct OriginalAppearanceReference {
    boost::filesystem::path carrier_model;
    std::string carrier_sha256;
    std::string topology_sha256;
    boost::filesystem::path origin_model;
    std::string origin_sha256;

    bool valid() const
    {
        return !carrier_model.empty() && !origin_model.empty() &&
            AI::SurfaceSelectionPersistence::detail::valid_fingerprint(carrier_sha256) &&
            AI::SurfaceSelectionPersistence::detail::valid_fingerprint(topology_sha256) &&
            AI::SurfaceSelectionPersistence::detail::valid_fingerprint(origin_sha256);
    }

    nlohmann::json encode(const boost::filesystem::path& root) const
    {
        if (!valid()) throw std::invalid_argument("Invalid original appearance reference.");
        const auto carrier = carrier_model.lexically_relative(root);
        const auto origin = origin_model.lexically_relative(root);
        const auto safe_relative = [](const boost::filesystem::path& path) {
            return !path.empty() && !path.is_absolute() && !path.has_root_path() &&
                std::none_of(path.begin(), path.end(), [](const auto& part) { return part == ".."; });
        };
        if (!safe_relative(carrier) || !safe_relative(origin))
            throw std::invalid_argument("Original appearance paths are outside the model library.");
        return {{"schema", "orca.model-original-appearance/v1"},
                {"carrier_model", carrier.generic_string()},
                {"carrier_sha256", carrier_sha256},
                {"topology_sha256", topology_sha256},
                {"origin_model", origin.generic_string()},
                {"origin_sha256", origin_sha256}};
    }
};

struct ResolvedOriginalAppearance {
    OriginalAppearanceReference reference;
    TriangleMesh carrier_mesh;
    ObjInfo carrier_appearance;
    AI::ModelArtifactTextureSurface carrier_texture;
    bool restored_legacy_chain {false};
};

namespace original_appearance_detail {

inline bool stopped(const std::function<bool()>& canceled)
{
    return canceled && canceled();
}

inline bool safe_library_file(const boost::filesystem::path& root,
                              const boost::filesystem::path& relative,
                              boost::filesystem::path& resolved)
{
    if (root.empty() || relative.empty() || relative.is_absolute() || relative.has_root_path()) return false;
    const auto normalized = relative.lexically_normal();
    if (normalized.empty() || normalized == "." ||
        std::any_of(normalized.begin(), normalized.end(), [](const auto& part) { return part == ".."; }))
        return false;
    boost::system::error_code error;
    const auto canonical_root = AI::canonical_model_path(root, error);
    if (error) return false;
    auto candidate = canonical_root;
    for (const auto& part : normalized) {
        candidate /= part;
        if (boost::filesystem::is_symlink(AI::model_io_path(candidate), error) || error) return false;
    }
    resolved = AI::canonical_model_path(candidate, error);
    if (error) return false;
    const auto within = resolved.lexically_relative(canonical_root);
    return !within.empty() && !within.is_absolute() && *within.begin() != "..";
}

inline nlohmann::json read_record(const boost::filesystem::path& path)
{
    boost::system::error_code error;
    const auto bytes = boost::filesystem::file_size(AI::model_io_path(path), error);
    if (error || bytes == 0 || bytes > 128ULL * 1024 * 1024 || boost::filesystem::is_symlink(AI::model_io_path(path), error))
        return {};
    boost::filesystem::ifstream input(AI::model_io_path(path), std::ios::binary);
    return input ? nlohmann::json::parse(input, nullptr, false) : nlohmann::json();
}

// A finishing version inherits the final AI count from its verified model
// history, never from the currently selected generation page or target suite.
inline int ai_source_color_count(boost::filesystem::path model,
                                 const boost::filesystem::path& root,
                                 boost::filesystem::path record = {})
{
    try {
        for (size_t depth = 0; depth < 64; ++depth) {
            const auto doc = read_record(record.empty() ? AI::beauty_metadata_path(model, root) : record);
            record.clear();
            if (!doc.is_object()) break;
            const auto hash = AI::model_artifact_sha256(model);
            if (hash.empty() || (doc.contains("model_sha256") && doc.at("model_sha256") != hash)) break;
            const auto palette = doc.find("palette");
            const int count = doc.value("ai_source_color_count",
                palette != doc.end() && palette->is_array() ? int(palette->size()) : 0);
            if (count >= 4 && count <= 6) return count;
            if (!doc.contains("source_model") || !doc.contains("source_sha256")) break;
            boost::filesystem::path parent;
            if (!safe_library_file(root, boost::filesystem::path(doc.at("source_model").get<std::string>()), parent) ||
                AI::model_artifact_sha256(parent) != doc.at("source_sha256")) break;
            model = std::move(parent);
        }
    } catch (const std::exception&) { /* Invalid history cannot authorize a source basis. */ }
    return 0;
}

inline bool has_appearance(const indexed_triangle_set& mesh, const ObjInfo& appearance,
                           const AI::ModelArtifactTextureSurface& texture)
{
    return appearance.vertex_colors.size() == mesh.vertices.size() ||
        appearance.face_colors.size() == mesh.indices.size() ||
        texture.faces.size() == mesh.indices.size();
}

inline bool load_carrier(const boost::filesystem::path& path, const std::string& expected_hash,
                         const std::string& expected_topology, ResolvedOriginalAppearance& output,
                         std::string& error, const std::function<bool()>& canceled)
{
    if (stopped(canceled)) { error = "Original appearance loading canceled."; return false; }
    if (AI::model_artifact_sha256(path) != expected_hash) {
        error = "原始配色证据哈希已变化。";
        return false;
    }
    TriangleMesh mesh;
    ObjInfo appearance;
    AI::ModelArtifactTextureSurface texture;
    std::string load_error;
    const auto read = [&](bool preserve_mesh) {
        return AI::load_model_artifact(path, mesh, appearance, load_error, canceled, &texture,
            nullptr, preserve_mesh) && !mesh.empty();
    };
    if (!read(true)) {
        error = load_error.empty() ? "无法读取原始配色证据。" : load_error;
        return false;
    }
    // Older references may bind to OBJ's normalized winding. Accept only the
    // topology the record actually binds, for either reader mode.
    if (AI::SurfaceSelectionPersistence::topology_fingerprint(mesh.its) != expected_topology &&
        (AI::model_artifact_format(path) != "obj" || !read(false) ||
         AI::SurfaceSelectionPersistence::topology_fingerprint(mesh.its) != expected_topology)) {
        error = "原始配色证据与当前模型拓扑不匹配。";
        return false;
    }
    if (!has_appearance(mesh.its, appearance, texture)) {
        error = "原始模型不包含可用的贴图、顶点色或面颜色。";
        return false;
    }
    output.carrier_mesh = std::move(mesh);
    output.carrier_appearance = std::move(appearance);
    output.carrier_texture = std::move(texture);
    return true;
}

// Colour-only writers may split coincident vertices. Preserve the ordered
// corner binding exactly; a nearest-face query can borrow colour from a touching
// surface or the other side of a material seam.
inline bool map_ordered_corner_appearance(const indexed_triangle_set& source,
                                          const ObjInfo& appearance,
                                          indexed_triangle_set& target,
                                          std::vector<RGBA>& colors,
                                          std::string& error,
                                          const std::function<bool()>& canceled = {},
                                          bool require_same_positions = true,
                                          std::vector<RGBA>* staged_candidate_colors = nullptr)
{
    const bool vertex_colors = appearance.vertex_colors.size() == source.vertices.size();
    const bool face_colors = appearance.face_colors.size() == source.indices.size();
    if ((!vertex_colors && !face_colors) || source.indices.size() != target.indices.size()) {
        error = "原始配色缺少可验证的面角点对应关系。";
        return false;
    }
    const auto vertex_count = target.vertices.size();
    colors.assign(vertex_count, RGBA {1.f, 1.f, 1.f, 1.f});
    std::vector<bool> bound(vertex_count, false);
    std::map<std::pair<int, RGBA>, int> split_vertices;
    for (size_t face = 0; face < source.indices.size(); ++face) {
        if ((face & 4095) == 0 && stopped(canceled)) {
            error = "Original appearance mapping canceled.";
            return false;
        }
        for (int corner = 0; corner < 3; ++corner) {
            const int from = source.indices[face][corner], to = target.indices[face][corner];
            if (from < 0 || size_t(from) >= source.vertices.size() ||
                to < 0 || size_t(to) >= vertex_count ||
                !source.vertices[from].allFinite() || !target.vertices[to].allFinite() ||
                (require_same_positions && source.vertices[from] != target.vertices[to])) {
                error = "原始配色的有序面角点与候选模型不匹配。";
                return false;
            }
            const RGBA& color = vertex_colors ? appearance.vertex_colors[from] : appearance.face_colors[face];
            if (!std::all_of(color.begin(), color.end(), [](float channel) { return std::isfinite(channel); })) {
                error = "原始配色包含无效颜色。";
                return false;
            }
            if (bound[to] && colors[to] != color) {
                if (!staged_candidate_colors) {
                    error = "候选模型合并了不同的原始面角点颜色。";
                    return false;
                }
                // The private workbench OBJ and its companion share indices.
                // Copy the palette color and position while binding the original seam.
                const auto key = std::make_pair(to, color);
                auto split = split_vertices.find(key);
                if (split == split_vertices.end()) {
                    if (!MeshResourceBudget::editable(target.vertices.size() + 1, target.indices.size())) {
                        error = "原始配色边界超出模型编辑资源上限。";
                        return false;
                    }
                    const Vec3f position = target.vertices[to];
                    const RGBA candidate_color = (*staged_candidate_colors)[to];
                    const int index = int(target.vertices.size());
                    target.vertices.push_back(position);
                    staged_candidate_colors->push_back(candidate_color);
                    colors.push_back(color);
                    split = split_vertices.emplace(key, index).first;
                }
                target.indices[face][corner] = split->second;
                continue;
            }
            colors[to] = color;
            bound[to] = true;
        }
    }
    if (std::find(bound.begin(), bound.end(), false) != bound.end()) {
        error = "候选模型包含无法绑定原始配色的顶点。";
        return false;
    }
    return true;
}

inline bool map_appearance_to_vertices(const indexed_triangle_set& source,
                                       const ObjInfo& appearance,
                                       const indexed_triangle_set& target,
                                       std::vector<RGBA>& colors,
                                       std::string& error,
                                       const std::function<bool()>& canceled = {})
{
    colors.clear();
    error.clear();
    const bool vertex_colors = appearance.vertex_colors.size() == source.vertices.size();
    const bool face_colors = appearance.face_colors.size() == source.indices.size();
    if (!vertex_colors && !face_colors) {
        error = "原始配色载体缺少可映射的顶点色或面颜色。";
        return false;
    }
    if (source.vertices.empty() || source.indices.empty() || target.vertices.empty() || target.indices.empty()) {
        error = "原始配色映射缺少有效网格。";
        return false;
    }
    try {
        // Repair can remove zero-area source faces. They have no surface
        // appearance to transfer and must not win a nearest-face query at a
        // surviving corner. Keep original face IDs for face-color lookup.
        decltype(source.indices) surface_faces;
        std::vector<size_t> source_faces;
        surface_faces.reserve(source.indices.size());
        source_faces.reserve(source.indices.size());
        for (size_t face = 0; face < source.indices.size(); ++face) {
            if ((face & 4095) == 0 && stopped(canceled))
                throw std::runtime_error("Original appearance mapping canceled.");
            const auto& triangle = source.indices[face];
            for (int corner = 0; corner < 3; ++corner)
                if (triangle[corner] < 0 || size_t(triangle[corner]) >= source.vertices.size() ||
                    !source.vertices[triangle[corner]].allFinite())
                    throw std::runtime_error("原始配色映射遇到无效来源面。");
            const Vec3d a = source.vertices[triangle[0]].cast<double>();
            const Vec3d u = source.vertices[triangle[1]].cast<double>() - a;
            const Vec3d v = source.vertices[triangle[2]].cast<double>() - a;
            if (u.cross(v).squaredNorm() == 0.) continue;
            surface_faces.push_back(triangle);
            source_faces.push_back(face);
        }
        if (surface_faces.empty())
            throw std::runtime_error("原始配色映射缺少有效来源面。");
        const auto tree = AABBTreeIndirect::build_aabb_tree_over_indexed_triangle_set(
            source.vertices, surface_faces);
        colors.assign(target.vertices.size(), RGBA {1.f, 1.f, 1.f, 1.f});
        for (size_t index = 0; index < target.vertices.size(); ++index) {
            if ((index & 4095) == 0 && stopped(canceled))
                throw std::runtime_error("Original appearance mapping canceled.");
            size_t face = 0;
            Vec3d nearest;
            const Vec3d query = target.vertices[index].cast<double>();
            const double distance = AABBTreeIndirect::squared_distance_to_indexed_triangle_set(
                source.vertices, surface_faces, tree, query, face, nearest);
            if (!std::isfinite(distance) || distance < 0. || face >= surface_faces.size())
                throw std::runtime_error("原始配色无法映射到修复候选。");
            face = source_faces[face];
            // Model preview also gives vertex colors precedence when an
            // artifact exposes both representations. Keep the immutable
            // carrier and topology-remap paths on the same rule.
            if (vertex_colors) {
                const auto& triangle = source.indices[face];
                const Vec3d a = source.vertices[triangle[0]].cast<double>();
                const Vec3d u = source.vertices[triangle[1]].cast<double>() - a;
                const Vec3d v = source.vertices[triangle[2]].cast<double>() - a;
                const Vec3d q = nearest - a;
                const double uu = u.dot(u), uv = u.dot(v), vv = v.dot(v);
                const double denominator = u.cross(v).squaredNorm();
                if (denominator <= 0.)
                    throw std::runtime_error("原始配色映射遇到无效来源面。");
                const double b = std::clamp((vv * q.dot(u) - uv * q.dot(v)) / denominator, 0., 1.);
                const double c = std::clamp((uu * q.dot(v) - uv * q.dot(u)) / denominator, 0., 1. - b);
                for (size_t channel = 0; channel < 4; ++channel)
                    colors[index][channel] = float((1. - b - c) * appearance.vertex_colors[triangle[0]][channel] +
                        b * appearance.vertex_colors[triangle[1]][channel] +
                        c * appearance.vertex_colors[triangle[2]][channel]);
            } else {
                colors[index] = appearance.face_colors[face];
            }
        }
        return true;
    } catch (const std::exception& failure) {
        colors.clear();
        error = failure.what();
        return false;
    }
}

inline bool map_candidate_appearance(const indexed_triangle_set& current, const ObjInfo& appearance,
    indexed_triangle_set& candidate, std::vector<RGBA>& colors, std::string& error,
    const std::function<bool()>& canceled, std::vector<RGBA>* staged_candidate_colors = nullptr)
{
    if (staged_candidate_colors && staged_candidate_colors->size() != candidate.vertices.size()) {
        error = "待保存的配色候选缺少顶点颜色。";
        return false;
    }
    const bool ordered_connectivity = current.vertices.size() == candidate.vertices.size() &&
        current.indices == candidate.indices;
    if (ordered_connectivity)
        return map_ordered_corner_appearance(current, appearance, candidate, colors, error, canceled,
                                             false, staged_candidate_colors);
    const auto geometry = AI::SurfaceSelectionPersistence::geometry_fingerprint(current);
    if (!geometry.empty() && geometry == AI::SurfaceSelectionPersistence::geometry_fingerprint(candidate))
        return map_ordered_corner_appearance(current, appearance, candidate, colors, error, canceled,
                                             true, staged_candidate_colors);
    return map_appearance_to_vertices(current, appearance, candidate, colors, error, canceled);
}

inline boost::filesystem::path validate_companion_destination(
    const boost::filesystem::path& destination, const boost::filesystem::path& root)
{
    if (boost::filesystem::is_symlink(AI::model_io_path(destination)))
        throw std::runtime_error("原始配色伴随文件路径无效。");
    boost::system::error_code path_error;
    const auto canonical_root = AI::canonical_model_path(root, path_error);
    if (path_error) throw std::runtime_error("模型目录不可用。");
    const auto canonical_parent = AI::canonical_model_path(destination.parent_path(), path_error);
    if (path_error) throw std::runtime_error("原始配色伴随文件目录不可用。");
    const auto relative_parent = canonical_parent.lexically_relative(canonical_root);
    if (relative_parent.empty() || relative_parent.is_absolute() || *relative_parent.begin() == "..")
        throw std::runtime_error("原始配色伴随文件必须位于模型目录中。");
    return canonical_parent / destination.filename();
}

inline std::optional<OriginalAppearanceReference> decode_reference(
    const nlohmann::json& value, const boost::filesystem::path& root,
    const std::string& expected_topology, std::string& error)
{
    if (!value.is_object() || value.value("schema", std::string()) != "orca.model-original-appearance/v1") {
        error = "原始配色证据记录格式无效。";
        return std::nullopt;
    }
    for (const char* field : {"carrier_model", "carrier_sha256", "topology_sha256", "origin_model", "origin_sha256"})
        if (!value.contains(field) || !value[field].is_string()) {
            error = "原始配色证据记录缺少必要字段。";
            return std::nullopt;
        }
    OriginalAppearanceReference reference;
    boost::filesystem::path carrier, origin;
    if (!safe_library_file(root, boost::filesystem::path(value["carrier_model"].get<std::string>()), carrier) ||
        !safe_library_file(root, boost::filesystem::path(value["origin_model"].get<std::string>()), origin)) {
        error = "原始配色证据路径无效或不在模型目录中。";
        return std::nullopt;
    }
    reference.carrier_model = carrier;
    reference.carrier_sha256 = value["carrier_sha256"].get<std::string>();
    reference.topology_sha256 = value["topology_sha256"].get<std::string>();
    reference.origin_model = origin;
    reference.origin_sha256 = value["origin_sha256"].get<std::string>();
    if (!reference.valid() || reference.topology_sha256 != expected_topology) {
        error = "原始配色证据身份与当前模型不匹配。";
        return std::nullopt;
    }
    if (AI::model_artifact_sha256(origin) != reference.origin_sha256) {
        error = "最初导入模型已缺失或发生变化。";
        return std::nullopt;
    }
    return reference;
}

// A missing immutable companion may be reconstructed from the hash-bound
// parent chain. A changed carrier, invalid path or missing origin must still
// fail rather than silently treating a saved low-color version as the source.
inline bool missing_appearance_companion(const nlohmann::json& value,
    const boost::filesystem::path& root, const std::string& topology)
{
    try {
        if (value.at("schema") != "orca.model-original-appearance/v1" ||
            value.at("topology_sha256") != topology ||
            !AI::SurfaceSelectionPersistence::detail::valid_fingerprint(
                value.at("carrier_sha256").get<std::string>())) return false;
        const boost::filesystem::path relative(value.at("carrier_model").get<std::string>());
        boost::filesystem::path parent, origin;
        if (relative.empty() || relative.is_absolute() || relative.has_root_path() ||
            std::any_of(relative.begin(), relative.end(), [](const auto& part) { return part == ".."; }) ||
            !safe_library_file(root, relative.parent_path(), parent) ||
            !safe_library_file(root, boost::filesystem::path(value.at("origin_model").get<std::string>()), origin) ||
            AI::model_artifact_sha256(origin) != value.at("origin_sha256")) return false;
        const auto carrier = parent / relative.filename();
        return !boost::filesystem::exists(AI::model_io_path(carrier)) && !boost::filesystem::is_symlink(AI::model_io_path(carrier));
    } catch (const std::exception&) { return false; }
}

} // namespace original_appearance_detail

// Both OBJ files are still private to the repair transaction. Their ordered
// faces are shared with the certified native mesh, while the two color layers
// may require additional coincident vertices in the serialized carriers.
inline OriginalAppearanceReference stage_workbench_candidate_appearance(
    const WorkbenchRepairStaging& staging, indexed_triangle_set& candidate,
    std::vector<RGBA>& candidate_colors, const OriginalAppearanceReference& inherited,
    const boost::filesystem::path& destination, const boost::filesystem::path& root,
    std::string& candidate_hash, const std::function<bool()>& canceled = {})
{
    using namespace original_appearance_detail;
    const auto companion = validate_companion_destination(destination, root);
    std::string error;
    std::vector<RGBA> original_colors;
    const auto decoded = decode_reference(inherited.encode(root), root, inherited.topology_sha256, error);
    if (!decoded) throw std::runtime_error(error);
    {
        ResolvedOriginalAppearance resolved;
        if (!load_carrier(decoded->carrier_model, decoded->carrier_sha256, decoded->topology_sha256,
                          resolved, error, canceled) ||
            !map_candidate_appearance(resolved.carrier_mesh.its, resolved.carrier_appearance,
                                      candidate, original_colors, error, canceled, &candidate_colors))
            throw std::runtime_error(error);
    }
    if (AI::model_artifact_sha256(decoded->carrier_model) != decoded->carrier_sha256)
        throw std::runtime_error("当前模型在原始配色映射期间发生变化。");
    const auto topology = AI::SurfaceSelectionPersistence::topology_fingerprint(candidate);
    if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(topology))
        throw std::runtime_error("无法建立修复候选的拓扑身份。");

    const auto stage_verified_obj = [&](const boost::filesystem::path& path,
                                        const std::vector<RGBA>& colors) {
        if (stopped(canceled)) throw std::runtime_error("Original appearance mapping canceled.");
        if (!AI::write_model_artifact(path, candidate, colors, error)) throw std::runtime_error(error);
        const auto hash = AI::model_artifact_sha256(path);
        TriangleMesh reopened;
        ObjInfo appearance;
        if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(hash) ||
            !AI::load_model_artifact(path, reopened, appearance, error, canceled) ||
            reopened.its.indices != candidate.indices || reopened.its.vertices != candidate.vertices ||
            appearance.vertex_colors.size() != colors.size())
            throw std::runtime_error(error.empty() ? "原始配色与候选文件读回校验失败。" : error);
        // The existing vertex-colored OBJ stores sRGB. Alpha and texture
        // sampling remain available from the referenced immutable origin.
        for (size_t vertex = 0; vertex < colors.size(); ++vertex) {
            if ((vertex & 4095) == 0 && stopped(canceled))
                throw std::runtime_error("Original appearance mapping canceled.");
            if (!std::equal(colors[vertex].begin(), colors[vertex].begin() + 3,
                            appearance.vertex_colors[vertex].begin()))
                throw std::runtime_error("原始配色与候选文件的颜色读回校验失败。");
        }
        return hash;
    };
    const auto model_hash = stage_verified_obj(staging.model(), candidate_colors);
    const auto companion_hash = stage_verified_obj(staging.appearance(), original_colors);
    candidate_hash = model_hash;
    return {companion, companion_hash, topology, decoded->origin_model, decoded->origin_sha256};
}

inline bool resolve_original_appearance_reference(
    const OriginalAppearanceReference& reference, const indexed_triangle_set& current_mesh,
    const boost::filesystem::path& root, ResolvedOriginalAppearance& output,
    std::string& error, const std::function<bool()>& canceled = {})
{
    using namespace original_appearance_detail;
    output = {};
    error.clear();
    const std::string topology = AI::SurfaceSelectionPersistence::topology_fingerprint(current_mesh);
    if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(topology) ||
        topology != reference.topology_sha256) {
        error = "原始配色证据与当前模型拓扑不匹配。";
        return false;
    }
    nlohmann::json encoded;
    try { encoded = reference.encode(root); }
    catch (const std::exception& failure) { error = failure.what(); return false; }
    const auto decoded = decode_reference(encoded, root, topology, error);
    if (!decoded) return false;
    output.reference = *decoded;
    return load_carrier(decoded->carrier_model, decoded->carrier_sha256, topology,
                        output, error, canceled);
}

// A topology-changing repair uses the current coordinates for the closest-point
// query, but samples color from the immutable carrier with the same ordered
// connectivity. This prevents a saved low-color preview becoming the next AI
// palette source after repair.
inline bool prepare_original_appearance_for_candidate(
    const boost::filesystem::path& current_model,
    const boost::filesystem::path& candidate_model,
    const std::string& expected_current_sha256,
    const OriginalAppearanceReference& inherited,
    const boost::filesystem::path& carrier_destination,
    const boost::filesystem::path& root,
    OriginalAppearanceReference& result,
    std::string& error,
    const std::function<bool()>& canceled = {},
    bool force_candidate_geometry = false,
    WorkbenchRepairStaging* repair_staging = nullptr)
{
    using namespace original_appearance_detail;
    result = {};
    error.clear();
    boost::filesystem::path temporary;
    bool carrier_published = false;
    const auto cleanup = [&] {
        boost::system::error_code ignored;
        if (!temporary.empty()) boost::filesystem::remove(AI::model_io_path(temporary), ignored);
        if (carrier_published) boost::filesystem::remove(AI::model_io_path(carrier_destination), ignored);
    };
    try {
        if (stopped(canceled)) throw std::runtime_error("Original appearance mapping canceled.");
        if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(expected_current_sha256) ||
            AI::model_artifact_sha256(current_model) != expected_current_sha256)
            throw std::runtime_error("当前模型在原始配色映射期间发生变化。");

        TriangleMesh current_mesh, candidate_mesh;
        ObjInfo ignored_appearance;
        std::string load_error;
        if (!AI::load_model_artifact(current_model, current_mesh, ignored_appearance, load_error, canceled) ||
            current_mesh.empty())
            throw std::runtime_error(load_error.empty() ? "无法读取修复前模型。" : load_error);
        ResolvedOriginalAppearance resolved;
        if (!resolve_original_appearance_reference(inherited, current_mesh.its, root, resolved, error, canceled))
            return false;
        if (!AI::load_model_artifact(candidate_model, candidate_mesh, ignored_appearance, load_error, canceled) ||
            candidate_mesh.empty())
            throw std::runtime_error(load_error.empty() ? "无法读取修复候选模型。" : load_error);
        const std::string topology = AI::SurfaceSelectionPersistence::topology_fingerprint(candidate_mesh.its);
        if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(topology))
            throw std::runtime_error("无法建立修复候选的拓扑身份。");
        if (topology == inherited.topology_sha256 && !force_candidate_geometry) {
            result = resolved.reference;
            return true;
        }

        std::vector<RGBA> colors;
        if (!map_candidate_appearance(current_mesh.its, resolved.carrier_appearance,
                candidate_mesh.its, colors, error, canceled))
            return false;
        if (AI::model_artifact_sha256(current_model) != expected_current_sha256)
            throw std::runtime_error("当前模型在原始配色映射期间发生变化。");
        validate_companion_destination(carrier_destination, root);
        temporary = repair_staging ? repair_staging->appearance() :
            carrier_destination.parent_path() / boost::filesystem::unique_path(".source-appearance-%%%%-%%%%.obj");
        if (!AI::write_model_artifact(temporary, candidate_mesh.its, colors, error)) {
            cleanup();
            return false;
        }
        if (stopped(canceled)) throw std::runtime_error("Original appearance mapping canceled.");
        if (repair_staging) {
            repair_staging->publish(temporary, carrier_destination, AI::model_artifact_sha256(temporary), canceled);
            temporary.clear();
        } else if (boost::filesystem::exists(AI::model_io_path(carrier_destination))) {
            // Legacy restoration reuses only an identical companion.
            if (AI::model_artifact_sha256(temporary) != AI::model_artifact_sha256(carrier_destination))
                throw std::runtime_error("原始配色伴随文件已存在且内容不同，未覆盖现有资产。");
            boost::filesystem::remove(AI::model_io_path(temporary));
            temporary.clear();
        } else {
            boost::filesystem::rename(AI::model_io_path(temporary), AI::model_io_path(carrier_destination));
            temporary.clear();
            carrier_published = true;
        }
        const auto carrier_hash = AI::model_artifact_sha256(carrier_destination);
        if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(carrier_hash))
            throw std::runtime_error("原始配色伴随文件校验失败。");
        result = {AI::canonical_model_path(carrier_destination), carrier_hash, topology,
                  resolved.reference.origin_model, resolved.reference.origin_sha256};
        carrier_published = false;
        return true;
    } catch (const std::exception& failure) {
        cleanup();
        error = failure.what();
        return false;
    }
}

// Resolve explicit references first. Legacy records and source artifacts stay
// unchanged; a verified colour-only vertex split may publish a new companion.
inline bool resolve_original_appearance(const boost::filesystem::path& current_model,
                                        const indexed_triangle_set& current_mesh,
                                        const nlohmann::json& current_metadata,
                                        const boost::filesystem::path& root,
                                        ResolvedOriginalAppearance& output,
                                        std::string& error,
                                        const std::function<bool()>& canceled = {})
{
    using namespace original_appearance_detail;
    output = {};
    error.clear();
    const std::string topology = AI::SurfaceSelectionPersistence::topology_fingerprint(current_mesh);
    const std::string geometry = AI::SurfaceSelectionPersistence::geometry_fingerprint(current_mesh);
    if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(topology)) {
        error = "无法建立当前模型的拓扑身份。";
        return false;
    }
    std::string recovery_origin_hash;
    if (current_metadata.is_object() && current_metadata.contains("original_appearance")) {
        const auto decoded = decode_reference(current_metadata["original_appearance"], root, topology, error);
        if (decoded) {
            output.reference = *decoded;
            return load_carrier(decoded->carrier_model, decoded->carrier_sha256, topology, output, error, canceled);
        }
        if (!current_metadata.contains("source_model") ||
            current_metadata.value("model_sha256", std::string{}) != AI::model_artifact_sha256(current_model) ||
            !missing_appearance_companion(current_metadata["original_appearance"], root, topology)) return false;
        recovery_origin_hash = current_metadata["original_appearance"].at("origin_sha256").get<std::string>();
        error.clear();
    }

    const bool has_parent = current_metadata.is_object() && current_metadata.contains("source_model");
    boost::filesystem::path candidate;
    std::string candidate_hash;
    std::string candidate_topology = topology;
    boost::filesystem::path origin = current_model;
    std::string origin_hash = AI::model_artifact_sha256(current_model);
    nlohmann::json metadata = current_metadata;
    std::set<std::string> visited;
    boost::system::error_code current_error;
    const auto canonical_current = AI::canonical_model_path(current_model, current_error);
    if (current_error) {
        error = "无法确认当前模型的历史身份。";
        return false;
    }
    visited.insert(canonical_current.generic_string());
    for (size_t depth = 0; depth < 64 && metadata.is_object() && metadata.contains("source_model"); ++depth) {
        if (stopped(canceled)) { error = "Original appearance loading canceled."; return false; }
        if (!metadata["source_model"].is_string() || !metadata.contains("source_sha256") ||
            !metadata["source_sha256"].is_string()) {
            error = "历史版本的来源模型记录不完整。";
            return false;
        }
        boost::filesystem::path source;
        if (!safe_library_file(root, boost::filesystem::path(metadata["source_model"].get<std::string>()), source)) {
            error = "历史版本引用了无效的来源模型路径。";
            return false;
        }
        const auto key = source.generic_string();
        if (!visited.insert(key).second) { error = "历史版本的来源模型链存在循环。"; return false; }
        const std::string expected_hash = metadata["source_sha256"].get<std::string>();
        if (!AI::SurfaceSelectionPersistence::detail::valid_fingerprint(expected_hash) ||
            AI::model_artifact_sha256(source) != expected_hash) {
            error = "历史版本的来源模型已缺失或发生变化。";
            return false;
        }
        TriangleMesh mesh;
        ObjInfo appearance;
        AI::ModelArtifactTextureSurface texture;
        std::string load_error;
        if (!AI::load_model_artifact(source, mesh, appearance, load_error, canceled, &texture) || mesh.empty()) {
            error = load_error.empty() ? "无法读取历史来源模型。" : load_error;
            return false;
        }
        const std::string source_topology = AI::SurfaceSelectionPersistence::topology_fingerprint(mesh.its);
        const bool compatible = source_topology == topology || (!geometry.empty() &&
            AI::SurfaceSelectionPersistence::geometry_fingerprint(mesh.its) == geometry);
        const auto record = AI::beauty_metadata_path(source, root);
        auto source_metadata = read_record(record);
        if (compatible && source_metadata.is_object() && source_metadata.contains("original_appearance")) {
            const auto inherited = decode_reference(source_metadata["original_appearance"], root, source_topology, error);
            if (inherited) {
                auto companion = current_model;
                companion.replace_extension(".source-appearance.obj");
                OriginalAppearanceReference mapped;
                if (!prepare_original_appearance_for_candidate(source, current_model, expected_hash,
                        *inherited, companion, root, mapped, error, canceled)) return false;
                output.restored_legacy_chain = true;
                output.reference = mapped;
                return load_carrier(mapped.carrier_model, mapped.carrier_sha256, topology, output, error, canceled);
            }
            if (!missing_appearance_companion(source_metadata["original_appearance"], root, source_topology))
                return false;
            const auto source_origin = source_metadata["original_appearance"].at("origin_sha256").get<std::string>();
            if (!recovery_origin_hash.empty() && recovery_origin_hash != source_origin) return false;
            recovery_origin_hash = source_origin;
            error.clear();
        }
        if (compatible &&
            has_appearance(mesh.its, appearance, texture)) {
            candidate = source;
            candidate_hash = expected_hash;
            candidate_topology = source_topology;
        }
        origin = source;
        origin_hash = expected_hash;
        metadata = std::move(source_metadata);
        if (!metadata.is_object()) break;
        if (depth == 63 && metadata.contains("source_model")) {
            error = "历史版本的来源模型链超过安全上限。";
            return false;
        }
    }

    if (!has_parent) {
        candidate = current_model;
        candidate_hash = origin_hash;
    }
    if (candidate.empty() || (!recovery_origin_hash.empty() && origin_hash != recovery_origin_hash)) {
        error = "未找到与当前拓扑兼容的原始配色证据。";
        return false;
    }
    output.reference = {candidate, candidate_hash, topology, origin, origin_hash};
    if (candidate_topology != topology) {
        auto companion = current_model;
        companion.replace_extension(".source-appearance.obj");
        const OriginalAppearanceReference inherited {candidate, candidate_hash, candidate_topology, origin, origin_hash};
        if (!prepare_original_appearance_for_candidate(candidate, current_model, candidate_hash,
                inherited, companion, root, output.reference, error, canceled)) return false;
    }
    if (!output.reference.valid()) { error = "原始配色证据身份无效。"; return false; }
    output.restored_legacy_chain = has_parent;
    return load_carrier(output.reference.carrier_model, output.reference.carrier_sha256, topology, output, error, canceled);
}

inline boost::filesystem::path original_appearance_library_root(
    const boost::filesystem::path& model, const boost::filesystem::path& metadata)
{
    if (!metadata.empty() && metadata.parent_path().filename() == "downloads")
        return metadata.parent_path().parent_path();
    const boost::filesystem::path configured = boost::filesystem::path(Slic3r::data_dir()) / "models";
    boost::system::error_code error;
    const auto root = AI::canonical_model_path(configured, error);
    const auto file = AI::canonical_model_path(model, error);
    if (!error) {
        const auto relative = file.lexically_relative(root);
        if (!relative.empty() && !relative.is_absolute() && *relative.begin() != "..") return root;
    }
    return {};
}

} // namespace Slic3r::GUI
