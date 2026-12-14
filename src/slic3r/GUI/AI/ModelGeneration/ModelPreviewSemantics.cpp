#include "ModelPreview3D.hpp"
#include "WorkbenchRegionColors.hpp"
#include "BeautyColorPaint.hpp"
#include "BeautySurfacePaint.hpp"
#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/Tesselate.hpp"
#include "BeautyWorkbenchColorGate.hpp"
#include "slic3r/GUI/Plater.hpp"
#include "slic3r/GUI/PartPlate.hpp"
#include "slic3r/GUI/AI/Orca/External3mfFilamentDraft.hpp"
#include "libslic3r/Utils.hpp"
#include <wx/stdpaths.h>

namespace Slic3r::GUI {
void ModelPreview3D::PreparedModel::prepare_region_colors(const std::function<bool()>& stopped)
{
    region_colors.reset();
    if (!native_portrait_partition || !automatic_color_units || !direct_original_source ||
        !has_source_appearance || baked_surface_paint || color_trial || history_colors ||
        printer_filament_restore || color_blocks || shape_details || !face_color_overrides.empty() ||
        !saved_semantic_faces.empty() || !saved_semantic_subfaces.empty() || !leaf_edits.empty()) return;
    const auto& partition = *native_portrait_partition;
    const auto count = PreviewPalette::default_ai_palette_colors;
    if (partition.geometry_id != geometry_id || partition.painted.indices.size() != triangles ||
        triangles > 1100000 || (stopped && stopped())) return;

    const auto start = std::chrono::steady_clock::now();
    try {
        const auto reduction = NativePortrait::reduce_workbench_automatic_palette(partition, count);
        std::vector<PreviewPalette::Color> centers;
        for (size_t cluster : reduction.group_cluster_ids) {
            const auto& rgb = partition.painted.cluster_colors.at(cluster);
            centers.push_back({rgb[0]/255.f, rgb[1]/255.f, rgb[2]/255.f});
        }
        auto result = PreviewPalette::ColorRegions::prepare(partition.painted, *automatic_color_units,
            centers, [this](size_t face) { return direct_original_source->has_exact_binding(face); }, stopped);
        if (model_prepare_timing_enabled())
            BOOST_LOG_TRIVIAL(info) << "AI automatic region cleanup: faces=" << triangles
                << ", changed=" << result.changes.size() << ", elapsed_ms="
                << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (!result.changes.empty())
            region_colors = std::make_shared<WorkbenchRegionColors>(
                WorkbenchRegionColors{partition.partition_digest, std::move(result)});
    } catch (const std::exception& error) {
        // This optional refinement must never prevent loading the original palette.
        if (!stopped || !stopped())
            BOOST_LOG_TRIVIAL(warning) << "AI automatic region cleanup skipped: " << error.what();
    }
}

bool ModelPreview3D::region_colors_active() const
{
    return m_region_color_model && m_region_colors && m_native_portrait_partition &&
        m_region_colors->partition_digest == m_native_portrait_partition->partition_digest &&
        !has_native_portrait_partition_conflict() && !m_color_blocks && !m_semantic_ready &&
        !m_honor_mix && !m_baked_surface_paint && m_color_trial_enabled;
}

// Locks and the pre-printer source can change without a new palette.
// Reuse the prepared corrections and invalidate consumers only when the
// overlay enters or leaves the displayed and exported surface.
void ModelPreview3D::refresh_region_color_inputs()
{
    if (!m_region_colors) return;
    const bool was_active = region_colors_active();
    refresh_region_colors();
    if (was_active == region_colors_active()) return;
    ++m_color_trial_revision;
    m_round_base_material_color.reset();
    if (m_canvas) m_canvas->Refresh(false);
    if (m_color_trial_changed) m_color_trial_changed(m_trial_palette.size());
}

void ModelPreview3D::refresh_region_colors()
{
    m_region_color_model.reset();
    if (!m_region_colors || !m_semantic_source || !m_native_portrait_partition ||
        !m_color_trial || !m_color_trial_enabled || !m_canvas || !m_context) return;
    const auto trial = m_color_trial->state();
    const auto* original = m_printer_filament_restore && m_printer_filament_restore->geometry_id == m_geometry_id
        ? &m_printer_filament_restore->color_trial : nullptr;
    if (!m_region_colors->matches(trial, original) || !m_canvas->SetCurrent(*m_context)) return;
    try {
        FaceColorOverrides colors;
        colors.reserve(m_region_colors->corrections.changes.size());
        m_region_colors->for_each(trial, [&](size_t face, const auto& color, auto) {
            colors.emplace_back(face, color);
        });
        auto overlay = std::make_unique<GLModel>();
        overlay->init_from(ModelPreviewGeometry::manual_color_geometry(
            m_semantic_source->mesh, m_manual_corner_normals, colors));
        m_region_color_model = std::move(overlay);
    } catch (const std::exception& error) {
        BOOST_LOG_TRIVIAL(warning) << "AI automatic region preview skipped: " << error.what();
    }
}

void ModelPreview3D::clear_honor_mix()
{
    m_honor_mix_tasks.cancel();
    m_honor_mix_busy = false;
    if (m_honor_mix) ++m_color_trial_revision;
    m_honor_mix_model.reset();
    m_honor_mix.reset();
    m_applied_honor_mix.reset();
    m_honor_mix_notice.clear();
    if (m_color_trial) m_color_trial->set_honor_mix_count(0);
}

bool ModelPreview3D::install_honor_mix(std::shared_ptr<const HonorSuiteMix> appearance)
{
    std::unique_ptr<GLModel> overlay;
    if (appearance && !appearance->faces.empty()) {
        const auto* suite = active_honor_filament_suite();
        if (!suite || suite->id != appearance->suite_id || appearance->geometry != m_geometry_id ||
            !m_semantic_source || !m_context || !m_canvas->SetCurrent(*m_context)) return false;
        const auto& mesh = m_semantic_source->mesh;
        FaceColorOverrides colors;
        colors.reserve(appearance->faces.size());
        for (const auto& face : appearance->faces) {
            if (face.index >= mesh.indices.size() || face.slot >= appearance->palette.size()) return false;
            colors.emplace_back(face.index, appearance->palette[face.slot]);
        }
        try {
            if (m_manual_corner_normals.size() != mesh.indices.size() * 3)
                m_manual_corner_normals = ModelPreviewNormals::corner_normals(mesh);
            overlay = std::make_unique<GLModel>();
            overlay->init_from(ModelPreviewGeometry::manual_color_geometry(mesh, m_manual_corner_normals, colors));
        } catch (const std::exception& error) {
            BOOST_LOG_TRIVIAL(warning) << "Honor mixed color preview: " << error.what();
            return false;
        }
    }
    if (m_honor_mix != appearance) ++m_color_trial_revision;
    m_honor_mix = std::move(appearance);
    m_honor_mix_model = std::move(overlay);
    m_color_trial->set_honor_mix_count(m_honor_mix ? m_honor_mix->requested_count : 0);
    if (m_canvas) m_canvas->Refresh(false);
    return true;
}

void ModelPreview3D::clear_external_3mf_filament_preview()
{
    if (m_external_filament_faces.empty()) return;
    m_external_filament_model.reset();
    m_external_filament_geometry.clear();
    m_external_filament_faces.clear();
    m_external_filament_colors.clear();
    ++m_color_trial_revision;
    m_canvas->Refresh(false);
}

bool ModelPreview3D::show_external_3mf_filament_preview(const nlohmann::json& runs, const External3mfFilamentDraft& draft)
{
    clear_external_3mf_filament_preview();
    if (!runs.is_array() || !draft.configuration || !m_context) return false;
    const auto& mesh = m_semantic_source ? m_semantic_source->mesh :
        m_region_editor->ready() ? m_region_editor->mesh() : m_pending_mesh;
    if (mesh.indices.empty()) return false;
    const auto* palette = draft.configuration->project_config.option<ConfigOptionStrings>("filament_colour");
    if (!palette) return false;
    std::vector<PreviewPalette::Color> colors(palette->values.size());
    for (const auto& [source, target] : draft.source_slots) {
        if (target < 0 || size_t(target) >= colors.size() || !AI::is_rgb_hex_color(palette->values[target]))
            return false;
        colors[target] = WorkbenchFilamentRecipes::color(palette->values[target]);
    }
    std::vector<uint8_t> faces;
    faces.reserve(mesh.indices.size());
    FaceColorOverrides overlay_colors;
    for (const auto& run : runs) {
        if (!run.is_array() || run.size() != 2 || !run[0].is_number_unsigned() || !run[1].is_number_integer())
            return false;
        const auto count = run[0].get<size_t>();
        const auto source = run[1].get<int>();
        const auto target = draft.source_slots.find(source - 1);
        if (!count || count > mesh.indices.size() - faces.size() || source < 1 ||
            target == draft.source_slots.end() || target->second < 0 || size_t(target->second) >= colors.size())
            return false;
        const auto begin = faces.size();
        faces.insert(faces.end(), count, uint8_t(target->second));
        if (draft.configuration->is_mixed_filament(size_t(target->second)))
            for (size_t face = begin; face < faces.size(); ++face)
                overlay_colors.emplace_back(face, colors[target->second]);
    }
    if (faces.size() != mesh.indices.size()) return false;
    if (!overlay_colors.empty()) {
        if (!m_canvas->SetCurrent(*m_context)) return false;
        try {
            if (m_manual_corner_normals.size() != mesh.indices.size() * 3)
                m_manual_corner_normals = ModelPreviewNormals::corner_normals(mesh);
            auto overlay = std::make_unique<GLModel>();
            overlay->init_from(ModelPreviewGeometry::manual_color_geometry(mesh, m_manual_corner_normals, overlay_colors));
            m_external_filament_model = std::move(overlay);
        } catch (const std::exception& error) {
            BOOST_LOG_TRIVIAL(warning) << "External 3MF mixed color preview: " << error.what();
            return false;
        }
    }
    m_external_filament_geometry = m_geometry_id;
    m_external_filament_faces = std::move(faces);
    m_external_filament_colors = std::move(colors);
    ++m_color_trial_revision;
    m_canvas->Refresh(false);
    return true;
}

bool ModelPreview3D::restore_applied_honor_mix(std::shared_ptr<const HonorSuiteMix> appearance)
{
    const auto* bundle = wxGetApp().preset_bundle;
    const auto* suite = active_honor_filament_suite();
    if (!appearance || !bundle || !suite || suite->id != appearance->suite_id ||
        appearance->geometry != m_geometry_id || appearance->suite_revision != suite->revision ||
        appearance->configuration_signature != PrinterFilamentConfig::capture(*bundle).signature) return false;
    auto restored = std::make_shared<HonorSuiteMix>(*appearance);
    restored->leaf_revision = leaf_edit_revision();
    if (!install_honor_mix(restored)) return false;
    m_applied_honor_mix = std::move(restored);
    return true;
}

void ModelPreview3D::accept_honor_mix()
{
    if (!m_honor_mix) return;
    auto applied = std::make_shared<HonorSuiteMix>(*m_honor_mix);
    applied->configuration.reset();
    applied->changes.clear();
    applied->project_references.clear();
    applied->affected_slots.clear();
    applied->configuration_signature = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature;
    m_honor_mix = m_applied_honor_mix = std::move(applied);
    m_honor_mix_notice = wxString::Format(_L("目标 %d 色 · 模型实际使用 %u 色 · 第 6 槽专供支撑"),
        m_honor_mix->requested_count, unsigned(m_honor_mix->used_colors));
}

std::set<size_t> ModelPreview3D::project_filament_references(bool protect_support)
{
    auto* plater = wxGetApp().plater();
    const auto* bundle = wxGetApp().preset_bundle;
    if (!plater || !bundle) return {};
    std::vector<const DynamicPrintConfig*> plates;
    auto& plate_list = plater->get_partplate_list();
    for (int i = 0; i < plate_list.get_plate_count(); ++i)
        plates.push_back(plate_list.get_plate(i)->config());
    const auto configuration = bundle->full_config();
    auto references = PrinterFilamentConfig::honor_suite_referenced_slots(plater->model(), plates,
        plater->model().objects.empty() ? nullptr : &configuration);
    if (protect_support)
        for (const auto* key : {"support_filament", "support_interface_filament"})
            if (const auto* slot = configuration.option<ConfigOptionInt>(key); slot && slot->value > 0)
                references.insert(size_t(slot->value - 1));
    return references;
}

void ModelPreview3D::request_honor_mix_preview(int count)
{
    const auto* suite = active_honor_filament_suite();
    const auto* bundle = wxGetApp().preset_bundle;
    if (!suite || !bundle || !m_semantic_source || !project_matching_valid()) return;
    const auto current = PrinterFilamentConfig::capture(*bundle);
    if (!current.ready || current.slots.size() < suite->physical_slots.size()) return;

    std::vector<size_t> bases;
    std::vector<PreviewPalette::Color> base_colors;
    for (size_t i = 0; i < suite->model_slot_count; ++i) {
        if (!current.slots[i].configured || !current.slots[i].compatible) return;
        bases.push_back(current.slots[i].slot);
        base_colors.push_back(WorkbenchFilamentRecipes::color(current.slots[i].color));
    }
    const auto* support = bundle->project_config.option<ConfigOptionInt>("support_filament");
    const auto* interface_filament = bundle->project_config.option<ConfigOptionInt>("support_interface_filament");
    const auto support_slot = suite->support_slot_index();
    if (!support || !interface_filament || !support_slot ||
        support->value != int(current.slots[*support_slot].slot + 1) ||
        interface_filament->value != support->value) return;

    std::vector<uint8_t> protected_faces(m_triangle_count);
    for (const auto& item : m_face_color_overrides)
        if (item.first < protected_faces.size()) protected_faces[item.first] = 1;
    const auto surface = workbench_surface_palette(false);
    if (surface.faces.size() != m_triangle_count) return;
    for (const auto& child : surface.subfaces)
        if (child.face_id < protected_faces.size()) protected_faces[child.face_id] = 1;
    if (m_color_blocks && honor_suite_v2_appearance_active()) {
        const auto& track = m_color_blocks->current();
        using Label = AI::SemanticColoring::Label;
        for (size_t i = 0; i < m_color_blocks->units.size(); ++i) {
            const auto& block = track.blocks[track.unit_blocks[i]];
            const auto label = block.semantic;
            const bool anatomy = label == Label::FaceSkin || label == Label::BodySkin || label == Label::Hair ||
                label == Label::Lips || label == Label::MouthInterior || label == Label::EyeSclera ||
                label == Label::Iris || label == Label::Eyebrow;
            const auto face = m_color_blocks->units[i].face;
            if (face < protected_faces.size() && (anatomy || block.status == PortraitColorBlocks::Status::ManualConfirmed))
                protected_faces[face] = 1;
        }
        for (const auto& component : m_color_blocks->protected_components)
            for (const auto face : component.faces)
                if (face < protected_faces.size()) protected_faces[face] = 1;
        for (const auto& item : m_color_blocks->face_overrides)
            if (item.face < protected_faces.size()) protected_faces[item.face] = 1;
    }
    if (m_portrait_shapes && m_portrait_shapes->surface_partition && !m_manual_cell_colors.empty())
        for (const auto& row : m_portrait_shapes->surface_partition->at("faces")) {
            const auto face = row.at("source_face_id").get<size_t>();
            if (face >= protected_faces.size()) continue;
            for (const auto& cell : row.at("cells"))
                if (m_manual_cell_colors.count(cell.at("id").get<std::string>())) {
                    protected_faces[face] = 1;
                    break;
                }
        }

    std::vector<size_t> base_binding;
    base_binding.reserve(surface.faces.size());
    for (size_t face = 0; face < surface.faces.size(); ++face) {
        const auto& entry = surface.faces[face];
        const auto slot = entry.preferred_slot.value_or(
            bases[PrinterFilamentPreview::nearest(entry.color, base_colors)]);
        base_binding.push_back(slot);
        if (std::find(bases.begin(), bases.end(), slot) == bases.end()) protected_faces[face] = 1;
    }
    std::set<size_t> child_slots;
    for (const auto& child : surface.subfaces)
        child_slots.insert(child.preferred_slot.value_or(bases[PrinterFilamentPreview::nearest(child.color, base_colors)]));

    const int minimum = int(suite->model_slot_count);
    m_color_trial->set_honor_mix_count(count);
    const auto task = m_honor_mix_tasks.begin(m_geometry_id);
    const auto reference = m_color_trial->capture_honor_mix_reference();
    auto request = std::make_shared<HonorSuiteMix>();
    request->geometry = m_geometry_id;
    request->suite_id = suite->id;
    request->suite_revision = suite->revision;
    request->configuration_signature = current.signature;
    request->project_references = project_filament_references();
    request->requested_count = count;
    request->leaf_revision = leaf_edit_revision();
    const auto revision = color_trial_revision();
    m_honor_mix_busy = true;
    m_honor_mix_notice = _L("正在计算荣耀套装叠色…");
    if (m_color_trial_changed) m_color_trial_changed(workbench_palette_color_count());
    wxWeakRef<ModelPreview3D> weak(this);
    const bool accepted = Presentation::background_tasks().submit(task,
        [request, draft = std::make_shared<PresetBundle>(*bundle), reference, minimum,
         bases = std::move(bases), base_binding = std::move(base_binding),
         protected_faces = std::move(protected_faces), child_slots = std::move(child_slots)]
        (const Presentation::TaskContext& context) mutable {
            const int count = request->requested_count;
            const auto basis = count > minimum ? reference(size_t(count)) : PreviewPalette::AutomaticColorBasis{};
            const bool has_reference = basis.valid() && basis.unit_source_slots.size() == base_binding.size();
            std::vector<double> area(has_reference ? basis.source_palette.size() : 0);
            if (has_reference) {
                for (size_t face = 0; face < base_binding.size(); ++face)
                    if (!protected_faces[face]) area[basis.unit_source_slots[face]] += basis.unit_area[face];
            }
            // Plan the palette the user asked for. Project references guard
            // publication, so those recipes cannot silently fill the draft.
            std::set<size_t> retained = child_slots;
            retained.insert(base_binding.begin(), base_binding.end());
            std::string error;
            const auto plan = WorkbenchFilamentRecipes::stage_honor_mix_targets(
                *draft, bases, has_reference ? basis.source_palette : std::vector<PreviewPalette::Color>{},
                area, size_t(count - minimum), error, retained);
            if (!plan) throw std::runtime_error(error.empty() ? "无法验证荣耀叠色配方" : error);
            request->affected_slots = WorkbenchFilamentRecipes::changed_project_slots(
                *draft, *plan->configuration, plan->changes);
            draft = plan->configuration;
            request->changes = plan->changes;
            std::array<size_t, size_t(EnforcerBlockerType::ExtruderMax)> rebound_slots {};
            for (size_t slot = 0; slot < rebound_slots.size(); ++slot) {
                int native = int(slot + 1);
                for (const auto& change : request->changes)
                    native = PrinterFilamentSlotRemap::remap(native, change);
                rebound_slots[slot] = size_t(native - 1);
            }
            std::set<size_t> used;
            for (const size_t slot : child_slots) used.insert(rebound_slots[slot]);
            for (size_t face = 0; face < base_binding.size(); ++face) {
                size_t slot = rebound_slots[base_binding[face]];
                if (has_reference && !protected_faces[face]) {
                    if ((face & 4095u) == 0 && context.canceled()) return std::shared_ptr<HonorSuiteMix>{};
                    if (const auto mix = plan->bindings[basis.unit_source_slots[face]]) {
                        slot = *mix;
                        request->faces.push_back({uint32_t(face), uint8_t(slot)});
                    }
                }
                used.insert(slot);
            }
            request->used_colors = used.size();
            request->palette.resize(draft->filament_presets.size());
            std::set<size_t> mixed_slots;
            for (const auto& face : request->faces) mixed_slots.insert(face.slot);
            for (const size_t slot : mixed_slots)
                request->palette[slot] = WorkbenchFilamentRecipes::color(
                    draft->project_config.opt_string("filament_colour", unsigned(slot)));
            request->configuration = std::move(draft);
            return request;
        }, [weak, task, request, revision](Presentation::TaskResult<std::shared_ptr<HonorSuiteMix>> result) {
            if (!weak || !weak->m_honor_mix_tasks.matches(task)) return;
            auto* self = weak.get();
            self->m_honor_mix_busy = false;
            const auto* live = wxGetApp().preset_bundle;
            const auto* suite = self->active_honor_filament_suite();
            const bool same_suite = live && suite && suite->id == request->suite_id &&
                suite->revision == request->suite_revision && self->m_geometry_id == request->geometry;
            if (result.canceled || !same_suite) {
                self->m_honor_mix_notice.clear();
            } else if (self->leaf_edit_revision() != request->leaf_revision ||
                self->color_trial_revision() != revision ||
                PrinterFilamentConfig::capture(*live).signature != request->configuration_signature ||
                project_filament_references() != request->project_references) {
                self->clear_honor_mix();
                if (self->project_matching_valid())
                    self->request_honor_mix_preview(request->requested_count);
                if (!self->m_honor_mix_busy && self->m_color_trial_changed)
                    self->m_color_trial_changed(self->workbench_palette_color_count());
                return;
            } else if (!result.value || !*result.value || !self->install_honor_mix(*result.value)) {
                self->m_honor_mix_notice = _L("叠色预览生成失败，已保留当前外观。");
            } else {
                if (request->faces.empty() && !self->m_applied_honor_mix &&
                    request->changes.empty() &&
                    request->configuration->project_config == live->project_config &&
                    request->configuration->filament_presets == live->filament_presets)
                    self->install_honor_mix({});
                self->m_color_trial->set_honor_mix_count(request->requested_count);
                self->m_honor_mix_notice = wxString::Format(_L("目标 %d 色 · 模型实际使用 %u 色 · 第 6 槽专供支撑"),
                    request->requested_count, unsigned(request->used_colors));
                if (request->blocked_by_project())
                    self->m_honor_mix_notice += _L("\n切片工程正在使用相关耗材或混色。请先处理对应模型，再应用。");
            }
            if (self->m_color_trial_changed) self->m_color_trial_changed(self->workbench_palette_color_count());
        }, Presentation::TaskPriority::Visible);
    if (!accepted) {
        m_honor_mix_busy = false;
        m_honor_mix_notice = _L("叠色预览暂时不可用，请重试。");
        if (m_color_trial_changed) m_color_trial_changed(workbench_palette_color_count());
    }
}

void ModelPreview3D::capture_printer_filament_restore_snapshot()
{
    if (m_printer_filament_restore || m_geometry_id.empty() || !m_color_trial) return;
    PrinterFilamentRestoreSnapshot snapshot;
    snapshot.color_blocks=m_color_blocks;
    snapshot.native_portrait_partition=m_native_portrait_partition;
    snapshot.geometry_id = m_geometry_id;
    snapshot.color_trial = m_color_trial->state();
    // Keep the in-memory source verbatim.  The trial must be able to restore
    // the exact automatic, printer, manual, or saved-card source after the
    // user leaves printer-filament preview.  Persistence normalizes a copy
    // below because dynamic saved-card indices are not stable on disk.
    snapshot.face_color_overrides = m_face_color_overrides;
    snapshot.automatic_face_colors = m_automatic_face_colors;
    snapshot.automatic_subface_colors = m_automatic_subface_colors;
    snapshot.saved_semantic_faces = m_saved_semantic_faces;
    snapshot.saved_semantic_subfaces = m_saved_semantic_subfaces;
    snapshot.portrait_shapes = m_portrait_shapes;
    snapshot.shapes_unlocked = m_shapes_unlocked;
    snapshot.leaf_edits = leaf_edit_metadata();
    m_printer_filament_restore = std::move(snapshot);
}

bool ModelPreview3D::restore_printer_filament_preview_source()
{
    if (!m_printer_filament_restore) return true;
    const auto target_state = m_color_trial ? m_color_trial->state() : ModelPreviewColorControls::State{};
    if (m_printer_filament_restore->geometry_id != m_geometry_id || !m_color_trial) {
        m_printer_filament_restore.reset();
        return false;
    }
    const auto& snapshot = *m_printer_filament_restore;

    m_color_blocks=snapshot.color_blocks;
    m_native_portrait_partition=snapshot.native_portrait_partition;
    m_face_color_overrides = snapshot.face_color_overrides;
    m_automatic_face_colors = snapshot.automatic_face_colors;
    m_automatic_subface_colors = snapshot.automatic_subface_colors;
    m_saved_semantic_faces = snapshot.saved_semantic_faces;
    m_saved_semantic_subfaces = snapshot.saved_semantic_subfaces;
    m_portrait_shapes = snapshot.portrait_shapes;
    m_shapes_unlocked = snapshot.shapes_unlocked;
    // Keep the source the user just selected (automatic, manual, or a saved
    // trial card). Only the appearance layers are restored from before the
    // printer application.
    m_color_trial_enabled = target_state.enabled;
    m_trial_palette = m_color_trial->colors();
    if (!snapshot.leaf_edits.is_null() && !restore_leaf_edits(snapshot.leaf_edits)) {
        m_printer_filament_restore.reset();
        return false;
    }
    if (!m_face_color_overrides.empty()) {
        if (!restore_beauty_face_colors(m_face_color_overrides)) {
            m_printer_filament_restore.reset();
            return false;
        }
    } else {
        m_manual_color_model.reset();
    }
    if (!rebuild_semantic_preview_from_color_blocks()) m_semantic_model.reset();
    if (m_canvas) m_canvas->Refresh(false);
    m_printer_filament_restore.reset();
    BOOST_LOG_TRIVIAL(info) << "AI restored pre-printer appearance: source="
        << m_color_trial->state().source << ", colors=" << m_trial_palette.size();
    return true;
}

bool ModelPreview3D::restore_printer_filament_input_source()
{
    if (!m_printer_filament_restore) return true;
    const auto snapshot = *m_printer_filament_restore;
    if (!m_color_trial || snapshot.geometry_id != m_geometry_id) {
        m_printer_filament_restore.reset();
        return false;
    }

    // Rebuild the color-control source as well as the appearance layers. The
    // normal source-switch path intentionally keeps the printer source
    // selected for display, but a second Apply must use the original model
    // colors as matching input.
    m_restoring_printer_input = true;
    m_suppress_semantic_change = true;
    m_color_trial->restore(snapshot.color_trial);
    m_suppress_semantic_change = false;
    m_restoring_printer_input = false;
    m_color_blocks=snapshot.color_blocks;
    m_native_portrait_partition=snapshot.native_portrait_partition;
    m_face_color_overrides = snapshot.face_color_overrides;
    m_automatic_face_colors = snapshot.automatic_face_colors;
    m_automatic_subface_colors = snapshot.automatic_subface_colors;
    m_saved_semantic_faces = snapshot.saved_semantic_faces;
    m_saved_semantic_subfaces = snapshot.saved_semantic_subfaces;
    m_portrait_shapes = snapshot.portrait_shapes;
    m_shapes_unlocked = snapshot.shapes_unlocked;
    if (!snapshot.leaf_edits.is_null() && !restore_leaf_edits(snapshot.leaf_edits)) {
        // A failed restore cannot be retried against a partially rebuilt
        // appearance. Drop the snapshot so a later trial cannot reuse stale
        // geometry-bound state.
        m_printer_filament_restore.reset();
        return false;
    }
    if (!m_face_color_overrides.empty()) {
        if (!restore_beauty_face_colors(m_face_color_overrides)) {
            m_printer_filament_restore.reset();
            return false;
        }
    } else {
        m_manual_color_model.reset();
    }
    if (!rebuild_semantic_preview_from_color_blocks()) m_semantic_model.reset();
    m_color_trial_enabled = m_color_trial->enabled();
    m_trial_palette = m_color_trial->colors();
    if (m_canvas) m_canvas->Refresh(false);
    m_printer_filament_restore.reset();
    return true;
}

bool ModelPreview3D::exit_printer_filament_trial()
{
    clear_honor_mix();
    if (!m_printer_filament_restore) return true;
    if (!m_color_trial || m_printer_filament_restore->geometry_id != m_geometry_id) {
        m_printer_filament_restore.reset();
        return false;
    }
    // Restore the source selection first while suppressing the normal source
    // callback.  The regular preview-source restore then reinstates the
    // captured appearance layers and releases the snapshot atomically.
    const auto source = m_printer_filament_restore->color_trial;
    m_suppress_semantic_change = true;
    m_color_trial->restore(source);
    m_suppress_semantic_change = false;
    return restore_printer_filament_preview_source();
}

nlohmann::json ModelPreview3D::printer_filament_restore_metadata() const
{
    if (!m_printer_filament_restore || m_printer_filament_restore->geometry_id != m_geometry_id) return {};
    const auto& snapshot = *m_printer_filament_restore;
    auto semantic = [&](const FaceColorOverrides& faces, const SubfaceColorOverrides& subfaces) {
        nlohmann::json result = {{"schema", "orca.semantic-result/v1"}, {"geometry_id", m_geometry_id},
            {"face_count", m_triangle_count}, {"faces", nlohmann::json::array()}, {"subfaces", nlohmann::json::array()}};
        for (const auto& item : faces) result["faces"].push_back({item.first, item.second});
        for (const auto& item : subfaces) result["subfaces"].push_back({item.face_id, item.path.depth, item.path.value, item.color});
        return result;
    };
    nlohmann::json result = {{"schema", "orca.printer-filament-restore/v1"}, {"geometry_id", m_geometry_id},
        {"color_trial", AI::ColorTrialPersistence::encode_workbench_trial(snapshot.color_trial, m_triangle_count, m_geometry_id)},
        {"face_color_intent", AI::SurfaceSelectionPersistence::encode_colors(snapshot.face_color_overrides, m_triangle_count, m_geometry_id)},
        {"semantic_result", semantic(snapshot.saved_semantic_faces, snapshot.saved_semantic_subfaces)},
        {"automatic_semantic_result", semantic(snapshot.automatic_face_colors, snapshot.automatic_subface_colors)},
        {"leaf_edits", snapshot.leaf_edits}, {"shapes_unlocked", snapshot.shapes_unlocked}};
    if (snapshot.portrait_shapes && snapshot.portrait_shapes->compatible(m_geometry_id, m_triangle_count)) {
        auto reference = PortraitShapeCache::save(*snapshot.portrait_shapes, boost::filesystem::path(Slic3r::data_dir()) / "cache");
        reference["model_sha256"] = AI::model_artifact_sha256(m_model_path);
        result["portrait_shape_reference"] = std::move(reference);
    }
    if(snapshot.color_blocks)result["portrait_color_blocks"]=PortraitColorBlocks::save(*snapshot.color_blocks,
        boost::filesystem::path(Slic3r::data_dir())/"cache"/"portrait-color-blocks");
    return result;
}

bool ModelPreview3D::apply_project_filament_palette(const std::vector<size_t>* bindings)
{
    capture_printer_filament_restore_snapshot();
    const auto before = m_color_trial->state();
    const bool honor_v2 = active_honor_filament_suite() && m_color_blocks &&
        m_color_blocks->strategy == PortraitColorBlocks::Strategy::ColorRegionMajorityV2;
    m_suppress_semantic_change = true;
    const bool applied = bindings ? m_color_trial->apply_project_filament_bindings(*bindings) : m_color_trial->apply_project_filament_palette();
    m_suppress_semantic_change = false;
    if (!applied) return false;
    if (!honor_v2) m_color_blocks.reset();
    m_selected_color_block.reset();
    const auto& palette = m_color_trial->project_colors();
    const auto after = m_color_trial->state();
    if (honor_v2 && m_color_blocks && !after.semantic_palette.empty()) {
        auto blocks = std::make_shared<PortraitColorBlocks::Result>(*m_color_blocks);
        if (!PortraitColorBlocks::remap_to_palette(*blocks, after.semantic_palette, true,
                blocks->role_slot_locks)) return false;
        m_color_blocks = std::move(blocks);
    }
    auto recolor = [&palette, &before, &after, bindings](auto& color) {
        const auto& target = bindings
            ? after.colors[PrinterFilamentPreview::nearest({color[0], color[1], color[2]}, before.colors)]
            : palette[PrinterFilamentPreview::nearest({color[0], color[1], color[2]}, palette)];
        for (size_t i = 0; i < 3; ++i) color[i] = target[i];
    };
    auto recolor_semantic = [&](auto& color) {
        if (bindings && !before.semantic_palette.empty()) {
            const auto& target = after.semantic_palette[PrinterFilamentPreview::nearest({color[0], color[1], color[2]}, before.semantic_palette)];
            for (size_t i = 0; i < 3; ++i) color[i] = target[i];
        } else recolor(color);
    };
    for (auto& item : m_face_color_overrides) recolor(item.second);
    for (auto& item : m_automatic_face_colors) recolor_semantic(item.second);
    for (auto& item : m_automatic_subface_colors) recolor_semantic(item.color);
    for (auto& item : m_manual_leaf_colors) recolor(item.second);
    for (auto& item : m_manual_cell_colors) recolor(item.second);
    if (m_portrait_shapes) {
        auto shapes = std::make_shared<PortraitShapeDetails>(*m_portrait_shapes);
        for (auto& item : shapes->cell_colors) recolor(item.second);
        m_portrait_shapes = std::move(shapes);
    }
    if (!m_face_color_overrides.empty() && !restore_beauty_face_colors(m_face_color_overrides)) return false;
    ++m_leaf_edit_revision;
    if (honor_v2) {
        if (!rebuild_semantic_preview_from_color_blocks()) return false;
    } else if (m_leaf_editing) refresh_leaf_colors();
    else m_semantic_model.reset();
    m_canvas->Refresh(false);
    return true;
}

bool ModelPreview3D::apply_project_filament_basis(bool physical_only)
{
    capture_printer_filament_restore_snapshot();
    const auto before = m_color_trial->state();
    m_suppress_semantic_change = true;
    const bool applied = m_color_trial->apply_project_filament_basis(physical_only);
    m_suppress_semantic_change = false;
    if (!applied) return false;

    m_color_blocks.reset();
    m_selected_color_block.reset();
    const auto after = m_color_trial->state();
    auto recolor = [&after](auto& color) {
        if (after.mapping_colors.empty() || after.colors.size() != after.mapping_colors.size()) return;
        const size_t target = PrinterFilamentPreview::nearest(
            {color[0], color[1], color[2]}, after.mapping_colors);
        if (target >= after.colors.size()) return;
        for (size_t channel = 0; channel < 3; ++channel) color[channel] = after.colors[target][channel];
    };
    for (auto& item : m_face_color_overrides) recolor(item.second);
    for (auto& item : m_automatic_face_colors) recolor(item.second);
    for (auto& item : m_automatic_subface_colors) recolor(item.color);
    for (auto& item : m_manual_leaf_colors) recolor(item.second);
    for (auto& item : m_manual_cell_colors) recolor(item.second);
    if (m_portrait_shapes) {
        auto shapes = std::make_shared<PortraitShapeDetails>(*m_portrait_shapes);
        for (auto& item : shapes->cell_colors) recolor(item.second);
        m_portrait_shapes = std::move(shapes);
    }
    if (!m_face_color_overrides.empty() && !restore_beauty_face_colors(m_face_color_overrides)) return false;
    ++m_leaf_edit_revision;
    if (m_leaf_editing) refresh_leaf_colors();
    else m_semantic_model.reset();
    m_canvas->Refresh(false);
    return true;
}

ModelPreview3D::WorkbenchSurfacePalette ModelPreview3D::workbench_surface_palette(
    bool include_honor_mix, bool staged_honor_mix) const
{
    WorkbenchSurfacePalette result;
    const auto& mesh = m_semantic_source ? m_semantic_source->mesh :
        m_region_editor->ready() ? m_region_editor->mesh() : m_pending_mesh;
    const auto trial = m_color_trial->state();
    const bool baked = m_baked_surface_paint && !trial.enabled;
    const auto& vertex = !baked && m_semantic_source ? m_semantic_source->vertex_colors :
        m_region_editor->ready() ? m_region_editor->vertex_colors() : m_pending_vertex_colors;
    if (mesh.indices.empty()) return result;

    std::map<size_t, size_t> honor_face_slots;
    std::map<std::tuple<size_t, uint8_t, uint8_t>, size_t> honor_subface_slots;
    if (trial.source == 1 && honor_suite_v2_appearance_active() &&
        trial.project_color_slots.size() == trial.colors.size()) {
        const auto& track = m_color_blocks->current();
        for (size_t unit_index = 0; unit_index < m_color_blocks->units.size(); ++unit_index) {
            if (unit_index >= track.unit_blocks.size() ||
                track.unit_blocks[unit_index] >= track.blocks.size()) continue;
            const auto& unit = m_color_blocks->units[unit_index];
            const auto slot = track.blocks[track.unit_blocks[unit_index]].display_slot;
            if (slot < 0 || size_t(slot) >= trial.project_color_slots.size()) continue;
            const size_t native_slot = trial.project_color_slots[size_t(slot)];
            if (unit.path.depth == 0) honor_face_slots[unit.face] = native_slot;
            else honor_subface_slots[{unit.face, unit.path.depth, unit.path.value}] = native_slot;
        }
        if (m_color_blocks->active == PortraitColorBlocks::Track::ProcessedFaceColor)
            for (const auto& overlay : m_color_blocks->face_overrides) {
                if (overlay.face >= track.unit_blocks.size() || overlay.slot >= trial.project_color_slots.size()) continue;
                if (track.blocks.at(track.unit_blocks[overlay.face]).status == PortraitColorBlocks::Status::ManualConfirmed) continue;
                honor_face_slots[overlay.face] = trial.project_color_slots[overlay.slot];
            }
    }
    auto preferred_target = [&trial](const PreviewPalette::Color& color) -> std::optional<size_t> {
        if (trial.source != 1) return {};
        const uint32_t key = PrinterFilamentPreview::rgb8(color);
        std::optional<size_t> matched_slot;
        for (const auto& item : {std::make_pair(&trial.colors, &trial.project_color_slots),
                                 std::make_pair(&trial.semantic_palette, &trial.project_semantic_slots)}) {
            for (size_t index = 0; index < item.first->size() && index < item.second->size(); ++index)
                if (PrinterFilamentPreview::rgb8((*item.first)[index]) == key) {
                    const size_t slot = (*item.second)[index];
                    if (matched_slot && *matched_slot != slot) return {};
                    matched_slot = slot;
                }
        }
        return matched_slot;
    };
    auto map_source = [&trial](const PreviewPalette::Color& source) {
        WorkbenchSurfaceColor mapped {source, {}};
        if (!trial.enabled || trial.mapping_colors.empty() || trial.mapping_colors.size() != trial.colors.size())
            return mapped;
        const size_t index = PrinterFilamentPreview::nearest(source, trial.mapping_colors);
        if (index >= trial.colors.size()) return mapped;
        mapped.color = trial.colors[index];
        if (trial.source == 1 && index < trial.project_color_slots.size())
            mapped.preferred_slot = trial.project_color_slots[index];
        return mapped;
    };

    result.faces.reserve(mesh.indices.size());
    const bool external = !trial.enabled && m_external_filament_geometry == m_geometry_id &&
        m_external_filament_faces.size() == mesh.indices.size();
    for (size_t face = 0; face < mesh.indices.size(); ++face) {
        if (external) {
            const size_t slot = m_external_filament_faces[face];
            result.faces.push_back({m_external_filament_colors[slot], slot});
            continue;
        }
        PreviewPalette::Color color {.7f, .7f, .7f};
        if (!baked && m_semantic_source && m_semantic_source->face_colors.size() == mesh.indices.size()) {
            const auto& rgba = m_semantic_source->face_colors[face];
            color = {rgba[0], rgba[1], rgba[2]};
        } else if (vertex.size() == mesh.vertices.size()) {
            color = {0.f, 0.f, 0.f};
            for (const int point : mesh.indices[face])
                for (size_t channel = 0; channel < 3; ++channel)
                    color[channel] += vertex[size_t(point)][channel] / 3.f;
        }
        result.faces.push_back(map_source(color));
    }
    // Same source slots as the sparse preview. Keep the physical channel
    // identity even for duplicate filament colors. Explicit edits win below.
    if (region_colors_active())
        m_region_colors->for_each(trial, [&](size_t face, const auto& color, auto slot) {
            result.faces.at(face) = {color, slot};
        });
    for (const auto& item : import_face_color_overrides(true)) {
        if (item.first >= result.faces.size()) {
            result.faces.clear();
            result.subfaces.clear();
            return result;
        }
        const auto fixed = honor_face_slots.find(item.first);
        result.faces[item.first] = {item.second, fixed == honor_face_slots.end()
            ? preferred_target(item.second) : std::optional<size_t>(fixed->second)};
    }
    for (const auto& item : import_subface_color_overrides(true)) {
        if (item.face_id >= result.faces.size()) {
            result.faces.clear();
            result.subfaces.clear();
            return result;
        }
        const auto fixed = honor_subface_slots.find({item.face_id, item.path.depth, item.path.value});
        result.subfaces.push_back({{item.color, fixed == honor_subface_slots.end()
                ? preferred_target(item.color) : std::optional<size_t>(fixed->second)},
            item.face_id, item.path.depth, item.path.value});
    }
    if (include_honor_mix && m_honor_mix && m_honor_mix->geometry == m_geometry_id &&
        m_honor_mix->leaf_revision == leaf_edit_revision()) {
        if (staged_honor_mix) {
            const auto move_slot = [&](WorkbenchSurfaceColor& surface) {
                if (!surface.preferred_slot) return;
                int native = int(*surface.preferred_slot + 1);
                for (const auto& change : m_honor_mix->changes)
                    native = PrinterFilamentSlotRemap::remap(native, change);
                surface.preferred_slot = size_t(native - 1);
            };
            for (auto& face : result.faces) move_slot(face);
            for (auto& child : result.subfaces) move_slot(child);
        }
        for (const auto& face : m_honor_mix->faces)
            result.faces[face.index] = {m_honor_mix->palette[face.slot], size_t(face.slot)};
    }
    return result;
}

ModelPreview3D::FaceColorOverrides ModelPreview3D::printer_filament_export_faces() const
{
    auto result = import_face_color_overrides(true);
    const auto trial = m_color_trial->state();
    if (trial.source == 2 && trial.suite_id == "honor.people.six" && !trial.suite_fallback_reason.empty()) {
        const auto surface = workbench_surface_palette();
        result.clear(); result.reserve(surface.faces.size());
        for (size_t face = 0; face < surface.faces.size(); ++face) result.emplace_back(face, surface.faces[face].color);
        return result;
    }
    if (trial.source != 1 || !project_matching_valid()) return result;
    if (region_colors_active())
        m_region_colors->for_each(trial, [&](size_t face, const auto& color, auto) {
            result.emplace_back(face, color);
        });
    const auto& mesh = m_semantic_source ? m_semantic_source->mesh :
        m_region_editor->ready() ? m_region_editor->mesh() : m_pending_mesh;
    const auto& vertex = m_semantic_source ? m_semantic_source->vertex_colors :
        m_region_editor->ready() ? m_region_editor->vertex_colors() : m_pending_vertex_colors;
    std::unordered_set<size_t> assigned;
    for (const auto& item : result) assigned.insert(item.first);
    for (size_t face = 0; face < mesh.indices.size(); ++face) {
        if (assigned.count(face)) continue;
        PreviewPalette::Color color{.7f, .7f, .7f};
        if (m_semantic_source && m_semantic_source->face_colors.size() == mesh.indices.size()) {
            const auto& rgba = m_semantic_source->face_colors[face];
            color = {rgba[0], rgba[1], rgba[2]};
        } else if (vertex.size() == mesh.vertices.size()) {
            color = {0.f, 0.f, 0.f};
            for (const int v : mesh.indices[face]) for (size_t c = 0; c < 3; ++c) color[c] += vertex[size_t(v)][c] / 3.f;
        }
        result.emplace_back(face, trial.colors[PrinterFilamentPreview::nearest(color, trial.mapping_colors)]);
    }
    return result;
}

bool ModelPreview3D::restore_beauty_face_colors(const FaceColorOverrides& colors)
{
    if (!m_has_model || !m_context || !m_canvas->SetCurrent(*m_context)) return false;
    try {
        const indexed_triangle_set* mesh = m_semantic_source ? &m_semantic_source->mesh :
            m_region_editor->ready() ? &m_region_editor->mesh() :
            current_region_preparation() ? &m_region_preparation->mesh :
            !m_pending_mesh.indices.empty() ? &m_pending_mesh : nullptr;
        if (!mesh) return false;
        std::unique_ptr<GLModel> model;
        if (!colors.empty()) {
            if (m_manual_corner_normals.size() != mesh->indices.size() * 3)
                m_manual_corner_normals = ModelPreviewNormals::corner_normals(*mesh);
            auto geometry = ModelPreviewGeometry::manual_color_geometry(*mesh, m_manual_corner_normals, colors);
            model = std::make_unique<GLModel>();
            model->init_from(std::move(geometry));
        }
        m_face_color_overrides = colors;
        m_manual_color_model = std::move(model);
        m_canvas->Refresh(false);
        return true;
    } catch (const std::exception& error) {
        BOOST_LOG_TRIVIAL(warning) << "Manual color preview failed: " << error.what();
        return false;
    }
}

struct ModelPreview3D::BeautyPaintInput {
    std::shared_ptr<const AI::VertexColorRegionEditor> editor;
    BeautySurfacePaint paint;
    std::shared_ptr<const BeautySurfacePaint::Snapshot> committed;
    std::unique_ptr<BeautySurfacePaint::View> view;
    BeautySurfacePaint::Pick pick;
    std::optional<size_t> slot;
    float edge_limit {0.f};
    bool base_visible {false};
    bool dragging {false}, changed {false}, needs_upload {false};
    std::vector<std::unique_ptr<GLModel>> models;

