#pragma once

#include "BeautySurfacePaint.hpp"
#include "ModelOriginalSurfaceSampler.hpp"
#include "libslic3r/MeshResourceBudget.hpp"

#include <limits>

namespace Slic3r::GUI {

class BeautyPaintVersionFiles {
public:
    BeautyPaintVersionFiles(boost::filesystem::path model, boost::filesystem::path appearance)
        : model(std::move(model)), appearance(std::move(appearance)) {}
    BeautyPaintVersionFiles(const BeautyPaintVersionFiles&) = delete;
    BeautyPaintVersionFiles& operator=(const BeautyPaintVersionFiles&) = delete;
    ~BeautyPaintVersionFiles()
    {
        if (published) return;
        boost::system::error_code ignored;
        if (owns_model) boost::filesystem::remove(AI::model_io_path(model), ignored);
        if (owns_appearance) boost::filesystem::remove(AI::model_io_path(appearance), ignored);
    }

    const boost::filesystem::path model, appearance;
    bool published {false};
    bool owns_model {false}, owns_appearance {false};
};

struct StagedBeautyPaintVersion {
    AI::ModelMatchedColors matched;
    OriginalAppearanceReference appearance;
    size_t source_face_count = 0;
    std::map<size_t, size_t> source_face_extra_triangles;
};

inline StagedBeautyPaintVersion write_beauty_paint_version(
    BeautyPaintVersionFiles& files, const boost::filesystem::path& source,
    const boost::filesystem::path& library_root, const OriginalAppearanceReference& inherited,
    const BeautyPaintGeometry& draft, AI::ModelMatchedColors match, const std::function<bool()>& canceled = {},
    bool preserve_source_mesh = false)
{
    const auto stop = [&] {
        if (canceled && canceled()) throw std::runtime_error("涂色版本保存已取消。");
    };
    if (!match.valid() || draft.mesh.indices.size() != draft.slots.size() ||
        draft.mesh.indices.size() != draft.original_face.size() || draft.slots.size() > 2000000)
        throw std::runtime_error("细分网格或耗材槽位超出保存范围。");
    stop();
    const auto source_hash = match.source_sha256;
    TriangleMesh source_mesh;
    ObjInfo source_colors;
    AI::ModelArtifactTextureSurface texture;
    std::string error;
    const auto current_source_hash = AI::model_artifact_sha256(source, canceled);
    stop();
    if (current_source_hash.empty())
        throw std::runtime_error("暂时无法读取入场模型。恢复文件访问后可直接重试保存。");
    if (current_source_hash != source_hash)
        throw std::runtime_error("入场模型已变化，请重新打开美颜工作台。");
    if (!AI::load_model_artifact(source, source_mesh, source_colors, error, canceled, &texture, nullptr, preserve_source_mesh))
        throw std::runtime_error(error.empty() ? "无法读取入场模型。" : error);
    if (source_mesh.its.indices.size() != match.face_slots.size() ||
        AI::SurfaceSelectionPersistence::geometry_fingerprint(source_mesh.its) != match.geometry_id)
        throw std::runtime_error("入场模型的面序或耗材槽位已变化，请重新打开美颜工作台。");

    const auto origin = inherited.valid() ? inherited.origin_model : source;
    const auto origin_hash = inherited.valid() ? inherited.origin_sha256 : source_hash;
    auto sampler = ModelOriginalSurfaceSampler::load(origin, origin_hash, source_mesh.its, error, canceled,
        origin_hash == source_hash ? &source_mesh : nullptr, origin_hash == source_hash ? &source_colors : nullptr,
        origin_hash == source_hash ? &texture : nullptr);
    if (!sampler) throw std::runtime_error(error.empty() ? "无法读取入场模型的原始外观。" : error);

    std::map<size_t, uint32_t> palette;
    for (const auto& channel : match.palette)
        if (channel.compatible) palette.emplace(channel.slot, *PrinterFilamentPreview::rgb8(channel.display_color));
    for (const auto& recipe : match.mixed_recipes)
        if (recipe.existing_virtual_slot)
            palette.emplace(*recipe.existing_virtual_slot, *PrinterFilamentPreview::rgb8(recipe.target_color));

    // Current and original appearance carriers share exactly the same ordered
    // corners. Split only where either layer would merge a color seam.
    indexed_triangle_set mesh;
    mesh.indices.reserve(draft.mesh.indices.size());
    std::vector<RGBA> colors, appearance;
    std::map<std::tuple<int, uint32_t, RGBA>, int> corners;
    std::map<size_t, size_t> source_face_extra_triangles;
    const auto& original = source_mesh.its;
    int previous_face = -1;
    for (size_t face = 0; face < draft.mesh.indices.size(); ++face) {
        if ((face & 1023) == 0) stop();
        const int provenance = draft.original_face[face];
        if (provenance < 0 || size_t(provenance) >= original.indices.size() ||
            provenance < previous_face || provenance > previous_face + 1)
            throw std::runtime_error("细分面缺少原面映射。");
        if (provenance == previous_face) ++source_face_extra_triangles[provenance];
        previous_face = provenance;
        const auto& from = original.indices[provenance];
        const std::array<Vec3d, 3> source_corners {original.vertices[from[0]].cast<double>(),
            original.vertices[from[1]].cast<double>(), original.vertices[from[2]].cast<double>()};
        const Vec3d u = source_corners[1] - source_corners[0];
        const Vec3d v = source_corners[2] - source_corners[0];
        const Vec3d normal = u.cross(v);
        const double area = normal.squaredNorm();
        if (!std::isfinite(area))
            throw std::runtime_error("细分面对应的原面无效。");
        // Midpoint splits round to float. Measure the error in model units
        // because very narrow faces amplify it in barycentric coordinates.
        constexpr double midpoint_roundoff = 8.0 * std::numeric_limits<float>::epsilon();
        const double limit_squared = midpoint_roundoff * midpoint_roundoff *
            std::max({source_corners[0].squaredNorm(), source_corners[1].squaredNorm(), source_corners[2].squaredNorm()});
        const auto slot = palette.find(draft.slots[face]);
        if (slot == palette.end())
            throw std::runtime_error("细分面引用了无效的耗材槽位。");
        const uint32_t rgb = slot->second;
        const auto color = PrinterFilamentPreview::rgb8_color(rgb);
        stl_triangle_vertex_indices indices;
        for (int corner = 0; corner < 3; ++corner) {
            const int from_vertex = draft.mesh.indices[face][corner];
            const auto& point = draft.mesh.vertices.at(from_vertex);
            std::array<float, 3> weights{};
            if (area == 0.) {
                // Zero-area faces cannot be picked. Retain their exact corners and entry slot.
                if (point != original.vertices[from[corner]] || draft.slots[face] != match.face_slots[provenance])
                    throw std::runtime_error("原有退化面的几何或耗材槽位已变化。");
                weights[corner] = 1.f;
            } else {
                const Vec3d position = point.cast<double>();
                const Vec3d offset = position - source_corners[0];
                const double b = offset.cross(v).dot(normal) / area;
                const double c = u.cross(offset).dot(normal) / area;
                const double plane_offset = offset.dot(normal);
                if (!position.allFinite() || plane_offset * plane_offset > limit_squared * area)
                    throw std::runtime_error("细分面超出原三角面。");
                weights = {float(1. - b - c), float(b), float(c)};
                if (std::min({1. - b - c, b, c}) < 0.) {
                    // Clamp only the appearance sample to its nearest source
                    // edge. Persist the exact ordered corners from the selector.
                    double nearest = std::numeric_limits<double>::infinity();
                    for (int edge = 0; edge < 3; ++edge) {
                        const int next = (edge + 1) % 3;
                        const Vec3d direction = source_corners[next] - source_corners[edge];
                        const Vec3d delta = position - source_corners[edge];
                        const double t = std::clamp(delta.dot(direction) / direction.squaredNorm(), 0., 1.);
                        const double distance = (delta - t * direction).squaredNorm();
                        if (distance < nearest) {
                            nearest = distance;
                            weights = {};
                            weights[edge] = float(1. - t);
                            weights[next] = float(t);
                        }
                    }
                    if (nearest > limit_squared)
                        throw std::runtime_error("细分面超出原三角面。");
                }
            }
            const auto base = sampler->sample(provenance, weights);
            const RGBA original_color {base[0], base[1], base[2], 1.f};
            const auto [found, added] = corners.emplace(std::make_tuple(from_vertex, rgb, original_color), int(mesh.vertices.size()));
            if (added) {
                if (!MeshResourceBudget::editable(mesh.vertices.size() + 1, draft.mesh.indices.size()))
                    throw std::runtime_error("细分颜色边界超出编辑容量。");
                mesh.vertices.push_back(point);
                colors.push_back({color[0], color[1], color[2], 1.f});
                appearance.push_back(original_color);
            }
            indices[corner] = found->second;
        }
        mesh.indices.push_back(indices);
    }
    if (previous_face + 1 != int(original.indices.size()))
        throw std::runtime_error("细分面未覆盖完整的入场模型。");

    const auto write_verified = [&](const auto& path, const auto& expected, bool& owned) {
        stop();
        if (!AI::write_model_artifact(path, mesh, expected, error)) throw std::runtime_error(error);
        owned = true;
        TriangleMesh readback;
        ObjInfo read_colors;
        if (!AI::load_model_artifact(path, readback, read_colors, error, canceled, nullptr, nullptr, true) ||
            readback.its.indices != mesh.indices || readback.its.vertices != mesh.vertices ||
            read_colors.vertex_colors != expected)
            throw std::runtime_error(error.empty() ? "细分几何或颜色读回不一致。" : error);
        const auto hash = AI::model_artifact_sha256(path);
        if (!AI::is_lowercase_sha256(hash)) throw std::runtime_error("细分文件哈希校验失败。");
        return hash;
    };
    match.source_sha256 = write_verified(files.model, colors, files.owns_model);
    const auto companion = original_appearance_detail::validate_companion_destination(files.appearance, library_root);
    const auto appearance_hash = write_verified(files.appearance, appearance, files.owns_appearance);
    match.geometry_id = AI::SurfaceSelectionPersistence::geometry_fingerprint(mesh);
    match.face_slots = draft.slots;
    match.subface_slots.clear();
    AI::ModelMatchedColors decoded;
    if (!AI::decode_model_matched_colors(AI::encode_model_matched_colors(match), decoded, error) ||
        decoded.face_slots != draft.slots || decoded.geometry_id != match.geometry_id ||
        decoded.source_sha256 != match.source_sha256 ||
        AI::model_artifact_sha256(source) != source_hash || AI::model_artifact_sha256(origin) != origin_hash)
        throw std::runtime_error(error.empty() ? "细分耗材槽位或模型来源校验失败。" : error);
    const auto topology = AI::SurfaceSelectionPersistence::topology_fingerprint(mesh);
    return {std::move(match), {companion, appearance_hash, topology, origin, origin_hash},
        original.indices.size(), std::move(source_face_extra_triangles)};
}

} // namespace Slic3r::GUI
