#include "ExternalWorkbenchModel.hpp"
#include "slic3r/GUI/GUI.hpp"
#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "slic3r/GUI/Redesign/RedesignMessageDialog.hpp"
#include "BeautyWorkbenchControls.hpp"
#include "BeautyWorkbenchTransactionController.hpp"
#include "ModelPreview3D.hpp"
#include "slic3r/GUI/AI/Orca/OrcaWorkspaceAdapter.hpp"
#include "slic3r/GUI/AI/Orca/External3mfFilamentDraft.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchPrinterFilaments.hpp"
#include "slic3r/GUI/AI/Orca/OrcaPrintPaletteSnapshot.hpp"
#include "ModelGenerationPresentation.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/AI/Model/BeautySurface.hpp"
#include "WorkbenchModelInspection.hpp"
#include "WorkbenchImportColorDialog.hpp"
#include "WorkbenchImportEligibility.hpp"
#include "WorkbenchImportSession.hpp"
#include "WorkbenchStyle.hpp"
#include "WorkbenchPopupMotion.hpp"
#include "VerifiedModelFiles.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchNativeImportTopology.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/I18N.hpp"
#include <wx/weakref.h>
#include <wx/notebook.h>
#include <wx/stattext.h>
#include <wx/choice.h>
#include <wx/slider.h>
#include <wx/tglbtn.h>
#include <wx/sizer.h>
#include <wx/msgdlg.h>
#include <wx/scrolwin.h>

namespace Slic3r::GUI {

namespace {

void style_workbench_color_confirmation(RedesignConfirmationOptions& options)
{
    options.message_point_size = 11;
    options.action_point_size = 11;
    options.fit_message_to_content = true;
    options.maximum_message_height = 240;
}

}

std::vector<FilamentColorPack> ModelGenerationPanel::project_filament_color_sources() const
{
    return m_model_preview ? m_model_preview->configuration_color_sources() : std::vector<FilamentColorPack>{};
}

void ModelGenerationPanel::mount_workbench(wxWindow* parent, wxWindow* beauty_overlay_root)
{
    if (!m_workbench_shell || !parent || m_workbench_shell->GetParent() == parent) return;
    if (!m_workbench_mount_lease.mount(m_workbench_shell, parent)) return;
    m_beauty_overlay_root = beauty_overlay_root;
    m_workbench_shell->Show(m_finishing_workbench);
    parent->Layout();
}

void ModelGenerationPanel::unmount_workbench()
{
    restore_beauty_overlay_host();
    set_workbench_presented(false);
    set_creation_history_sidebar(nullptr);
    restore_workbench_import_history();
    if (!m_workbench_shell || m_workbench_shell->GetParent() == this) return;
    if (!m_workbench_mount_lease.restore()) return;
    m_workbench_shell->Hide();
}

wxWindow* ModelGenerationPanel::workbench_import_viewport() const
{
    return m_model_preview ? m_model_preview->workbench_viewport_window() : m_workbench_view_host;
}
wxWindow* ModelGenerationPanel::workbench_import_history() const { return m_workbench_history.panel; }

void ModelGenerationPanel::toggle_workbench_history()
{
    if (m_workbench_import_feedback || m_workbench_import_running) return;
    m_workbench_history_state.toggle(false, m_workbench_editing);
    if (!m_workbench_editing) {
        update_workbench_history_visibility();
        if (m_workbench_history.panel->IsShown()) reveal_workbench_history();
        else {
            m_workbench_shell->Layout();
            static_cast<wxScrolledWindow*>(m_workbench_shell)->Scroll(0, -1);
        }
        queue_workbench_surface_refresh();
        return;
    }
    m_workbench_editing = false;
    update_finishing_selection();
    refresh_model_finishing(); refresh_post_generation_workbench();
    reveal_workbench_history();
}

bool ModelGenerationPanel::update_workbench_history_visibility()
{
    if (!m_workbench_history.panel || !m_workbench_history_toggle || m_workbench_history_home) return false;
    auto* toggle = m_workbench_history_toggle;
    const bool open = m_workbench_history_state.panel_visible(false, m_finishing_workbench, m_workbench_editing);
    bool changed = false;
    if (!m_workbench_import_feedback && m_workbench_history.panel->IsShown() != open)
        changed = m_workbench_history.panel->Show(open);
    const bool show_toggle = m_finishing_workbench && !m_workbench_editing;
    if (toggle->IsShown() != show_toggle)
        changed = toggle->Show(show_toggle) || changed;
    const bool return_history = m_workbench_editing;
    const wxString action = return_history ? _L("返回历史模型") :
        open ? _L("收起历史模型") : _L("展开历史模型");
    if (toggle->GetName() != action) toggle->SetName(action);
    if (!toggle->GetToolTip() || toggle->GetToolTipText() != action)
        toggle->SetToolTip(action);
    static_cast<WorkbenchButton*>(toggle)->set_drawer_open(return_history || open);
    toggle->Enable(!m_workbench_import_feedback && !m_workbench_import_running);
    return changed;
}

void ModelGenerationPanel::reveal_workbench_history()
{
    if (!m_finishing_workbench || m_workbench_history_home ||
        !m_workbench_history.panel || !m_workbench_history.panel->IsShown() || !m_workbench_shell) return;
    auto* shell = static_cast<wxScrolledWindow*>(m_workbench_shell);
    shell->Layout();
    const auto client = shell->GetClientSize();
    if (client.x <= 0 || client.y <= 0) return;
    const auto left = shell->ScreenToClient(m_workbench_history.panel->ClientToScreen(wxPoint())).x;
    int x, y, unit_x, unit_y;
    shell->GetViewStart(&x, &y);
    shell->GetScrollPixelsPerUnit(&unit_x, &unit_y);
    const int target = workbench_history_scroll_target(client.x, left,
        m_workbench_history.panel->GetSize().x, x, unit_x,
        shell->FromDIP(workbench_history_handle_size()).x);
    if (target != x) shell->Scroll(target, -1);
    queue_workbench_surface_refresh();
}

void ModelGenerationPanel::mount_workbench_import_history(wxWindow* parent)
{
    if (!parent || !m_workbench_history.panel || m_workbench_history_home) return;
    m_workbench_import_history_was_shown = m_workbench_history.panel->IsShown();
    m_workbench_history_home = m_workbench_history.panel->GetParent();
    m_workbench_history_toggle->Hide();
    if (!m_history_mount_lease.mount(m_workbench_history.panel, parent)) {
        m_workbench_history_home = nullptr; return;
    }
    m_workbench_history.panel->Show(m_workbench_import_history_was_shown);
    parent->Layout();
}

void ModelGenerationPanel::restore_workbench_import_history()
{
    if (!m_workbench_history_home) return;
    if (!m_history_mount_lease.restore()) return;
    auto* home = m_workbench_history_home;
    m_workbench_history_home = nullptr;
    if (home == m_workbench_stage)
        m_workbench_history.panel->SetBackgroundColour(workbench_overview_history_fill);
    update_workbench_history_visibility();
    home->Layout();
    layout_workbench_history_toggle(true);
}

void ModelGenerationPanel::set_creation_history_sidebar(wxWindow* parent)
{
    if (m_creation_history_host.get() == parent) return;
    if (m_creation_history.panel) m_creation_history.panel->Destroy();
    if (m_creation_history_toggle) m_creation_history_toggle->Destroy();
    m_creation_history = {};
    m_creation_history_toggle = nullptr;
    m_creation_history_host = nullptr;
    if (!parent || !parent->GetSizer()) return;

    initialize_for_shell_host();
    m_creation_history_host = parent;
    auto* toggle = new WorkbenchButton(parent, wxEmptyString);
    toggle->SetCornerRadius(0);
    toggle->SetPaddingSize(FromDIP(wxSize()));
    toggle->SetBackgroundColour(wxColour(49, 49, 54));
    toggle->set_drawer_assets();
    toggle->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_shutdown || m_workbench_import_feedback || m_workbench_import_running) return;
        m_workbench_history_state.toggle(true, false);
        layout_creation_history_sidebar();
    });
    m_creation_history_toggle = toggle;
    parent->GetSizer()->Add(toggle, 0, wxALIGN_CENTER_VERTICAL);
    parent->GetSizer()->Add(build_workbench_history(parent, m_creation_history), 1, wxEXPAND);
    auto* panel = m_creation_history.panel;
    wxWeakRef<ModelGenerationPanel> weak(this);
    panel->Bind(wxEVT_DESTROY, [weak, panel](wxWindowDestroyEvent& event) {
        if (weak && event.GetEventObject() == panel && weak->m_creation_history.panel == panel) {
            weak->m_creation_history = {};
            weak->m_creation_history_toggle = nullptr;
            weak->m_creation_history_host = nullptr;
        }
        event.Skip();
    });
    layout_creation_history_sidebar();
    refresh_workbench_history();
    load_library_entries(true, true);
}

