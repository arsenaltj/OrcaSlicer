#pragma once

#include "LocalPrintColorCommit.hpp"
#include "slic3r/AI/Contracts/ModelBaseBinding.hpp"
#include "OrcaModelPreparation.hpp"
#include "slic3r/GUI/ModelImportPlacement.hpp"
#include <functional>

namespace Slic3r::GUI::LocalPrintModelImport {

// Point the workbench model's +X front toward the plate handle at -Y.
inline constexpr double workbench_front_yaw = -PI / 2.;

// This route owns one already decoded/color-assigned model, not the ordinary
// file importer. Placement is completed before taking the project's snapshot.
inline bool prepare(const ModelObject& source, const Vec2d& placement, const Vec2d& bed_size,
    std::unique_ptr<Model>& destination, std::string& error, bool apply_round_base_preparation = false,
    const std::optional<AI::ModelBaseBinding>& base_binding = {}, double initial_yaw = 0.,
    double height = ModelImportPlacement::max_edge_mm)
{
    auto fail = [&](const char* message) { error = message; return false; };
    error.clear();
    if (source.volumes.size() != 1 || !source.volumes.front()->is_model_part() ||
        !source.volumes.front()->material_id().empty() || source.input_file.empty() ||
        source.volumes.front()->source.input_file.empty() || !source.instances.empty())
        return fail("Color import requires one new model with its preserved source reference.");
    const auto& mesh = source.volumes.front()->mesh().its;
    if (mesh.indices.empty() || mesh.vertices.empty() || !placement.allFinite() ||
        !bed_size.allFinite() || (bed_size.array() <= 0).any() || !std::isfinite(height) || height <= 0.)
        return fail("The model or build area is empty or invalid.");
    for (const auto& vertex : mesh.vertices) if (!vertex.allFinite()) return fail("The model contains invalid coordinates.");
    for (const auto& face : mesh.indices) for (int c = 0; c < 3; ++c)
        if (face[c] < 0 || size_t(face[c]) >= mesh.vertices.size()) return fail("The model contains invalid face indices.");
    auto prepared = std::make_unique<Model>();
    auto* object = prepared->add_object(source);
    object->center_around_origin();
    auto* instance = object->add_instance();
    instance->set_rotation(Z, initial_yaw);
    object->invalidate_bounding_box();
    const Vec3d size = object->instance_bounding_box(0, true).size();
    if (!size.allFinite())
        return fail("The model has invalid dimensions.");
    Vec3d limit = ModelImportPlacement::size_limit(bed_size, height);
    if (base_binding && !base_binding->valid()) return fail("底座实体槽绑定无效，未导入模型。");
    if (apply_round_base_preparation) {
        const auto body_limit = workbench_round_base_body_limit(limit);
        if (!body_limit) return fail("当前打印范围无法容纳 3 mm 底座。");
        limit = *body_limit;
    }
    // Scale only the detached instance after source and paint validation. Resizing
    // the triangles here would invalidate their source and color identities.
    ModelImportPlacement::scale_instance(*instance, ModelImportPlacement::shrink_factor(size, limit));
    if (apply_round_base_preparation) {
        try {
            const auto proposal = prepare_workbench_round_base(*object);
            apply_model_preparation(*object, proposal);
            if (base_binding) {
                auto* base = object->volumes.back();
                if (base->name != "AI round base") return fail("底座体积身份无效。");
                base->config.set_key_value("extruder", new ConfigOptionInt(int(base_binding->physical_slot + 1)));
            }
        } catch (const std::exception&) {
            return fail("无法为当前模型安全生成 3 mm 底座。");
        }
    }
    object->ensure_on_bed(false);
    Vec3d offset = instance->get_offset();
    offset.head<2>() = placement;
    instance->set_offset(offset);
    instance->set_assemble_transformation(instance->get_transformation());
    destination = std::move(prepared);
    return true;
}

inline bool place(ModelObject& object, const ModelImportPlacement::Target& target, std::string& error)
{
    if (object.instances.size() != 1) {
        error = "The model requires one new instance for placement.";
        return false;
    }
    auto& instance = *object.instances.front();
    if (!target.place(instance, error)) return false;
    instance.set_assemble_transformation(instance.get_transformation());
    return true;
}

inline bool prepare_model(const ModelObject& source, const ModelImportPlacement::Target& target,
    std::unique_ptr<Model>& model, std::string& error, bool apply_round_base_preparation = false,
    const std::optional<AI::ModelBaseBinding>& base_binding = {}, double initial_yaw = 0.)
{
    return prepare(source, target.preferred_position, target.available_xy(), model, error,
        apply_round_base_preparation, base_binding, initial_yaw, target.height) &&
        place(*model->objects.front(), target, error);
}

// The optional finalizer runs under the caller's snapshot suppression before
// registration. A failed refresh restores only this attempt's model and config.
template<class Record>
bool adopt(Model& model, const ModelObject& source, UndoRedo::ProjectConfigUndo::Prepared& config,
    ProjectConfigRestore::ColorCache& cache, PresetBundle& bundle, Record&& record,
    size_t& index, std::string& error, std::function<bool(size_t)> finalize = {})
{
    error.clear();
    const size_t before = model.objects.size();
    const bool changed = config.changed;
    bool committed = false;
    auto rollback = [&] {
        if (committed && changed) {
            config.changed = true;
            ProjectConfigRestore::commit(config, cache, bundle);
            config.changed = true;
        }
        while (model.objects.size() > before) model.delete_object(model.objects.size() - 1);
    };
    try {
        model.add_object(source);
        if (finalize) {
            ProjectConfigRestore::commit(config, cache, bundle);
            committed = true;
            if (!finalize(before)) {
                rollback(); error = "Unable to finish the color import."; return false;
            }
        }
        if (!record()) {
            rollback(); error = "Unable to record the color import in project history."; return false;
        }
    } catch (...) { rollback(); throw; }
    if (!committed) ProjectConfigRestore::commit(config, cache, bundle);
    index = before;
    return true;
}
} // namespace Slic3r::GUI::LocalPrintModelImport
