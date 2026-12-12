#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "ModelGenerationPresentation.hpp"
#include "ModelPreview3D.hpp"
#include "BeautyRestorePreparation.hpp"
#include "BeautyWorkbenchControls.hpp"
#include "BeautyWorkbenchTransactionController.hpp"
#include "WorkbenchStyle.hpp"
#include "slic3r/GUI/AI/Orca/OrcaPrintPaletteSnapshot.hpp"
#include "slic3r/GUI/AI/Orca/WorkbenchPrinterFilaments.hpp"
#include "slic3r/GUI/AI/Model/BeautyDocument.hpp"
#include "slic3r/GUI/AI/Model/BeautyMetadata.hpp"
#include "slic3r/GUI/AI/Model/BeautySurface.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/GUI.hpp"
#include "slic3r/GUI/GUI_Utils.hpp"
#include "slic3r/GUI/Plater.hpp"
#include "slic3r/GUI/PartPlate.hpp"
#include "slic3r/GUI/Widgets/Button.hpp"
#include "slic3r/GUI/Widgets/TextInput.hpp"
#include "libslic3r/PresetBundle.hpp"
#include "libslic3r/Print.hpp"
#include "slic3r/GUI/I18N.hpp"
#include <boost/filesystem.hpp>
#include <nlohmann/json.hpp>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/filedlg.h>
#include <wx/notebook.h>
#include <wx/numformatter.h>
#include <wx/msgdlg.h>
#include <wx/menu.h>
#include <wx/textctrl.h>
#include <wx/tglbtn.h>
#include <wx/scrolwin.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/weakref.h>
#include <wx/wrapsizer.h>
#include <wx/wupdlock.h>