void ModelGenerationPanel::layout_creation_history_sidebar()
{
    auto* host = m_creation_history_host.get();
    auto* toggle = m_creation_history_toggle.get();
    if (!host || !toggle || !m_creation_history.panel) return;
    const bool open = m_workbench_history_state.creation_open;
    const auto toggle_size = host->FromDIP(workbench_history_handle_size());
    if (toggle->GetMinSize() != toggle_size) {
        static_cast<WorkbenchButton*>(toggle)->rescale_workbench();
        toggle->SetMinSize(toggle_size);
        toggle->SetMaxSize(toggle_size);
    }
    const auto action = open ? _L("收起历史模型") : _L("展开历史模型");
    if (toggle->GetName() != action) toggle->SetName(action);
    if (toggle->GetToolTipText() != action) toggle->SetToolTip(action);
    static_cast<WorkbenchButton*>(toggle)->set_drawer_open(open);
    toggle->Enable(!m_workbench_import_feedback && !m_workbench_import_running);
    m_creation_history.panel->Show(open);
    const auto panel_size = host->FromDIP(wxSize(workbench_overview_history_width, 200));
    auto* search = m_creation_history.search->GetParent();
    search->SetMinSize(host->FromDIP(wxSize(212, 32)));
    search->SetMaxSize(host->FromDIP(wxSize(-1, 32)));
    m_creation_history.panel->SetMinSize(panel_size);
    const auto minimum = wxSize(toggle_size.x + (open ? panel_size.x : 0), -1);
    if (host->GetMinSize() != minimum) {
        host->SetMinSize(minimum);
        host->InvalidateBestSize();
        host->GetParent()->Layout();
    }
    host->Layout();
}

void ModelGenerationPanel::set_workbench_import_feedback(bool active)
{
    if (active == m_workbench_import_feedback) return;
    if (active) m_workbench_import_history_was_shown = m_workbench_history.panel->IsShown();
    m_workbench_import_feedback = active;
    m_workbench_settings->Enable(!active);
    if (m_model_preview) m_model_preview->set_workbench_input_locked(active);
    m_workbench_history_toggle->Enable(!active);
    if (m_creation_history_toggle) m_creation_history_toggle->Enable(!active);
    refresh_workbench_history();
}

std::vector<BeautyColorItem> ModelGenerationPanel::local_recolor_palette() const
{
    std::vector<BeautyColorItem> palette;
    if (wxGetApp().preset_bundle) {
        const auto filaments = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle);
        for (const auto& slot : filaments.slots) {
            if (!slot.exists || !slot.configured || !slot.compatible || !AI::is_rgb_hex_color(slot.color)) continue;
            palette.push_back({slot.color, u8"耗材 " + std::to_string(slot.slot + 1),
                               slot.slot, BeautyColorSource::Physical});
        }
        for (const auto& slot : filaments.mixed) {
            if (!slot.valid || !AI::is_rgb_hex_color(slot.color)) continue;
            palette.push_back({slot.color, u8"叠色 " + std::to_string(slot.slot + 1),
                               slot.slot, BeautyColorSource::Mixed});
        }
    }
    // Beauty editing is print-bound: an unavailable live native palette must
    // stay unavailable instead of silently exposing arbitrary project/model
    // RGB values. The entry gate will explain how to restore compatibility.
    if (!palette.empty() || (m_finishing_workbench && m_workbench_editing)) return palette;

    auto fallback = project_palette();
    if (fallback.empty())
        fallback = !m_displayed_model_palette.empty() ? m_displayed_model_palette : m_job_palette;
    if (fallback.size() > PreviewPalette::max_preview_colors)
        fallback.resize(PreviewPalette::max_preview_colors);
    for (size_t slot = 0; slot < fallback.size(); ++slot) {
        if (!AI::is_rgb_hex_color(fallback[slot])) continue;
        palette.push_back({fallback[slot], u8"耗材 " + std::to_string(slot + 1),
                           slot, BeautyColorSource::Physical});
    }
    return palette;
}

bool ModelGenerationPanel::beauty_color_match_current() const
{
    if (!m_model_preview || !m_beauty_matched_colors ||
        !m_beauty_matched_colors->valid() ||
        m_beauty_color_gate_state != BeautyColorGateState::Compatible)
        return false;
    const auto* bundle = wxGetApp().preset_bundle;
    if (!bundle) return false;
    const auto configuration = PrinterFilamentConfig::capture(*bundle);
    const auto native = OrcaPrintPaletteSnapshot::capture(*bundle);
    const auto& matched = *m_beauty_matched_colors;
    const std::string source_sha256 = m_beauty_session->source()
        ? m_beauty_session->source()->model_sha256
        : m_model_preview->model_sha256();
    const std::string geometry_id = m_beauty_session->source()
        ? m_beauty_session->source()->geometry_id : m_model_preview->geometry_id();
    return matched.source_sha256 == source_sha256 && matched.geometry_id == geometry_id &&
        configuration.signature == m_beauty_color_gate_configuration_signature &&
        matched.material_fingerprint == native.material_fingerprint &&
        matched.process_fingerprint == native.process_fingerprint;
}

