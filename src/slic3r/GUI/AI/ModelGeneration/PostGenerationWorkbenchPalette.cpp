#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "ModelPreview3D.hpp"
#include "BeautyRestorePreparation.hpp"
#include "BeautyWorkbenchControls.hpp"
#include "BeautyWorkbenchTransactionController.hpp"
#include "ModelGenerationPresentation.hpp"
#include "WorkbenchStyle.hpp"
#include "slic3r/GUI/ColorPickerDialog.hpp"
#include "slic3r/GUI/Redesign/RedesignMessageDialog.hpp"
#include "slic3r/GUI/I18N.hpp"
#include "slic3r/GUI/Plater.hpp"
#include "slic3r/GUI/PartPlate.hpp"
#include "slic3r/GUI/PresetComboBoxes.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/AI/Orca/OrcaPrintPaletteSnapshot.hpp"
#include "slic3r/GUI/Presentation/UiRuntime.hpp"
#include <wx/display.h>
#include <wx/menu.h>
#include <wx/sizer.h>
#include <wx/utils.h>
#include <wx/weakref.h>
#include <wx/wupdlock.h>
#include <wx/wrapsizer.h>
#include <boost/filesystem/fstream.hpp>
#include <cctype>
#include <utility>

namespace Slic3r::GUI {

struct ModelPreviewColorControls::PaletteDetails {
    struct Row {
        wxPanel* panel;
        wxPanel* chip;
        WorkbenchStaticText* hex;
        WorkbenchStaticText* label;
        WorkbenchSwitch* keep;
    };

    explicit PaletteDetails(wxWindow* owner)
        : anchor(owner), window(new WorkbenchFloatingCard(wxGetTopLevelParent(owner)))
    {
        auto* dialog = window.get();
        const auto title = _L("色卡详情");
        dialog->SetTitle(title);
        dialog->SetFont(owner->GetFont());
        root = new wxBoxSizer(wxVERTICAL);
        auto* header = new wxPanel(dialog, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE);
        header->SetName("ai_content_color");
        header->SetBackgroundColour(dialog->GetBackgroundColour());
        auto* header_line = new wxBoxSizer(wxHORIZONTAL);
        auto* caption = new WorkbenchLabel(header, title);
        caption->SetFont(wxGetApp().bold_font());
        caption->SetForegroundColour(wxColour(235, 235, 235));
        reset = workbench_button(header, _L("重置试色"));
        header_line->Add(caption, 1, wxALIGN_CENTER_VERTICAL);
        header_line->Add(reset, 0);
        header->SetSizer(header_line);
        root->Add(header, 0, wxEXPAND | wxALL);

        for (wxWindow* handle : {static_cast<wxWindow*>(header), static_cast<wxWindow*>(caption)}) {
            handle->SetCursor(wxCursor(wxCURSOR_SIZING));
            handle->Bind(wxEVT_LEFT_DOWN, [this, handle](wxMouseEvent& event) {
                if (drag_handle || !window) return;
                drag_offset = handle->ClientToScreen(event.GetPosition()) - window->GetPosition();
                drag_handle = handle;
                handle->CaptureMouse();
            });
            handle->Bind(wxEVT_MOTION, [this, handle](wxMouseEvent&) {
                if (drag_handle == handle && handle->HasCapture()) move_with_pointer();
            });
            handle->Bind(wxEVT_LEFT_UP, [this, handle](wxMouseEvent&) {
                if (drag_handle != handle) return;
                move_with_pointer();
                end_drag();
            });
            handle->Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) {
                drag_handle = nullptr;
            });
        }

        scroll = new WorkbenchScrolledWindow(dialog, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
        scroll->SetBackgroundColour(dialog->GetBackgroundColour());
        list = new wxBoxSizer(wxVERTICAL);
        scroll->SetSizer(list);
        root->Add(scroll, 1, wxEXPAND | wxLEFT | wxRIGHT);
        auto* footer = new wxBoxSizer(wxHORIZONTAL);
        status = new WorkbenchLabel(dialog);
        status->SetForegroundColour(wxColour(185, 185, 190));
        done = workbench_button(dialog, _L("完成"));
        footer->Add(status, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, dialog->FromDIP(8));
        footer->Add(done, 0, wxALIGN_CENTER_VERTICAL);
        root->Add(footer, 0, wxEXPAND | wxALL);
        dialog->SetSizer(root);

        for (auto& row : rows) {
            row.panel = new wxPanel(scroll, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxCLIP_CHILDREN);
            row.panel->SetName("ai_content_color");
            row.panel->SetBackgroundColour(wxColour(38, 38, 42));
            auto* line = new wxBoxSizer(wxHORIZONTAL);
            row.chip = new wxPanel(row.panel, wxID_ANY);
            row.chip->SetName("ai_content_color");
            row.chip->SetBackgroundStyle(wxBG_STYLE_PAINT);
            row.chip->Bind(wxEVT_PAINT, [chip = row.chip](wxPaintEvent&) {
                wxAutoBufferedPaintDC dc(chip);
                dc.SetBackground(wxBrush(chip->GetBackgroundColour()));
                dc.Clear();
            });
            row.hex = new WorkbenchStaticText(row.panel, wxID_ANY, wxEmptyString);
            row.hex->SetForegroundColour(wxColour(235, 235, 235));
            row.label = new WorkbenchStaticText(row.panel, wxID_ANY, _L("保留"));
            row.label->SetForegroundColour(wxColour(200, 200, 204));
            row.keep = new WorkbenchSwitch(row.panel, _L("保留"));
            line->Add(row.chip, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, dialog->FromDIP(8));
            line->Add(row.hex, 1, wxALIGN_CENTER_VERTICAL);
            line->Add(row.label, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, dialog->FromDIP(4));
            line->Add(row.keep, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, dialog->FromDIP(6));
            row.panel->SetSizer(line);
            list->Add(row.panel, 0, wxEXPAND | wxBOTTOM);
            row.panel->Hide();
        }
    }

    wxRect display_area(int display = wxNOT_FOUND) const
    {
        if (display == wxNOT_FOUND)
            display = wxDisplay::GetFromWindow(window->IsShown() ? window.get() : anchor.get());
        return wxDisplay(display == wxNOT_FOUND ? 0 : display).GetClientArea();
    }

    void move_inside_display(wxPoint position, int display = wxNOT_FOUND)
    {
        const wxRect area = display_area(display);
        const wxSize size = window->GetSize();
        position.x = std::clamp(position.x, area.x, std::max(area.x, area.x + area.width - size.x));
        position.y = std::clamp(position.y, area.y, std::max(area.y, area.y + area.height - size.y));
        if (window->GetPosition() != position) window->Move(position);
    }

    void move_with_pointer()
    {
        if (!window) return;
        const auto cursor = wxGetMousePosition();
        move_inside_display(cursor - drag_offset, wxDisplay::GetFromPoint(cursor));
    }

    void end_drag()
    {
        auto* handle = std::exchange(drag_handle, nullptr);
        if (handle && handle->HasCapture()) handle->ReleaseMouse();
    }

    void resize()
    {
        const wxRect area = display_area();
        const auto* owner = window->GetParent();
        const int host_height = owner ? owner->GetClientSize().y : area.height;
        const int width = std::min(window->FromDIP(420), area.width);
        status->SetLabel(notice);
        status->Wrap(std::max(1, width - window->FromDIP(104)));
        scroll->SetMinSize(wxSize(0, 0));
        const int controls_height = root->CalcMin().y;
        const int maximum_height = std::min(area.height,
            std::max(window->FromDIP(240), host_height * 3 / 4));
        const int list_height = std::min(list->CalcMin().y, std::max(0, maximum_height - controls_height));
        scroll->SetMinSize(wxSize(0, list_height));
        const wxSize size(width, list_height + controls_height);
        const bool size_changed = window->GetClientSize() != size;
        if (size_changed) window->SetClientSize(size);
        window->Layout();
        scroll->FitInside();
        if (size_changed || !window->IsShown())
            apply_workbench_floating_card_shape(window.get(), 8, window->GetBackgroundColour());
        if (window->IsShown()) move_inside_display(window->GetPosition());
    }

    void rescale()
    {
        if (!window || window->IsBeingDeleted()) return;
        const int margin = window->FromDIP(12);
        scroll->SetScrollRate(0, margin);
        reset->SetMinSize(window->FromDIP(wxSize(92, 32)));
        done->SetMinSize(window->FromDIP(wxSize(72, 32)));
        for (auto* item : root->GetChildren()) item->SetBorder(margin);
        for (const auto& row : rows) {
            row.panel->SetMinSize(window->FromDIP(wxSize(-1, 36)));
            row.chip->SetMinSize(window->FromDIP(wxSize(42, 22)));
            row.keep->rescale_workbench();
            list->GetItem(row.panel)->SetBorder(window->FromDIP(4));
        }
        resize();
    }

    void position_initial()
    {
        const auto* owner = window->GetParent();
        const wxRect bounds = owner ? owner->GetScreenRect() : anchor->GetScreenRect();
        const int margin = window->FromDIP(16);
        move_inside_display(wxPoint(bounds.GetRight() + 1 - window->GetSize().x - margin,
            anchor->GetScreenRect().y + margin));
    }

    void show_colors(const std::vector<Color>& colors, bool show_keep, bool enable_keep, bool allow_edit,
        const PreviewPalette::RetainedRows& locks, const wxString& message)
    {
        bool layout_changed = notice != message;
        notice = message;
        if (editable != allow_edit) {
            editable = allow_edit;
            for (const auto& row : rows) {
                for (auto* control : {static_cast<wxWindow*>(row.chip), static_cast<wxWindow*>(row.hex)}) {
                    control->SetCursor(editable ? wxCursor(wxCURSOR_HAND) : wxNullCursor);
                    control->SetToolTip(editable ? _L("修改试色颜色") : wxEmptyString);
                }
            }
        }
        for (size_t index = 0; index < rows.size(); ++index) {
            const auto& row = rows[index];
            layout_changed |= row.panel->Show(index < colors.size());
            if (index >= colors.size()) continue;
            const auto color = wx_color(colors[index]);
            if (row.chip->GetBackgroundColour() != color) {
                row.chip->SetBackgroundColour(color);
                row.chip->Refresh(false);
            }
            const auto hex = color.GetAsString(wxC2S_HTML_SYNTAX);
            if (row.hex->GetLabel() != hex) {
                row.hex->SetLabel(hex);
                const auto label = wxString::Format(_L("保留颜色 %s"), hex);
                row.keep->SetName(label);
                row.keep->SetToolTip(label);
            }
            const bool row_changed = row.label->Show(show_keep);
            row.keep->Show(show_keep);
            if (show_keep) {
                if (row.keep->GetValue() != locks[index]) row.keep->SetValue(locks[index]);
                if (row.keep->IsEnabled() != enable_keep) row.keep->Enable(enable_keep);
            }
            if (row_changed) row.panel->Layout();
        }
        if (layout_changed) resize();
    }

    wxWeakRef<wxWindow> anchor;
    wxWeakRef<WorkbenchFloatingCard> window;
    wxWindow* drag_handle {nullptr};
    WorkbenchScrolledWindow* scroll;
    wxBoxSizer* root;
    wxBoxSizer* list;
    WorkbenchLabel* status;
    WorkbenchButton* reset;
    WorkbenchButton* done;
    std::array<Row, PreviewPalette::max_preview_colors> rows;
    wxPoint drag_offset;
    wxString notice;
    bool editable {false};
    bool picker_open {false};
};

ModelPreviewColorControls::~ModelPreviewColorControls()
{
    cancel_workbench_count();
    dismiss_workbench_palette_details();
}