namespace Slic3r::GUI {
using namespace ModelGenerationPresentation;
namespace {
constexpr int beauty_finishing_tools[] = {4, 1, 3, 5, 1};
// Native wrapping may keep an entire CJK sentence as one word. Measure the
// displayed text so a narrow tool panel never truncates its instructions.
void wrap_workbench_text(wxStaticText* label, int width, bool preserve_lines = false)
{
    wxString source = label->GetLabel(), line, result;
    source.Replace("\r", "");
    if (!preserve_lines) source.Replace("\n", "");
    for (wxUniChar character : source) {
        if (character == '\n') {
            result += line + "\n"; line.clear();
            continue;
        }
        wxString next = line; next += character;
        if (!line.empty() && label->GetTextExtent(next).x > width) {
            result += line + "\n"; line.clear();
        }
        line += character;
    }
    const wxString wrapped = result + line;
    label->SetLabel(wrapped);
    wxClientDC dc(label);
    dc.SetFont(label->GetFont());
    label->SetMinSize(wxSize(1, dc.GetMultiLineTextExtent(wrapped).y + label->FromDIP(2)));
}

void apply_workbench_theme(wxWindow* window, bool enabled,
                           const wxColour& enabled_surface = wxColour(32, 32, 35))
{
    if (!window) return;
    const wxColour surface = enabled ? enabled_surface : *wxWHITE;
    const wxColour text = enabled ? wxColour(238, 240, 244) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
    window->SetBackgroundColour(surface);
    window->SetForegroundColour(text);
    for (wxWindow* child : window->GetChildren())
        apply_workbench_theme(child, enabled, enabled_surface);
    if (auto* toggle = dynamic_cast<WorkbenchSwitch*>(window)) toggle->rescale_workbench();
}

}
bool ModelGenerationPanel::finishing_workbench_layout_ready(bool enabled) const
{
    const bool common_ready = GetSizer() && m_generation_content && m_generation_header &&
        m_model_page && m_model_page->GetSizer() && m_comparison_panel &&
        m_workbench_view_host && m_workbench_view_host->GetSizer() && m_workbench_shell &&
        m_model_preview && m_model_stats && m_front_model_view && m_reset_model_view &&
        m_workflow_panel && m_preview_area && m_expand_images && m_zoom_out && m_zoom_in &&
        m_zoom_fit && m_preview_zoom && m_finishing_shortcut && m_preview_stage_hint &&
        m_preview_message && m_result_summary && m_preview_kind && m_model_decision_panel;
    if (!common_ready) return false;
    return enabled ? m_local_recolor_toggle != nullptr :
        m_workbench_overview_actions && m_workbench_history_toggle && m_finishing_gray;
}

void ModelGenerationPanel::set_finishing_workbench(bool enabled)
{
    if (m_finishing_workbench == enabled) return;
    if (!finishing_workbench_layout_ready(enabled)) {
        BOOST_LOG_TRIVIAL(error) << "Refusing workbench mode switch because its window layout is incomplete: enabled="
            << enabled << ", page_initialized=" << m_page_initialized
            << ", model_page=" << bool(m_model_page)
            << ", comparison=" << bool(m_comparison_panel)
            << ", workbench_host=" << bool(m_workbench_view_host)
            << ", workbench_shell=" << bool(m_workbench_shell);
        return;
    }
    if (!enabled) set_workbench_presented(false);
    // Reparent, theme and lay out the shared viewport before exposing the new mode.
    wxWindowUpdateLocker mode_updates(this);
    m_finishing_workbench = enabled;
    if (enabled) {
        m_model_page->GetSizer()->Detach(m_comparison_panel);
        m_comparison_panel->Reparent(m_workbench_view_host);
        m_workbench_view_host->GetSizer()->Add(m_comparison_panel, 1, wxEXPAND);
    } else {
        layout_workbench_overview();
        m_workbench_view_host->GetSizer()->Detach(m_comparison_panel);
        m_comparison_panel->Reparent(m_model_page);
        m_model_page->GetSizer()->Insert(0, m_comparison_panel, 1, wxEXPAND | wxALL, FromDIP(12));
    }
    GetSizer()->Show(m_generation_content, !enabled, true);
    m_generation_header->Show(!enabled);
    m_workbench_shell->Show(enabled);
    SetBackgroundColour(enabled ? m_workbench_shell->GetParent()->GetBackgroundColour() : *wxWHITE);
    if (enabled) m_workbench_shell->SetBackgroundColour(m_workbench_shell->GetParent()->GetBackgroundColour());
    m_model_preview->set_selection_preview_suppressed(enabled &&
        ((!m_finishing_candidate.empty() && !m_finishing_before) || (!m_finishing_accepted_path.empty() &&
         m_displayed_model_path == m_finishing_accepted_path)));
    m_model_preview->set_beauty_view(enabled);
    m_model_preview->set_color_controls_visible(!enabled);
    m_model_stats->Show(!enabled);
    m_front_model_view->Show(!enabled);
    m_reset_model_view->Show(!enabled);
    apply_workbench_theme(m_finishing_panel, enabled);
    apply_workbench_theme(m_workbench_footer, enabled);
    if (!m_workbench_history_sidebar_mounted)
        apply_workbench_theme(m_workbench_history_panel, enabled, workbench_overview_history_fill);
    if (enabled && m_workbench_history_search && !m_workbench_history_sidebar_mounted) {
        m_workbench_history_search->SetBackgroundColour(wxColour(49, 49, 54));
        m_workbench_history_search->SetForegroundColour(wxColour(235, 235, 235));
    }
    update_workbench_history_visibility();
    if (m_model_preview && m_model_preview->GetParent()) {
        auto* model_card = m_model_preview->GetParent();
        // The workbench stage supplies the frame. Fill the model column all
        // the way to its clip region and the shared edge with history.
        const int preview_margin = enabled ? 0 : FromDIP(10);
        m_comparison_panel->GetSizer()->GetItem(model_card)->SetBorder(preview_margin);
        model_card->GetSizer()->GetItem(m_model_preview)->SetBorder(preview_margin);
        model_card->SetWindowStyleFlag(enabled ? wxBORDER_NONE : wxBORDER_SIMPLE);
        model_card->SetMinSize(enabled ? wxSize(FromDIP(420), FromDIP(480))
                                       : wxSize(FromDIP(440), FromDIP(560)));
        m_model_preview->SetMinSize(enabled ? wxSize(FromDIP(420), FromDIP(480))
                                            : wxSize(FromDIP(420), FromDIP(280)));
        model_card->SetBackgroundColour(enabled ? workbench_overview_card_fill : *wxWHITE);
        if (model_card->GetParent())
            model_card->GetParent()->SetBackgroundColour(enabled ? workbench_overview_card_fill : wxColour(241, 244, 245));
    }
    // Switching views is not a model transaction. Keep the current Beauty
    // timeline so returning to the workbench can still undo its edits.
    if (enabled && m_preview_book) { m_preview_book->SetSelection(0); show_model_comparison(); }
    m_workflow_panel->Show(!enabled);
    m_preview_area->Show(!enabled);
    m_expand_images->SetValue(false);
    m_expand_images->Show(!enabled);
    m_zoom_out->Show(!enabled); m_zoom_in->Show(!enabled);
    m_zoom_fit->Show(!enabled); m_preview_zoom->Show(!enabled);
    m_finishing_shortcut->SetLabel(enabled ? _L("返回作品／导入") : _L("进入工作台"));
    m_preview_stage_hint->Show(!enabled);
    m_preview_message->Show(!enabled);
    m_result_summary->Show(!enabled);
    m_preview_kind->SetLabel(enabled ? _L("美颜工作台") : _L("结果对照"));
    if (enabled) {
        m_local_recolor_toggle->SetValue(false);
        const int operation = m_beauty_controls ? m_beauty_controls->operation_index() : 0;
        if (m_finishing_tool && operation >= 0 && operation < int(std::size(beauty_finishing_tools)))
            m_finishing_tool->SetSelection(beauty_finishing_tools[operation]);
    }
    if (m_finishing_tool) m_finishing_tool->Show(!enabled);
    m_model_decision_panel->Hide();
    refresh_local_recolor_controls();
    if (!enabled) { m_finishing_gray->SetValue(false); m_model_preview->set_gray_view(false); }
    update_finishing_selection();
    refresh_model_finishing();
    Layout();
    m_comparison_panel->Layout();
    // Re-evaluate the three-column breakpoint immediately when switching
    // modes; the panel size itself may not change during the toggle.
    m_comparison_panel->SendSizeEvent();
    m_model_page->Layout(); m_model_page->FitInside(); m_model_page->Scroll(0, 0);
    // Thumbnail targets depend on which history surface is visible after the switch.
    if (enabled) refresh_workbench_history();
    if (enabled && m_library_entries.empty())
        load_library_entries();
}

PostGenerationUiState ModelGenerationPanel::post_generation_ui_state() const
{
    auto state = derive_post_generation_ui_state(
        m_finishing_workbench ? PostGenerationUiState::Mode::Workbench
                              : PostGenerationUiState::Mode::Result,
        m_model_preview_ready,
        !m_displayed_model_path.empty(),
        m_busy || m_preview_loading || m_workbench_import_running || m_beauty_restore_running,
        m_finishing_running || (m_workbench_check_running && !has_external_workbench_model()),
        (m_beauty_transactions && m_beauty_transactions->processing()) ||
            (m_model_preview && m_model_preview->semantic_processing()) ||
            (m_portrait_task && m_portrait_task->snapshot().running()) ||
            (m_finishing_workbench && m_model_preview && m_model_preview->selection_busy()),
        !m_finishing_candidate.empty(),
        m_finishing_before || m_finishing_compare_held,
        m_finishing_workbench && m_beauty_controls && m_beauty_controls->has_changes(),
        !m_finishing_undo_path.empty() || (m_model_preview && m_model_preview->can_undo_selection()) ||
            (m_beauty_transactions && m_beauty_transactions->undo_count() > 0),
        !m_finishing_redo_path.empty() || (m_model_preview && m_model_preview->can_redo_selection()) ||
            (m_beauty_transactions && m_beauty_transactions->redo_count() > 0),
        m_workbench_load_error);
    if (m_finishing_workbench && m_workbench_editing && !beauty_color_match_current()) {
        // A live filament edit invalidates the saved native-slot identity
        // immediately, before the asynchronous recheck has had a chance to
        // publish Checking/Blocked into the sidebar.
        state.can_edit = false;
        state.can_switch_version = false;
        state.can_preview = false;
        state.can_accept = false;
        state.can_redo = false;
        state.can_import = false;
    }
    const int tool = m_finishing_tool ? m_finishing_tool->GetSelection() : -1;
    if (AI::model_artifact_format(m_displayed_model_path) == "glb" && (tool == 3 || tool == 5))
        state.can_preview = false;
    return state;
}

void ModelGenerationPanel::update_finishing_selection()
{
    m_model_preview->set_beauty_editing_active(m_finishing_workbench && m_workbench_editing,
        m_beauty_overlay_bar != nullptr);
    if (m_workbench_editing && m_beauty_overlay_bar) {
        // A pending stroke owns its projection and its current tool until it finishes or is cancelled.
        if (!m_model_preview->beauty_edit_input_pending())
            m_model_preview->set_selection_enabled(post_generation_ui_state().can_edit && !m_model_preview->cell_editing());
        return;
    }
    const bool local = m_finishing_workbench && m_workbench_editing && (m_finishing_tool->GetSelection() == 1 || m_finishing_tool->GetSelection() == 4 || m_finishing_tool->GetSelection() == 5);
    m_model_preview->set_selection_enabled(local && post_generation_ui_state().can_edit &&
        !m_workbench_check_running && !m_model_preview->semantic_processing() &&
        (m_finishing_candidate.empty() || m_finishing_workbench));
    if (!local) return;
    const auto selected = m_model_preview->selected_face_count();
    const auto protected_faces = m_model_preview->protected_face_count();
    m_finishing_selection_status->SetLabel(wxString::Format(_L("已选 %llu 个面 · 保护 %llu 个面"),
        static_cast<unsigned long long>(selected), static_cast<unsigned long long>(protected_faces)));
    update_region_mode();
}

void ModelGenerationPanel::refresh_model_finishing()
{
    if (!m_finishing_panel) return;
    if (!m_finishing_undo_path.empty() && m_displayed_model_path != m_finishing_accepted_path) {
        m_finishing_undo_path.clear(); m_finishing_accepted_path.clear();
    }
    if (!m_finishing_running && !m_finishing_candidate.empty() && m_displayed_model_path != m_finishing_source) {
        // Selecting a different library model invalidates only the unaccepted
        // local preview, never the selected file or its history record.
        boost::system::error_code ignored;
        if (m_displayed_model_path != m_finishing_candidate)
            boost::filesystem::remove(AI::model_io_path(m_finishing_candidate), ignored);
        clear_unaccepted_beauty_candidates();
        m_beauty_session->clear_draft();
        m_beauty_reoptimization_before.reset();
        m_finishing_candidate_region_evidence.reset();
        m_finishing_candidate_secondary_evidence.reset();
        m_finishing_candidate_secondary_error.clear();
        if (m_beauty_transactions) m_beauty_transactions->reset();
        m_finishing_candidate.clear();
        m_finishing_candidate_original_appearance = {};
        m_finishing_candidate_original_appearance_error.clear();
        m_finishing_source.clear(); m_finishing_undo_path.clear();
        m_model_preview->set_selection_preview_suppressed(false);
    }
    const bool pending = !m_finishing_candidate.empty();
    const bool ready = m_model_preview_ready && is_nonempty_model(m_displayed_model_path);
    const bool transaction_busy = (m_portrait_task && m_portrait_task->snapshot().running()) || m_workbench_check_running || (m_beauty_transactions && m_beauty_transactions->processing()) ||
        m_model_preview->semantic_processing() ||
        (m_finishing_workbench && m_model_preview->selection_busy());
    const bool show_beauty_actions = m_finishing_workbench && m_workbench_editing && !m_beauty_overlay_bar && !m_workbench_check_running &&
        !(m_workbench_auto_repair && (m_finishing_running || pending));
    const bool show_finishing_panel = m_finishing_workbench && m_workbench_editing && !m_beauty_overlay_bar &&
        (ready || m_finishing_running || pending);
    const bool repaint_layout = m_finishing_workbench &&
        (m_finishing_panel->IsShown() != show_finishing_panel ||
         m_workbench_history_panel->IsShown() != m_workbench_history_state.panel_visible(
             m_workbench_history_sidebar_mounted, m_finishing_workbench, m_workbench_editing) ||
         m_workbench_footer->IsShown() != show_beauty_actions);
    // Status/progress updates do not change the page structure. Freezing the
    // GL host for those updates lets Windows retain stale child surfaces.
    std::unique_ptr<wxWindowUpdateLocker> workbench_updates;
    if (repaint_layout && m_workbench_shell)
        workbench_updates = std::make_unique<wxWindowUpdateLocker>(m_workbench_shell);
    m_finishing_panel->Show(show_finishing_panel);
    m_workbench_footer->Show(show_beauty_actions);
    const auto beauty_source = pending ? m_finishing_candidate : m_displayed_model_path;
    const auto ui_state = post_generation_ui_state();
    if ((workbench_beauty_editing_available || has_external_workbench_model()) && m_beauty_controls) {
        m_beauty_controls->set_color_gate(m_beauty_color_gate_state, m_beauty_color_gate_message);
        m_beauty_controls->synchronize(beauty_source, ui_state.can_edit,
            show_finishing_panel,
            m_busy || m_finishing_running || transaction_busy, pending, generated_models_root());
    }
    const bool editable = ui_state.can_edit && !m_model_preview->selection_busy();
    const int tool = m_finishing_tool->GetSelection();
    const bool cleanup = tool == 5;
    const bool local = tool == 1 || cleanup || tool == 4;
    const bool color = tool == 2 || tool == 4;
    if (!m_finishing_workbench || m_workbench_editing)
        m_model_preview->set_color_controls_visible(!m_finishing_workbench || tool == 2);
    const bool selection_visible = local || tool == 4;
    const bool show_more_selection = !m_finishing_workbench ||
        (m_beauty_controls && m_beauty_controls->more_tools_open());
    m_finishing_selection_section->Show(m_finishing_workbench && selection_visible && show_more_selection);
    m_finishing_selection_section->SetLabel(m_finishing_selection_open ? _L("收起选择区域") : _L("选择区域"));
    m_finishing_selection_controls->Show(selection_visible && show_more_selection &&
        (!m_finishing_workbench || m_finishing_selection_open));
    m_finishing_overlay_row->Show(selection_visible && show_more_selection &&
        (!m_finishing_workbench || m_finishing_selection_open));
    m_finishing_overlay->Enable(editable && !pending);
    const bool beauty_editable = m_finishing_workbench && editable;
    m_finishing_selection_controls->Enable((editable && !pending) || beauty_editable);
    m_finishing_tool->Enable(editable && !pending);
    m_finishing_preset->Show(!m_finishing_workbench && !color && tool != 3 && !cleanup);
    m_finishing_smooth->Show(!m_finishing_workbench && !color && tool != 3 && !cleanup);
    m_finishing_strength->Show(!m_finishing_workbench && !color && tool != 3);
    m_finishing_strength_value->Show(!m_finishing_workbench && !color && tool != 3);
    m_finishing_strength_value->SetLabel(wxString::Format(_L("处理强度：%d%%"), m_finishing_strength->GetValue()));
    m_finishing_cleanup_hint->Show(cleanup);
    m_finishing_gray->Show(!m_finishing_workbench && !color && !cleanup);
    m_finishing_strength->SetToolTip(cleanup
        ? _L("力度越大，可合并的杂色块越大。仅处理选区内部；不会自动识别五官、纽扣或花纹。")
        : _L("强度越高，柔化越明显。保护轮廓与细小结构；可随时调整并重新预览。"));
    m_finishing_repair->Show(!m_finishing_workbench && tool == 3);
    // Automatic topology repairs are committed without a user candidate
    // review.  Keep the footer free of the legacy compare affordance while
    // that save transaction is running; manual beauty candidates retain it.
    const bool beauty_comparable = m_beauty_session->source() && beauty_session_has_changes();
    const bool beauty_footer_processing = transaction_busy || m_finishing_running ||
        m_beauty_color_gate_state == BeautyColorGateState::Checking ||
        (m_beauty_controls && m_beauty_controls->partitioning());
    const bool beauty_compare_available = beauty_workbench_compare_available(
        ready, beauty_footer_processing, m_beauty_color_gate_state, pending, beauty_comparable);
    m_finishing_compare_model->Show(m_finishing_workbench
        ? !beauty_footer_processing
        : (pending && !m_workbench_auto_repair));
    m_finishing_compare_model->Enable(m_finishing_workbench
        ? beauty_compare_available
        : editable && pending && !m_workbench_auto_repair);
    m_finishing_compare_model->SetLabel(m_finishing_workbench
        ? (m_finishing_before ? _L("查看修改后") : _L("修改前后对比"))
        : (m_finishing_before ? _L("当前为处理前") : _L("按住查看处理前")));
    if (m_finishing_compare_model->GetParent()->IsShownOnScreen())
        m_finishing_compare_model->GetParent()->Layout();
    m_finishing_preview->Enable(editable);
    m_finishing_preview->SetLabel(pending ? _L("按当前强度重新预览") : cleanup ? _L("预览去杂效果") : _L("预览处理效果"));
    m_finishing_preset->Enable(editable);
    m_finishing_smooth->Enable(editable);
    m_finishing_repair->Enable(editable);
    m_finishing_strength->Enable(editable && (cleanup || m_finishing_smooth->GetValue()));
    for (wxButton* button : {m_finishing_compare, m_finishing_accept, m_finishing_discard}) {
        button->Show(pending && !m_finishing_workbench); button->Enable(editable);
    }
    m_finishing_preview->Show(!m_finishing_workbench && !m_finishing_running && (!color || (tool == 4 && pending)));
    m_finishing_cancel->Show(!m_finishing_workbench && (m_finishing_running || transaction_busy));
    m_finishing_undo->Show(!m_finishing_workbench && !m_finishing_undo_path.empty() && !pending && !m_finishing_running);
    m_finishing_undo->Enable(editable);
    if (!m_finishing_redo_path.empty() && m_displayed_model_path != m_finishing_redo_source)
        m_finishing_redo_path.clear();
    m_finishing_redo->Show(!m_finishing_workbench && !m_finishing_redo_path.empty() && !pending && !m_finishing_running);
    m_finishing_redo->Enable(editable);
    const auto* honor_progress = workbench_honor_optimization_status();
    if (pending || m_finishing_running || transaction_busy || honor_progress) {
        // A generated-model result can have an automatic topology candidate
        // from the background workbench check.  That candidate belongs to the
        // workbench review flow; it must not relabel the generation page as a
        // Beauty preview or remove its workbench entry point.
        const bool generation_result = m_ui_model_generation_context && !m_finishing_workbench;
        m_status->SetLabel(generation_result && !m_workbench_check_running && !m_finishing_running
            ? _L("3D 模型已生成，可打开工作台查看与检查。")
            : honor_progress ? wxString::FromUTF8(honor_progress)
            : m_native_workbench_partition_running ? wxString::FromUTF8(m_workbench_operation_notice)
            : m_workbench_check_running ? wxString::FromUTF8(workbench_check_status_line(m_workbench_check_result))
            : m_finishing_running ? _L("正在本地处理，可切换页面或取消。")
            : transaction_busy ? _L("正在处理人像区域，可旋转、缩放、查看日志或取消。")
            : _L("美颜预览就绪，接受新版本后可导入。"));
        m_import->Disable(); m_recheck_model->Disable(); m_visual_review_model->Disable();
        if (!beauty_editable) m_local_recolor_panel->Hide();
        m_discard->Disable();
        m_preprocess->Disable(); m_generate->Disable();
        // Disabling selection cancels its worker; let the busy guard block new input.
        if (!beauty_editable && !m_model_preview->selection_busy()) m_model_preview->set_selection_enabled(false);
        if (local) m_finishing_selection_status->SetLabel(wxString::Format(_L("本次处理 %llu 个面 · 未选区域受保护"),
            static_cast<unsigned long long>(m_finishing_options.selected_faces.size())));
    }
    if (m_finishing_running) m_stop->Hide();
    if (m_displayed_model_job_id.rfind("finish-", 0) == 0) {
        m_recheck_model->Disable(); m_visual_review_model->Disable();
        m_recheck_model->SetToolTip(_L("本地处理版本请导入准备页，检查实际打印条件。"));
    }
    wrap_workbench_text(m_finishing_status,
        std::max(FromDIP(80), m_finishing_scroll->GetClientSize().x - FromDIP(34)));
    wrap_workbench_text(m_finishing_selection_status, FromDIP(240));
    if (m_finishing_panel->IsShownOnScreen()) {
        m_finishing_panel->Layout();
        m_finishing_scroll->Layout();
        m_finishing_scroll->FitInside();
        if (auto* page = dynamic_cast<wxScrolledWindow*>(m_finishing_panel->GetParent())) {
            page->Layout(); page->FitInside();
        }
    }
    if (m_workbench_history_scroller) {
        // Browsing is independent of replacing the active asset. In particular
        // importing or checking must not disable the scrollbar or reset cards.
        update_workbench_history_actions();
    }
    if (m_finishing_workbench) {
        const auto state = post_generation_ui_state();
        m_beauty_controls->set_history_permissions(state.can_undo, state.can_redo);
        refresh_post_generation_workbench();
    }
    if (m_apply_filaments_saving && !m_save_and_return && !m_busy && !m_finishing_running && !m_beauty_restore_running) {
        // Restoration refreshes controls before the export callback sets its
        // final failure message. Wait for that callback to finish before rollback.
        wxWeakRef<ModelGenerationPanel> weak(this);
        CallAfter([weak] {
            if (!weak || weak->m_shutdown || !weak->m_apply_filaments_saving ||
                weak->m_save_and_return || weak->m_busy || weak->m_finishing_running ||
                weak->m_beauty_restore_running) return;
            weak->m_workbench_operation_notice = into_u8(weak->m_finishing_status->GetLabel());
            weak->finish_printer_filament_application(false);
            weak->refresh_controls();
        });
    }
    // Queue one paint after thawing and the final layout, rather than exposing
    // each native child independently through recursive synchronous Update().
    workbench_updates.reset();
    if (repaint_layout) queue_workbench_surface_refresh();
    if (m_save_and_return && !m_busy && !m_finishing_running && !m_workbench_check_running) {
        wxWeakRef<ModelGenerationPanel> weak(this);
        CallAfter([weak] { if (weak && !weak->m_shutdown) weak->finish_workbench_save(); });
    }
}

void ModelGenerationPanel::reset_beauty_asset()
{
    if (!m_beauty_session) return;
    clear_beauty_paint_candidate();
    reset_portrait_session();
    // Explicit history navigation starts a new asset, not an unmatched Beauty
    // session inherited from the previous model.
    m_workbench_editing = false;
    cancel_beauty_color_gate();
    if (m_workbench_check_cancel) m_workbench_check_cancel->store(true);
    Presentation::background_tasks().retire(m_workbench_check_worker);
    m_workbench_check_cancel.reset();
    finish_workbench_check_timing("asset-replaced");
    m_workbench_check_running = m_workbench_auto_repair = false;
    clear_pending_workbench_ai_palette();
    m_workbench_check_path.clear();
    m_workbench_check_result = {};
    m_workbench_operation_notice.clear();
    m_workbench_printer_filament_error.clear();
    m_applied_filaments_saved_model.clear();
    m_applied_filaments_saved_signature.clear();
    clear_unaccepted_beauty_candidates();
    m_finishing_source.clear();
    m_finishing_candidate.clear();
    m_finishing_undo_path.clear();
    m_finishing_accepted_path.clear();
    m_finishing_redo_path.clear();
    m_finishing_redo_source.clear();
    m_finishing_redo_id.clear();
    m_finishing_id.clear();
    m_finishing_source_context = {};
    m_finishing_restore_context = {};
    m_finishing_restore_selection = {};
    m_finishing_redo_preview = {};
    m_finishing_options = {};
    m_finishing_result = {};
    m_finishing_candidate_face_overrides.clear();
    m_finishing_candidate_semantic_faces.clear();
    m_finishing_candidate_semantic_subfaces.clear();
    m_finishing_candidate_semantic_provenance = {};
    m_finishing_candidate_baked_appearance = nullptr;
    m_finishing_candidate_region_evidence.reset();
    m_finishing_candidate_secondary_evidence.reset();
    m_finishing_candidate_original_appearance = {};
    m_finishing_candidate_original_appearance_error.clear();
    m_beauty_compare_draft.reset();
    m_beauty_matched_colors.reset();
    m_beauty_color_gate_state = BeautyColorGateState::Unchecked;
    m_beauty_color_gate_message.clear();
    m_beauty_color_gate_cache.reset();
    m_beauty_color_gate_cache_key.clear();
    m_beauty_color_gate_configuration_signature.clear();
    m_finishing_before = m_finishing_compare_held = m_save_and_return = false;
    m_portrait_mode = false;
    if (m_beauty_controls) m_beauty_controls->reset_asset();
    m_beauty_session->reset();
    m_beauty_reoptimization_before.reset();
    m_portrait_draft_before.reset();
    m_portrait_preview_draft.reset();
    m_beauty_manual_color_dirty = false;
}

std::function<void()> ModelGenerationPanel::capture_model_context()
{
    return [this, job = m_job_id, displayed = m_displayed_model_job_id,
        artifact = m_artifact_path, source = m_displayed_model_path, palette = m_job_palette, roles = m_job_palette_roles,
        display_palette = m_displayed_model_palette, display_roles = m_displayed_model_palette_roles,
        printable = m_job_use_printable_colors, manifest = m_color_intent_path,
        schema = m_color_intent_schema, hash = m_color_intent_sha256, format = m_artifact_format,
        encoding = m_artifact_color_encoding, quality = m_model_quality, visual = m_visual_quality,
        refinement = m_model_refinement, library = m_library_model_loaded] {
        // Undo/redo restores a legitimate asset context. Give it a fresh route
        // identity so delayed notifications cannot restore the previous version.
        if (m_displayed_model_job_id != displayed || m_displayed_model_path != source)
            ++m_model_generation_session;
        m_job_id = job; m_displayed_model_job_id = displayed;
        m_artifact_path = artifact; m_displayed_model_path = source;
        m_job_palette = palette; m_job_palette_roles = roles;
        m_displayed_model_palette = display_palette; m_displayed_model_palette_roles = display_roles;
        m_job_use_printable_colors = printable; m_color_intent_path = manifest;
        m_color_intent_schema = schema; m_color_intent_sha256 = hash;
        m_artifact_format = format; m_artifact_color_encoding = encoding;
        m_model_quality = quality; m_visual_quality = visual; m_model_refinement = refinement;
        m_library_model_loaded = library; m_ready = m_artifact_download_started = m_model_preview_ready = true;
        m_last_imported_model_path.clear();
    };
}

BeautyCandidateSnapshot ModelGenerationPanel::capture_beauty_candidate() const
{
    BeautyCandidateSnapshot snapshot;
    if (wxGetApp().preset_bundle)
        snapshot.project_printer = wxGetApp().preset_bundle->printers.get_selected_preset_name();
    snapshot.source = m_finishing_source.empty() ? m_displayed_model_path : m_finishing_source;
    snapshot.candidate = m_finishing_candidate;
    snapshot.model_sha256 = snapshot.candidate.empty()
        ? (m_beauty_session->source() && m_beauty_session->source()->source == snapshot.source
            ? m_beauty_session->source()->model_sha256 : m_model_preview->model_sha256())
        : (!m_finishing_result.output_sha256.empty() ? m_finishing_result.output_sha256
            : m_model_preview->model_sha256());
    snapshot.id = m_finishing_id;
    snapshot.geometry_id = m_model_preview->geometry_id();
    snapshot.original_appearance = m_model_preview->original_appearance_reference();
    snapshot.original_appearance_error = m_model_preview->original_appearance_error();
    snapshot.result = m_finishing_result;
    snapshot.options = m_finishing_options;
    snapshot.selection = m_model_preview->selection_state();
    snapshot.color_trial = m_model_preview->color_trial_state();
    snapshot.initial_color_trial = m_model_preview->initial_color_trial_snapshot();
    snapshot.applied_honor_mix = m_model_preview->applied_honor_mix();
    snapshot.manual_color_dirty = m_beauty_manual_color_dirty;
    snapshot.dirty = m_beauty_controls && m_beauty_controls->has_changes();
    snapshot.face_overrides = m_model_preview->face_color_overrides();
    snapshot.semantic_faces = (m_finishing_candidate.empty() || m_beauty_manual_color_dirty) && m_model_preview->semantic_result_active()
        ? m_model_preview->import_face_color_overrides(true) : m_finishing_candidate_semantic_faces;
    snapshot.semantic_subfaces = (m_finishing_candidate.empty() || m_beauty_manual_color_dirty) && m_model_preview->semantic_result_active()
        ? m_model_preview->import_subface_color_overrides(true) : m_finishing_candidate_semantic_subfaces;
    snapshot.semantic_provenance = m_finishing_candidate_semantic_provenance;
    snapshot.region_evidence = m_model_preview->semantic_region_evidence();
    snapshot.region_evidence_error = m_model_preview->semantic_region_evidence_error();
    snapshot.secondary_evidence = m_model_preview->secondary_region_evidence();
    snapshot.secondary_evidence_error = m_model_preview->secondary_region_evidence_error();
    snapshot.color_blocks=m_model_preview->portrait_color_blocks();
    snapshot.native_portrait_partition=m_model_preview->native_portrait_partition();
    snapshot.printer_restore=m_model_preview->printer_restore_snapshot();
    snapshot.matched_colors = m_beauty_matched_colors;
    snapshot.matched_configuration_signature = m_beauty_color_gate_configuration_signature;
    snapshot.shape_details = m_model_preview->portrait_shape_details();
    snapshot.shapes_unlocked = m_model_preview->portrait_shapes_unlocked();
    snapshot.leaf_edits=m_model_preview->leaf_edit_metadata();
    if (m_beauty_controls) snapshot.partition = m_beauty_controls->capture_partition();
    return snapshot;
}

void ModelGenerationPanel::prepare_beauty_restoration(BeautyCandidateSnapshot snapshot,
    std::function<void(std::shared_ptr<BeautyRestorePreparation>)> complete)
{
    Presentation::assert_gui_thread();
    auto completion = std::make_shared<std::function<void(std::shared_ptr<BeautyRestorePreparation>)>>(std::move(complete));
    auto failed = [&](const std::string& error) {
        auto result = std::make_shared<BeautyRestorePreparation>(); result->error = error;
        if (*completion) (*completion)(std::move(result));
    };
    if (m_shutdown || !m_model_preview || m_beauty_restore_running || m_preview_loading) {
        failed("版本恢复失败，当前模型保持不变。"); return;
    }
    const auto sequence = m_sequence;
    const auto model_session = m_model_generation_session;
    const auto path = snapshot.candidate.empty() ? snapshot.source : snapshot.candidate;
    const auto metadata = AI::beauty_metadata_path(path, generated_models_root());
    const auto task = m_beauty_restore_scope.begin(path.string(), Presentation::TaskLifetime::Transaction);
    wxWeakRef<ModelGenerationPanel> weak(this);
    m_beauty_restore_running = true;
    refresh_controls();
    const bool accepted = Presentation::background_tasks().submit(task,
        [snapshot = std::move(snapshot), path, metadata](const Presentation::TaskContext& context) {
            auto result = std::make_shared<BeautyRestorePreparation>();
            try {
                const auto canceled = [&] { return context.canceled(); };
                if (canceled()) return result;
                const auto hash = snapshot.model_sha256.empty() ? AI::model_artifact_sha256(path) : snapshot.model_sha256;
                auto files = std::make_shared<VerifiedModelFiles>();
                if (!files->verify(path, hash)) throw std::runtime_error("历史模型文件缺失或已变更");
                boost::system::error_code ec;
                const auto metadata_hash = boost::filesystem::is_regular_file(metadata, ec)
                    ? AI::model_artifact_sha256(metadata) : std::string{};
                if (!files->verify(metadata, metadata_hash, true))
                    throw std::runtime_error("历史模型记录已变更");
                const std::optional<OriginalAppearanceReference> appearance =
                    snapshot.original_appearance.valid() || !snapshot.original_appearance_error.empty()
                        ? std::optional<OriginalAppearanceReference>(snapshot.original_appearance) : std::nullopt;
                if (!ModelPreview3D::prepare_model(path, result->model, result->error, snapshot.face_overrides,
                        metadata, true, canceled, nullptr, appearance)) return result;
                const auto& original = result->model.original_appearance;
                if (original.valid() && (!files->verify(original.carrier_model, original.carrier_sha256) ||
                        !files->verify(original.origin_model, original.origin_sha256)))
                    throw std::runtime_error("历史模型原色来源已变更");
                if (result->model.artifact_sha256 != hash || !files->current())
                    throw std::runtime_error("历史模型文件缺失或已变更");
                result->model.prepare_render_geometry(canceled);
                result->model.installation_files = std::move(files);
            } catch (const std::exception& error) { result->error = error.what(); }
            return result;
        }, [weak, task, sequence, model_session, completion](
                Presentation::TaskResult<std::shared_ptr<BeautyRestorePreparation>> outcome) mutable {
            if (!weak || !weak->m_beauty_restore_scope.owns(task)) return;
            weak->m_beauty_restore_running = false;
            if (weak->m_shutdown || sequence != weak->m_sequence || model_session != weak->m_model_generation_session) return;
            auto prepared = outcome.value ? std::move(*outcome.value) : std::make_shared<BeautyRestorePreparation>();
            if (outcome.canceled || outcome.error) prepared->error = "版本恢复失败，当前模型保持不变。";
            if (*completion) (*completion)(std::move(prepared));
            if (weak) weak->refresh_controls();
        }, Presentation::TaskPriority::Visible);
    if (!accepted) {
        m_beauty_restore_running = false;
        failed("版本恢复失败，当前模型保持不变。");
        refresh_controls();
    }
}

void ModelGenerationPanel::restore_beauty_candidate_async(BeautyCandidateSnapshot snapshot,
    std::function<void(bool)> complete)
{
    wxWeakRef<ModelGenerationPanel> weak(this);
    // Capture before moving the worker input: argument evaluation order must
    // not turn the commit snapshot into a moved-from value.
    auto commit_snapshot = std::make_shared<BeautyCandidateSnapshot>(snapshot);
    prepare_beauty_restoration(std::move(snapshot), [weak, commit_snapshot, complete = std::move(complete)](auto prepared) {
        if (!weak || weak->m_shutdown) return;
        const bool ok = weak->restore_beauty_candidate_prepared(*commit_snapshot, prepared);
        if (complete) complete(ok);
    });
}

bool ModelGenerationPanel::restore_beauty_candidate_prepared(const BeautyCandidateSnapshot& snapshot,
    const std::shared_ptr<BeautyRestorePreparation>& preparation)
{
    Presentation::assert_gui_thread();
    if (!preparation || !preparation->error.empty()) return false;
    const auto path = snapshot.candidate.empty() ? snapshot.source : snapshot.candidate;
    if (snapshot.model_sha256.empty() || preparation->model.path != path ||
        preparation->model.artifact_sha256 != snapshot.model_sha256) return false;
    if (auto* bundle = wxGetApp().preset_bundle;
        !snapshot.can_restore_project_config(bundle ? bundle->printers.get_selected_preset_name() : std::string())) {
        m_workbench_operation_notice = "这条记录属于另一台打印机。切回原打印机后可恢复耗材。";
        refresh_post_generation_workbench();
        return false;
    }
    if (snapshot.project_config && !snapshot.project_filament_action && wxGetApp().plater()) {
        const size_t retained = snapshot.project_presets.size();
        for (const auto& plate : wxGetApp().plater()->model().plates_custom_gcodes)
            for (const auto& code : plate.second.gcodes)
                if ((code.type == CustomGCode::ColorChange || code.type == CustomGCode::ToolChange) &&
                    code.extruder > int(retained)) {
                    m_workbench_operation_notice = "准备页换色指令仍使用本次新增叠色，请先移除该引用再撤销耗材应用";
                    refresh_controls(); return false;
                }
        for (const auto* object : wxGetApp().plater()->model().objects) {
            auto used = [&](const auto& config) {
                for (const char* key : {"extruder", "support_filament", "support_interface_filament"})
                    if (config.has(key) && config.opt_int(key) > int(retained)) return true;
                return false;
            };
            bool referenced = used(object->config);
            for (const auto& range : object->layer_config_ranges) referenced = referenced || used(range.second);
            for (const auto* volume : object->volumes) {
                referenced = referenced || used(volume->config);
                for (int slot : volume->get_extruders()) referenced = referenced || slot > int(retained);
            }
            if (referenced) {
                m_workbench_operation_notice = "准备页对象仍使用本次新增叠色，请先撤销该模型导入再撤销耗材应用";
                refresh_controls(); return false;
            }
        }
    }
    std::string config_error;
    if (snapshot.project_config && (!wxGetApp().preset_bundle || !wxGetApp().plater() ||
        !ProjectConfigRestore::validate(*snapshot.project_config, snapshot.project_presets, *wxGetApp().preset_bundle, config_error))) {
        m_workbench_operation_notice = "无法恢复耗材配置：" + config_error; return false;
    }
    const auto view = m_model_preview->view_state();
    size_t triangles = 0, colors = 0;
    Vec3d dimensions;
    std::string error;
    bool config_changed = false;
    if (snapshot.project_config) {
        auto& bundle = *wxGetApp().preset_bundle;
        config_changed = bundle.project_config != *snapshot.project_config || bundle.filament_presets != snapshot.project_presets;
        PresetBundle staged(bundle);
        staged.project_config = *snapshot.project_config;
        staged.filament_presets = snapshot.project_presets;
        std::vector<PrinterFilamentSlotRemap::Change> changes;
        for (size_t count = bundle.filament_presets.size(); count > snapshot.project_presets.size(); --count)
            changes.push_back({{}, int(count - 1), 0});
        for (size_t at = bundle.filament_presets.size(); at < snapshot.project_presets.size(); ++at)
            changes.push_back({{at}, -1, -1});
        auto* plater = wxGetApp().plater();
        const bool restored = snapshot.project_filament_action
            ? plater->replay_printer_filament_action(*snapshot.project_filament_action,
                snapshot.project_filament_after, config_error)
            : plater->apply_printer_filament_config(staged, changes, config_error);
        if (!restored) {
            m_workbench_operation_notice = "无法恢复耗材配置：" + config_error; return false;
        }
    }
    invalidate_printer_filament_trial_for_model_change();
    if (!m_model_preview->load_prepared_model(std::move(preparation->model), {}, triangles, dimensions, colors, error)) {
        // Only undo the configuration action just committed above; a no-op
        // restoration must never undo an unrelated project action.
        if (snapshot.project_filament_action) {
            wxGetApp().plater()->replay_printer_filament_action(*snapshot.project_filament_action,
                !snapshot.project_filament_after, config_error);
        } else if (config_changed) wxGetApp().plater()->undo();
        m_finishing_status->SetLabel(_L("版本恢复失败，当前模型保持不变：") + from_u8(error));
        return false;
    }
    m_model_preview->restore_view(view);
    m_model_preview_ready = true;
    m_workbench_load_error = false;
    m_model_stats->SetLabel(wxString::Format(_L("%llu 个三角面 · %llu 个原始色值\n%.1f × %.1f × %.1f mm"),
        static_cast<unsigned long long>(triangles), static_cast<unsigned long long>(colors),
        dimensions.x(), dimensions.y(), dimensions.z()));
    m_finishing_source = snapshot.source;
    m_finishing_candidate = snapshot.candidate;
    m_finishing_id = snapshot.id;
    m_finishing_result = snapshot.result;
    m_finishing_options = snapshot.options;
    m_finishing_candidate_face_overrides = snapshot.face_overrides;
    m_finishing_candidate_semantic_faces = snapshot.semantic_faces;
    m_finishing_candidate_semantic_subfaces = snapshot.semantic_subfaces;
    m_finishing_candidate_semantic_provenance = snapshot.semantic_provenance;
    m_finishing_candidate_region_evidence = snapshot.region_evidence;
    m_finishing_candidate_region_error = snapshot.region_evidence_error;
    m_finishing_candidate_secondary_evidence = snapshot.secondary_evidence;
    m_finishing_candidate_secondary_error = snapshot.secondary_evidence_error;
    m_finishing_candidate_original_appearance = snapshot.candidate.empty()
        ? OriginalAppearanceReference {} : snapshot.original_appearance;
    m_finishing_candidate_original_appearance_error = snapshot.candidate.empty()
        ? std::string {} : snapshot.original_appearance_error;
    m_model_preview->restore_semantic_region_evidence(snapshot.region_evidence, snapshot.region_evidence_error);
    m_model_preview->restore_secondary_region_evidence(snapshot.secondary_evidence, snapshot.secondary_evidence_error);
    m_model_preview->restore_portrait_shapes(snapshot.shape_details, snapshot.shapes_unlocked);
    m_model_preview->restore_leaf_edits(snapshot.leaf_edits);
    if (m_beauty_controls) m_beauty_controls->restore_partition_snapshot(snapshot.partition);
    m_model_preview->restore_color_trial_without_recognition(snapshot.color_trial);
    if (!snapshot.semantic_faces.empty() || !snapshot.semantic_subfaces.empty()) {
        m_model_preview->set_saved_semantic_result(snapshot.semantic_faces, snapshot.semantic_subfaces);
        m_model_preview->synchronize_project_bound_semantics(snapshot.color_trial, m_model_preview->color_trial_state());
        m_finishing_candidate_semantic_faces = m_model_preview->import_face_color_overrides(true);
        m_finishing_candidate_semantic_subfaces = m_model_preview->import_subface_color_overrides(true);
    }
    if (!m_model_preview->restore_native_portrait_partition(snapshot.native_portrait_partition) ||
        !m_model_preview->restore_portrait_color_blocks(snapshot.color_blocks))
        return false;
    m_model_preview->restore_initial_color_trial_snapshot(snapshot.initial_color_trial);
    m_model_preview->restore_printer_restore_snapshot(snapshot.printer_restore);
    if (snapshot.applied_honor_mix && !m_model_preview->restore_applied_honor_mix(snapshot.applied_honor_mix))
        return false;
    m_beauty_matched_colors = snapshot.matched_colors;
    m_beauty_color_gate_configuration_signature = snapshot.matched_configuration_signature;
    if (snapshot.matched_colors && snapshot.matched_colors->valid() && wxGetApp().preset_bundle) {
        const auto configuration = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle);
        const auto native = OrcaPrintPaletteSnapshot::capture(*wxGetApp().preset_bundle);
        const bool compatible = snapshot.matched_colors->source_sha256 == snapshot.model_sha256 &&
            snapshot.matched_colors->geometry_id == m_model_preview->geometry_id() &&
            configuration.signature == snapshot.matched_configuration_signature &&
            snapshot.matched_colors->material_fingerprint == native.material_fingerprint &&
            snapshot.matched_colors->process_fingerprint == native.process_fingerprint;
        m_beauty_color_gate_state = compatible
            ? BeautyColorGateState::Compatible : BeautyColorGateState::Blocked;
        m_beauty_color_gate_message = compatible
            ? "模型颜色已逐面绑定到当前耗材，可安全编辑。"
            : "恢复的版本与当前耗材配置不兼容；新增编辑和保存已暂停。";
    } else if (m_workbench_editing) {
        m_beauty_color_gate_state = BeautyColorGateState::Blocked;
        m_beauty_color_gate_message = "恢复的版本没有完整耗材槽位记录；请重新完成配色检查。";
    }
    if (snapshot.geometry_id == m_model_preview->geometry_id() &&
        snapshot.selection.selected.size() == m_model_preview->editing_face_count())
        m_model_preview->restore_selection_state(snapshot.selection);
    m_finishing_selection_state = snapshot.selection;
    m_finishing_before = false;
    m_beauty_manual_color_dirty = snapshot.manual_color_dirty;
    if (m_beauty_controls) m_beauty_controls->set_dirty(snapshot.dirty);
    m_model_preview->set_selection_preview_suppressed(!snapshot.candidate.empty());
    m_finishing_compare->SetLabel(_L("查看处理前"));
    if (m_beauty_transactions) {
        if (snapshot.candidate.empty()) m_beauty_transactions->mark_editing();
        else m_beauty_transactions->mark_preview_ready();
    }
    refresh_controls();
    update_finishing_selection();
    return true;
}