bool ModelGenerationPanel::beauty_session_has_changes() const
{
    if (!m_workbench_editing) return false;
    return beauty_workbench_has_unsaved_changes(
        !m_finishing_candidate.empty(), m_beauty_manual_color_dirty,
        m_beauty_controls && m_beauty_controls->has_changes(), bool(m_beauty_compare_draft));
}

void ModelGenerationPanel::update_region_mode()
{
    if (!m_model_preview || !m_finishing_selection_operation) return;
    const auto gesture = static_cast<ModelPreview3D::SelectionGesture>(m_finishing_selection_operation->GetSelection());
    m_model_preview->set_selection_gesture(gesture, FromDIP(m_finishing_radius->GetValue() * 4));
    m_model_preview->set_selection_operation(AI::RegionSelectionOperation::AddSimilar);
    m_model_preview->set_selection_settings(AI::RegionSelectionSettings {});
    m_model_preview->set_selection_preview_color(ColorRGBA(1.0f, 0.55f, 0.0f, 1.0f));
}


bool ModelGenerationPanel::has_external_workbench_model() const
{
    return !m_displayed_model_path.empty() && external_workbench_model(m_external_workbench_model);
}

bool ModelGenerationPanel::external_workbench_color_texture() const
{
    return external_workbench_has_texture(m_external_workbench_model, m_external_workbench_plate);
}

void ModelGenerationPanel::select_external_workbench_plate(size_t plate)
{
    if (!can_download_workbench_model() || !has_external_workbench_model() || plate == m_external_workbench_plate ||
        plate >= m_external_workbench_model["plates"].size()) return;
    const auto& target = m_external_workbench_model["plates"][plate];
    try {
        const auto path = external_workbench_path(ModelGenerationPresentation::generated_models_root(),
            target.value("edited", target.value("preview", std::string())));
        const auto hash = target.value("edited_sha256", target.value("sha256", std::string()));
        auto request = std::make_shared<ModelHistoryOpenRequest>();
        request->external_model = m_external_workbench_model;
        const auto job = target.value("edit_job", m_external_workbench_model.value("job", m_displayed_model_job_id));
        if (!load_library_entry(path, {}, {}, {}, {}, false, {}, {}, {}, job, from_path(path.filename()),
                false, {}, request, hash))
            throw std::runtime_error("The archived preview could not be opened.");
    } catch (const std::exception&) {
        wxMessageBox(_L("无法读取这个预览盘。"), _L("模型读取失败"), wxOK | wxICON_ERROR, wxGetTopLevelParent(this));
    }
}

PostGenerationWorkbenchState ModelGenerationPanel::workbench_snapshot() const
{
    PostGenerationWorkbenchState state;
    state.actions = post_generation_ui_state();
    state.external_model = has_external_workbench_model();
    state.revision = m_sequence;
    state.asset_id = m_displayed_model_job_id;
    state.model_path = m_displayed_model_path.string();
    if (native_workbench_context_matches(m_native_workbench_context)) {
        state.source_sha256 = m_native_workbench_context.source_sha256;
        state.geometry_id = m_native_workbench_context.geometry_id;
        state.appearance_id = m_native_workbench_context.appearance_id;
    }
    state.candidate_path = m_finishing_candidate.string();
    for (const auto& color : local_recolor_palette()) state.palette.push_back(color.color);
    if (m_model_preview) {
        const auto trial = m_model_preview->color_trial_state();
        state.automatic_palette_requested_count = trial.automatic_count > 0
            ? size_t(trial.automatic_count) : 0;
        state.automatic_palette_active = workbench_default_ai_palette_ready(
            trial.enabled, trial.source, trial.automatic_count, !trial.suite_id.empty(),
            !trial.automatic_basis_signature.empty());
    }
    state.editing = m_workbench_editing;
    state.workbench_presented = m_workbench_presented;
    state.modal_blocking = (m_finishing_workbench && m_workbench_presented && m_workbench_editing) ||
        workbench_modal_navigation_blocked(m_finishing_workbench,
        m_workbench_presented, workbench_honor_optimization_status() != nullptr, m_workbench_check_card_visible,
        m_workbench_check_running, m_workbench_auto_repair && m_finishing_running,
        m_native_workbench_partition_running, m_workbench_check_result, state.external_model);
    state.semantic_mode = m_semantic_mode;
    if (m_portrait_task) state.portrait_optimization = m_portrait_task->snapshot();
    state.portrait_enabled = m_portrait_mode;
    const auto portrait = m_model_preview ? m_model_preview->portrait_shape_details() : nullptr;
    state.portrait_available = m_model_preview && m_model_preview->active_shape_locks();
    if (!state.portrait_available) state.portrait_unavailable_reason = portrait
        ? "当前保护边界与运行时不兼容，或没有可保护的细节。请使用匹配的 R6 运行时与保护数据。"
        : "当前模型缺少通过身份校验的人像保护数据。";
    state.dirty = m_beauty_controls && m_beauty_controls->has_changes();
    state.project_palette = m_palette_provider.printable_palette();
    state.project_channels = m_project_channels_provider ? m_project_channels_provider() : state.project_palette.physical_channels;
    if (wxGetApp().preset_bundle) state.printer_filaments = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle);
    state.can_edit_project_colors = state.actions.can_edit && m_finishing_candidate.empty() && bool(m_project_color_edit);
    state.can_reoptimize_regions = workbench_region_optimization_allowed(state.actions,
        !m_finishing_candidate.empty(), m_model_preview && m_model_preview->semantic_reoptimization_available());
    if (!state.can_reoptimize_regions) state.reoptimization_reason = m_model_preview
        ? m_model_preview->semantic_reoptimization_reason().ToUTF8().data() : "当前没有已加载模型。";
    state.actions.can_switch_version = state.actions.can_switch_version && !state.dirty;
    state.actions.can_import = state.actions.can_import && !state.dirty;
    if (m_workbench_check_path == state.model_path && m_workbench_check_revision == state.revision)
        state.check = m_workbench_check_result;
    if (!state.candidate_path.empty() || state.dirty) {
        // Keep the original and candidate topology reports visible while a
        // repair is awaiting confirmation. Import remains blocked until the
        // candidate is accepted and checked again.
        if (state.candidate_path.empty()) {
            state.check = {};
            state.check.summary = "存在未保存修改，接受并保存后自动复检。";
        }
    }
    const bool portrait_blocked = state.portrait_optimization.running() || state.portrait_optimization.outcome == PortraitOutcome::DraftOnly;
    state.can_reoptimize_regions = state.can_reoptimize_regions && !portrait_blocked;
    state.actions.can_switch_version = state.actions.can_switch_version && !portrait_blocked;
    state.actions.can_import = state.actions.can_import && !portrait_blocked;
    state.can_edit_project_colors = state.can_edit_project_colors && !portrait_blocked;
    state.can_apply_printer_filaments = state.can_edit_project_colors && state.printer_filaments.ready &&
        !(m_model_preview && m_model_preview->selection_busy());
    state.apply_filaments_reason = !state.printer_filaments.ready ? state.printer_filaments.reason :
        !state.can_apply_printer_filaments ? "模型处理中或存在未接受候选，请先完成当前操作" : "";
    const bool candidate_pending = !state.candidate_path.empty() ||
        state.check.candidate_status == RepairCandidateStatus::Generating ||
        state.check.candidate_status == RepairCandidateStatus::Ready;
    const bool topology_safe = state.external_model || workbench_topology_accepted(state.check);
    state.can_import_for_slicing = state.actions.can_import && !candidate_pending && !state.dirty && topology_safe;
    if (!state.external_model && !m_workbench_check_running && !m_native_workbench_partition_running &&
        (state.check.status == WorkbenchCheckStatus::Attention || state.check.status == WorkbenchCheckStatus::Invalid))
        state.check.status = WorkbenchCheckStatus::Failed;
    if (m_model_preview && !m_model_preview->project_matching_valid() &&
        state.printer_filaments.ready && state.can_edit_project_colors) {
        // The old slot identity is only a preference. Import rebuilds an exact
        // RGB8 binding from the current physical and mixed slots, so a changed
        // layout must reach that coverage check instead of being disabled here.
        state.apply_filaments_reason = "耗材配置已变化；导入时将按当前颜色重新校验，也可重新映射模型";
    }
    if (m_model_preview) {
        state.faces = m_model_preview->triangle_count();
        state.vertices = m_model_preview->vertex_count();
    }
    if (m_library_removals->active() && m_busy) {
        state.check = {};
        state.check.summary = "正在删除历史模型…";
        state.can_import_for_slicing = false;
    }
    return state;
}