void ModelPreviewColorControls::show_workbench_palette_details(wxWindow* owner)
{
    if (!m_workbench_editable || !workbench_palette_details_available() || !owner->IsShownOnScreen()) return;
    if (m_palette_details && m_palette_details->window) {
        m_palette_details->window->Raise();
        return;
    }

    auto details = m_palette_details = std::make_shared<PaletteDetails>(owner);
    auto* dialog = details->window.get();
    wxWeakRef<ModelPreviewColorControls> weak(this);
    const auto close = [weak, details] {
        if (weak && weak->m_palette_details == details) weak->finish_workbench_palette_details();
    };
    details->done->Bind(wxEVT_BUTTON, [close](wxCommandEvent&) { close(); });
    dialog->Bind(wxEVT_CLOSE_WINDOW, [close](wxCloseEvent&) { close(); });
    dialog->Bind(wxEVT_CHAR_HOOK, &ModelPreviewColorControls::on_workbench_palette_key, this);
    if (auto* host = dialog->GetParent())
        host->Bind(wxEVT_CHAR_HOOK, &ModelPreviewColorControls::on_workbench_palette_key, this);
    dialog->Bind(wxEVT_DPI_CHANGED, [details](wxDPIChangedEvent& event) {
        event.Skip();
        if (details->window) details->window->CallAfter([details] { details->rescale(); });
    });

    for (size_t index = 0; index < details->rows.size(); ++index) {
        const auto& row = details->rows[index];
        for (auto* control : {static_cast<wxWindow*>(row.chip), static_cast<wxWindow*>(row.hex)}) {
            control->Bind(wxEVT_LEFT_UP, [weak, details, index, anchor = row.chip](wxMouseEvent& event) {
                if (weak && weak->m_palette_details == details && details->editable)
                    weak->edit_workbench_palette_color(index, anchor);
                else
                    event.Skip();
            });
        }
        auto* keep = row.keep;
        keep->Bind(wxEVT_TOGGLEBUTTON, [weak, details, index, keep](wxCommandEvent& event) {
            const int source = weak ? weak->workbench_palette_source() : -1;
            if (!weak || weak->m_palette_details != details || !weak->m_workbench_editable ||
                (source != 0 && source != 2) || !weak->workbench_count_editable() ||
                index >= weak->workbench_palette_colors().size()) {
                keep->SetValue(!event.IsChecked());
                return;
            }
            const auto pending = weak->m_workbench_count_requests.pending()
                ? weak->m_workbench_count_requests.latest() : std::nullopt;
            if (pending && pending->kind == WorkbenchPaletteCountRequests::Kind::Reset) {
                keep->SetValue(!event.IsChecked());
                return;
            }
            weak->cancel_workbench_count();
            const bool checked = event.IsChecked();
            auto* original = weak->current_source() == 1 && weak->workbench_printer_source
                ? weak->workbench_printer_source() : nullptr;
            if (original) original->locks[index] = checked;
            else weak->m_locks[index]->SetValue(checked);
            // A native click changes GetValue() before dispatch, but the painted toggle still has the old bitmap.
            keep->SetValue(checked);
            if (pending) weak->request_workbench_count(pending->count, true);
            weak->sync_workbench_count_controls();
            weak->sync_workbench_palette_details();
        });
    }
    details->reset->Bind(wxEVT_BUTTON, [weak, details](wxCommandEvent&) {
        if (!weak || weak->m_palette_details != details || !weak->m_workbench_editable) return;
        weak->reset_workbench_trial();
        if (weak->m_palette_details == details) details->scroll->Scroll(0, 0);
    });

    sync_workbench_palette_details();
    details->rescale();
    details->position_initial();
    dialog->Show();
}