    BeautyPaintInput(std::shared_ptr<const AI::VertexColorRegionEditor> source,
                     const AI::ModelMatchedColors& entry)
        : editor(std::move(source)), paint(editor->mesh(), entry),
          committed(std::make_shared<const BeautySurfacePaint::Snapshot>())
    {}

    void apply(const BeautySurfacePaint::Footprint& footprint)
    {
        if (paint.paint(*view, footprint, edge_limit, pick, slot, base_visible))
            changed = needs_upload = true;
    }

    void restore(const std::shared_ptr<const BeautySurfacePaint::Snapshot>& state)
    {
        paint.restore(*state);
        committed = state;
        changed = dragging = false;
        needs_upload = true;
    }
};

void ModelPreview3D::prepare_beauty_surface_paint(const AI::ModelMatchedColors& entry)
{
    end_beauty_surface_paint();
    m_beauty_paint_entry = entry;
    ensure_region_editor(false);
}

void ModelPreview3D::end_beauty_surface_paint()
{
    m_beauty_paint_slot.reset();
    m_beauty_paint_entry.reset();
    m_beauty_paint_input.reset();
    if (m_canvas) m_canvas->Refresh(false);
}

std::vector<PrinterFilamentPreview::NativeColorSlot> ModelPreview3D::beauty_surface_palette() const
{
    return m_beauty_paint_entry ? BeautySurfacePaint::paintable_slots(*m_beauty_paint_entry)
                               : std::vector<PrinterFilamentPreview::NativeColorSlot>{};
}

bool ModelPreview3D::ensure_beauty_surface_paint()
{
    if (m_beauty_paint_input) return true;
    if (!m_beauty_paint_entry || !ensure_region_editor(false) || cell_editing()) return false;
    const auto& editor = m_leaf_editing ? m_leaf_editing->canonical_editor : m_region_editor;
    try {
        m_beauty_paint_input = std::make_shared<BeautyPaintInput>(editor, *m_beauty_paint_entry);
    } catch (const std::exception& error) {
        BOOST_LOG_TRIVIAL(warning) << "Beauty paint preparation failed: " << error.what();
        show_region_preparation_status(_L("无法准备当前模型的表面涂色。"));
        return false;
    }
    return true;
}

bool ModelPreview3D::beauty_surface_paint_dirty() const
{
    return m_beauty_paint_input && !m_beauty_paint_input->committed->triangles_to_split.empty();
}

std::shared_ptr<const BeautyPaintGeometry> ModelPreview3D::beauty_paint_geometry() const
{
    return beauty_surface_paint_dirty() && !m_beauty_paint_input->dragging
        ? std::make_shared<const BeautyPaintGeometry>(m_beauty_paint_input->paint.geometry()) : nullptr;
}

bool ModelPreview3D::begin_beauty_paint_drag()
{
    const bool erase = m_selection_gesture == SelectionGesture::LassoErase ||
        m_selection_gesture == SelectionGesture::BrushErase;
    if ((!erase && !m_beauty_paint_slot) || !ensure_beauty_surface_paint()) return false;
    auto& input = *m_beauty_paint_input;
    try {
        if (!input.view) {
            const int width = edit_view_width(), height = std::max(1, m_canvas->GetClientSize().y);
            const auto base = m_round_base_preview.layout(m_geometry_id, m_bounds);
            const auto& bounds = base ? base->bounds : m_bounds;
            const double radius = std::max(0.001, 0.5 * bounds.size().norm());
            const double half_height = fitted_half_height(bounds, width, height);
            const double units_per_pixel = 2.0 * half_height / height;
            Transform3d view = Geometry::translation_transform(Vec3d(m_pan_x * radius, m_pan_y * radius, -3 * radius)) *
                view_rotation() * Geometry::translation_transform(-bounds.center());
            if (base) view = view * base->body_transform;
            const Transform3d inverse = view.inverse();
            const Vec3d direction = inverse.linear() * -Vec3d::UnitZ();
            const auto project = [view, width, height, units_per_pixel](const Vec3f& point) {
                const Vec3d p = view * point.cast<double>();
                return Vec3d(p.x() / units_per_pixel + 0.5 * width, 0.5 * height - p.y() / units_per_pixel, p.z());
            };
            input.pick = [inverse, direction, base, width, height, units_per_pixel, editor = input.editor](const Vec2d& p)
                -> std::optional<size_t> {
                const Vec3d origin = inverse * Vec3d((p.x() - 0.5 * width) * units_per_pixel,
                    (0.5 * height - p.y()) * units_per_pixel, 0);
                const auto hit = pick_edit_surface(*editor, origin, direction, base);
                return hit ? std::optional<size_t>(hit->face) : std::nullopt;
            };
            const double scale = view.linear().colwise().norm().maxCoeff();
            input.edge_limit = float(FromDIP(2) * units_per_pixel / scale);
            input.base_visible = bool(base);
            input.view = std::make_unique<BeautySurfacePaint::View>(input.editor->mesh(), project, width, height);
        }
        input.slot = erase ? std::nullopt : m_beauty_paint_slot;
        input.dragging = true;
        if (!lasso_gesture(m_selection_gesture))
            input.apply(BeautySurfacePaint::Footprint(m_stroke.back(), m_stroke.back(), m_brush_radius));
        return true;
    } catch (const std::exception& error) {
        input.restore(input.committed);
        BOOST_LOG_TRIVIAL(warning) << "Beauty paint could not start: " << error.what();
        show_region_preparation_status(_L("本次涂色未开始，请缩小范围后重试。"));
        return false;
    }
}

void ModelPreview3D::advance_beauty_paint_drag()
{
    if (!m_beauty_paint_input || !m_beauty_paint_input->dragging ||
        lasso_gesture(m_selection_gesture) || m_stroke.size() < 2) return;
    auto& input = *m_beauty_paint_input;
    try {
        input.apply(BeautySurfacePaint::Footprint(m_stroke[m_stroke.size() - 2], m_stroke.back(), m_brush_radius));
    } catch (const std::exception& error) {
        input.restore(input.committed);
        BOOST_LOG_TRIVIAL(warning) << "Beauty paint could not continue: " << error.what();
        show_region_preparation_status(_L("本次涂色已撤回，请缩小范围后重试。"));
    }
}

void ModelPreview3D::commit_beauty_paint_drag()
{
    if (!m_beauty_paint_input || !m_beauty_paint_input->dragging) return;
    auto& input = *m_beauty_paint_input;
    const auto before = input.committed;
    try {
        if (lasso_gesture(m_selection_gesture)) {
            const auto outline = selection_outline();
            if (outline.size() >= 3) input.apply(BeautySurfacePaint::Footprint(outline));
        } else {
            advance_beauty_paint_drag();
        }
        input.dragging = false;
        m_drawing_selection = false;
        if (!input.changed) return;
        input.changed = false;
        const auto after = std::make_shared<const BeautySurfacePaint::Snapshot>(input.paint.snapshot());
        if (*after == *before) return;
        input.committed = after;
        const auto restore = [this, owner = std::weak_ptr<BeautyPaintInput>(m_beauty_paint_input)](auto state) {
            return [this, owner, state] {
                const auto target = owner.lock();
                if (!target || m_beauty_paint_input != target || target->dragging) return false;
                target->restore(state);
                m_canvas->Refresh(false);
                return true;
            };
        };
        if (m_beauty_paint_history_commit) m_beauty_paint_history_commit(restore(before), restore(after));
    } catch (const std::exception& error) {
        input.restore(before);
        BOOST_LOG_TRIVIAL(warning) << "Beauty paint commit failed: " << error.what();
        show_region_preparation_status(_L("本次涂色已撤回，请缩小范围后重试。"));
    }
}

void ModelPreview3D::cancel_beauty_paint_drag()
{
    if (!m_beauty_paint_input || !m_beauty_paint_input->dragging) return;
    auto& input = *m_beauty_paint_input;
    if (input.changed) input.restore(input.committed);
    input.dragging = false;
    if (m_canvas) m_canvas->Refresh(false);
}

void ModelPreview3D::invalidate_beauty_paint_view()
{
    if (!m_beauty_paint_input) return;
    if (m_drawing_selection) finish_drag();
    m_beauty_paint_input->view.reset();
    m_beauty_paint_input->pick = {};
}

void ModelPreview3D::sample_beauty_surface(const Vec3d& origin, const Vec3d& direction,
    const std::optional<WorkbenchRoundBaseLayout>& base)
{
    if (!m_eyedropper || !ensure_beauty_surface_paint()) return;
    const auto& input = *m_beauty_paint_input;
    if (const auto hit = pick_edit_surface(*input.editor, origin, direction, base)) {
        const Vec3f point = (origin + hit->distance * direction).cast<float>();
        if (const auto slot = input.paint.slot_at(hit->face, point)) m_eyedropper(*slot);
    }
}

void ModelPreview3D::render_beauty_surface_paint(GLShaderProgram* shader)
{
    if (!m_beauty_paint_input) return;
    auto& input = *m_beauty_paint_input;
    if (input.needs_upload) {
        input.needs_upload = false;
        input.models.clear();
        std::map<RGBA, GLModel::Geometry> layers;
        input.paint.visit_paint([&layers](const auto& vertices, const RGBA& color) {
            auto& geometry = layers[color];
            const Vec3f normal = (vertices[1] - vertices[0]).cross(vertices[2] - vertices[0]).normalized();
            const auto first = unsigned(geometry.vertices_count());
            for (const auto& vertex : vertices) geometry.add_vertex(vertex, normal);
            geometry.add_triangle(first, first + 1, first + 2);
        });
        for (auto& [color, geometry] : layers) {
            auto model = std::make_unique<GLModel>();
            model->init_from(std::move(geometry));
            model->set_color(ColorRGBA(color[0], color[1], color[2], 1.f));
            input.models.push_back(std::move(model));
        }
    }
    if (input.models.empty()) return;
    shader->set_uniform("use_uniform_color", true);
    shader->set_uniform("preview_texture_enabled", false);
    shader->set_uniform("preview_color_count", 0);
    glsafe(::glEnable(GL_POLYGON_OFFSET_FILL));
    glsafe(::glPolygonOffset(-1.f, -1.f));
    for (const auto& model : input.models) model->render(shader);
    glsafe(::glDisable(GL_POLYGON_OFFSET_FILL));
}

void ModelPreview3D::render_beauty_paint_feedback(GLShaderProgram* shader)
{
    const double width = edit_view_width(), height = std::max(1, m_canvas->GetClientSize().y);
    const bool lasso = lasso_gesture(m_selection_gesture);
    std::vector<Vec2d> path;
    if (lasso) {
        path = selection_outline();
    } else {
        constexpr unsigned segments = 48;
        for (unsigned i = 0; i < segments; ++i) {
            const double angle = (6.283185307179586 / segments) * i;
            path.emplace_back(m_stroke.back() + m_brush_radius * Vec2d(std::cos(angle), std::sin(angle)));
        }
    }
    if (path.size() < 2) return;

    const auto add = [&](GLModel::Geometry& geometry, const Vec2d& p) {
        geometry.add_vertex(Vec3f(float(2 * p.x() / width - 1), float(1 - 2 * p.y() / height), 0.f),
                            Vec3f(0.f, 0.f, 1.f));
    };
    const auto render = [&](GLModel::Geometry geometry, const ColorRGBA& color) {
        if (geometry.is_empty()) return;
        GLModel model;
        model.init_from(std::move(geometry));
        model.set_color(color);
        model.render(shader);
    };
    const auto stroke = [&](double thickness, const ColorRGBA& color) {
        GLModel::Geometry geometry;
        for (size_t i = 0; i < path.size(); ++i) {
            const auto& a = path[i];
            const auto& b = path[(i + 1) % path.size()];
            const Vec2d delta = b - a;
            if (delta.squaredNorm() < 1e-10) continue;
            const Vec2d offset = Vec2d(-delta.y(), delta.x()).normalized() * (0.5 * thickness);
            const auto first = unsigned(geometry.vertices_count());
            add(geometry, a - offset); add(geometry, a + offset);
            add(geometry, b + offset); add(geometry, b - offset);
            geometry.add_triangle(first, first + 1, first + 2);
            geometry.add_triangle(first, first + 2, first + 3);
        }
        render(std::move(geometry), color);
    };

    const bool depth = ::glIsEnabled(GL_DEPTH_TEST), cull = ::glIsEnabled(GL_CULL_FACE);
    const bool blend = ::glIsEnabled(GL_BLEND);
    GLint src_rgb, dst_rgb, src_alpha, dst_alpha;
    glsafe(::glGetIntegerv(GL_BLEND_SRC_RGB, &src_rgb));
    glsafe(::glGetIntegerv(GL_BLEND_DST_RGB, &dst_rgb));
    glsafe(::glGetIntegerv(GL_BLEND_SRC_ALPHA, &src_alpha));
    glsafe(::glGetIntegerv(GL_BLEND_DST_ALPHA, &dst_alpha));
    glsafe(::glDisable(GL_DEPTH_TEST));
    glsafe(::glDisable(GL_CULL_FACE));
    glsafe(::glEnable(GL_BLEND));
    glsafe(::glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
    shader->start_using();
    shader->set_uniform("view_model_matrix", Transform3d::Identity());
    shader->set_uniform("projection_matrix", Transform3d::Identity());
    shader->set_uniform("view_normal_matrix", Matrix3d(Matrix3d::Identity()));
    shader->set_uniform("use_uniform_color", true);
    shader->set_uniform("preview_texture_enabled", false);
    shader->set_uniform("preview_color_count", 0);
    shader->set_uniform("preview_lighting", false);
    shader->set_uniform("preview_unlit_overlay", true);
    shader->set_uniform("gray_view", false);
    if (lasso && path.size() >= 3) {
        Polygon poly;
        for (const auto& p : path) poly.points.emplace_back(scaled(p.x()), scaled(p.y()));
        GLModel::Geometry fill;
        const auto triangles = triangulate_expolygons_2d(union_ex(Polygons{std::move(poly)}, pftEvenOdd));
        for (size_t i = 0; i + 2 < triangles.size(); i += 3) {
            add(fill, triangles[i]); add(fill, triangles[i + 1]); add(fill, triangles[i + 2]);
            fill.add_triangle(unsigned(i), unsigned(i + 1), unsigned(i + 2));
        }
        render(std::move(fill), ColorRGBA(0.28f, 0.56f, 1.f, 0.22f));
    }
    stroke(FromDIP(lasso ? 4 : 3), ColorRGBA(0.06f, 0.09f, 0.14f, 1.f));
    stroke(FromDIP(lasso ? 2 : 1), ColorRGBA(0.94f, 0.97f, 1.f, 1.f));
    shader->stop_using();
    glsafe(::glBlendFuncSeparate(src_rgb, dst_rgb, src_alpha, dst_alpha));
    if (!blend) glsafe(::glDisable(GL_BLEND));
    if (cull) glsafe(::glEnable(GL_CULL_FACE));
    if (depth) glsafe(::glEnable(GL_DEPTH_TEST));
}

std::optional<AI::VertexColorRegionEditor::SurfaceHit> ModelPreview3D::pick_edit_surface(
    const AI::VertexColorRegionEditor& editor, const Vec3d& origin, const Vec3d& direction,
    const std::optional<WorkbenchRoundBaseLayout>& base)
{
    const auto hit = editor.pick_surface(origin, direction);
    if (!hit || !base) return hit;

    const Vec3d start = base->body_transform * origin - base->base_transform.translation();
    double enter_distance = 0.0;
    double exit_distance = hit->distance;
    constexpr double epsilon = 1e-10;
    if (std::abs(direction.z()) > epsilon) {
        const double bottom = -start.z() / direction.z();
        const double top = (base->height - start.z()) / direction.z();
        enter_distance = std::max(enter_distance, std::min(bottom, top));
        exit_distance = std::min(exit_distance, std::max(bottom, top));
    } else if (start.z() < 0.0 || start.z() > base->height) return hit;

    const double a = direction.head<2>().squaredNorm();
    const double c = start.head<2>().squaredNorm() - base->radius * base->radius;
    if (a > epsilon) {
        const double b = start.head<2>().dot(direction.head<2>());
        const double discriminant = b * b - a * c;
        if (discriminant < 0.0) return hit;
        const double root = std::sqrt(discriminant);
        enter_distance = std::max(enter_distance, (-b - root) / a);
        exit_distance = std::min(exit_distance, (-b + root) / a);
    } else if (c > 0.0) return hit;
    return enter_distance <= exit_distance && enter_distance < hit->distance ? std::nullopt : hit;
}

ModelPreview3D::BeautyPaintResult ModelPreview3D::paint_beauty_faces(
    const std::vector<size_t>& faces, const RGBA& color, size_t native_slot, const AI::ModelMatchedColors& matched)
{
    BeautyPaintResult painted;
    if (!m_beauty_view || !m_region_editor->ready() || selection_busy() || semantic_processing() ||
        !same_stamp(m_model_stamp, file_stamp(m_model_path))) return painted;
    auto selection = selection_state();
    selection.selected.assign(editing_face_count(), 0);
    for (size_t face : faces) if (face < selection.selected.size()) selection.selected[face] = 1;
    constrain_shape_selection(selection);
    const std::array<float, 3> target {color[0], color[1], color[2]};
    if (!m_leaf_editing) {
        for (size_t face : faces) {
            if (face >= selection.selected.size() || !selection.selected[face] ||
                (face < selection.protected_faces.size() && selection.protected_faces[face])) continue;
            const auto slot = beauty_surface_slot(matched, face);
            if (slot && *slot != native_slot) painted.faces.push_back(face);
        }
        if (painted.faces.empty()) return painted;
        std::sort(painted.faces.begin(), painted.faces.end());
        painted.faces.erase(std::unique(painted.faces.begin(), painted.faces.end()), painted.faces.end());
        const auto result = paint_beauty_face_colors(m_face_color_overrides, selection, painted.faces, target);
        if (result.changed && !restore_beauty_face_colors(result.colors)) return {};
        painted.changed = painted.faces.size();
        return painted;
    }
    // Arbitrary contour cells do not have a representation in the existing
    // applied-printer-filament-match schema. Keep this P0 path read-only until
    // it can preserve a native slot without inventing a new external format.
    if (cell_editing()) return painted;
    const auto eligible = paint_beauty_face_colors({}, selection, faces, target);
    if (!eligible.changed || !m_semantic_source || !m_context || !m_canvas->SetCurrent(*m_context)) return painted;
    auto colors = m_manual_leaf_colors;
    for (const auto& item : eligible.colors) {
        const auto& key = m_leaf_editing->keys[item.first];
        const auto slot = beauty_surface_slot(matched, key.source_face_id, key.depth, key.path);
        if (!slot || *slot == native_slot) continue;
        colors[key] = target;
        if (key.depth == 0) painted.faces.push_back(key.source_face_id);
        else painted.subfaces.push_back({key.source_face_id, key.depth, key.path, native_slot});
    }
    painted.changed = painted.faces.size() + painted.subfaces.size();
    if (!painted.changed) return {};
    AI::BeautyLeafEdits::capture(*m_leaf_editing, m_portrait_shapes->locks, colors, selection_state());
    m_manual_leaf_colors = std::move(colors);
    ++m_leaf_edit_revision;
    refresh_leaf_colors();
    return painted;
}

ModelPreview3D::BeautyPaintResult ModelPreview3D::restore_beauty_region(
    const std::vector<size_t>& faces, const FaceColorOverrides& baseline_faces,
    const nlohmann::json& baseline_leaf_edits, const AI::ModelMatchedColors& matched,
    const AI::ModelMatchedColors& baseline_slots)
{
    BeautyPaintResult restored;
    if (!m_beauty_view || !m_region_editor->ready() || selection_busy() || semantic_processing() ||
        !same_stamp(m_model_stamp, file_stamp(m_model_path))) return restored;
    auto selection = selection_state();
    selection.selected.assign(editing_face_count(), 0);
    for (size_t face : faces) if (face < selection.selected.size()) selection.selected[face] = 1;
    constrain_shape_selection(selection);
    auto eligible = [&](size_t face) {
        return face < selection.selected.size() && selection.selected[face] &&
            (face >= selection.protected_faces.size() || !selection.protected_faces[face]);
    };
    const auto restore_override = [](auto& colors, const auto& baseline, const auto& key) {
        const auto source = baseline.find(key);
        const auto existing = colors.find(key);
        if (source == baseline.end()) {
            if (existing == colors.end()) return false;
            colors.erase(existing);
        } else {
            if (existing != colors.end() && existing->second == source->second) return false;
            colors[key] = source->second;
        }
        return true;
    };
    const auto slot_changed = [&](size_t face, uint8_t depth, uint8_t path) {
        return beauty_surface_slot(matched, face, depth, path) !=
               beauty_surface_slot(baseline_slots, face, depth, path);
    };

    if (!m_leaf_editing) {
        std::map<size_t, std::array<float, 3>> current(
            m_face_color_overrides.begin(), m_face_color_overrides.end());
        const std::map<size_t, std::array<float, 3>> baseline(
            baseline_faces.begin(), baseline_faces.end());
        for (size_t face : faces) {
            if (!eligible(face)) continue;
            if (restore_override(current, baseline, face) || slot_changed(face, 0, 0))
                restored.faces.push_back(face);
        }
        std::sort(restored.faces.begin(), restored.faces.end());
        restored.faces.erase(std::unique(restored.faces.begin(), restored.faces.end()), restored.faces.end());
        if (restored.faces.empty()) return restored;
        FaceColorOverrides colors(current.begin(), current.end());
        if (!restore_beauty_face_colors(colors)) return {};
        restored.changed = restored.faces.size();
        return restored;
    }
    if (cell_editing() || !m_portrait_shapes) return restored;

    std::map<AI::BeautyLeafKey, AI::SemanticColoring::Color> baseline;
    try {
        if (!baseline_leaf_edits.is_null() && !baseline_leaf_edits.empty())
            baseline = AI::BeautyLeafEdits::decode(
                baseline_leaf_edits, *m_leaf_editing, m_portrait_shapes->locks).colors;
    } catch (const std::exception& error) {
        BOOST_LOG_TRIVIAL(warning) << "Beauty entry-color restore rejected: " << error.what();
        return restored;
    }
    auto colors = m_manual_leaf_colors;
    for (size_t face : faces) {
        if (!eligible(face) || face >= m_leaf_editing->keys.size()) continue;
        const auto& key = m_leaf_editing->keys[face];
        if (!restore_override(colors, baseline, key) && !slot_changed(key.source_face_id, key.depth, key.path))
            continue;
        if (key.depth == 0) restored.faces.push_back(key.source_face_id);
        else restored.subfaces.push_back({key.source_face_id, key.depth, key.path, 0});
    }
    restored.changed = restored.faces.size() + restored.subfaces.size();
    if (!restored.changed) return restored;
    AI::BeautyLeafEdits::capture(*m_leaf_editing, m_portrait_shapes->locks, colors, selection_state());
    m_manual_leaf_colors = std::move(colors);
    ++m_leaf_edit_revision;
    refresh_leaf_colors();
    return restored;
}

bool ModelPreview3D::restore_portrait_color_blocks(std::shared_ptr<const PortraitColorBlocks::Result> blocks,bool refresh)
{
    if(blocks && (blocks->geometry_id!=m_geometry_id || blocks->face_count!=m_triangle_count))return false;
    if (blocks && (blocks->algorithm_version != PortraitColorBlocks::portrait_postprocess_algorithm_version ||
        !blocks->native_partition_identity || !m_native_portrait_partition ||
        blocks->native_partition_identity->partition_digest != m_native_portrait_partition->partition_digest)) return false;
    const auto previous = m_color_blocks;
    m_color_blocks=std::move(blocks);
    m_selected_color_block.reset();
    if (refresh && active_honor_filament_suite() && m_color_blocks &&
        m_color_blocks->strategy == PortraitColorBlocks::Strategy::ColorRegionMajorityV2 &&
        !rebuild_semantic_preview_from_color_blocks()) {
        m_color_blocks = previous;
        return false;
    }
    return true;
}

bool ModelPreview3D::switch_portrait_color_track(PortraitColorBlocks::Track track)
{
    if(!m_color_blocks || semantic_processing() || selection_busy())return false;
    auto copy=std::make_shared<PortraitColorBlocks::Result>(*m_color_blocks);copy->active=track;
    if(!restore_portrait_color_blocks(std::move(copy)))return false;
    m_selected_color_block.reset();m_selection_model.reset();
    ++m_leaf_edit_revision;
    if(m_portrait_input_changed)m_portrait_input_changed();
    return true;
}

bool ModelPreview3D::select_portrait_color_block(uint32_t id)
{
    if(!m_color_blocks || !m_semantic_source || id>=m_color_blocks->current().blocks.size() ||
        !m_context || !m_canvas->SetCurrent(*m_context))return false;
    GLModel::Geometry geometry;
    geometry.format={GLModel::Geometry::EPrimitiveType::Triangles,GLModel::Geometry::EVertexLayout::P3N3};
    BoundingBoxf3 bounds;
    const auto& mesh=m_semantic_source->mesh;
    for(const auto member:m_color_blocks->current().blocks[id].members) {
        const auto& unit=m_color_blocks->units[member];const auto bary=PortraitColorBlocks::corners(unit.path);
        std::array<Vec3f,3> positions;
        for(int k=0;k<3;++k) {
            positions[k]=Vec3f::Zero();
            for(int c=0;c<3;++c)positions[k]+=bary[k][c]*mesh.vertices[mesh.indices[unit.face][c]];
            bounds.merge(positions[k].cast<double>());
        }
        Vec3f normal=(positions[1]-positions[0]).cross(positions[2]-positions[0]);
        if(normal.squaredNorm()>1e-12f)normal.normalize();else normal=Vec3f::UnitZ();
        const auto base=uint32_t(geometry.vertices_count());
        for(const auto& v:positions)geometry.add_vertex(v,normal);
        geometry.add_triangle(base,base+1,base+2);
    }
    if(geometry.is_empty())return false;
    auto model=std::make_unique<GLModel>();model->init_from(std::move(geometry));
    model->set_color(ColorRGBA(.95f,.75f,.1f,1.f));m_selection_model=std::move(model);
    m_selected_color_block=id;m_selection_enabled=true;m_selection_overlay_visible=true;m_selection_preview_suppressed=false;
    const auto rotation=view_rotation();const Vec3d offset=rotation.linear()*(bounds.center()-m_bounds.center()).cast<double>();
    const double radius=std::max(.001,.5*m_bounds.size().norm());m_pan_x=-offset.x()/radius;m_pan_y=-offset.y()/radius;
    m_canvas->Refresh(false);return true;
}

bool ModelPreview3D::recolor_portrait_color_block(uint32_t id,const std::array<float,3>& color)
{
    if(!m_color_blocks || semantic_processing() || selection_busy())return false;
    auto copy=std::make_shared<PortraitColorBlocks::Result>(*m_color_blocks);
    if(!copy->recolor(id,color))return false;
    // Explicit block edits supersede earlier root paint only on affected roots.
    // Every other unit retains its captured ordinary appearance.
    const auto old_faces=m_face_color_overrides;
    const auto old_leaves=m_manual_leaf_colors;
    std::set<size_t> roots;
    for(auto member:copy->current().blocks[id].members)roots.insert(copy->units[member].face);
    m_face_color_overrides.erase(std::remove_if(m_face_color_overrides.begin(),m_face_color_overrides.end(),
        [&](const auto& f){return roots.count(f.first);}),m_face_color_overrides.end());
    // The captured ordinary track already contains the old edit appearance.
    // Remove only intersecting edit keys so they cannot mask an explicit block
    // color, while unaffected units keep their captured colors.
    for(auto it=m_manual_leaf_colors.begin();it!=m_manual_leaf_colors.end();) {
        bool overlap=false;
        for(auto member:copy->current().blocks[id].members) {
            const auto& unit=copy->units[member];const auto& key=it->first;
            if(unit.face!=key.source_face_id)continue;
            const auto a=unit.path,b=AI::SemanticColoring::SubfacePath{key.depth,key.path};
            overlap = a.depth<=b.depth ? (b.value>>(2*(b.depth-a.depth)))==a.value :
                (a.value>>(2*(a.depth-b.depth)))==b.value;
            if(overlap)break;
        }
        if(overlap)it=m_manual_leaf_colors.erase(it);else ++it;
    }
    if(!restore_portrait_color_blocks(std::move(copy))) {m_face_color_overrides=old_faces;m_manual_leaf_colors=old_leaves;return false;}
    restore_beauty_face_colors(m_face_color_overrides);
    refresh_leaf_colors();
    m_selected_color_block.reset();m_selection_model.reset();++m_leaf_edit_revision;
    if(m_portrait_input_changed)m_portrait_input_changed();
    return true;
}

nlohmann::json ModelPreview3D::portrait_color_blocks_metadata() const
{
    if(!m_color_blocks)return {};
    return PortraitColorBlocks::save(*m_color_blocks,boost::filesystem::path(Slic3r::data_dir())/"cache"/"portrait-color-blocks");
}

void ModelPreview3D::update_semantic_coloring()
{
    const bool honor_request = m_color_trial && m_color_trial->honor_suite_request_pending();
    if (honor_request && (m_external_workbench || !active_honor_filament_suite()->semantic_coloring())) {
        if (m_semantic_controller) m_semantic_controller->cancel();
        m_semantic_timer.Stop();
        m_suppress_semantic_change = true;
        const bool applied = m_color_trial->commit_honor_suite_nearest(
            m_external_workbench ? _L("已按贴图近色映射荣耀耗材") : wxString());
        m_suppress_semantic_change = false;
        if (applied) {
            m_color_blocks.reset();
            m_automatic_face_colors.clear();
            m_automatic_subface_colors.clear();
            m_semantic_model.reset();
            m_semantic_ready = false;
        }
        if (m_honor_suite_application_complete) m_honor_suite_application_complete(applied);
        return;
    }
    if ((!honor_request && !portrait_recognition_enabled()) ||
        (honor_request && !portrait_recognition_enabled() && !m_native_portrait_partition) ||
        !m_has_model || !m_semantic_source ||
        (!honor_request && (!m_color_trial_enabled || !m_color_trial->color_block_postprocess_enabled()))) {
        if (m_semantic_controller) m_semantic_controller->cancel();
        if (honor_request) {
            const wxString reason = !portrait_recognition_enabled()
                ? _L("本地人物语义识别不可用。")
                : !m_semantic_source
                ? _L("当前模型缺少可靠人物语义输入，未应用套装。")
                : _L("当前模型无法启动人物语义识别，未应用套装。");
            fallback_honor_people_suite(reason);
            if (m_semantic_completion) {
                auto callback = std::move(m_semantic_completion);
                callback(false);
            }
            return;
        }
        m_color_trial->set_semantic_region_availability({});
        m_color_trial->set_semantic_status(wxEmptyString, false);
        if (m_semantic_completion) {
            m_semantic_error = semantic_reoptimization_reason();
            if (m_semantic_error.empty()) m_semantic_error = _L("自动划区语义识别当前不可用，请重新确认模型输入。");
            auto callback = std::move(m_semantic_completion);
            callback(false);
        }
        return;
    }
    if (!m_semantic_controller) {
        const auto executable = std::filesystem::path(wxStandardPaths::Get().GetExecutablePath().ToStdWstring());
        m_semantic_controller = std::make_unique<ModelSemanticColoring>(executable.parent_path() / "ai" / "portrait_semantics",
            std::filesystem::u8path(Slic3r::data_dir()) / "cache" / "portrait_semantics");
    }
    auto saved=std::make_shared<ModelSemanticColoring::SavedAppearance>();
    saved->geometry_id=m_semantic_source->geometry_id;saved->face_count=m_semantic_source->mesh.indices.size();
    if(!honor_request && m_color_blocks) {
        auto baseline=*m_color_blocks;baseline.active=PortraitColorBlocks::Track::ProcessedFaceColor;
        for(auto& b:baseline.tracks[1].blocks)b.display=b.original;
        baseline.appearance(saved->faces,saved->subfaces);
        saved->color_blocks=m_color_blocks;
    } else if(!honor_request && m_semantic_ready) {
        saved->faces=import_face_color_overrides(true);saved->subfaces=import_subface_color_overrides(true);
    }
    if (!honor_request) AI::compose_leaf_colors(saved->faces,saved->subfaces,m_manual_leaf_colors);
    const auto& mapping = honor_request
        ? m_color_trial->honor_suite_request_palette() : m_color_trial->mapping_colors();
    const auto& targets = honor_request
        ? m_color_trial->honor_suite_request_palette() : m_color_trial->colors();
    const auto& portrait_card = honor_request
        ? m_color_trial->honor_suite_request_palette() : m_color_trial->semantic_portrait_card();
    const auto& palette_roles = honor_request
        ? m_color_trial->honor_suite_request_roles() : m_color_trial->semantic_palette_roles();
    const auto fixed_role_slots = honor_request
        ? m_color_trial->honor_suite_request_role_slots() : std::map<std::string, size_t>{};
    const std::string request_context = honor_request
        ? m_color_trial->honor_suite_request_context() : std::string{};
    if (m_semantic_controller->request(m_semantic_source, mapping, targets,
                                      portrait_card, honor_request ? FaceColorOverrides{} : m_face_color_overrides,
                                      std::filesystem::path(m_model_path.native()), m_portrait_shapes, palette_roles,
                                      !m_shapes_unlocked && m_manual_leaf_colors.empty() && m_manual_cell_colors.empty(),
                                       honor_request ? std::map<std::string, AI::SemanticColoring::Color>{} : m_manual_cell_colors,
                                       m_portrait_progress,std::move(saved),
                                       honor_request ? m_color_trial->honor_suite_source_basis().requested_count :
                                           size_t(std::clamp(m_color_trial->automatic_count(), 1, int(PreviewPalette::max_preview_colors))),
                                       false, honor_request, fixed_role_slots, request_context,
                                       honor_request ? m_native_portrait_partition : nullptr)) {
        m_semantic_submission_edit_revision = m_leaf_edit_revision;
        m_semantic_submission_manual = m_face_color_overrides;
        m_semantic_submission_unlocked = m_shapes_unlocked;
        m_semantic_submission_context = request_context;
        m_semantic_submission_geometry = m_geometry_id;
        // Retain the current immutable preview throughout recognition. Adoption
        // below is transactional; a failed job leaves it untouched.
        m_color_trial->set_semantic_status(honor_request
            ? _L("正在识别人像区域并应用荣耀套装")
            : _L("正在本机识别人像区域，可旋转模型或取消……"), true);
        if (honor_request) {
            publish_honor_suite_semantic_progress(true, 0,
                _L("正在识别人像区域并匹配肤色、头发、眼白、牙齿和嘴唇，请稍候……"),
                request_context, m_geometry_id);
        }
        m_semantic_timer.Start(100);
    } else {
        if (honor_request && m_semantic_controller->busy()) {
            publish_honor_suite_semantic_progress(true, m_semantic_controller->progress(),
                _L("正在识别人像区域并匹配肤色、头发、眼白、牙齿和嘴唇，请稍候……"),
                request_context, m_geometry_id);
        }
        if (m_semantic_completion) {
            m_semantic_error = _L("相同的自动划区语义识别请求已存在，请等待完成或取消后重试。");
            auto callback = std::move(m_semantic_completion);
            callback(false);
        }
    }
}

bool ModelPreview3D::rebuild_semantic_preview_from_color_blocks()
{
    if (!m_color_blocks || !m_semantic_source || !m_context || !m_canvas ||
        !m_context->IsOK() || !m_canvas->SetCurrent(*m_context)) return false;
    FaceColorOverrides automatic_faces;
    SubfaceColorOverrides automatic_subfaces;
    m_color_blocks->appearance(automatic_faces, automatic_subfaces);
    auto faces = AI::SemanticColoring::compose(
        automatic_faces, m_face_color_overrides, true);
    auto subfaces = AI::SemanticColoring::compose_subfaces(
        automatic_subfaces, m_face_color_overrides, true);
    AI::compose_leaf_colors(faces, subfaces, m_manual_leaf_colors);
    faces = implicit_cell_colors(std::move(faces));
    subfaces = contour_subfaces(std::move(subfaces));
    const auto cells = import_cell_color_overrides();
    auto geometry = build_semantic_colored_geometry(*m_semantic_source, faces, subfaces, {},
        m_portrait_shapes ? m_portrait_shapes->surface_partition.get() : nullptr, &cells);
    if (geometry.is_empty()) return false;
    try {
        auto model = std::make_unique<GLModel>();
        model->init_from(std::move(geometry));
        m_automatic_face_colors = std::move(automatic_faces);
        m_automatic_subface_colors = std::move(automatic_subfaces);
        m_semantic_model = std::move(model);
        m_semantic_ready = true;
        m_canvas->Refresh(false);
        return true;
    } catch (const std::exception& error) {
        BOOST_LOG_TRIVIAL(warning) << "Honor portrait V2 preview rebuild failed: " << error.what();
        return false;
    }
}

bool ModelPreview3D::fallback_honor_people_suite(const wxString& reason)
{
    if (!m_color_trial || !m_color_trial->honor_suite_request_pending() ||
        !active_honor_filament_suite() || active_honor_filament_suite()->id != "honor.people.six" ||
        !m_semantic_source || !m_native_portrait_partition || !m_native_portrait_partition->valid() ||
        m_native_portrait_partition->geometry_id != m_semantic_source->geometry_id)
        return reject_honor_suite_application(reason);
    m_semantic_error = reason;
    m_suppress_semantic_change = true;
    const bool applied = m_color_trial->commit_honor_suite_nearest(_L("近色回退：") + reason);
    m_suppress_semantic_change = false;
    if (!applied) return reject_honor_suite_application(reason);
    m_color_blocks.reset(); m_automatic_face_colors.clear(); m_automatic_subface_colors.clear();
    m_semantic_model.reset(); m_semantic_ready = false;
    m_color_trial_enabled = m_color_trial->enabled(); m_trial_palette = m_color_trial->colors();
    m_color_trial->set_semantic_status(_L("近色回退：") + reason, false);
    m_canvas->Refresh(false);
    if (m_honor_suite_application_complete) m_honor_suite_application_complete(true);
    return true;
}

bool ModelPreview3D::reject_honor_suite_application(const wxString& reason)
{
    if (!m_color_trial || !m_color_trial->honor_suite_request_pending()) return false;
    const wxString message = _L("人物语义配色未完成，模型与耗材保持原状。") + "\n" + reason;
    m_semantic_error = reason;
    m_color_trial->reject_honor_suite_request(message);
    m_color_trial->set_semantic_status(message, false);
    if (m_honor_suite_application_complete) m_honor_suite_application_complete(false);
    return false;
}

void ModelPreview3D::rebuild_semantic_preview_from_cached_result()
{
    if (honor_suite_v2_appearance_active()) {
        if (rebuild_semantic_preview_from_color_blocks()) return;
    }
    if (m_leaf_editing && (!m_manual_leaf_colors.empty() || !m_manual_cell_colors.empty())) {
        refresh_leaf_colors();
        return;
    }
    m_semantic_model.reset();
    m_semantic_ready = false;
    if (m_canvas) m_canvas->Refresh(false);
}

void ModelPreview3D::finish_semantic_coloring()
{
    if (!m_semantic_controller) {
        publish_honor_suite_semantic_progress(false, 0, wxEmptyString,
            m_semantic_submission_context, m_semantic_submission_geometry);
        m_semantic_submission_context.clear();
        m_semantic_submission_geometry.clear();
        m_semantic_timer.Stop();
        return;
    }
    if (auto result = m_semantic_controller->poll()) {
        const bool honor_submission = !m_semantic_submission_context.empty();
        const std::string honor_context = m_semantic_submission_context;
        const std::string honor_geometry = m_semantic_submission_geometry;
        if (honor_submission && (!m_color_trial->honor_suite_request_pending() ||
            m_semantic_submission_geometry != m_geometry_id ||
            m_semantic_submission_context != m_color_trial->honor_suite_request_context())) {
            m_semantic_controller->cancel();
            m_semantic_timer.Stop();
            publish_honor_suite_semantic_progress(false, 0, wxEmptyString,
                honor_context, honor_geometry);
            m_semantic_submission_context.clear();
            m_semantic_submission_geometry.clear();
            return;
        }
        if (m_semantic_submission_edit_revision != m_leaf_edit_revision ||
            m_semantic_submission_manual != m_face_color_overrides ||
            m_semantic_submission_unlocked != m_shapes_unlocked) {
            m_semantic_controller->cancel();
            m_semantic_timer.Stop();
            m_semantic_error = honor_submission
                ? _L("识别期间模型编辑已变化，已保留编辑，套装未应用。")
                : _L("已保留新的手工编辑，过期的人像优化结果未应用。");
            if (honor_submission) reject_honor_suite_application(m_semantic_error);
            else m_color_trial->set_semantic_status(m_semantic_error, false);
            if (honor_submission)
                publish_honor_suite_semantic_progress(false, 0, m_semantic_error,
                    honor_context, honor_geometry);
            if (m_semantic_completion) {
                auto callback = std::move(m_semantic_completion);
                callback(false);
            }
            return;
        }
        if (honor_submission) {
            const size_t reliable_roles = result->color_blocks
                ? PortraitColorBlocks::reliable_fixed_role_blocks(*result->color_blocks,
                    m_color_trial->honor_suite_request_role_slots()) : 0;
            wxString fallback_reason;
            const auto* suite = m_color_trial->active_honor_suite();
            if (result->source_region_failure || (suite && suite->id == "honor.people.six" &&
                (!result->color_blocks || result->color_blocks->source_palette.empty() || result->geometry.is_empty()))) {
                const wxString reason=result->error.empty() ? _L("AI 源色区域或实际颜色边界未能建立，已保留原配色。") : wxString::FromUTF8(result->error);
                reject_honor_suite_application(reason);
                publish_honor_suite_semantic_progress(false,0,reason,honor_context,honor_geometry);
                if (m_semantic_completion) {auto callback=std::move(m_semantic_completion);callback(false);}
                m_semantic_timer.Stop();return;
            }
            if (!result->error.empty())
                fallback_reason = _L("本地人物语义识别不可用。");
            else if (!result->person_detected)
                fallback_reason = _L("未检测到人物。");
            else if (!result->color_blocks || reliable_roles == 0)
                fallback_reason = _L("已检测到人物，但没有可信的区域绑定。");
            else if (result->geometry.is_empty())
                fallback_reason = _L("人物语义预览无法建立，未应用套装。");
            if (!fallback_reason.empty() && result->color_blocks && !result->color_blocks->source_palette.empty() &&
                result->error.empty() && !result->geometry.is_empty()) {
                if (result->semantic_fallback_reason.empty())
                    result->semantic_fallback_reason = std::string("近色回退：") + fallback_reason.ToStdString(wxConvUTF8);
                fallback_reason.clear();
            }
            if (!fallback_reason.empty()) {
                if (result->analysis) {
                    m_semantic_analysis = std::move(result->analysis);
                    m_region_runtime_identity = std::move(result->region_runtime_identity);
                    m_person_detected = result->person_detected;
                    auto evidence = SemanticRegionEvidence::from_analysis(
                        *m_semantic_analysis, m_region_runtime_identity);
                    if (evidence) restore_semantic_region_evidence(std::move(evidence));
                }
                m_semantic_error = fallback_reason;
                fallback_honor_people_suite(fallback_reason);
                publish_honor_suite_semantic_progress(false, 0, fallback_reason,
                    honor_context, honor_geometry);
                BOOST_LOG_TRIVIAL(info) << "Honor suite semantic match fell back: person="
                    << result->person_detected << ", reliable_roles=" << reliable_roles
                    << ", error=" << result->error;
                if (m_semantic_completion) {
                    auto callback = std::move(m_semantic_completion);
                    callback(false);
                }
                m_semantic_timer.Stop();
                return;
            }
        }
        bool completed = false;
        if (!result->error.empty()) {
            m_semantic_error = wxString::FromUTF8(result->error.c_str());
            BOOST_LOG_TRIVIAL(warning) << "Local semantic coloring unavailable: " << result->error;
            m_color_trial->set_semantic_status(_L("自动划区语义识别暂不可用；原生配色保持不变。"), false);
        } else if (result->analysis_only && result->analysis) {
            m_semantic_error.clear();
            m_semantic_analysis = std::move(result->analysis);
            m_region_runtime_identity = std::move(result->region_runtime_identity);
            m_person_detected = result->person_detected;
            auto evidence = SemanticRegionEvidence::from_analysis(*m_semantic_analysis, m_region_runtime_identity);
            if (evidence && restore_semantic_region_evidence(std::move(evidence))) {
                std::string detail_error;
                auto details = SecondaryRegionEvidence::from_primary(*m_region_evidence,
                    AI::model_artifact_sha256(m_model_path), m_semantic_source->content_id, detail_error,
                    result->verified_original_source);
                restore_secondary_region_evidence(std::move(details), detail_error);
            }
            m_color_trial->set_semantic_region_availability(
                AI::SemanticColoring::semantic_region_availability(*m_semantic_analysis));
            m_color_trial->set_semantic_status(m_person_detected
                ? _L("自动划区语义标签已就绪；颜色和区域边界未改变。")
                : _L("未检测到人像；将继续使用纯颜色自动划区。"), false);
            completed = true;
        } else if (result->geometry.is_empty()) {
            m_semantic_error = _L("未找到足够可靠的人像区域。");
            m_color_trial->set_semantic_status(_L("未找到足够可靠的人像区域，已沿用原有配色。"), false);
        } else if (m_context && m_canvas->SetCurrent(*m_context)) {
            m_semantic_error.clear();
            auto model = std::make_unique<GLModel>();
            model->init_from(std::move(result->geometry));
            if (result->error.empty())
                restore_portrait_shapes(std::move(result->shape_details), m_shapes_unlocked);
            m_semantic_analysis = std::move(result->analysis);
            m_region_runtime_identity = std::move(result->region_runtime_identity);
            m_person_detected = result->person_detected;
            if (m_semantic_analysis && result->error.empty()) {
                auto evidence = SemanticRegionEvidence::from_analysis(*m_semantic_analysis, m_region_runtime_identity);
                if (evidence && restore_semantic_region_evidence(std::move(evidence))) {
                    std::string detail_error;
                    auto details = SecondaryRegionEvidence::from_primary(*m_region_evidence,
                        AI::model_artifact_sha256(m_model_path), m_semantic_source->content_id, detail_error,
                        result->verified_original_source);
                    restore_secondary_region_evidence(std::move(details), detail_error);
                }
            }

            m_semantic_model = std::move(model);
            m_color_blocks=std::move(result->color_blocks);
            m_selected_color_block.reset();
            m_automatic_face_colors = std::move(result->automatic);
            m_automatic_subface_colors = std::move(result->automatic_subfaces);
            m_semantic_ready = true;
            if (m_leaf_editing && (!m_manual_leaf_colors.empty() || !m_manual_cell_colors.empty())) refresh_leaf_colors();
            m_color_trial->set_semantic_region_availability(
                AI::SemanticColoring::semantic_region_availability(*m_semantic_analysis));
            const bool has_region_override = std::any_of(
                m_color_trial->semantic_region_slots().begin(), m_color_trial->semantic_region_slots().end(),
                [](int slot) { return slot >= 0; });
            if (has_region_override) rebuild_semantic_preview_from_cached_result();
            if (honor_submission) {
                const size_t used = honor_suite_used_color_count();
                m_suppress_semantic_change = true;
                const bool committed = result->semantic_fallback_reason.empty()
                    ? m_color_trial->commit_honor_suite_semantic(used)
                    : m_color_trial->commit_honor_suite_nearest(wxString::FromUTF8(result->semantic_fallback_reason));
                m_suppress_semantic_change = false;
                if (!committed) {
                    m_semantic_model.reset();
                    m_color_blocks.reset();
                    m_automatic_face_colors.clear();
                    m_automatic_subface_colors.clear();
                    m_semantic_ready = false;
                    m_semantic_error = _L("荣耀套装请求已失效，识别结果未应用。");
                    m_color_trial->set_semantic_status(m_semantic_error, false);
                    publish_honor_suite_semantic_progress(false, 0, m_semantic_error,
                        honor_context, honor_geometry);
                    m_semantic_submission_context.clear();
                    m_semantic_submission_geometry.clear();
                    m_semantic_timer.Stop();
                    return;
                }
                m_color_trial_enabled = m_color_trial->enabled();
                m_trial_palette = m_color_trial->colors();
                m_color_trial->set_semantic_status(result->semantic_fallback_reason.empty() ? wxString::Format(
                    _L("荣耀耗材套装语义配色完成 · 当前使用 %llu/5 色，第 6 槽专供支撑。"),
                    static_cast<unsigned long long>(used)) : wxString::FromUTF8(result->semantic_fallback_reason), false);
                m_semantic_submission_context.clear();
                m_semantic_submission_geometry.clear();
            } else if(m_color_blocks) {
                m_color_trial->set_semantic_status(wxString::Format(_L("自动划区语义识别完成 · 已读取 %llu 个兼容旧区域。"),
                    static_cast<unsigned long long>(m_color_blocks->unresolved_count())),false);
            } else if (result->parent_repair_cells) {
                m_color_trial->set_semantic_status(wxString::Format(
                    _L("自动划区语义识别完成 · 已读取 %llu 个兼容旧单元。"),
                    static_cast<unsigned long long>(result->parent_repair_cells)), false);
            } else {
                m_color_trial->set_semantic_status(_L("自动划区语义标签已就绪；原生配色未改变。"), false);
            }
            completed = true;
        } else {
            m_semantic_error = _L("OpenGL 预览无法加载识别结果。");
            // The CPU result was consumed, but could not be adopted by the
            // preview. Invalidate the request so a later user action can retry;
            // do not keep the timer alive or reuse an older semantic surface.
            m_semantic_controller->cancel();
            // Keep the previous immutable appearance if GPU adoption fails.
            if (honor_submission)
                reject_honor_suite_application(_L("人物语义预览无法加载，未应用套装。"));
            else
                m_color_trial->set_semantic_status(_L("自动划区语义预览暂不可用；原生配色保持不变。"), false);
        }
        if (honor_submission)
            publish_honor_suite_semantic_progress(false, completed ? 100 : 0,
                m_semantic_error, honor_context, honor_geometry);
        BOOST_LOG_TRIVIAL(info) << "Local semantic coloring completed: ms=" << result->elapsed_ms
            << ", cache_hit=" << result->cache_hit << ", auto_faces=" << m_automatic_face_colors.size()
            << ", auto_subfaces=" << m_automatic_subface_colors.size()
            << ", added_triangles=" << result->subface_added_triangles
            << ", rejected_subfaces=" << result->subface_rejected_candidates
            << ", parent_repair_cells=" << result->parent_repair_cells
            << ", parent_repair_status=" << result->parent_repair_status
            << ", person=" << result->person_detected;
        if (!result->parent_repair_audit.is_null() && !result->parent_repair_audit.empty())
            BOOST_LOG_TRIVIAL(info) << "Portrait parent cleanup audit: " << result->parent_repair_audit.dump();
        if (!result->shape_error.empty()) BOOST_LOG_TRIVIAL(warning) << "Portrait shape details unavailable: " << result->shape_error;
        BOOST_LOG_TRIVIAL(info) << "Portrait shape locks: " << (m_portrait_shapes ? m_portrait_shapes->contour_locks ?
            m_portrait_shapes->contour_locks->document.at("locks").size() : m_portrait_shapes->locks.locks.size() : 0);
        m_canvas->Refresh(false);
        if (m_semantic_completion) {
            auto callback = std::move(m_semantic_completion);
            callback(completed);
        }
        if (honor_submission && completed && m_honor_suite_application_complete)
            m_honor_suite_application_complete(true);
    }
    if (!m_semantic_controller->busy()) {
        if (!m_semantic_submission_context.empty()) {
            publish_honor_suite_semantic_progress(false, 0, wxEmptyString,
                m_semantic_submission_context, m_semantic_submission_geometry);
            m_semantic_submission_context.clear();
            m_semantic_submission_geometry.clear();
        }
        m_semantic_timer.Stop();
    } else if (m_semantic_submission_context.empty()) {
        m_color_trial->set_semantic_status(
            wxString::Format(_L("正在本机识别人像区域 · %d%%"), m_semantic_controller->progress()), true);
    } else {
        m_color_trial->set_semantic_status(_L("正在识别人像区域并应用荣耀套装"), true);
        publish_honor_suite_semantic_progress(true, m_semantic_controller->progress(),
            _L("正在识别人像区域并匹配肤色、头发、眼白、牙齿和嘴唇，请稍候……"));
    }
}
} // namespace Slic3r::GUI