bool ModelGenerationPanel::settings_printer_switch_blocked() const
{
    return m_workbench_editing || m_workbench_import_running || m_workbench_import_feedback || m_workbench_check_card_visible ||
        m_apply_filaments_saving || m_beauty_restore_running || m_finishing_running ||
        !m_finishing_candidate.empty() || m_portrait_draft_before || m_workbench_honor_semantic_active ||
        m_honor_suite_partition_pending ||
        (m_beauty_transactions && m_beauty_transactions->processing()) ||
        (m_model_preview && m_model_preview->semantic_processing());
}

bool ModelGenerationPanel::can_replace_model_asset() const
{
    if (m_asset_replace_guard && !m_asset_replace_guard()) return false;
    return !m_shutdown && !m_workbench_editing && !m_library_removals->active() && !m_history_open && !m_preview_loading && !m_beauty_restore_running && !m_workbench_import_feedback && !m_portrait_draft_before &&
        !(m_portrait_task && m_portrait_task->snapshot().running()) && post_generation_asset_switch_allowed(
        m_busy || m_preview_download_in_flight || (m_workbench_check_running && !has_external_workbench_model()) ||
            m_workbench_import_running,
        m_finishing_running,
        (m_beauty_transactions && m_beauty_transactions->processing()) ||
            (m_model_preview && m_model_preview->semantic_processing()),
        !m_finishing_candidate.empty(), m_finishing_before, m_beauty_controls && m_beauty_controls->has_changes());
}


void ModelGenerationPanel::set_workbench_import_running(bool running)
{
    m_workbench_import_running = running;
    refresh_post_generation_workbench();
    publish_workbench_state();
}

void ModelGenerationPanel::set_workbench_listener(PostGenerationWorkbenchListener listener)
{
    m_workbench_listener = std::move(listener);
    publish_workbench_state();
}

void ModelGenerationPanel::publish_workbench_state()
{
    if (!m_save_and_return && m_workbench_editing) m_after_beauty_save = {};
    if (!m_shutdown && m_workbench_listener) m_workbench_listener(workbench_snapshot());
}

void ModelGenerationPanel::set_workbench_presented(bool presented)
{
    if (presented && m_workbench_preparing) {
        queue_workbench_surface_refresh(true);
        return;
    }
    wxWindow* surface = m_beauty_overlay_mount.active() ? m_workbench_stage : m_workbench_shell;
    const bool active = presented && !m_shutdown && m_finishing_workbench && surface && surface->IsShownOnScreen();
    if (m_workbench_presented == active) return;

    m_workbench_presented = active;
    ++m_workbench_presentation_sequence;
    if (!active) {
        if (m_beauty_entry_pending) cancel_beauty_color_gate();
        if (m_workbench_editing && m_model_preview) m_model_preview->cancel_beauty_edit_input();
        m_native_workbench_partition_retry.reset();
        finish_workbench_check_timing("presentation-left");
        if (m_model_preview) m_model_preview->set_workbench_palette_editable(false);
        if (m_model_preview) m_model_preview->observe_presentation_frame({});
        if (m_model_preview) m_model_preview->observe_overlay_frame({});
        if (m_model_preview) m_model_preview->cancel_view_navigation();
        m_workbench_check_card_visible = false;
        m_workbench_honor_semantic_active = false;
        m_workbench_honor_semantic_progress = 0;
        m_workbench_honor_semantic_context.clear();
        m_workbench_honor_semantic_geometry.clear();
        m_workbench_honor_semantic_message.clear();
        if (surface && surface->IsShownOnScreen()) layout_workbench_overview();
        hide_workbench_check_card();
    } else {
        using Presentation::Dirty;
        queue_workbench_surface_refresh(false, Dirty::Visibility | Dirty::Overlay | Dirty::Viewport);
        ensure_workbench_check();
    }
    refresh_beauty_overlay();
    publish_workbench_state();
}

void ModelGenerationPanel::prepare_workbench_presentation(std::function<void(bool)> complete)
{
    set_workbench_presented(false);
    m_workbench_preparing = true;
    m_workbench_preparation_complete = std::move(complete);
    reveal_workbench_history();
    queue_workbench_surface_refresh();
}

void ModelGenerationPanel::present_workbench_restore_frame()
{
    if (m_shutdown || (!m_workbench_presented && !m_workbench_preparing)) return;
    queue_workbench_surface_refresh(true);
    m_workbench_surface_refresh.flush();
}

void ModelGenerationPanel::request_workbench_viewport_refresh()
{
    if (!m_workbench_presented && !m_workbench_preparing) return;
    using Presentation::Dirty;
    queue_workbench_surface_refresh(false, Dirty::Viewport | Dirty::Overlay);
}