void ModelPreviewColorControls::present_workbench_palette_details()
{
    auto* dialog = m_palette_details ? m_palette_details->window.get() : nullptr;
    if (!dialog || !dialog->IsShownOnScreen()) return;
#ifdef __WXMSW__
    // Swatches use their native background, which must be erased and repainted on restore.
    ::RedrawWindow(dialog->GetHandle(), nullptr, nullptr,
        RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
#else
    dialog->Refresh();
    dialog->Update();
#endif
}

void ModelPreviewColorControls::dismiss_workbench_palette_details()
{
    auto details = std::move(m_palette_details);
    if (!details || !details->window || details->window->IsBeingDeleted()) return;
    auto* dialog = details->window.get();
    if (auto* host = dialog->GetParent())
        host->Unbind(wxEVT_CHAR_HOOK, &ModelPreviewColorControls::on_workbench_palette_key, this);
    dialog->Unbind(wxEVT_CHAR_HOOK, &ModelPreviewColorControls::on_workbench_palette_key, this);
    details->end_drag();
    details->window->Hide();
    details->window->Destroy();
}

void ModelPreviewColorControls::finish_workbench_palette_details()
{
    if (m_workbench_count_requests.tracking()) {
        cancel_workbench_count();
        sync_workbench_count_controls();
    }
    dismiss_workbench_palette_details();
}

void ModelPreviewColorControls::on_workbench_palette_key(wxKeyEvent& event)
{
    if (m_palette_details && !m_palette_details->picker_open && event.GetKeyCode() == WXK_ESCAPE)
        finish_workbench_palette_details();
    else event.Skip();
}

void ModelPreviewColorControls::close_workbench_palette_details()
{
    if (!m_palette_details && !m_workbench_count_requests.latest()) return;
    cancel_workbench_count();
    dismiss_workbench_palette_details();
    sync_workbench_count_controls();
}

void ModelPreviewColorControls::sync_workbench_palette_details()
{
    if (!m_palette_details || !m_palette_details->window) return;
    const auto* original = current_source() == 1 && workbench_printer_source ? workbench_printer_source() : nullptr;
    PreviewPalette::RetainedRows locks {};
    for (size_t index = 0; index < locks.size(); ++index)
        locks[index] = original ? original->locks[index] : m_locks[index]->GetValue();
    const int source = workbench_palette_source();
    const bool allow_edit = m_workbench_editable && source == 2 && (current_source() == 2 || original);
    const bool show_keep = (source == 0 || source == 2) && workbench_count_editable();
    const bool pending = m_workbench_count_requests.pending();
    const bool resetting = pending &&
        m_workbench_count_requests.latest()->kind == WorkbenchPaletteCountRequests::Kind::Reset;
    wxString status = m_notice;
    if (pending)
        status = resetting ? _L("正在恢复默认配色…") : _L("正在更新配色…");
    m_palette_details->show_colors(workbench_palette_colors(), show_keep, m_workbench_editable && !resetting,
        allow_edit && !resetting, locks, status);
}

void ModelPreviewColorControls::edit_workbench_palette_color(size_t index, wxWindow* anchor)
{
    auto details = m_palette_details;
    if (!details || !details->window || details->picker_open || !details->editable) return;
    const auto colors = workbench_palette_colors();
    if (index >= colors.size()) return;
    const int source = current_source();
    const auto* original = source == 1 && workbench_printer_source ? workbench_printer_source() : nullptr;
    const auto mapping = original ? original->mapping_colors : m_mapping_colors;
    const auto slots = original ? original->source_to_target_slot : m_color_card_remap.source_to_target_slot;
    const auto& color = colors[index];

    cancel_workbench_count();
    sync_workbench_count_controls();
    sync_workbench_palette_details();
    const auto geometry = m_geometry_id;
    const auto histogram = m_histogram;
    wxWeakRef<ModelPreviewColorControls> weak(this);
    // The frame outlives the modeless card if the model changes while the picker is open.
    details->picker_open = true;
    ColorPickerDialog picker(details->window->GetParent(), ColorRGBA(color[0], color[1], color[2], 1.f),
                             {}, false, anchor);
    const int answer = picker.ShowModal();
    details->picker_open = false;
    if (answer != wxID_OK || !picker.selection() || !weak || weak->m_palette_details != details ||
        !weak->m_workbench_editable || weak->m_geometry_id != geometry || weak->m_histogram != histogram ||
        weak->current_source() != source || weak->workbench_palette_source() != 2 ||
        weak->workbench_palette_colors() != colors) return;

    const auto* current = source == 1 && weak->workbench_printer_source ? weak->workbench_printer_source() : nullptr;
    if (source == 1 && !current) return;
    if ((current ? current->mapping_colors : weak->m_mapping_colors) != mapping ||
        (current ? current->source_to_target_slot : weak->m_color_card_remap.source_to_target_slot) != slots) return;
    const auto* replacement = std::get_if<ColorRGBA>(&*picker.selection());
    if (!replacement || !weak->restore_workbench_count_source()) return;
    weak->apply_trial_color(index, {replacement->r(), replacement->g(), replacement->b()});
}

void ModelPreviewColorControls::apply_trial_color(size_t index, const Color& replacement)
{
    if (showing_card_slots()) {
        if (index >= m_color_card_palette.size()) return;
        const auto& slots = m_color_card_remap.source_to_target_slot;
        const auto source = std::find(slots.begin(), slots.end(), index);
        if (source != slots.end() && !PreviewPalette::replace_trial_target_color(
                m_colors, m_mapping_colors, size_t(source - slots.begin()), replacement)) return;
        m_color_card_palette[index] = m_color_card_remap.target_palette[index] = replacement;
        m_notice = _L("已更新试色颜色，保留 AI 配色区域。");
    } else if (semantic_optimization()) {
        // Legacy suite previews associate targets with a semantic region palette.
        const auto original = semantic_palette();
        if (index >= original.size()) return;
        m_semantic_mapping = semantic_mapping_palette();
        m_semantic_colors = original;
        m_semantic_colors[index] = replacement;
        for (auto& target : m_colors)
            if (target == original[index]) target = replacement;
        m_notice = _L("已更新试色颜色，保留区域对应关系。");
    } else {
        if (!PreviewPalette::replace_trial_target_color(m_colors, m_mapping_colors, index, replacement)) return;
        if (m_semantic_colors.size() != m_colors.size()) m_semantic_colors = m_colors;
        if (m_semantic_mapping.empty()) m_semantic_mapping = m_mapping_colors;
        m_semantic_colors[index] = replacement;
        m_notice = _L("已更新试色颜色，保留区域对应关系。");
    }
    sync_active_palette_state();
    set_source_internal(2);
    m_last_source = 2;
    m_manual_count = m_count->GetValue();
    m_enabled = true;
    changed();
}

void ModelPreviewColorControls::reset_workbench_trial()
{
    cancel_workbench_count();
    if (!m_histogram) {
        m_notice = _L("当前模型缺少可匹配的原色，已保留当前试色。");
        update();
        return;
    }
    m_workbench_count_seed.emplace();
    m_workbench_count_seed->geometry_id = m_geometry_id;
    m_workbench_count_seed->automatic = true;
    m_workbench_count_requests.request(int(PreviewPalette::initial_trial_color_count()), true,
        WorkbenchPaletteCountRequests::Kind::Reset);
    sync_workbench_count_controls();
    sync_workbench_palette_details();
    schedule_workbench_count();
}

bool ModelPreviewColorControls::restore_workbench_count_source()
{
    if (current_source() != 1) return true;
    const auto* original = workbench_printer_source ? workbench_printer_source() : nullptr;
    if (!original || !original->suite_id.empty()) return false;
    const State saved = *original;
    restore(saved);
    if (on_source_changed && current_source() != 1) on_source_changed(1, current_source());
    return current_source() != 1;
}

WorkbenchPaletteCountSeed ModelPreviewColorControls::capture_workbench_count_seed() const
{
    WorkbenchPaletteCountSeed seed;
    seed.automatic = current_source() == 0;
    seed.fidelity = m_fidelity->GetValue();
    seed.geometry_id = m_geometry_id;
    seed.colors = m_colors;
    seed.mapping = m_mapping_colors;
    seed.semantic_colors = m_semantic_colors;
    seed.semantic_mapping = m_semantic_mapping;
    for (size_t index = 0; index < seed.locks.size(); ++index) seed.locks[index] = m_locks[index]->GetValue();
    if (current_source() == 2 && !m_color_card_palette.empty())
        use_workbench_card_rows(seed, m_color_card_remap);
    return seed;
}

bool ModelPreviewColorControls::apply_workbench_count(WorkbenchPaletteCountResult result)
{
    if (result.available_colors) {
        const int retained = std::clamp(m_automatic_count, 1, int(PreviewPalette::max_preview_colors));
        m_count->SetValue(retained);
        m_notice = wxString::Format(_L("原始配色证据只能形成 %u 个可区分颜色，已保留此前 %d 色预览。"),
            unsigned(*result.available_colors), retained);
        return false;
    }
    const auto lock_notice = _L("已达到保留色数下限。取消保留后可继续减少。");
    if (m_notice == lock_notice) m_notice.clear();
    m_suite_region_binding.reset();
    m_color_card_remap = {};
    m_color_card_palette.clear();
    const int count = int(result.palette.colors.size());
    m_count->SetValue(count);
    for (size_t index = 0; index < result.palette.locks.size(); ++index)
        m_locks[index]->SetValue(result.palette.locks[index]);
    if (result.limited_by_locks) m_notice = lock_notice;
    if (result.palette.automatic) {
        m_suggestion_colors = result.palette.colors;
        m_semantic_roles.clear();
        m_semantic_card.clear();
        if (result.used_native_basis && !result.limited_by_locks) {
            m_notice = count == result.requested_count
                ? wxString::Format(_L("已切换到 %d 色原生原子分区映射。"), count)
                : wxString::Format(_L("原生原子分区只有 %u 个可区分颜色，已使用实际色数。"), unsigned(count));
        }
    } else if (m_semantic_colors.size() != size_t(count) && m_semantic_card.empty()) {
        m_semantic_roles.clear();
    }
    m_automatic_basis = std::move(result.basis);
    m_colors = std::move(result.palette.colors);
    m_mapping_colors = std::move(result.palette.mapping);
    m_semantic_colors = std::move(result.palette.semantic_colors);
    m_semantic_mapping = std::move(result.palette.semantic_mapping);
    return true;
}

void ModelPreviewColorControls::sync_workbench_count_controls()
{
    if (!m_workbench_count) return;
    const auto& colors = workbench_palette_colors();
    const int actual = colors.empty() ? m_count->GetValue() : int(colors.size());
    const bool pending = m_workbench_count_requests.pending();
    const auto& latest = m_workbench_count_requests.latest();
    const int number = pending ? latest->count : actual;
    const int slider = pending || m_workbench_count_requests.tracking() ? latest->count : actual;
    const wxString label = pending || colors.empty() ? _L("目标色数") : _L("当前色数");
    if (m_workbench_count_label->GetLabel() != label) {
        m_workbench_count_label->SetLabel(label);
        m_workbench_count_row->Layout();
    }
    if (m_workbench_count->GetValue() != slider) m_workbench_count->SetValue(slider);
    m_workbench_count_input->SetValue(number);
}

void ModelPreviewColorControls::cancel_workbench_count()
{
    if (!m_workbench_count_requests.latest()) return;
    m_workbench_count_timer.Stop();
    m_workbench_count_scope.cancel();
    m_workbench_count_requests.invalidate();
    m_workbench_count_seed.reset();
}

void ModelPreviewColorControls::request_workbench_count(int value, bool final)
{
    if (!m_workbench_editable || !m_histogram || honor_suite_selected() || !workbench_count_editable()) return;
    if (!m_palette_details && !m_workbench_count_requests.pending()) {
        if (final) set_workbench_count(value);
        return;
    }
    if (!restore_workbench_count_source()) return;
    value = std::clamp(value, 1, int(PreviewPalette::max_preview_colors));
    if (!m_workbench_count_requests.tracking() && !m_workbench_count_requests.pending() &&
        value == m_count->GetValue() && !m_colors.empty()) {
        sync_workbench_count_controls();
        return;
    }
    if (!m_workbench_count_seed || !m_workbench_count_requests.tracking()) {
        const auto& latest = m_workbench_count_requests.latest();
        if (!latest || latest->kind != WorkbenchPaletteCountRequests::Kind::Adjust ||
            latest->count != value || !final || !m_workbench_count_seed)
            m_workbench_count_seed = capture_workbench_count_seed();
    }
    m_workbench_count_requests.request(value, final);
    sync_workbench_count_controls();
    sync_workbench_palette_details();
    schedule_workbench_count();
}

void ModelPreviewColorControls::schedule_workbench_count()
{
    const auto now = WorkbenchPaletteCountRequests::Clock::now();
    const auto delay = m_workbench_count_requests.wait(now);
    if (!delay) return;
    if (*delay > std::chrono::milliseconds::zero()) {
        m_workbench_count_timer.StartOnce(int(delay->count()));
        return;
    }
    m_workbench_count_timer.Stop();
    const auto request = *m_workbench_count_requests.start(now);
    const bool reset = request.kind == WorkbenchPaletteCountRequests::Kind::Reset;
    const auto histogram = m_histogram;
    const auto units = m_automatic_units;
    const auto seed = *m_workbench_count_seed;
    const auto source = current_source();
    const auto compute_native = seed.automatic && capture_native_palette_basis
        ? capture_native_palette_basis() : WorkbenchNativePaletteBasis{};
    const auto initial = reset && m_initial_trial && m_initial_trial->default_ai_palette
        ? m_initial_trial : nullptr;
    const auto task = m_workbench_count_scope.begin(seed.geometry_id);
    wxWeakRef<ModelPreviewColorControls> weak(this);
    const auto complete = [weak, request, reset, histogram, source, task](
        Presentation::TaskResult<WorkbenchPaletteCountResult> result) {
        if (!weak) return;
        const bool latest = weak->m_workbench_count_requests.complete(request);
        if (latest && weak->m_workbench_count_scope.matches(task) &&
            weak->m_workbench_editable && weak->m_histogram == histogram &&
            weak->m_geometry_id == task.identity && weak->current_source() == source) {
            weak->m_notice.clear();
            if (reset && result.value) {
                if (result.value->basis.valid()) {
                    weak->set_source_internal(0);
                    weak->m_last_source = 0;
                    weak->m_fidelity->SetValue(true);
                } else result.value.reset();
            }
            if (result.value && weak->apply_workbench_count(std::move(*result.value))) {
                weak->sync_active_palette_state();
                if (reset || source == 0) weak->m_automatic_count = weak->m_count->GetValue();
                else if (source == 2) weak->m_manual_count = weak->m_count->GetValue();
                weak->m_enabled = !weak->m_colors.empty();
                if (reset) {
                    weak->m_manual_count = weak->m_count->GetValue();
                    if (weak->m_automatic_count < request.count)
                        weak->m_notice = wxString::Format(
                            _L("原始配色证据只能形成 %d 个可区分颜色，已应用实际色数。"), weak->m_automatic_count);
                    if (source != 0 && weak->on_source_changed) weak->on_source_changed(source, 0);
                }
                weak->changed(true);
                BOOST_LOG_TRIVIAL(info) << "[WorkbenchPaletteCount] count=" << weak->m_count->GetValue()
                    << " tracking=" << weak->m_workbench_count_requests.tracking();
            } else {
                if (!result.value) {
                    weak->m_notice = reset ? _L("默认配色匹配失败，请重试。") : _L("配色更新失败，请重试。");
                    if (!weak->m_workbench_count_requests.tracking())
                        weak->m_workbench_count_requests.invalidate();
                }
                weak->update();
            }
        }
        if (!weak->m_workbench_count_requests.tracking() && !weak->m_workbench_count_requests.pending())
            weak->m_workbench_count_seed.reset();
        weak->schedule_workbench_count();
    };
    if (!Presentation::background_tasks().submit(task,
            [seed, histogram, units, compute_native, request, reset, initial](const Presentation::TaskContext&) {
                if (reset)
                    return prepare_workbench_palette_reset(seed.geometry_id, *histogram, units.get(), compute_native,
                        initial ? &initial->basis : nullptr);
                return prepare_workbench_palette_count(seed, request.count, *histogram, units.get(), compute_native);
            }, complete))
        complete({});
}

namespace {

enum class NativeFilamentControl { Color, Preset, Actions };

void style_beauty_color_confirmation(RedesignConfirmationOptions& options)
{
    options.message_point_size = 11;
    options.action_point_size = 11;
    options.fit_message_to_content = true;
    options.maximum_message_height = 260;
}

std::optional<AI::ModelMatchedColors> saved_beauty_filament_match(
    const boost::filesystem::path& model, const boost::filesystem::path& root)
{
    const auto path = AI::beauty_metadata_path(model, root);
    boost::system::error_code error;
    if (!boost::filesystem::is_regular_file(path, error) || error ||
        boost::filesystem::file_size(path, error) > 128ULL * 1024 * 1024 || error) return {};
    boost::filesystem::ifstream input(path, std::ios::binary);
    if (!input) return {};
    const auto metadata = nlohmann::json::parse(input, [](int depth, nlohmann::json::parse_event_t event,
                                                          nlohmann::json& value) {
        if (event != nlohmann::json::parse_event_t::key || depth != 1) return true;
        const auto& key = value.get_ref<const std::string&>();
        return key == "model_sha256" || key == "applied_printer_filament_match";
    }, false);
    if (!metadata.is_object() || !metadata.contains("model_sha256") ||
        !metadata["model_sha256"].is_string() ||
        metadata["model_sha256"].get<std::string>() != AI::model_artifact_sha256(model) ||
        !metadata.contains("applied_printer_filament_match")) return {};
    AI::ModelMatchedColors matched;
    std::string decode_error;
    if (!AI::decode_model_matched_colors(metadata["applied_printer_filament_match"], matched, decode_error))
        return {};
    return matched;
}

BeautyColorGateRequest capture_beauty_color_gate_request(
    const PresetBundle& bundle, const ModelPreview3D& preview,
    const std::string& source_sha256,
    const std::optional<AI::ModelMatchedColors>& preferred = {})
{
    BeautyColorGateRequest request;
    request.source_sha256 = source_sha256;
    request.geometry_id = preview.geometry_id();
    const auto state = PrinterFilamentConfig::capture(bundle);
    request.configuration_signature = state.signature;
    if (source_sha256.empty() || request.geometry_id.empty()) {
        request.unavailable_reason = "当前模型身份无效，请重新载入模型。";
        return request;
    }
    if (!state.ready) {
        request.unavailable_reason = state.reason.empty() ? "请先配置当前打印机耗材。" : state.reason;
        return request;
    }
    const auto native_palette = OrcaPrintPaletteSnapshot::capture(bundle);
    request.material_fingerprint = native_palette.material_fingerprint;
    request.process_fingerprint = native_palette.process_fingerprint;
    request.palette = native_palette.physical_channels;
    request.mixed_recipes = native_palette.mixed_recipes;

    const auto surface = preview.workbench_surface_palette();
    if (surface.faces.size() != preview.triangle_count()) {
        request.unavailable_reason = "无法读取当前模型的完整表面配色。";
        return request;
    }
    request.faces.reserve(surface.faces.size());
    for (const auto& face : surface.faces)
        request.faces.push_back({face.color, face.preferred_slot});
    request.subfaces.reserve(surface.subfaces.size());
    for (const auto& child : surface.subfaces)
        request.subfaces.push_back({{child.color, child.preferred_slot}, child.face_id, child.depth, child.path});

    apply_preferred_beauty_filament_match(request, preferred);
    return request;
}

std::string workbench_filament_layout(const WorkbenchPrinterFilaments& state, const PresetBundle* bundle)
{
    auto layout = nlohmann::json::parse(state.layout, nullptr, false);
    if (layout.is_discarded() || !layout.is_object()) layout = nlohmann::json::object();
    layout["visible_mixed"] = nlohmann::json::array();
    for (const auto& mix : state.mixed) {
        nlohmann::json entry = {mix.slot, mix.valid};
        if (bundle && mix.slot < bundle->filament_presets.size())
            entry.push_back(parse_mixed_components(
                bundle->project_config.opt_string("filament_mixed_components", mix.slot)));
        layout["visible_mixed"].push_back(std::move(entry));
    }
    return layout.dump();
}

}

void ModelGenerationPanel::update_workbench_round_base_color(const WorkbenchPrinterFilaments& configuration)
{
    auto& preview = *m_model_preview;
    if (m_preview_loading || !preview.round_base_preview_enabled()) {
        m_workbench_round_base_color_key.reset();
        return;
    }
    const auto trial = preview.color_trial_state();
    const bool live_binding = trial.source == 1 && preview.project_matching_valid();
    const bool has_edit_match = m_beauty_color_gate_state == BeautyColorGateState::Compatible;
    const auto key = std::make_tuple(m_sequence, preview.leaf_edit_revision(),
        preview.color_trial_revision(), preview.model_sha256(), configuration.signature,
        live_binding, has_edit_match);
    if (m_workbench_round_base_color_key == key) return;
    m_workbench_round_base_color_key = key;

    std::optional<PreviewPalette::Color> color;
    const auto* bundle = wxGetApp().preset_bundle;
    if (bundle && (live_binding || beauty_color_match_current())) {
        // Resolve the displayed whole-face assignments using the same exact
        // matching as Go to Slice. Refresh on input changes, outside GL paint.
        const auto request = capture_beauty_color_gate_request(*bundle, preview, preview.model_sha256());
        const auto result = match_beauty_workbench_colors(request);
        if (result.matched) color = matched_model_default_color(*result.matched);
    }
    preview.set_round_base_material_color(color);
}

bool ModelGenerationPanel::request_workbench_filament_match(std::function<void(BeautyColorGateResult)> complete,
    std::function<void()> discard, std::shared_ptr<WorkbenchImportSession> import)
{
    if (m_shutdown || m_beauty_restore_running || !m_model_preview || !wxGetApp().preset_bundle) return false;
    auto request = capture_beauty_color_gate_request(*wxGetApp().preset_bundle, *m_model_preview,
        m_model_preview->model_sha256());
    const auto task = m_beauty_restore_scope.begin(m_displayed_model_path.string(), Presentation::TaskLifetime::Transaction);
    const auto path = m_model_preview->model_path();
    const auto sequence = m_sequence;
    const auto session = m_model_generation_session;
    const auto revision = m_model_preview->leaf_edit_revision();
    const auto geometry = m_model_preview->geometry_id();
    const auto signature = request.configuration_signature;
    wxWeakRef<ModelGenerationPanel> weak(this);
    m_beauty_restore_running = true;
    refresh_controls();
    struct Match { BeautyColorGateResult result; std::shared_ptr<VerifiedModelFiles> files; };
    const bool accepted = Presentation::background_tasks().submit(task,
        [request = std::move(request), path, import](const Presentation::TaskContext& context) {
            Match match;
            if (import && import->cancelled()) return match;
            match.files = std::make_shared<VerifiedModelFiles>();
            if (!match.files->verify(path, request.source_sha256)) {
                match.result.error = "模型内容已变化，请重新打开模型后重试。"; return match;
            }
            if (!import || !import->cancelled())
                match.result = match_beauty_workbench_colors(request, context.cancellation.get(), bool(import));
            return match;
        }, [weak, task, path, sequence, session, revision, geometry, signature, complete, discard, import](
            Presentation::TaskResult<Match> outcome) {
            if (!weak || !weak->m_beauty_restore_scope.owns(task)) {
                if (discard) discard();
                return;
            }
            weak->m_beauty_restore_running = false;
            const auto current = [&] {
                return weak && !weak->m_shutdown && weak->m_sequence == sequence &&
                    weak->m_model_generation_session == session && weak->m_model_preview &&
                    weak->m_model_preview->model_path() == path && weak->m_model_preview->geometry_id() == geometry &&
                    weak->m_model_preview->leaf_edit_revision() == revision;
            };
            if (!current() || (import && import->cancelled())) {
                if (weak && !weak->m_shutdown) weak->refresh_controls();
                if (discard) discard();
                return;
            }
            // Publish the released processing state before Shell can admit the
            // continuation. Its cached view otherwise still says cannot import.
            weak->refresh_controls();
            if (!current() || (import && import->cancelled())) {
                if (discard) discard();
                return;
            }
            Match match = outcome.value ? std::move(*outcome.value) : Match{};
            if (outcome.canceled || outcome.error || !wxGetApp().preset_bundle ||
                PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature != signature ||
                !match.files || !match.files->current()) {
                match.result = {};
                match.result.error = "模型或工程状态已变化，或正在执行其他处理任务。请完成当前操作后重新导入。";
            }
            complete(std::move(match.result));
        }, Presentation::TaskPriority::Visible);
    if (!accepted) { m_beauty_restore_running = false; refresh_controls(); }
    return accepted;
}

bool ModelGenerationPanel::request_beauty_color_gate(bool enter_after_success)
{
    if (enter_after_success && !workbench_beauty_editing_available) return false;
    if (m_shutdown || !m_model_preview || !m_model_preview_ready ||
        !ModelGenerationPresentation::is_nonempty_model(m_displayed_model_path)) return false;
    if (enter_after_success) m_beauty_entry_pending = true;

    if (m_beauty_color_gate_cancel) m_beauty_color_gate_cancel->store(true);
    const auto task = m_beauty_color_gate_scope.begin("beauty-color-gate");
    m_beauty_color_gate_cancel = task.cancellation;
    const std::uint64_t request_id = ++m_beauty_color_gate_request;
    const std::uint64_t model_sequence = m_sequence;
    const auto source = m_displayed_model_path;
    const auto source_sha256 = m_model_preview->model_sha256();
    auto* bundle = wxGetApp().preset_bundle;
    if (!bundle) {
        BeautyColorGateResult unavailable;
        unavailable.error = "当前没有可用的打印机耗材配置。";
        finish_beauty_color_gate(request_id, model_sequence, source, {}, std::move(unavailable));
        return m_workbench_editing;
    }
    auto preferred = m_beauty_matched_colors;
    auto request = capture_beauty_color_gate_request(*bundle, *m_model_preview, source_sha256, preferred);
    const auto identity = beauty_color_gate_identity(request);
    const std::string key = identity.cache_key();
    m_beauty_color_gate_expected_key = key;

    m_beauty_color_gate_state = BeautyColorGateState::Checking;
    m_beauty_color_gate_message = "正在核对模型每个区域与当前耗材……";
    refresh_model_finishing();
    refresh_post_generation_workbench();
    wxWeakRef<ModelGenerationPanel> weak(this);
    const auto cache = m_beauty_color_gate_cache;
    const auto cache_key = m_beauty_color_gate_cache_key;
    const auto root = ModelGenerationPresentation::generated_models_root();
    struct Evidence {
        BeautyColorGateResult result;
        BeautyColorGateIdentity identity;
        std::shared_ptr<VerifiedModelFiles> files;
    };
    const bool accepted = Presentation::background_tasks().submit(task,
        [request = std::move(request), source, root, preferred, cache, cache_key](const Presentation::TaskContext& context) mutable {
            Evidence evidence;
            evidence.files = std::make_shared<VerifiedModelFiles>();
            if (!evidence.files->verify(source, request.source_sha256)) {
                evidence.result.error = "模型内容已变化，请重新打开模型后重试。";
            } else {
                if (!preferred) {
                    const auto saved = saved_beauty_filament_match(source, root);
                    apply_preferred_beauty_filament_match(request, saved);
                }
                evidence.identity = beauty_color_gate_identity(request);
                evidence.result = cache && cache_key == evidence.identity.cache_key() ? *cache :
                    match_beauty_workbench_colors(request, context.cancellation.get());
            }
            return evidence;
        }, [weak, task, request_id, model_sequence, source, identity](Presentation::TaskResult<Evidence> outcome) mutable {
            if (!weak || weak->m_shutdown || !weak->m_beauty_color_gate_scope.matches(task) || outcome.canceled) return;
            if (!outcome.value || outcome.error) {
                BeautyColorGateResult result; result.error = "模型配色检查未完成，请重试。";
                weak->finish_beauty_color_gate(request_id, model_sequence, source, identity, std::move(result));
                return;
            }
            auto& evidence = *outcome.value;
            if (evidence.files && !evidence.files->current()) {
                evidence.result.matched.reset();
                evidence.result.error = "模型内容已变化，请重新打开模型后重试。";
            }
            if (evidence.identity.source_sha256.empty()) evidence.identity = identity;
            weak->m_beauty_color_gate_expected_key = evidence.identity.cache_key();
            weak->finish_beauty_color_gate(request_id, model_sequence, source, evidence.identity, std::move(evidence.result));
        }, Presentation::TaskPriority::Visible);
    if (!accepted) {
        BeautyColorGateResult result; result.error = "模型配色检查未完成，请重试。";
        finish_beauty_color_gate(request_id, model_sequence, source, identity, std::move(result));
    }
    return false;
}

void ModelGenerationPanel::finish_beauty_color_gate(
    std::uint64_t request_id, std::uint64_t model_sequence,
    boost::filesystem::path source, BeautyColorGateIdentity identity, BeautyColorGateResult result)
{
    if (m_shutdown || result.canceled || request_id != m_beauty_color_gate_request ||
        model_sequence != m_sequence || source != m_displayed_model_path) return;
    auto* bundle = wxGetApp().preset_bundle;
    if (!m_model_preview || !ModelGenerationPresentation::is_nonempty_model(source)) return;

    std::string current_configuration_signature;
    if (bundle) {
        const auto configuration = PrinterFilamentConfig::capture(*bundle);
        const auto native = OrcaPrintPaletteSnapshot::capture(*bundle);
        current_configuration_signature = configuration.signature;
        const bool native_changed =
            (!identity.material_fingerprint.empty() &&
             identity.material_fingerprint != native.material_fingerprint) ||
            (!identity.process_fingerprint.empty() &&
             identity.process_fingerprint != native.process_fingerprint);
        const bool stale = identity.cache_key() != m_beauty_color_gate_expected_key ||
            identity.source_sha256 != m_model_preview->model_sha256() ||
            identity.geometry_id != m_model_preview->geometry_id() ||
            identity.configuration_signature != configuration.signature ||
            native_changed;
        if (stale) {
            // Model and configuration identity are cheap to recheck here. The
            // full surface palette was captured once before the worker and is
            // not scanned again on the UI thread when matching completes.
            if (m_beauty_entry_pending || m_workbench_editing)
                request_beauty_color_gate(m_beauty_entry_pending);
            return;
        }
    } else {
        // A missing bundle is itself a stable blocked result. Do not leave an
        // entry request suspended merely because there is nothing to capture.
        result.matched.reset();
        result.missing_colors.clear();
        result.ambiguous_colors.clear();
        result.error = "当前没有可用的打印机耗材配置。";
        identity = {};
    }

    m_beauty_color_gate_cache_key = identity.cache_key();
    m_beauty_color_gate_cache = result;
    if (result.compatible()) {
        m_beauty_matched_colors = std::move(result.matched);
        m_beauty_color_gate_state = BeautyColorGateState::Compatible;
        m_beauty_color_gate_configuration_signature = std::move(current_configuration_signature);
        m_beauty_color_gate_message = "模型颜色已逐面绑定到当前耗材，可安全编辑。";
        if (m_beauty_entry_pending) {
            m_beauty_entry_pending = false;
            // The session baseline is established before any selection or
            // appearance input. Region restore, discard and history therefore
            // all share the same colors, native slots and protected selection.
            m_beauty_compare_draft.reset();
            m_beauty_session->start_draft(
                std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate()));
            m_workbench_editing = true;
            m_finishing_selection_open = false;
            update_finishing_selection();
        }
        refresh_model_finishing();
        refresh_post_generation_workbench();
        return;
    }

    m_beauty_color_gate_state = BeautyColorGateState::Blocked;
    m_beauty_color_gate_configuration_signature.clear();
    m_beauty_color_gate_message = result.error.empty()
        ? "模型仍有颜色未绑定到当前耗材，新增编辑和保存已暂停。" : result.error;
    refresh_model_finishing();
    refresh_post_generation_workbench();
    if (m_beauty_entry_pending && !m_workbench_editing) show_beauty_color_gate_guide(result);
}