void ModelGenerationPanel::record_beauty_candidate(BeautyWorkbenchTransactionController::OperationKind kind,
                                                   std::shared_ptr<BeautyCandidateSnapshot> before)
{
    if (!m_finishing_workbench || !m_beauty_transactions || !before) return;
    auto after = std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate());
    if (before->project_config && wxGetApp().preset_bundle) {
        after->project_config = std::make_shared<DynamicPrintConfig>(wxGetApp().preset_bundle->project_config);
        after->project_presets = wxGetApp().preset_bundle->filament_presets;
        after->project_filament_action = before->project_filament_action;
        after->project_filament_after = bool(after->project_filament_action);
    }
    m_beauty_session->record(kind, std::move(before), std::move(after), beauty_session_ports());
}

BeautyWorkbenchSession<BeautyCandidateSnapshot>::Ports ModelGenerationPanel::beauty_session_ports()
{
    return {
        {}, {}, // GUI consumers restore only through the strict asynchronous port.
        [](const boost::filesystem::path& path) {
            boost::system::error_code ignored;
            boost::filesystem::remove(AI::model_io_path(path), ignored);
        },
        [this](const BeautyCandidateSnapshot& snapshot, std::function<void(bool)> complete) {
            restore_beauty_candidate_async(snapshot, std::move(complete));
        }};
}

void ModelGenerationPanel::clear_unaccepted_beauty_candidates(size_t start)
{
    if (!m_beauty_session) return;
    m_beauty_session->clear_candidates(start, m_finishing_accepted_path, beauty_session_ports());
}

} // namespace Slic3r::GUI