void ModelGenerationPanel::cancel_workbench_presentation()
{
    m_workbench_preparing = false;
    m_workbench_preparation_complete = {};
    ++m_workbench_surface_revision;
    if (m_model_preview) {
        m_model_preview->observe_presentation_frame({});
        m_model_preview->observe_overlay_frame({});
    }
}

bool ModelGenerationPanel::request_open_workbench()
{
    if (m_shutdown || m_role != Role::WorkbenchAssets) return false;
    initialize_for_shell_host();
    BOOST_LOG_TRIVIAL(info) << "[WorkbenchOwnership] owner=" << this << " live=" << WorkbenchInstanceLease::live_instances()
        << " asset=" << m_displayed_model_job_id;
    if (!m_page_initialized || m_busy || !finishing_workbench_layout_ready(true)) {
        BOOST_LOG_TRIVIAL(error) << "Workbench open rejected before a complete model layout was available: page_initialized="
            << m_page_initialized << ", busy=" << m_busy
            << ", model_page=" << bool(m_model_page)
            << ", comparison=" << bool(m_comparison_panel)
            << ", workbench_host=" << bool(m_workbench_view_host)
            << ", workbench_shell=" << bool(m_workbench_shell);
        return false;
    }
    const bool opening = !m_finishing_workbench;
    if (!m_model_preview_ready) {
        m_workbench_editing = false;
    }
    // Publish exact ownership before presenting the workbench can start an
    // automatic check or any partition consumer.
    publish_native_workbench_context();
    set_finishing_workbench(true);
    if (opening) {
        m_portrait_mode = false;
        if (m_beauty_controls) m_beauty_controls->set_portrait_enabled(false);
    }
    load_library_entries(true);
    refresh_post_generation_workbench();
    synchronize_workbench_project_palette();
    publish_workbench_state();
    return true;
}

bool ModelGenerationPanel::request_enter_beauty(const WorkbenchPopupOrigin* origin)
{
    if (!m_workbench_presented || m_workbench_editing || m_beauty_entry_pending ||
        m_workbench_check_card_visible || !m_finishing_candidate.empty() || !post_generation_ui_state().can_edit)
        return false;
    if (origin) remember_beauty_popup(*origin);
    const bool entered = request_beauty_color_gate(true);
    if (!entered && !m_beauty_entry_pending) {
        cancel_beauty_popup();
        refresh_beauty_overlay();
    }
    return entered;
}

bool ModelGenerationPanel::request_return_overview(std::function<void()> after_return)
{
    if (m_shutdown) return false;
    if (m_workbench_editing && m_beauty_overlay_bar) m_model_preview->cancel_beauty_edit_input();
    const auto ui = post_generation_ui_state();
    const bool processing = ui.status == PostGenerationUiState::Status::Loading ||
        ui.status == PostGenerationUiState::Status::Processing ||
        m_beauty_color_gate_state == BeautyColorGateState::Checking ||
        (m_beauty_controls && m_beauty_controls->partitioning());
    const auto leave = derive_beauty_workbench_leave_state(processing, beauty_session_has_changes());
    if (m_workbench_editing && leave == BeautyWorkbenchLeaveState::Processing) {
        m_workbench_operation_notice = "当前处理尚未结束，请先等待完成或取消处理。";
        if (m_finishing_status) m_finishing_status->SetLabel(_L("当前处理尚未结束，请先等待完成或取消处理。"));
        refresh_model_finishing();
        return false;
    }

    // Comparison is a display-only state. Restore the draft before asking what
    // to do with it so Save always operates on the edited version.
    if (m_workbench_editing && m_finishing_before) {
        wxWeakRef<ModelGenerationPanel> weak(this);
        auto restored = [weak, after_return = std::move(after_return)](bool ok) mutable {
            if (!weak || weak->m_shutdown) return;
            if (!ok) {
                weak->m_workbench_operation_notice = "无法恢复修改后预览，已留在美颜工作台。";
                weak->refresh_model_finishing(); return;
            }
            weak->m_beauty_compare_draft.reset(); weak->m_finishing_before = false;
            weak->request_return_overview(std::move(after_return));
        };
        if (m_beauty_compare_draft) restore_beauty_candidate_async(*m_beauty_compare_draft, std::move(restored));
        else if (!m_finishing_candidate.empty()) show_finishing_version_async(m_finishing_candidate, std::move(restored));
        else restored(false);
        return false;
    }

    if (m_workbench_editing && leave == BeautyWorkbenchLeaveState::ConfirmChanges) {
        const bool can_save = beauty_color_match_current();
        RedesignConfirmationOptions options;
        options.style = wxYES_NO | wxCANCEL | wxCANCEL_DEFAULT;
        options.dismiss_result = wxID_CANCEL;
        style_workbench_color_confirmation(options);
        if (can_save)
            options.actions = {{wxID_YES, _L("保存并返回"), true},
                               {wxID_NO, _L("放弃修改并返回"), false},
                               {wxID_CANCEL, _L("留在此处"), false}};
        else
            options.actions = {{wxID_NO, _L("放弃修改并返回"), false},
                               {wxID_CANCEL, _L("留在此处"), false}};
        const int answer = show_redesign_confirmation(this,
            can_save
                ? _L("当前修改尚未保存。保存会生成新版本，原模型不会被覆盖。")
                : _L("当前耗材配置与模型配色不兼容，无法保存。可以放弃修改并返回，或留在此处恢复兼容配置。"),
            _L("返回模型总览"), options);
        if (can_save && answer == wxID_YES) {
            const bool accepted = request_save_and_return();
            if (accepted && m_save_and_return)
                m_after_beauty_save = std::move(after_return);
            else if (accepted && !m_workbench_editing && after_return)
                CallAfter(std::move(after_return));
            return accepted;
        }
        if (answer != wxID_NO) return false;
        wxWeakRef<ModelGenerationPanel> weak(this);
        discard_model_finishing_async([weak, after_return = std::move(after_return)](bool restored) {
            if (weak && !weak->m_shutdown && restored && !weak->beauty_session_has_changes()) {
                weak->complete_return_overview();
                if (after_return) weak->CallAfter(after_return);
            }
        });
        return false;
    }
    complete_return_overview();
    if (after_return) CallAfter(std::move(after_return));
    return true;
}

void ModelGenerationPanel::complete_return_overview()
{
    auto after_save = std::exchange(m_after_beauty_save, {});
    m_beauty_entry_pending = false;
    m_beauty_compare_draft.reset();
    if (m_workbench_editing && m_beauty_overlay_bar) m_beauty_session->close_manual_history();
    m_beauty_session->clear_draft();
    m_finishing_before = false;
    m_workbench_editing = false;
    restore_beauty_overlay_host();
    update_finishing_selection();
    refresh_model_finishing();
    refresh_post_generation_workbench();
    if (after_save) CallAfter(std::move(after_save));
}

