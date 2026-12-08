#pragma once

#include "BeautySurfacePaint.hpp"
#include "ModelOriginalSurfaceSampler.hpp"
#include "libslic3r/MeshResourceBudget.hpp"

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
};

inline StagedBeautyPaintVersion write_beauty_paint_version(
    BeautyPaintVersionFiles& files, const boost::filesystem::path& source,
    const boost::filesystem::path& library_root, const OriginalAppearanceReference& inherited,
    const BeautyPaintGeometry& draft, AI::ModelMatchedColors match, const std::function<bool()>& canceled = {})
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
    if (AI::model_artifact_sha256(source) != source_hash ||
        !AI::load_model_artifact(source, source_mesh, source_colors, error, canceled, &texture) ||
        source_mesh.its.indices.size() != match.face_slots.size() ||
        AI::SurfaceSelectionPersistence::geometry_fingerprint(source_mesh.its) != match.geometry_id)
        throw std::runtime_error(error.empty() ? "入场模型已变化，请重新打开美颜工作台。" : error);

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
    const auto& original = source_mesh.its;
    for (size_t face = 0; face < draft.mesh.indices.size(); ++face) {
        if ((face & 1023) == 0) stop();
        const int provenance = draft.original_face[face];
        if (provenance < 0 || size_t(provenance) >= original.indices.size())
            throw std::runtime_error("细分面缺少原面映射。");
        const auto& from = original.indices[provenance];
        const Vec3d a = original.vertices[from[0]].cast<double>();
        const Vec3d u = original.vertices[from[1]].cast<double>() - a;
        const Vec3d v = original.vertices[from[2]].cast<double>() - a;
        const Vec3d normal = u.cross(v);
        const double area = normal.squaredNorm();
        if (!std::isfinite(area) || area <= 0.)
            throw std::runtime_error("细分面对应的原面无效。");
        const uint32_t rgb = palette.at(draft.slots[face]);
        const auto color = PrinterFilamentPreview::rgb8_color(rgb);
        stl_triangle_vertex_indices indices;
        for (int corner = 0; corner < 3; ++corner) {
            const int from_vertex = draft.mesh.indices[face][corner];
            const auto& point = draft.mesh.vertices.at(from_vertex);
            const Vec3d offset = point.cast<double>() - a;
            const double b = offset.cross(v).dot(normal) / area;
            const double c = u.cross(offset).dot(normal) / area;
            const double limit = 1e-5 * std::max(1., std::max(u.norm(), v.norm()));
            if (std::min({b, c, 1.0 - b - c}) < -1e-3 ||
                std::abs(offset.dot(normal)) > limit * std::sqrt(area))
                throw std::runtime_error("细分面超出原三角面。");
            const auto base = sampler->sample(provenance, {float(1. - b - c), float(b), float(c)});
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

    const auto write_verified = [&](const auto& path, const auto& expected, bool& owned) {
        stop();
        if (!AI::write_model_artifact(path, mesh, expected, error)) throw std::runtime_error(error);
        owned = true;
        TriangleMesh readback;
        ObjInfo read_colors;
        if (!AI::load_model_artifact(path, readback, read_colors, error, canceled) ||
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
    return {std::move(match), {companion, appearance_hash, topology, origin, origin_hash}};
}

} // namespace Slic3r::GUI