void ModelGenerationPanel::show_beauty_color_gate_guide(const BeautyColorGateResult& result)
{
    wxString missing;
    const size_t visible = std::min<size_t>(result.missing_colors.size(), 8);
    for (size_t index = 0; index < visible; ++index) {
        if (index) missing += _L("、");
        missing += wxString::FromUTF8(result.missing_colors[index]);
    }
    if (result.missing_colors.size() > visible)
        missing += wxString::Format(_L(" 等 %llu 色"),
            static_cast<unsigned long long>(result.missing_colors.size()));
    wxString message = result.error.empty()
        ? _L("进入美颜前，需要让模型全部颜色对应当前可打印耗材。")
        : wxString::FromUTF8(result.error);
    if (!missing.empty()) message += _L("\n\n尚未匹配：") + missing;
    if (!result.ambiguous_colors.empty()) {
        wxString ambiguous;
        const size_t count = std::min<size_t>(result.ambiguous_colors.size(), 8);
        for (size_t index = 0; index < count; ++index) {
            if (index) ambiguous += _L("、");
            ambiguous += wxString::FromUTF8(result.ambiguous_colors[index]);
        }
        if (result.ambiguous_colors.size() > count) ambiguous += _L(" 等");
        message += _L("\n\n槽位身份不明确：") + ambiguous;
    }
    message += _L("\n\n推荐“用当前耗材适配模型”，会保存一个新模型版本，原模型不会被覆盖。\n") +
               _L("也可以保留模型配色，并按它配置当前耗材。");

    const int adapt_model = wxWindow::NewControlId();
    const int configure_filaments = wxWindow::NewControlId();
    RedesignConfirmationOptions options;
    options.style = wxCANCEL | wxCANCEL_DEFAULT;
    options.dismiss_result = wxID_CANCEL;
    style_beauty_color_confirmation(options);
    options.actions = {{adapt_model, _L("用当前耗材适配模型"), true},
                       {configure_filaments, _L("按模型配色配置耗材"), false}};
    const int answer = show_redesign_confirmation(this, message, _L("先完成打印配色"), options);
    if (answer == adapt_model) {
        apply_workbench_printer_filaments();
        if (!m_apply_filaments_saving && !m_beauty_restore_running) m_beauty_entry_pending = false;
    } else if (answer == configure_filaments) {
        if (m_printer_filament_trial_active) exit_printer_filament_trial();
        wxWeakRef<ModelGenerationPanel> weak(this);
        apply_model_palette_to_filaments([weak](bool applied) {
            if (!weak || weak->m_shutdown) return;
            if (applied && weak->m_printer_filament_trial_active) weak->request_beauty_color_gate(true);
            else weak->m_beauty_entry_pending = false;
        });
    } else {
        m_beauty_entry_pending = false;
        m_beauty_color_gate_state = BeautyColorGateState::Blocked;
        m_workbench_operation_notice = "已取消进入美颜，模型和耗材配置保持不变。";
        refresh_controls();
    }
}