bool ModelGenerationPanel::request_workbench_color_matching()
{
    const auto state = workbench_snapshot();
    if (!state.can_import_for_slicing || (!m_color_matching && !m_workbench_import) ||
        m_model_preview->honor_mix_busy()) return false;
    std::shared_ptr<const External3mfFilamentDraft> source_filaments;
    const auto model_sequence = m_sequence;
    if (state.external_model && m_workbench_import && uses_external_3mf_filaments()) {
        refresh_external_3mf_filaments();
        if (m_external_filaments_busy) return true;
        if (m_external_filaments && (m_external_filaments->configuration || !m_external_filaments->error.empty())) {
            source_filaments = m_external_filaments;
            if (!confirm_external_3mf_filaments(source_filaments)) return true;
            RedesignConfirmationOptions options;
            options.style = 0;
            options.dismiss_result = wxID_CANCEL;
            style_workbench_color_confirmation(options);
            options.actions = {{wxID_OK, _L("应用耗材草稿并去切片"), true},
                               {wxID_CANCEL, _L("返回工作台"), false}};
            if (show_redesign_confirmation(this, external_3mf_filament_status(), _L("应用 3MF 耗材草稿"), options) != wxID_OK ||
                m_sequence != model_sequence || !external_3mf_filaments_current(*source_filaments))
                return true;
        }
    }
    const auto mix = m_model_preview->honor_mix_pending() ? m_model_preview->honor_mix_preview() : nullptr;
    std::function<bool()> mix_current;
    if (mix) {
        if (!m_workbench_import || !mix->configuration) return false;
        const auto* plater = wxGetApp().plater();
        mix_current = [weak = wxWeakRef<ModelGenerationPanel>(this), mix,
                           workspace_current = OrcaWorkspaceAdapter(wxGetApp().plater(), {}).capture_import_guard()] {
            return weak && !weak->m_shutdown && weak->m_model_preview &&
                weak->m_model_preview->honor_mix_preview() == mix &&
                !weak->m_model_preview->honor_mix_busy() &&
                weak->m_model_preview->leaf_edit_revision() == mix->leaf_revision &&
                workspace_current();
        };
        if (!plater || mix->configuration_signature != state.printer_filaments.signature ||
            ModelPreview3D::project_filament_references() != mix->project_references) {
            m_model_preview->synchronize_project_colors();
            return true;
        }
        if (warn_about_referenced_filaments(mix->affected_slots)) return true;
        const int confirm = wxWindow::NewControlId();
        const int cancel = wxWindow::NewControlId();
        RedesignConfirmationOptions options;
        options.style = 0;
        options.dismiss_result = cancel;
        style_workbench_color_confirmation(options);
        options.actions = {{confirm, _L("保留模型配色并去切片"), true},
                           {cancel, _L("返回工作台"), false}};
        const auto text = wxString::Format(_L("应用当前荣耀套装配色后去切片。目标 %d 色，模型实际使用 %u 色。"),
            mix->requested_count, unsigned(mix->used_colors));
        if (show_redesign_confirmation(this, text, _L("应用叠色配方"), options) != confirm ||
            !mix_current()) return true;
    }
    const bool use_workbench_palette = mix || m_model_preview->color_trial_state().enabled ||
        m_model_preview->applied_honor_mix();
    if (state.external_model && m_workbench_import && !use_workbench_palette) {
        AI::ModelImportRequest request;
        request.artifact.local_path = m_displayed_model_path.string();
        request.artifact.job_id = m_displayed_model_job_id;
        request.external_workbench_source = m_external_workbench_model;
        request.external_workbench_source["selected_plate"] = m_external_workbench_plate;
        request.topology_check_sha256 = m_model_preview->model_sha256();
        request.apply_round_base_preparation = m_model_preview->round_base_preview_enabled() &&
            external_workbench_supports_base(m_external_workbench_model, m_external_workbench_plate);
        m_model_preview->close_workbench_palette_popups();
        wxWeakRef<ModelGenerationPanel> weak(this);
        return m_workbench_import([weak, request = std::move(request), source_filaments, model_sequence](
            const auto& session, WorkbenchImportPrepared prepared) {
            if (source_filaments) {
                const auto current = [weak, source_filaments, model_sequence] {
                    return weak && weak->m_sequence == model_sequence && weak->external_3mf_filaments_current(*source_filaments);
                };
                if (!current()) return false;
                session->set_external_filaments(source_filaments, current, [weak](bool accepted) {
                    if (!weak || weak->m_shutdown) return;
                    weak->set_project_color_sync_suspended(false);
                    if (accepted) weak->m_beauty_color_gate_cache.reset();
                    weak->synchronize_workbench_project_palette(false);
                });
                weak->set_project_color_sync_suspended(true);
            }
            prepared(request);
            return true;
        });
    }
    if (!m_workbench_import) return finish_workbench_color_matching(nullptr, {});

    // A floating palette should not be part of the retained workbench frame.
    m_model_preview->close_workbench_palette_popups();
    wxWeakRef<ModelGenerationPanel> weak(this);
    return m_workbench_import([weak, mix, mix_current = std::move(mix_current)](
            std::shared_ptr<WorkbenchImportSession> session, WorkbenchImportPrepared prepared) {
        if (!weak) return false;
        if (mix) {
            if (!mix_current()) return false;
            session->set_honor_mix(mix, mix_current, [weak, mix](bool accepted) {
                if (!weak || weak->m_shutdown) return;
                weak->set_project_color_sync_suspended(false);
                if (accepted && weak->m_model_preview->honor_mix_preview() == mix) {
                    weak->m_model_preview->rebind_unchanged_project_colors();
                    weak->m_model_preview->accept_honor_mix();
                    weak->m_beauty_color_gate_cache.reset();
                }
                weak->synchronize_workbench_project_palette(false);
            });
            // Project-change notifications during publication must not replace
            // the preview while the native snapshot can still be rolled back.
            weak->set_project_color_sync_suspended(true);
        }
        const auto discard = [prepared] { prepared(std::nullopt); };
        return weak->request_workbench_filament_match(
            [weak, session, prepared](BeautyColorGateResult match) {
                if (!weak || session->cancelled() || !weak->finish_workbench_color_matching(
                        &match, prepared, bool(session->honor_mix())))
                    prepared(std::nullopt);
            }, discard, session);
    });
}

bool ModelGenerationPanel::finish_workbench_color_matching(const BeautyColorGateResult* prepared_match,
    WorkbenchImportPrepared prepared, bool staged_honor_mix)
{
    const auto state = workbench_snapshot();
    if (!state.can_import_for_slicing) return false;
    if (!state.check.model_sha256.empty() &&
        m_model_preview->model_sha256() != state.check.model_sha256) {
        m_workbench_check_result = {};
        m_workbench_check_result.status = WorkbenchCheckStatus::Failed;
        m_workbench_check_result.summary = "模型文件已变化，请重新执行检查后再导入。";
        refresh_post_generation_workbench();
        return false;
    }
    AI::GeneratedModelArtifact artifact;
    artifact.local_path = m_displayed_model_path.string();
    artifact.job_id = m_displayed_model_job_id;
    artifact.format = m_artifact_format;
    artifact.color_encoding = m_artifact_color_encoding;
    artifact.generation_palette = m_displayed_model_palette;
    if (prepared_match) {
        AI::ModelImportRequest request;
        request.artifact = artifact;
        request.color_mode = AI::ImportColorMode::NativeMatch;
        request.use_saved_printer_match = false;
        auto* bundle = wxGetApp().preset_bundle;
        if (const auto* honor_suite = m_model_preview->active_honor_filament_suite()) {
            const auto compatibility = bundle
                ? PrinterFilamentConfig::honor_suite_compatibility(*bundle, *honor_suite)
                : PrinterFilamentConfig::HonorSuiteCompatibility{};
            if (!compatibility.compatible) {
                const wxString reason = wxString::FromUTF8(compatibility.reason.empty()
                    ? "当前打印机不支持六实体色荣耀耗材套装" : compatibility.reason);
                const wxString message = _L("当前模型使用荣耀六实体色耗材套装，但打印机配置不兼容。\n\n") + reason +
                    _L("\n\n推荐将当前真实耗材色映射到模型，此操作不会改变打印机耗材配置。完成后请确认预览并再次点击“去切片”。");
                const int map_to_model = wxWindow::NewControlId();
                const int return_to_workbench = wxWindow::NewControlId();
                RedesignConfirmationOptions options;
                options.style = 0;
                options.dismiss_result = return_to_workbench;
                style_workbench_color_confirmation(options);
                options.actions = {{map_to_model, _L("将耗材色映射到模型"), true},
                                   {return_to_workbench, _L("返回工作台"), false}};
                prepared(std::nullopt);
                const int answer = show_redesign_confirmation(this, message, _L("套装与打印机不兼容"), options);
                if (answer == map_to_model) apply_workbench_printer_filaments(true);
                return true;
            }
        }
        const auto& match = *prepared_match;
        if (!match.matched) {
            if (staged_honor_mix || !match.can_show_import_comparison()) {
                m_workbench_operation_notice = match.error;
                if (m_workbench_operation_notice.empty())
                    m_workbench_operation_notice = staged_honor_mix
                        ? "荣耀叠色预览中有区域无法绑定耗材，请重新核对配色。"
                        : "当前没有可用的打印机耗材配置。";
                refresh_post_generation_workbench();
                return false;
            }

            wxWeakRef<ModelGenerationPanel> weak(this);
            const auto edit_revision = m_model_preview->leaf_edit_revision();
            const auto current = [&] {
                const auto* current_bundle = wxGetApp().preset_bundle;
                return weak && !weak->m_shutdown && weak->m_workbench_shell && weak->m_sequence == state.revision &&
                    weak->m_model_preview && weak->m_model_preview->model_sha256() == state.check.model_sha256 &&
                    weak->m_model_preview->leaf_edit_revision() == edit_revision && current_bundle &&
                    PrinterFilamentConfig::capture(*current_bundle).signature == state.printer_filaments.signature;
            };
            prepared(std::nullopt);
            if (!current()) return true;
            const auto action = show_workbench_import_color_comparison(
                m_workbench_shell, match.import_comparison, WorkbenchColorDestination::Slice);
            if (action == WorkbenchImportColorAction::Close) return true;
            if (!current()) {
                if (weak && !weak->m_shutdown) {
                    weak->m_workbench_operation_notice = "模型或耗材已变化，请重新点击“去切片”核对配色。";
                    weak->refresh_post_generation_workbench();
                }
                return true;
            }
            if (action == WorkbenchImportColorAction::MapToModel)
                apply_workbench_printer_filaments(/*physical_only=*/false, /*continue_to_slice=*/true);
            else {
                // The modal action explicitly requests slicing. The workbench
                // button still only configures and previews the filament colors.
                apply_model_palette_to_filaments([weak, revision = state.revision,
                    presentation = m_workbench_presentation_sequence](bool applied) {
                    if (applied && weak && !weak->m_shutdown && weak->m_workbench_presented &&
                        weak->m_sequence == revision && weak->m_workbench_presentation_sequence == presentation)
                        weak->request_workbench_color_matching();
                });
            }
            return true;
        }
        request.matched_colors = *match.matched;
        if (m_beauty_manual_color_dirty || (m_beauty_controls && m_beauty_controls->has_changes())) {
            m_workbench_operation_notice = "模型存在未保存的局部改色，请先保存后再导入。";
            refresh_post_generation_workbench();
            return false;
        }
        if (state.external_model) {
            request.external_workbench_source = m_external_workbench_model;
            request.external_workbench_source["selected_plate"] = m_external_workbench_plate;
            request.topology_check_sha256 = m_model_preview->model_sha256();
            request.apply_round_base_preparation = m_model_preview->round_base_preview_enabled() &&
                external_workbench_supports_base(m_external_workbench_model, m_external_workbench_plate);
            prepared(std::move(request));
            return true;
        }
        request.face_color_geometry_id = m_model_preview->geometry_id();
        request.topology_risk_confirmed = false;
        request.topology_risk_reason = state.import_topology_reason;
        request.topology_check_sha256 = state.check.model_sha256;
        request.native_repair_before_slice = false;
        request.native_repair_source_sha256.clear();
        request.apply_round_base_preparation = m_model_preview->round_base_preview_enabled();
        if (!workbench_import_request_allowed(state, request)) {
            m_workbench_operation_notice = state.check.status == WorkbenchCheckStatus::Attention
                ? "请先在检查提示中确认继续导入；当前检查结果只绑定本次模型。"
                : "当前模型未通过可导入检查，无法进入切片。";
            refresh_post_generation_workbench();
            return false;
        }
        prepared(std::move(request));
    } else m_color_matching(artifact);
    return true;
}