void ModelGenerationPanel::cancel_beauty_color_gate()
{
    m_beauty_entry_pending = false;
    ++m_beauty_color_gate_request;
    if (m_beauty_color_gate_cancel) m_beauty_color_gate_cancel->store(true);
    m_beauty_color_gate_scope.cancel();
    m_beauty_color_gate_cancel.reset();
    m_beauty_color_gate_expected_key.clear();
    if (m_beauty_color_gate_state == BeautyColorGateState::Checking)
        m_beauty_color_gate_state = BeautyColorGateState::Unchecked;
}

void ModelGenerationPanel::toggle_printer_filament_trial()
{
    if (m_printer_filament_trial_active) exit_printer_filament_trial();
    else apply_model_palette_to_filaments();
}

void ModelGenerationPanel::apply_model_palette_to_filaments(std::function<void(bool)> complete)
{
    if (m_shutdown || m_beauty_restore_running || m_apply_filaments_saving || !m_model_preview ||
        !wxGetApp().plater() || !wxGetApp().preset_bundle) { if (complete) complete(false); return; }
    if (!workbench_snapshot().can_edit_project_colors || !m_finishing_candidate.empty()) {
        m_workbench_operation_notice = m_workbench_printer_filament_error =
            "模型处理中或存在未接受候选，请先完成当前操作。";
        refresh_controls(); publish_workbench_state();
        if (complete) complete(false);
        return;
    }
    if (!m_workbench_printer_filament_error.empty()) {
        m_workbench_printer_filament_error.clear();
        refresh_post_generation_workbench();
    }
    const auto entry = std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate());
    const auto signature = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature;
    const auto revision = m_model_preview->leaf_edit_revision();
    wxWeakRef<ModelGenerationPanel> weak(this);
    prepare_beauty_restoration(*entry, [weak, entry, signature, revision, complete = std::move(complete)](auto prepared) {
        if (!weak || weak->m_shutdown) return;
        const bool current = wxGetApp().preset_bundle && weak->m_model_preview &&
            weak->m_model_preview->leaf_edit_revision() == revision &&
            PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature == signature;
        const bool ready = current && prepared && prepared->error.empty() &&
            prepared->model.installation_files && prepared->model.installation_files->current();
        if (!ready) {
            weak->m_workbench_operation_notice = weak->m_workbench_printer_filament_error =
                prepared && !prepared->error.empty() ? prepared->error :
                    "模型或工程状态已变化，或正在执行其他处理任务。请完成当前操作后重新导入。";
            weak->refresh_controls(); weak->publish_workbench_state();
        }
        const bool success = ready && weak->apply_model_palette_to_filaments_prepared(*entry, prepared);
        if (complete) complete(success);
    });
}

bool ModelGenerationPanel::apply_model_palette_to_filaments_prepared(const BeautyCandidateSnapshot& entry,
    const std::shared_ptr<BeautyRestorePreparation>& prepared)
{
    if (m_shutdown || m_apply_filaments_saving || !m_model_preview || !wxGetApp().plater()) return false;
    auto report = [this](std::string message, bool error) {
        m_workbench_printer_filament_error = error ? message : std::string{};
        m_workbench_operation_notice = std::move(message);
        refresh_controls();
        publish_workbench_state();
    };
    const auto snapshot = workbench_snapshot();
    if (!snapshot.can_edit_project_colors || m_finishing_candidate.size()) {
        report("模型处理中或存在未接受候选，请先完成当前操作。", true);
        return false;
    }
    const auto card = m_model_preview->model_color_pack_for_filament_import();
    if (!card) {
        report("当前没有可导入的模型配色，请先生成 AI配色或完成试色。", true);
        return false;
    }
    auto* bundle = wxGetApp().preset_bundle;
    auto* plater = wxGetApp().plater();
    if (!bundle || !plater) {
        report("当前没有可用的打印机耗材配置。", true);
        return false;
    }
    const auto* honor_suite = m_model_preview->active_honor_filament_suite();
    PrinterFilamentConfig::StagedColorPackImport staged;
    std::string error;
    std::set<size_t> referenced_slots;
    if (honor_suite && honor_suite->id == "honor.people.six") {
        std::vector<const DynamicPrintConfig*> plate_configs;
        for (int i = 0; i < plater->get_partplate_list().get_plate_count(); ++i)
            plate_configs.push_back(plater->get_partplate_list().get_plate(i)->config());
        referenced_slots = PrinterFilamentConfig::honor_suite_referenced_slots(plater->model(), plate_configs);
    }
    const bool staged_ok = honor_suite
        ? PrinterFilamentConfig::stage_honor_physical_suite_import(*bundle, *honor_suite, staged, error, &referenced_slots)
        : PrinterFilamentConfig::stage_workbench_color_pack_import(*bundle, *card, staged, error);
    if (!staged_ok) {
        report(error.empty() ? honor_suite
            ? "荣耀耗材套装无法生成六个实体耗材槽，工程保持原状。"
            : "色卡无法生成可用的实体耗材与叠色配方，工程保持原状。" : error, true);
        return false;
    }

    std::vector<size_t> preview_bindings = staged.bindings;
    if (honor_suite) {
        const auto trial = m_model_preview->color_trial_state();
        std::vector<size_t> used;
        if (trial.suite_region_binding) {
            if (!trial.suite_region_binding->valid(trial.colors.size()) ||
                trial.suite_region_binding->suite_id != honor_suite->id ||
                trial.suite_region_binding->suite_revision != honor_suite->revision) {
                report("人物套装区域绑定与当前模型不匹配，工程保持原状。", true); return false;
            }
            for (size_t suite_slot : trial.suite_region_binding->source_to_model_slot)
                used.push_back(staged.bindings[suite_slot]);
        } else if (!trial.source_to_target_slot.empty()) {
            used.reserve(trial.source_to_target_slot.size());
            for (const size_t suite_slot : trial.source_to_target_slot) {
                if (suite_slot >= honor_suite->model_slot_count) {
                    report("荣耀套装区域与实体槽绑定不完整，工程保持原状。", true);
                    return false;
                }
                used.push_back(staged.bindings[suite_slot]);
            }
        } else {
            // People palettes are in physical order; pet nearest matching may
            // reuse a model color. Resolve only against model slots so white
            // never binds to the identically colored support spool.
            for (const auto& color : trial.colors) {
                size_t match = honor_suite->model_slot_count;
                for (size_t i = 0; i < honor_suite->model_slot_count; ++i) {
                    if (PrinterFilamentPreview::rgb8(color) ==
                        PrinterFilamentPreview::rgb8(honor_suite->physical_slots[i].color)) {
                        match = i; break;
                    }
                }
                if (match >= honor_suite->model_slot_count) {
                    report("荣耀套装模型颜色与实体槽不一致，工程保持原状。", true);
                    return false;
                }
                used.push_back(staged.bindings[match]);
            }
        }
        preview_bindings = std::move(used);
    }

    auto rollback_entry = [&] {
        const bool restored = restore_beauty_candidate_prepared(entry, prepared);
        if (!restored)
            BOOST_LOG_TRIVIAL(error) << "AI model-color import failed to restore its entry preview state";
        return restored;
    };
    // A previously persisted printer source may still be visible after a
    // history restore. Restore the captured model appearance only after all
    // read-only staging has succeeded, so early failures cannot change it.
    if (m_model_preview->color_trial_state().source == 1 &&
        !m_model_preview->restore_printer_filament_input_source()) {
        const bool restored = rollback_entry();
        report(restored ? "无法恢复进入试色前的模型外观，请重新载入模型后再试。" :
            "无法恢复进入试色前的模型外观，且点击前状态恢复失败；请重新载入模型。", true);
        return false;
    }

    set_project_color_sync_suspended(true);
    m_model_preview->set_project_configuration_override(staged.configuration);
    auto rollback_preview = [&] {
        m_model_preview->set_project_configuration_override({});
        set_project_color_sync_suspended(false);
        rollback_entry();
    };
    if (!m_model_preview->apply_project_filament_palette(&preview_bindings)) {
        rollback_preview();
        report("色卡暂存成功，但模型配色无法绑定到耗材；工程和模型预览均保持原状。", true);
        return false;
    }
    std::string preview_error;
    if (!m_model_preview->activate_printer_filament_preview(&preview_error)) {
        rollback_preview();
        BOOST_LOG_TRIVIAL(error) << "AI model-color import preview activation failed: "
            << preview_error;
        report("色卡暂存成功，但模型试色无法激活；工程和模型预览均保持原状。", true);
        return false;
    }
    if (PrinterFilamentConfig::capture(*bundle).signature != staged.source_signature) {
        rollback_preview();
        report("提交前打印机或耗材配置已变化，请重新导入色卡。", true);
        return false;
    }
    if (!plater->apply_printer_filament_config(*staged.configuration, staged.changes, error)) {
        rollback_preview();
        report(error.empty() ? "色卡提交失败，工程和模型预览均保持原状。" :
            "色卡提交失败，工程和模型预览均保持原状：" + error, true);
        return false;
    }
    m_model_preview->set_project_configuration_override({});
    set_project_color_sync_suspended(false);
    m_printer_filament_trial_active = true;
    m_printer_filament_trial_geometry = m_model_preview->geometry_id();
    m_printer_filament_trial_signature = PrinterFilamentConfig::capture(*bundle).signature;
    const std::string success = honor_suite
        ? "已应用荣耀耗材套装：" + std::to_string(staged.physical_count) + " 个实体耗材、" +
            std::to_string(staged.mixed_count) + " 个叠色槽" +
            (staged.mixed_count ? "（保留工程原有配方）" : "") + "，已进入试色"
        : "已导入 " + std::to_string(card->colors.size()) + " 色：" +
            std::to_string(staged.physical_count) + " 个实体槽 + " +
            std::to_string(staged.mixed_count) + " 个叠色槽，已进入试色";
    m_workbench_printer_filament_error.clear();
    m_workbench_operation_notice = success;
    synchronize_workbench_project_palette(true);
    refresh_controls();
    publish_workbench_state();
    return true;
}