bool ModelGenerationPanel::prepare_workbench_import_request_async(AI::ModelImportRequest request,
    std::shared_ptr<WorkbenchImportSession> session,
    std::function<void(AI::ModelImportRequest, std::string)> completion)
{
    Presentation::assert_gui_thread();
    if (m_shutdown || !m_model_preview || !session || !session->valid()) return false;
    if (request.external_workbench_source.is_object()) {
        wxGetApp().CallAfter([completion = std::move(completion), request = std::move(request)]() mutable {
            completion(std::move(request), {});
        });
        return true;
    }
    const auto portrait = capture_portrait_import_preparation(request);
    nlohmann::json native_reference, native_check;
    if (native_workbench_context_matches(m_native_workbench_context) &&
        WorkbenchArtifacts::native_partition_has_exact_mesh(m_native_workbench_partition_reference)) {
        native_reference = m_native_workbench_partition_reference;
        native_check = m_native_workbench_partition_certificate;
        if (m_model_preview->has_native_portrait_partition_conflict() ||
            !m_model_preview->import_subface_color_overrides(true).empty() ||
            native_reference.at("geometry_id") != m_model_preview->geometry_id() ||
            native_reference.at("appearance_id") != m_model_preview->semantic_source_content_id())
            throw std::runtime_error("Native portrait import contains uncommitted geometry or subfaces.");
    }
    const auto hash = m_model_preview->model_sha256();
    const auto path = m_displayed_model_path;
    const auto sequence = m_sequence;
    const auto task = m_import_preparation_scope.begin(path.string(), Presentation::TaskLifetime::Transaction);
    wxWeakRef<ModelGenerationPanel> weak(this);
    struct Prepared {
        AI::ModelImportRequest request;
        std::shared_ptr<const VerifiedModelFiles> files;
        std::string error;
        bool source_changed {false}, portrait_changed {false};
    };
    return Presentation::background_tasks().submit(task,
        [request = std::move(request), path, hash, portrait, native_reference, native_check, session](
                const Presentation::TaskContext& context) mutable {
            Prepared prepared;
            prepared.request = std::move(request);
            const auto canceled = [&] { return context.canceled() || session->cancelled(); };
            if (canceled()) return prepared;
            try {
                auto files = std::make_shared<VerifiedModelFiles>();
                if (!files->verify(path, hash)) {
                    prepared.source_changed = true;
                    prepared.error = "模型文件已变化，请重新执行检查后再导入。";
                    return prepared;
                }
                if (portrait) {
                    try { portrait(prepared.request); }
                    catch (...) { prepared.portrait_changed = true; throw; }
                }
                if (canceled()) return prepared;
                BeautyWorkbenchControls::prepare_import(path, prepared.request);
                if (native_reference.is_object())
                    freeze_native_import_topology_proof(prepared.request, native_reference, native_check, canceled);
                if (!files->current()) {
                    prepared.source_changed = true;
                    prepared.error = "模型文件已变化，请重新执行检查后再导入。";
                } else prepared.files = std::move(files);
            } catch (const std::exception& error) { prepared.error = error.what(); }
            return prepared;
        }, [weak, path, sequence, task, session, completion = std::move(completion)](
                Presentation::TaskResult<Prepared> outcome) mutable {
            if (!weak || weak->m_shutdown || !weak->m_import_preparation_scope.matches(task) || !session->valid()) return;
            auto prepared = std::move(outcome.value).value_or(Prepared{});
            if (outcome.error) prepared.error = "模型导入失败，工作副本已保留。";
            if (outcome.canceled || session->cancelled()) { completion({}, {}); return; }
            if (sequence != weak->m_sequence || path != weak->m_displayed_model_path ||
                (prepared.files && !prepared.files->current()))
                prepared.error = "模型或工程状态已变化，或正在执行其他处理任务。请完成当前操作后重新导入。";
            if (prepared.source_changed)
                weak->fail_workbench_check(prepared.error, WorkbenchCheckIssue::SourceChanged);
            if (prepared.portrait_changed && weak->m_beauty_controls) weak->m_beauty_controls->set_dirty(true);
            completion(std::move(prepared.request), std::move(prepared.error));
        }, Presentation::TaskPriority::Visible);
}

bool ModelGenerationPanel::request_enable_portrait(bool enabled)
{
    if (enabled && !workbench_snapshot().portrait_available) return false;
    if (!post_generation_ui_state().can_edit) return false;
    m_portrait_mode = enabled;
    if (m_beauty_controls) m_beauty_controls->set_portrait_enabled(enabled);
    refresh_model_finishing();
    publish_workbench_state();
    return true;
}

bool ModelGenerationPanel::request_save_and_return()
{
    if (m_workbench_editing && m_beauty_overlay_bar && m_model_preview->beauty_edit_input_pending()) return false;
    if (!post_generation_ui_state().can_edit) return false;
    if (m_workbench_editing) {
        if (!beauty_color_match_current()) {
            m_finishing_status->SetLabel(_L("当前模型配色尚未完整绑定到耗材；已暂停保存，请恢复兼容配置后重试。"));
            m_workbench_operation_notice = m_finishing_status->GetLabel().ToUTF8().data();
            show_beauty_save_error(m_finishing_status->GetLabel());
            refresh_controls();
            return false;
        }
    }
    m_model_preview->synchronize_project_colors();
    // Applying printer filaments deliberately starts from an invalidated
    // project match: the staged bundle contains the new slot identities and
    // must be committed before the match can become valid again.  The normal
    // save path still requires a valid match, while the application path is
    // protected by commit_printer_filament_application()'s source signature
    // check and rolls back on any failure.
    if (!m_apply_filaments_saving && !m_model_preview->project_matching_valid()) {
        m_finishing_status->SetLabel(_L("打印机或槽位已变化，请重新进入打印机耗材试色后保存。"));
        m_status->SetLabel(m_finishing_status->GetLabel());
        m_workbench_operation_notice = "打印机或槽位已变化，请重新进入打印机耗材试色后保存。";
        show_beauty_save_error(m_finishing_status->GetLabel());
        refresh_controls();
        publish_workbench_state();
        return false;
    }
    m_save_and_return = true;
    if (m_beauty_manual_color_dirty) {
        if (m_beauty_transactions && !m_beauty_transactions->begin(
                BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor)) {
            m_save_and_return = false;
            return false;
        }
        if (m_model_preview->beauty_surface_paint_dirty()) export_beauty_paint_candidate();
        else export_semantic_candidate();
        if (!m_finishing_running) m_save_and_return = false;
    }
    else if (!m_finishing_candidate.empty()) accept_model_finishing();
    else if (m_beauty_controls && m_beauty_controls->has_changes()) {
        if (m_model_preview->leaf_editing() || !m_model_preview->face_color_overrides().empty()) {
            if (m_beauty_transactions && !m_beauty_transactions->begin(
                    BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor)) {
                m_save_and_return = false;
                return false;
            }
            export_semantic_candidate();
        } else preview_model_finishing();
        if (!m_finishing_running) m_save_and_return = false;
    }
    else {
        m_save_and_return = false;
        complete_return_overview();
        ensure_workbench_check();
    }
    return true;
}

void ModelGenerationPanel::finish_workbench_save()
{
    if (!m_save_and_return || m_finishing_running || m_workbench_check_running || m_busy) return;
    if (!m_finishing_candidate.empty() && m_finishing_result.success) {
        accept_model_finishing();
        if (!m_finishing_running) m_save_and_return = false;
    } else if (m_finishing_result.success && (!m_beauty_controls || !m_beauty_controls->has_changes())) {
        m_save_and_return = false;
        complete_return_overview();
        ensure_workbench_check();
    } else m_save_and_return = false;
}

} // namespace Slic3r::GUI