void ModelGenerationPanel::exit_printer_filament_trial(const wxString& reason)
{
    if (!m_printer_filament_trial_active &&
        (!m_model_preview || m_model_preview->color_trial_state().source != 1)) return;
    // Clear the flag before restoring the source: the color-control callback
    // is synchronous and would otherwise re-enter this method.
    m_printer_filament_trial_active = false;
    const bool restored = m_model_preview && m_model_preview->exit_printer_filament_trial();
    m_printer_filament_trial_geometry.clear();
    m_printer_filament_trial_signature.clear();
    m_workbench_operation_notice = !reason.empty() ? std::string(reason.ToUTF8().data()) :
        (restored ? "已退出打印机耗材试色，模型已恢复进入前外观。" : "耗材试色已失效，请重新载入模型。 ");
    m_workbench_printer_filament_error = restored ? std::string{} : m_workbench_operation_notice;
    refresh_controls();
    publish_workbench_state();
}

void ModelGenerationPanel::invalidate_printer_filament_trial_for_model_change()
{
    m_workbench_printer_filament_error.clear();
    if (!m_printer_filament_trial_active) return;
    // Clear the panel-owned identity first. Restoring the captured source can
    // synchronously notify the color controls, and that callback must not
    // re-enter the user-facing exit path while the preview is being replaced.
    m_printer_filament_trial_active = false;
    if (m_model_preview) m_model_preview->exit_printer_filament_trial();
    m_printer_filament_trial_geometry.clear();
    m_printer_filament_trial_signature.clear();
}

void ModelGenerationPanel::apply_workbench_printer_filaments(bool physical_only, bool continue_to_slice)
{
    if (m_shutdown || m_beauty_restore_running || m_apply_filaments_saving || !m_model_preview ||
        !wxGetApp().preset_bundle || !workbench_snapshot().can_apply_printer_filaments) return;
    if (!m_workbench_printer_filament_error.empty()) {
        m_workbench_printer_filament_error.clear();
        refresh_post_generation_workbench();
    }
    auto before = std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate());
    before->project_config = std::make_shared<DynamicPrintConfig>(wxGetApp().preset_bundle->project_config);
    before->project_presets = wxGetApp().preset_bundle->filament_presets;
    const auto signature = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature;
    const auto revision = m_model_preview->leaf_edit_revision();
    wxWeakRef<ModelGenerationPanel> weak(this);
    prepare_beauty_restoration(*before, [weak, physical_only, continue_to_slice, before, signature, revision](auto prepared) {
        if (!weak || weak->m_shutdown) return;
        if (!prepared || !prepared->error.empty() ||
            !weak->m_model_preview || weak->m_model_preview->leaf_edit_revision() != revision ||
            !wxGetApp().preset_bundle ||
            PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature != signature) {
            weak->m_beauty_entry_pending = false;
            weak->m_workbench_operation_notice = weak->m_workbench_printer_filament_error =
                prepared && !prepared->error.empty() ? prepared->error :
                    "模型或工程状态已变化，或正在执行其他处理任务。请完成当前操作后重新导入。";
            weak->refresh_controls(); weak->publish_workbench_state();
            return;
        }
        weak->apply_workbench_printer_filaments_prepared(physical_only, continue_to_slice, before, prepared);
    });
}

void ModelGenerationPanel::apply_workbench_printer_filaments_prepared(bool physical_only, bool continue_to_slice,
    const std::shared_ptr<BeautyCandidateSnapshot>& before, const std::shared_ptr<BeautyRestorePreparation>& prepared)
{
    if (m_shutdown || m_apply_filaments_saving || !m_model_preview || !workbench_snapshot().can_apply_printer_filaments) return;
    auto report = [this](std::string message, bool error) {
        m_beauty_entry_pending = false;
        m_workbench_printer_filament_error = error ? message : std::string{};
        m_workbench_operation_notice = std::move(message);
        refresh_controls();
        publish_workbench_state();
    };
    m_apply_filaments_match.reset();
    auto* bundle = wxGetApp().preset_bundle;
    if (!bundle) {
        report("当前打印机耗材配置不可用", true);
        return;
    }
    const auto state = PrinterFilamentConfig::capture(*bundle);
    if (!state.ready) {
        report(state.reason.empty() ? "请先配置当前打印机耗材" : state.reason, true);
        return;
    }
    auto trial = m_model_preview->color_trial_state();
    if (m_applied_filaments_saved_model == m_displayed_model_path &&
        m_applied_filaments_saved_signature == state.signature && trial.source == 1 &&
        trial.enabled && m_model_preview->project_matching_valid() &&
        !m_beauty_manual_color_dirty && (!m_beauty_controls || !m_beauty_controls->has_changes())) {
        report("已应用并保存，可直接导入", false);
        return;
    }
    const bool trial_was_active = m_printer_filament_trial_active;
    const std::string trial_geometry = m_printer_filament_trial_geometry;
    const std::string trial_signature = m_printer_filament_trial_signature;
    wxWeakRef<ModelGenerationPanel> weak(this);
    auto rollback_model = [weak, before, prepared, trial_was_active, trial_geometry, trial_signature] {
        if (!weak || weak->m_shutdown) return false;
        auto* self = weak.get();
        auto rollback = *before;
        rollback.project_config.reset();
        rollback.project_presets.clear();
        const bool restored = self->restore_beauty_candidate_prepared(rollback, prepared);
        if (restored && trial_was_active) {
            self->m_printer_filament_trial_active = true;
            self->m_printer_filament_trial_geometry = trial_geometry;
            self->m_printer_filament_trial_signature = trial_signature;
        }
        return restored;
    };
    // Applying printer filaments is a read-only match against the live native
    // palette. Never stage color-card targets here: doing so changes the
    // printer slot count and invents recipes from the card.
    auto staged = std::make_shared<PresetBundle>(*bundle);
    if (trial.source == 1 && !m_model_preview->restore_printer_filament_input_source()) {
        const bool restored = rollback_model();
        report(restored ? "无法恢复应用前的模型颜色，请重新加载模型后再试" :
            "无法恢复应用前的模型颜色，且点击前状态恢复失败；请重新加载模型", true);
        return;
    }
    m_model_preview->set_project_configuration_override(staged);
    if (!m_model_preview->apply_project_filament_basis(physical_only)) {
        m_model_preview->set_project_configuration_override({});
        const bool restored = rollback_model();
        report(restored ? "耗材匹配失败，原模型和工程配置保持不变" :
            "耗材匹配失败，且点击前模型状态恢复失败；请重新加载模型", true);
        return;
    }
    std::string preview_error;
    if (!m_model_preview->activate_printer_filament_preview(&preview_error)) {
        m_model_preview->set_project_configuration_override({});
        const bool restored = rollback_model();
        BOOST_LOG_TRIVIAL(error) << "AI printer-to-model preview activation failed: "
            << preview_error;
        report(restored ? "耗材已匹配，但预览刷新失败，原模型和工程配置保持不变" :
            "耗材已匹配，但预览与点击前模型状态均恢复失败；请重新加载模型", true);
        return;
    }
    if (m_beauty_controls) m_beauty_controls->synchronize_preview_options();
    auto request = capture_beauty_color_gate_request(*staged, *m_model_preview, m_model_preview->model_sha256());
    const auto task = m_beauty_restore_scope.begin(m_displayed_model_path.string(), Presentation::TaskLifetime::Transaction);
    const auto sequence = m_sequence;
    const auto session = m_model_generation_session;
    const auto path = m_displayed_model_path;
    const auto geometry = m_model_preview->geometry_id();
    const auto edit_revision = m_model_preview->leaf_edit_revision();
    const auto signature = state.signature;
    m_beauty_restore_running = true;
    refresh_controls();
    const bool accepted = Presentation::background_tasks().submit(task,
        [request = std::move(request), path](const Presentation::TaskContext& context) {
            BeautyColorGateResult result;
            VerifiedModelFiles files;
            if (!files.verify(path, request.source_sha256)) {
                result.error = "模型内容已变化，请重新打开模型后重试。"; return result;
            }
            result = match_beauty_workbench_colors(request, context.cancellation.get());
            if (!files.current()) { result.matched.reset(); result.error = "模型内容已变化，请重新打开模型后重试。"; }
            return result;
        }, [weak, task, sequence, session, path, geometry, edit_revision, signature,
            before, staged, trial_was_active, rollback_model, continue_to_slice](Presentation::TaskResult<BeautyColorGateResult> outcome) {
            if (!weak || !weak->m_beauty_restore_scope.owns(task)) return;
            weak->m_beauty_restore_running = false;
            if (weak->m_shutdown || weak->m_sequence != sequence || weak->m_model_generation_session != session ||
                weak->m_displayed_model_path != path || !weak->m_model_preview ||
                weak->m_model_preview->geometry_id() != geometry || weak->m_model_preview->leaf_edit_revision() != edit_revision) return;
            auto* self = weak.get();
            auto captured_match = outcome.value ? std::move(*outcome.value) : BeautyColorGateResult{};
            const bool current = wxGetApp().preset_bundle &&
                PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature == signature;
            if (!current || outcome.canceled || outcome.error) captured_match.matched.reset();
            self->m_apply_filaments_match = std::move(captured_match.matched);
            if (!self->m_apply_filaments_match) {
                self->m_beauty_entry_pending = false;
                self->m_model_preview->set_project_configuration_override({});
                const bool restored = rollback_model();
                const auto message = !restored
                    ? "耗材应用未生成完整绑定，且点击前模型状态恢复失败；请重新加载模型"
                    : captured_match.error.empty()
                    ? std::string("耗材应用没有生成完整面级匹配，原模型和工程配置保持不变")
                    : captured_match.error + " 原模型和工程配置保持不变";
                self->m_workbench_operation_notice = self->m_workbench_printer_filament_error = message;
                self->refresh_controls(); self->publish_workbench_state(); return;
            }
            self->m_apply_filaments_before = before;
            self->m_apply_filaments_staged = staged;
            self->m_apply_filaments_changes.clear();
            self->m_apply_filaments_source_identity = signature;
            self->m_apply_filaments_before_trial_active = trial_was_active;
            self->m_apply_filaments_continue_to_slice = continue_to_slice;
            self->m_apply_filaments_saving = true;
            self->m_beauty_session->start_draft(before);
            self->m_beauty_manual_color_dirty = true;
            if (self->m_beauty_controls) self->m_beauty_controls->set_dirty(true);
            self->m_workbench_operation_notice = "正在应用并自动保存……";
            self->m_workbench_printer_filament_error.clear();
            if (!self->request_save_and_return()) self->finish_printer_filament_application(false);
            self->refresh_controls();
            self->publish_workbench_state();
        }, Presentation::TaskPriority::Visible);
    if (!accepted) {
        m_beauty_restore_running = false;
        m_model_preview->set_project_configuration_override({});
        rollback_model();
        report("耗材应用没有生成完整面级匹配，原模型和工程配置保持不变", true);
    }

}

bool ModelGenerationPanel::commit_printer_filament_application(std::string& error)
{
    if (!m_apply_filaments_saving) return true;
    auto* bundle = wxGetApp().preset_bundle;
    auto* plater = wxGetApp().plater();
    if (!bundle || !plater || !m_apply_filaments_staged ||
        PrinterFilamentConfig::capture(*bundle).signature != m_apply_filaments_source_identity) {
        error = "保存期间打印机或耗材已变化，本次应用未提交"; return false;
    }
    return plater->apply_printer_filament_config(*m_apply_filaments_staged, m_apply_filaments_changes, error);
}

void ModelGenerationPanel::finish_printer_filament_application(bool success)
{
    if (!m_apply_filaments_saving) return;
    const bool continue_to_slice = std::exchange(m_apply_filaments_continue_to_slice, false) && success;
    const bool resume_beauty_entry = success && m_beauty_entry_pending;
    m_save_and_return = false;
    m_model_preview->set_project_configuration_override({});
    if (!success && m_apply_filaments_before) {
        if (m_beauty_restore_running) return;
        // The model baseline must not restore an external native config edit.
        const auto before = m_apply_filaments_before;
        before->project_config.reset(); before->project_presets.clear();
        const auto signature = m_apply_filaments_source_identity;
        const bool trial_active = m_apply_filaments_before_trial_active;
        wxWeakRef<ModelGenerationPanel> weak(this);
        m_beauty_session->discard_async(m_finishing_accepted_path, beauty_session_ports(),
            [weak, before, signature, trial_active](bool restored) {
                if (!weak || weak->m_shutdown || weak->m_apply_filaments_before != before) return;
                auto* self = weak.get();
                if (restored && trial_active) {
                    self->m_printer_filament_trial_active = true;
                    self->m_printer_filament_trial_geometry = before->geometry_id;
                    self->m_printer_filament_trial_signature = signature;
                }
                self->m_workbench_operation_notice = (restored
                    ? "应用未保存，原模型和工程配置保留。 "
                    : "应用未保存，草稿恢复失败；候选及撤销记录保留，请重新加载模型后再试。 ") + self->m_workbench_operation_notice;
                self->m_workbench_printer_filament_error = self->m_workbench_operation_notice;
                self->m_apply_filaments_saving = false;
                self->m_apply_filaments_before.reset(); self->m_apply_filaments_staged.reset();
                self->m_apply_filaments_changes.clear(); self->m_apply_filaments_source_identity.clear();
                self->m_apply_filaments_match.reset(); self->m_apply_filaments_before_trial_active = false;
                self->m_beauty_entry_pending = false;
                self->synchronize_workbench_project_palette(false);
                self->refresh_controls(); self->publish_workbench_state();
            });
        return;
    } else if (success) {
        // A printer-to-model application publishes a saved model version, not
        // a temporary filament trial. If it started while a trial was active,
        // retire only the panel flag while preserving the source snapshot that
        // lets the opposite action recover the original model palette later.
        m_printer_filament_trial_active = false;
        m_printer_filament_trial_geometry.clear();
        m_printer_filament_trial_signature.clear();
        m_applied_filaments_saved_model = m_displayed_model_path;
        m_applied_filaments_saved_signature = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature;
        m_workbench_operation_notice = "已应用并保存，可直接导入";
        m_workbench_printer_filament_error.clear();
        m_finishing_status->SetLabel(_L("已应用并保存，可直接导入。"));
        m_status->SetLabel(m_finishing_status->GetLabel());
    }
    m_apply_filaments_saving = false;
    m_apply_filaments_before.reset(); m_apply_filaments_staged.reset();
    m_apply_filaments_changes.clear();
    m_apply_filaments_source_identity.clear();
    m_apply_filaments_match.reset();
    m_apply_filaments_before_trial_active = false;
    synchronize_workbench_project_palette(false);
    if (resume_beauty_entry) request_beauty_color_gate(true);
    else if (!success) m_beauty_entry_pending = false;
    if (continue_to_slice) {
        // Let version acceptance finish publishing the workbench state before starting import.
        wxWeakRef<ModelGenerationPanel> weak(this);
        CallAfter([weak, sequence = m_sequence, path = m_applied_filaments_saved_model,
                   signature = m_applied_filaments_saved_signature] {
            if (weak && !weak->m_shutdown && weak->m_workbench_presented &&
                weak->m_sequence == sequence && weak->m_displayed_model_path == path &&
                wxGetApp().preset_bundle &&
                PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature == signature)
                weak->request_workbench_color_matching();
        });
    }
}

void ModelGenerationPanel::synchronize_workbench_project_palette(bool activate_preview, bool printer_switched)
{
    if (m_shutdown || !m_workbench_project_colors) return;
    if (m_printer_filament_trial_active && m_model_preview &&
        !m_printer_filament_trial_geometry.empty() &&
        m_model_preview->geometry_id() != m_printer_filament_trial_geometry) {
        exit_printer_filament_trial(_L("模型已更换，打印机耗材试色已退出。"));
        return;
    }
    const auto snapshot = workbench_snapshot();
    const auto& state = snapshot.printer_filaments;
    const bool changed = state.signature != m_workbench_filament_signature;
    if (changed && printer_switched && m_printer_filament_trial_active) {
        exit_printer_filament_trial(_L("打印机已更换，请重新进行耗材试色。"));
    } else if (m_model_preview_ready) {
        m_model_preview->synchronize_project_colors(activate_preview);
    }
    if (m_printer_filament_trial_active && m_model_preview) {
        const auto trial = m_model_preview->color_trial_state();
        if (trial.source != 1 || !m_model_preview->project_matching_valid()) {
            exit_printer_filament_trial(_L("打印机耗材槽位已变化，试色映射已失效。"));
            return;
        }
        m_printer_filament_trial_signature = state.signature;
    }
    if (!changed) return;
    m_workbench_filament_signature = state.signature;
    m_workbench_project_palette = snapshot.project_palette;
    m_workbench_project_channels = snapshot.project_channels;
    const bool revalidate_beauty = m_workbench_editing;
    const auto* bundle = wxGetApp().preset_bundle;
    const std::string layout = workbench_filament_layout(state, bundle);
    const bool rebuild = layout != m_workbench_filament_layout ||
        m_workbench_filament_rows.size() != state.slots.size() + state.mixed.size();
    wxWindowUpdateLocker updates(m_workbench_project_colors);

    auto native_filament_control = [this](size_t id, NativeFilamentControl control, wxWindow* anchor = nullptr) {
        auto *plater = wxGetApp().plater();
        if (!plater) return false;
        for (auto *combo : plater->sidebar().combos_filament()) {
            if (!combo || combo->get_filament_idx() != int(id)) continue;
            if (control == NativeFilamentControl::Color) {
                if (!combo->clr_picker) return false;
                combo->show_color_picker(anchor);
                return true;
            }
            if (control == NativeFilamentControl::Preset)
                return combo->show_dropdown_at(anchor);
            auto *button = combo->edit_btn;
            if (!button) return false;
            // The native sidebar handler owns the menu's slot identity.  Use
            // that handler unchanged, but temporarily place its hidden button
            // below the visible workbench row so wxPopupMenu gets the right
            // screen anchor instead of the hidden sidebar origin.
            const wxPoint previous = button->GetPosition();
            if (anchor && button->GetParent()) {
                const wxPoint screen = anchor->ClientToScreen(
                    wxPoint(0, anchor->GetSize().GetHeight() + FromDIP(2)));
                button->SetPosition(button->GetParent()->ScreenToClient(screen));
            }
            wxCommandEvent event(wxEVT_BUTTON, button->GetId());
            event.SetEventObject(button);
            const bool handled = button->GetEventHandler()->ProcessEvent(event);
            if (anchor && button->GetParent()) button->SetPosition(previous);
            return handled;
        }
        return false;
    };
    if (rebuild) {
        auto* contents = m_workbench_project_colors->GetSizer();
        contents->Clear(true);
        m_workbench_filament_rows.clear();
        m_workbench_mixed_filament_title = nullptr;
        // Keep one native-style filament row per line. The workbench is a
        // narrow settings rail, so every row keeps the native control scale.
        auto* grid = new wxFlexGridSizer(1, FromDIP(5), FromDIP(7));
        grid->AddGrowableCol(0);
        contents->Add(grid, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        auto make_row = [&](size_t id, bool mixed) {
            const int row_height = FromDIP(PrinterFilamentConfig::workbench_row_height_dip);
            WorkbenchFilamentRowView view;
            view.slot = id;
            view.mixed = mixed;
            view.color = "\x01";
            view.panel = new wxPanel(m_workbench_project_colors);
            view.panel->SetBackgroundColour(m_workbench_project_colors->GetBackgroundColour());
            view.panel->SetMinSize(wxSize(-1, row_height));
            view.panel->SetMaxSize(wxSize(-1, row_height));
            view.panel->SetSizer(new wxBoxSizer(wxHORIZONTAL));
            view.swatch = new WorkbenchButton(view.panel, wxString::Format("%u", unsigned(id + 1)));
            view.swatch->SetMinSize(wxSize(row_height, row_height));
            view.swatch->SetMaxSize(wxSize(row_height, row_height));
            view.swatch->SetCornerRadius(FromDIP(4));
            view.swatch->SetName(wxString::Format("project_filament_color_%u", unsigned(id + 1)));
            view.preset = new WorkbenchButton(view.panel, wxEmptyString);
            view.preset->SetMinSize(wxSize(1, row_height));
            view.preset->SetMaxSize(wxSize(-1, row_height));
            view.preset->SetCornerRadius(FromDIP(7));
            view.preset->SetBorderWidth(0);
            view.preset->SetBackgroundColor(StateColor(
                std::pair<wxColour, int>(wxColour(94, 94, 98), StateColor::Hovered),
                std::pair<wxColour, int>(wxColour(80, 80, 84), StateColor::Normal),
                std::pair<wxColour, int>(wxColour(58, 58, 63), StateColor::Disabled)));
            view.preset->SetTextColor(StateColor(
                std::pair<wxColour, int>(wxColour(236, 237, 240), StateColor::Normal),
                std::pair<wxColour, int>(wxColour(145, 145, 151), StateColor::Disabled)));
            view.actions = new WorkbenchButton(view.panel, _L("..."));
            view.actions->SetMinSize(wxSize(row_height, row_height));
            view.actions->SetMaxSize(wxSize(row_height, row_height));
            view.actions->SetCornerRadius(row_height / 2);
            view.actions->SetBorderWidth(0);
            view.actions->SetBackgroundColor(StateColor(
                std::pair<wxColour, int>(wxColour(86, 86, 91), StateColor::Hovered),
                std::pair<wxColour, int>(wxColour(55, 55, 60), StateColor::Normal),
                std::pair<wxColour, int>(wxColour(48, 48, 52), StateColor::Disabled)));
            view.actions->SetTextColor(StateColor(wxColour(190, 190, 196)));
            view.actions->SetToolTip(_L("更多耗材操作"));
            view.panel->GetSizer()->Add(view.swatch, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, FromDIP(6));
            view.panel->GetSizer()->Add(view.preset, 1, wxALIGN_CENTER_VERTICAL);
            view.panel->GetSizer()->Add(view.actions, 0, wxLEFT | wxALIGN_CENTER_VERTICAL, FromDIP(6));
            return view;
        };
        for (const auto& slot : state.slots) {
            auto view = make_row(slot.slot, false);
            const wxWeakRef<ModelGenerationPanel> weak(this);
            auto edit = [weak, id=slot.slot] {
                if (weak && !weak->m_shutdown && weak->m_project_color_edit &&
                    weak->workbench_snapshot().can_edit_project_colors) weak->m_project_color_edit(id);
            };
            view.swatch->Bind(wxEVT_BUTTON,
                [weak, edit, native_filament_control, id=slot.slot, removable=slot.removable, swatch=view.swatch](wxCommandEvent&) {
                    if (!weak || weak->m_shutdown) return;
                    if (native_filament_control(id, NativeFilamentControl::Color, swatch)) {
                        wxWeakRef<ModelGenerationPanel> refresh(weak);
                        wxGetApp().CallAfter([refresh] {
                            if (refresh) refresh->synchronize_workbench_project_palette(true);
                        });
                        return;
                    }
                    wxMenu menu;
                    const int first = wxWindow::NewControlId(2);
                    menu.Append(first, _L("配置耗材"));
                    menu.Append(first + 1, _L("删除并替换引用"));
                    menu.Enable(first + 1, removable);
                    const int chosen = swatch->GetPopupMenuSelectionFromUser(menu);
                    if (chosen == first) edit();
                    else if (chosen == first + 1 && weak->m_project_filament_delete &&
                        weak->workbench_snapshot().can_edit_project_colors) weak->m_project_filament_delete(id);
                });
            view.preset->Bind(wxEVT_BUTTON,
                [weak, native_filament_control, id=slot.slot, preset=view.preset](wxCommandEvent&) {
                    if (!weak || weak->m_shutdown || !weak->workbench_snapshot().can_edit_project_colors) return;
                    native_filament_control(id, NativeFilamentControl::Preset, preset);
                    wxWeakRef<ModelGenerationPanel> refresh(weak);
                    wxGetApp().CallAfter([refresh] {
                        if (refresh) refresh->synchronize_workbench_project_palette(true);
                    });
                });
            view.actions->Bind(wxEVT_BUTTON,
                [weak, native_filament_control, id=slot.slot, actions=view.actions](wxCommandEvent&) {
                    if (!weak || weak->m_shutdown || !wxGetApp().plater() ||
                        !weak->workbench_snapshot().can_edit_project_colors) return;
                    native_filament_control(id, NativeFilamentControl::Actions, actions);
                    wxWeakRef<ModelGenerationPanel> refresh(weak);
                    wxGetApp().CallAfter([refresh] {
                        if (refresh) refresh->synchronize_workbench_project_palette(true);
                    });
                });
            grid->Add(view.panel, 0, wxEXPAND);
            m_workbench_filament_rows.push_back(std::move(view));
        }
        if (!state.mixed.empty()) {
            m_workbench_mixed_filament_title = new WorkbenchStaticText(
                m_workbench_project_colors, wxID_ANY, _L("叠色配方"));
            m_workbench_mixed_filament_title->SetForegroundColour(wxColour(190, 190, 196));
            contents->Add(m_workbench_mixed_filament_title, 0, wxTOP | wxBOTTOM, FromDIP(5));
            for (const auto& mix : state.mixed) {
                auto view = make_row(mix.slot, true);
                const wxWeakRef<ModelGenerationPanel> weak(this);
                view.swatch->Bind(wxEVT_BUTTON, [weak, id=mix.slot](wxCommandEvent&) {
                    auto* plater = wxGetApp().plater();
                    if (!weak || weak->m_shutdown || !plater ||
                        !weak->workbench_snapshot().can_edit_project_colors) return;
                    const auto panel = PrinterFilamentConfig::mixed_panel_index(
                        plater->mixed_filament_config_indices(), id);
                    if (!panel) return;
                    plater->sidebar().edit_mixed_filament(*panel);
                    wxWeakRef<ModelGenerationPanel> refresh(weak);
                    wxGetApp().CallAfter([refresh] {
                        if (refresh) refresh->synchronize_workbench_project_palette(true);
                    });
                });
                view.actions->Hide();
                if (mix.valid && bundle) {
                    const auto& config = bundle->project_config;
                    const auto ids = parse_mixed_components(
                        config.opt_string("filament_mixed_components", mix.slot));
                    view.components = new wxPanel(view.panel);
                    view.components->SetBackgroundColour(view.panel->GetBackgroundColour());
                    const int row_height = FromDIP(PrinterFilamentConfig::workbench_row_height_dip);
                    view.components->SetMinSize(wxSize(1, row_height));
                    view.components->SetMaxSize(wxSize(-1, row_height));
                    auto* wrap = new wxBoxSizer(wxHORIZONTAL);
                    view.components->SetSizer(wrap);
                    for (size_t i = 0; i < ids.size(); ++i) {
                        if (i) {
                            auto* plus = new WorkbenchStaticText(view.components, wxID_ANY, "+");
                            plus->SetForegroundColour(wxColour(190, 190, 196));
                            wrap->Add(plus, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(2));
                        }
                        auto* chip = new WorkbenchButton(view.components, wxString::Format("%u", ids[i]));
                        chip->SetMinSize(FromDIP(wxSize(22, 22)));
                        chip->SetMaxSize(FromDIP(wxSize(22, 22)));
                        chip->SetCornerRadius(FromDIP(4));
                        const size_t component_slot = ids[i] ? size_t(ids[i] - 1) : size_t(-1);
                        chip->Bind(wxEVT_BUTTON, [weak, id=component_slot](wxCommandEvent&) {
                            if (id != size_t(-1) && weak && !weak->m_shutdown && weak->m_project_color_edit &&
                                weak->workbench_snapshot().can_edit_project_colors) weak->m_project_color_edit(id);
                        });
                        wrap->Add(chip, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(2));
                        auto* ratio = new WorkbenchStaticText(view.components, wxID_ANY, wxEmptyString);
                        ratio->SetMinSize(FromDIP(wxSize(30, -1)));
                        ratio->SetForegroundColour(wxColour(190, 190, 196));
                        wrap->Add(ratio, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(3));
                        view.component_slots.push_back(component_slot);
                        view.component_swatches.push_back(chip);
                        view.component_ratios.push_back(ratio);
                        view.component_colors.emplace_back("\x01");
                        view.component_tooltips.emplace_back();
                        view.component_percentages.push_back(-1);
                    }
                    view.panel->GetSizer()->Replace(view.preset, view.components, true);
                    view.preset->Hide();
                }
                contents->Add(view.panel, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
                m_workbench_filament_rows.push_back(std::move(view));
            }
        }
        m_workbench_filament_layout = layout;
    }

    auto find_row = [&](size_t slot, bool mixed) -> WorkbenchFilamentRowView* {
        const auto found = std::find_if(m_workbench_filament_rows.begin(), m_workbench_filament_rows.end(),
            [slot, mixed](const auto& row) { return row.slot == slot && row.mixed == mixed; });
        return found == m_workbench_filament_rows.end() ? nullptr : &*found;
    };
    auto update_swatch = [&](WorkbenchButton* swatch, std::string& cached, const std::string& value) {
        if (!swatch || cached == value) return;
        wxColour color(wxString::FromUTF8(value));
        if (!color.IsOk()) color = wxColour(65, 65, 70);
        swatch->SetBackgroundColor(StateColor(color));
        const double luminance = 0.2126 * color.Red() + 0.7152 * color.Green() + 0.0722 * color.Blue();
        swatch->SetTextColor(StateColor(luminance > 140 ? wxColour(22, 22, 25) : wxColour(245, 245, 245)));
        cached = value;
    };
    auto update_text = [](WorkbenchButton* control, wxString& cached, const wxString& value) {
        if (control && cached != value) {
            control->SetLabel(value);
            cached = value;
        }
    };
    auto update_tooltip = [](wxWindow* control, wxString& cached, const wxString& value) {
        if (control && cached != value) {
            control->SetToolTip(value);
            cached = value;
        }
    };
    auto update_enabled = [&](WorkbenchFilamentRowView& row) {
        if (row.panel->IsEnabled() != snapshot.can_edit_project_colors)
            row.panel->Enable(snapshot.can_edit_project_colors);
        row.enabled = snapshot.can_edit_project_colors;
    };
    for (const auto& slot : state.slots) {
        auto* row = find_row(slot.slot, false);
        if (!row) continue;
        const wxString summary = slot.configured ? wxString::FromUTF8(slot.preset) : _L("待配置真实耗材");
        const wxString tooltip = summary + "\n" + wxString::FromUTF8(slot.material + " · " + slot.color +
            (slot.reason.empty() ? " · 已配置" : " · " + slot.reason));
        update_swatch(row->swatch, row->color, slot.color);
        update_text(row->preset, row->label, summary);
        if (row->tooltip != tooltip) {
            row->swatch->SetToolTip(tooltip);
            row->preset->SetToolTip(tooltip);
            row->tooltip = tooltip;
        }
        update_enabled(*row);
    }
    for (const auto& mix : state.mixed) {
        auto* row = find_row(mix.slot, true);
        if (!row) continue;
        const wxString text = wxString::FromUTF8(mix.recipe);
        const wxString tooltip = text + "\n" + _L("预估叠色；实物色准需打印验证") +
            "\n" + wxString::FromUTF8(mix.reason);
        update_swatch(row->swatch, row->color, mix.color);
        update_text(row->preset, row->label, text);
        if (row->tooltip != tooltip) {
            row->swatch->SetToolTip(text + "\n" + _L("预估叠色；实物色准需打印验证"));
            row->preset->SetToolTip(tooltip);
            row->tooltip = tooltip;
        }
        if (row->components && bundle) {
            const auto ratios = parse_mixed_ratios(
                bundle->project_config.opt_string("filament_mixed_sublayer_ratios", mix.slot),
                row->component_slots.size());
            for (size_t i = 0; i < row->component_slots.size(); ++i) {
                const auto found = std::find_if(state.slots.begin(), state.slots.end(),
                    [&](const auto& slot) { return slot.slot == row->component_slots[i]; });
                if (found != state.slots.end()) {
                    update_swatch(row->component_swatches[i], row->component_colors[i], found->color);
                    const wxString component_tooltip = wxString::FromUTF8(found->preset + " · " + found->color);
                    update_tooltip(row->component_swatches[i], row->component_tooltips[i], component_tooltip);
                }
                const int percentage = i < ratios.size() ? int(std::lround(ratios[i] * 100)) : 0;
                if (row->component_percentages[i] != percentage) {
                    row->component_ratios[i]->SetLabel(wxString::Format("%d%%", percentage));
                    row->component_percentages[i] = percentage;
                }
            }
        }
        update_enabled(*row);
    }
    if (rebuild) {
        const int natural_height = m_workbench_project_colors->GetSizer()->CalcMin().y;
        m_workbench_project_colors->SetMinSize(wxSize(1, natural_height));
        m_workbench_project_colors->SetMaxSize(wxDefaultSize);
        m_workbench_project_colors->InvalidateBestSize();
        m_workbench_project_colors->Layout();
        m_workbench_settings_scroll->Layout();
        m_workbench_settings_scroll->FitInside();
    }
    if (revalidate_beauty && !beauty_color_match_current()) {
        m_beauty_color_gate_state = printer_switched ? BeautyColorGateState::Blocked : BeautyColorGateState::Checking;
        m_beauty_color_gate_message = printer_switched ? "打印机已更换，请重新匹配当前耗材。" :
            "耗材配置已变化，正在重新核对；新增编辑和保存已暂停。";
        refresh_model_finishing();
    }
    refresh_post_generation_workbench();
    publish_workbench_state();
    if (revalidate_beauty && !printer_switched) {
        wxWeakRef<ModelGenerationPanel> weak(this);
        wxGetApp().CallAfter([weak] {
            if (weak && !weak->m_shutdown && weak->m_workbench_editing)
                weak->request_beauty_color_gate(false);
        });
    }
}

} // namespace Slic3r::GUI
