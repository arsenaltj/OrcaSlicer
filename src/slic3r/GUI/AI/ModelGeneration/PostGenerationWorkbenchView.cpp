#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "slic3r/GUI/Widgets/Label.hpp"
#include "ModelGenerationPresentation.hpp"
#include "ExternalWorkbenchModel.hpp"
#include "ModelPreview3D.hpp"
#include "BeautyWorkbenchControls.hpp"
#include "BeautyWorkbenchTransactionController.hpp"
#include "WorkbenchStyle.hpp"
#include "WorkbenchPopupMotion.hpp"
#include "slic3r/GUI/Redesign/RedesignFeatureFlags.hpp"
#include "slic3r/GUI/Redesign/RedesignPaintPanel.hpp"
#include "slic3r/GUI/Redesign/HonorBrandMark.hpp"
#include "slic3r/GUI/Redesign/StartupSetupDialog.hpp"
#include "slic3r/GUI/AI/Model/BeautyDocument.hpp"
#include "slic3r/GUI/AI/Model/BeautySurface.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/GUI.hpp"
#include "slic3r/GUI/GUI_Utils.hpp"
#include "slic3r/GUI/Plater.hpp"
#include "slic3r/GUI/AI/Orca/OrcaFilamentSelection.hpp"
#include "slic3r/GUI/PartPlate.hpp"
#include "slic3r/GUI/Widgets/Button.hpp"
#include "slic3r/GUI/Widgets/TextInput.hpp"
#include "libslic3r/PresetBundle.hpp"
#include "libslic3r/Print.hpp"
#include "slic3r/GUI/I18N.hpp"
#include <boost/filesystem.hpp>
#include <nlohmann/json.hpp>
#include <array>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/display.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/gauge.h>
#include <wx/notebook.h>
#include <wx/msgdlg.h>
#include <wx/menu.h>
#include <wx/textctrl.h>
#include <wx/textdlg.h>
#include <wx/tglbtn.h>
#include <wx/toplevel.h>
#include <wx/scrolwin.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/statbmp.h>
#include <wx/stdpaths.h>
#include <wx/stattext.h>
#include <wx/weakref.h>
#include <wx/wrapsizer.h>
#include <wx/wupdlock.h>

namespace Slic3r::GUI {


using namespace ModelGenerationPresentation;
namespace {
constexpr int beauty_finishing_tools[] = {4, 1, 3, 5, 1};

struct ViewToolIcons {
    const char* normal;
    int size;
    const char* selected = nullptr;
    int selected_size = 0;
    bool lighten_normal = false;
};
constexpr std::array overview_icons{
    ViewToolIcons{"view-white", 20, "view-white-on", 20},
    ViewToolIcons{"view-material", 20, "view-material-on", 20},
    ViewToolIcons{"view-normals", 20, "view-normals-on", 20},
    ViewToolIcons{"view-wireframe", 20, "view-wireframe-on", 20},
    ViewToolIcons{"view-grid-off", 17, "view-grid", 17},
    ViewToolIcons{"view-camera", 17},
    ViewToolIcons{"view-environment", 20, "view-environment-on", 20},
    ViewToolIcons{"view-base", 17, "view-base-on", 17},
    ViewToolIcons{"view-compare", 20, "view-compare-on", 20, true},
};

void set_view_tool_icon(WorkbenchButton* control, const ViewToolIcons& icons, bool selected)
{
    const bool active = selected && icons.selected;
    control->set_scaled_icon(std::string("figma-ux/workbench-overview-") + (active ? icons.selected : icons.normal),
        active ? icons.selected_size : icons.size, false, !active && icons.lighten_normal);
}

void select_view_tool(WorkbenchButton* control, const ViewToolIcons& icons, bool selected)
{
    if (control->GetValue() == selected) return;
    control->SetValue(selected);
    if (icons.selected) set_view_tool_icon(control, icons, selected);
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
void ModelGenerationPanel::build_workbench_overview(wxWindow* viewport)
{
    const wxColour card_colour(28, 28, 31);
    const wxColour muted(171, 171, 178);
    const wxColour text(235, 235, 238);
    const auto card = [viewport](const wxColour& fill, int radius) {
        auto* panel = new WorkbenchPaintedPanel(viewport, fill, radius);
        panel->SetName("ai_workbench_surface");
        panel->clip_to_canvas();
        panel->Hide();
        return panel;
    };
    const auto label = [](wxWindow* parent, const wxString& value, const wxColour& colour,
                          int alignment = wxALIGN_CENTER_VERTICAL) {
        auto* control = new WorkbenchLabel(parent, value, alignment);
        control->DisableFocusFromKeyboard();
        control->SetFont(wxFontInfo(9).FaceName("HONOR Sans Design"));
        control->SetForegroundColour(colour);
        return control;
    };
    const auto button = [this](wxWindow* parent, const wxString& value, wxSize size) {
        auto* control = workbench_button(parent, value);
        control->SetPaddingSize(FromDIP(wxSize(6, 0)));
        control->SetMinSize(FromDIP(size));
        control->SetCornerRadius(FromDIP(8));
        return control;
    };

    static_assert(overview_icons.size() == static_cast<size_t>(ViewTool::Count));
    m_workbench_view_tools = std::make_unique<wxBoxSizer>(wxHORIZONTAL);
    auto* view_row = m_workbench_view_tools.get();
    view_row->SetContainingWindow(viewport);
    const auto add_view_tool = [&](ViewTool tool, const wxString& title, auto action) {
        const auto index = static_cast<size_t>(tool);
        auto* control = m_workbench_view_buttons[index] = workbench_button(viewport, wxEmptyString);
        control->use_transparent_canvas();
        control->use_keyboard_focus_cue();
        const wxSize size = FromDIP(wxSize(24, 24));
        control->SetPaddingSize(wxSize(0, 0));
        control->SetMinSize(size);
        control->SetMaxSize(size);
        control->SetCornerRadius(FromDIP(tool == ViewTool::Original ? 6 : 5));
        const wxColour hovered = tool == ViewTool::Original ? wxColour(37, 37, 41) : wxColour(69, 69, 75);
        const wxColour transparent(0, 0, 0, 0);
        const wxColour selected = tool == ViewTool::AutoRotate ? wxColour(53, 69, 102) : transparent;
        StateColor background(
            std::pair<wxColour, int>(transparent, StateColor::Disabled),
            std::pair<wxColour, int>(wxColour(79, 79, 86), StateColor::Pressed),
            std::pair<wxColour, int>(hovered, StateColor::Hovered),
            std::pair<wxColour, int>(selected, StateColor::Checked),
            std::pair<wxColour, int>(transparent, StateColor::Normal));
        background.setTakeFocusedAsHovered(false);
        control->SetBackgroundColor(background);
        control->SetName(title);
        control->SetToolTip(title);
        set_view_tool_icon(control, overview_icons[index], false);
        control->Bind(wxEVT_BUTTON, [control, action](wxCommandEvent&) { action(control); });
        control->Hide();
        view_row->Add(control, 0, wxALIGN_CENTER_VERTICAL);
        view_row->AddSpacer(FromDIP(8));
        return control;
    };
    const auto divider = [&] {
        auto* line = new WorkbenchPaintedPanel(viewport, wxColour(82, 82, 86));
        line->SetMinSize(FromDIP(wxSize(1, 13)));
        line->Hide();
        view_row->Remove(view_row->GetItemCount() - 1);
        view_row->Add(line, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, FromDIP(10));
    };
    using Shading = ModelPreview3D::WorkbenchShading;
    const auto change_shading = [this](Shading mode) {
        return [this, mode](WorkbenchButton*) {
            m_model_preview->toggle_workbench_shading(mode);
            refresh_post_generation_workbench();
        };
    };
    add_view_tool(ViewTool::White, _L("纯色白模"), change_shading(Shading::White));
    add_view_tool(ViewTool::Material, _L("PBR 渲染"), change_shading(Shading::Material));
    add_view_tool(ViewTool::Normals, _L("法线视图"), change_shading(Shading::Normals));
    divider();
    add_view_tool(ViewTool::Wireframe, _L("线框"), [this](WorkbenchButton*) {
        m_model_preview->set_wireframe_view(!m_model_preview->wireframe_view());
        refresh_post_generation_workbench();
    });
    divider();
    add_view_tool(ViewTool::Grid, _L("网格"), [this](WorkbenchButton*) {
        m_model_preview->set_workbench_grid_visible(!m_model_preview->workbench_grid_visible());
        refresh_post_generation_workbench();
    });
    auto* rotation = add_view_tool(ViewTool::AutoRotate, _L("自动旋转"), [this](WorkbenchButton*) {
        m_model_preview->set_auto_rotation(!m_model_preview->auto_rotation());
    });
    m_model_preview->set_auto_rotation_changed_callback([rotation = wxWeakRef<WorkbenchButton>(rotation)](bool running) {
        if (!rotation) return;
        select_view_tool(rotation.get(), overview_icons[static_cast<size_t>(ViewTool::AutoRotate)], running);
        rotation->SetToolTip(running ? _L("暂停自动旋转") : _L("开始自动旋转"));
    });
    add_view_tool(ViewTool::Environment, _L("环境光照"), [this](WorkbenchButton* control) {
        const bool enabled = !m_model_preview->workbench_lighting();
        m_model_preview->set_workbench_lighting(enabled);
        select_view_tool(control, overview_icons[static_cast<size_t>(ViewTool::Environment)], enabled);
    });
    add_view_tool(ViewTool::Base, _L("增加底座"), [this](WorkbenchButton*) {
        std::string error;
        m_model_preview->set_round_base_preview(!m_model_preview->round_base_preview_enabled(), error);
        if (!error.empty()) m_workbench_operation_notice = error;
        refresh_post_generation_workbench();
    });
    add_view_tool(ViewTool::Original, _L("原色对照"), [this](WorkbenchButton*) {
        m_model_preview->set_original_comparison(!m_model_preview->original_comparison_enabled());
        refresh_post_generation_workbench();
    });
    view_row->Remove(view_row->GetItemCount() - 1);

    auto* status = card(card_colour, 6);
    m_workbench_state_status = new WorkbenchStaticText(status, wxID_ANY, wxEmptyString,
        wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE | wxST_ELLIPSIZE_END);
    m_workbench_state_status->SetForegroundColour(wxColour(255, 194, 39));
    m_workbench_state_status->SetMinSize(wxSize(1, -1));
    auto* status_contents = new wxBoxSizer(wxVERTICAL);
    status_contents->Add(m_workbench_state_status, 1, wxEXPAND | wxALL, FromDIP(8));
    status->SetSizer(status_contents);

    auto* info = m_workbench_model_info = card(card_colour, 12);
    auto* measurements = new wxBoxSizer(wxVERTICAL);
    const std::array names{_L("拓扑"), _L("面数"), _L("顶点数"), _L("尺寸")};
    for (size_t row = 0; row < names.size(); ++row) {
        auto* line = new wxBoxSizer(wxHORIZONTAL);
        line->Add(label(info, names[row], muted), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT);
        auto* value = label(info, wxEmptyString, text, wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
        m_workbench_model_info_values[row] = value;
        line->Add(value, 1, wxALIGN_CENTER_VERTICAL);
        measurements->Add(line, 0, wxEXPAND);
    }
    auto* info_contents = new wxBoxSizer(wxVERTICAL);
    auto* top_space = info_contents->AddSpacer(0);
    info_contents->Add(measurements, 0, wxEXPAND | wxLEFT | wxRIGHT);
    auto* bottom_space = info_contents->AddSpacer(0);
    const auto size_measurements = [info, measurements, top_space, bottom_space] {
        top_space->SetMinSize(0, info->FromDIP(6));
        bottom_space->SetMinSize(0, info->FromDIP(2));
        info->GetSizer()->GetItem(measurements)->SetBorder(info->FromDIP(12));
        for (auto* item : measurements->GetChildren()) {
            auto* row = item->GetSizer();
            row->SetMinSize(-1, info->FromDIP(29));
            row->GetItem(size_t(0))->SetBorder(info->FromDIP(6));
        }
    };
    info->SetSizer(info_contents);
    size_measurements();
    info->Bind(wxEVT_DPI_CHANGED, [size_measurements](wxDPIChangedEvent& event) {
        size_measurements();
        event.Skip();
    });

    auto* repair = m_workbench_check_host = card(card_colour, 12);
    auto* repair_result = new wxBoxSizer(wxHORIZONTAL);
    m_workbench_check_heading = new WorkbenchStaticText(repair, wxID_ANY, _L("修复结果"));
    m_workbench_check_heading->SetFont(wxFontInfo(9).FaceName("HONOR Sans Design"));
    m_workbench_check_heading->SetForegroundColour(muted);
    repair_result->Add(m_workbench_check_heading, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(6));
    repair_result->AddStretchSpacer();
    auto* check = m_workbench_check = button(repair, _L("待检查"), wxSize(-1, 28));
    check->use_keyboard_focus_cue();
    check->SetFont(wxFontInfo(9).FaceName("HONOR Sans Design").Weight(wxFONTWEIGHT_MEDIUM));
    check->SetPaddingSize(wxSize(0, 0));
    StateColor check_background(
        std::pair<wxColour, int>(card_colour, StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(40, 40, 45), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(36, 36, 40), StateColor::Hovered),
        std::pair<wxColour, int>(card_colour, StateColor::Normal));
    check_background.setTakeFocusedAsHovered(false);
    check->SetBackgroundColor(check_background);
    check->Bind(wxEVT_BUTTON, [this, trigger = wxWeakRef<WorkbenchButton>(check)](wxCommandEvent&) {
        const bool running = m_workbench_check_running || m_native_workbench_partition_running ||
            (m_workbench_auto_repair && m_finishing_running);
        const auto outcome = workbench_check_outcome(workbench_snapshot().check, running);
        if (running)
            cancel_workbench_check();
        else if (has_external_workbench_model() || outcome == WorkbenchCheckOutcome::Passed ||
                 outcome == WorkbenchCheckOutcome::Failed) {
            const bool keyboard = trigger && trigger->keyboard_focus();
            show_workbench_check_details();
            if (trigger) trigger->set_keyboard_focus(keyboard);
        } else
            request_check_workbench();
        refresh_post_generation_workbench();
    });
    repair_result->Add(check, 0, wxALIGN_CENTER_VERTICAL);
    auto* repair_contents = new wxBoxSizer(wxVERTICAL);
    repair_contents->Add(repair_result, 1, wxEXPAND | wxLEFT | wxRIGHT);
    repair->SetSizer(repair_contents);
    const auto size_repair = [repair, repair_result] {
        repair_result->SetMinSize(-1, repair->FromDIP(40));
        repair->GetSizer()->GetItem(repair_result)->SetBorder(repair->FromDIP(12));
    };
    size_repair();
    repair->Bind(wxEVT_DPI_CHANGED, [size_repair](wxDPIChangedEvent& event) {
        size_repair();
        event.Skip();
    });

    auto* actions = m_workbench_overview_actions = card(wxColour(22, 22, 25), 24);
    auto* action_row = new wxBoxSizer(wxHORIZONTAL);
    m_beauty_entry_button = button(actions, _L("美颜工作台"), wxSize(130, 32));
    m_beauty_entry_button->use_keyboard_focus_cue();
    m_beauty_entry_button->SetCornerRadius(FromDIP(16));
    m_beauty_entry_button->set_scaled_icon("figma-ux/workbench-overview-beauty", 20);
    bind_workbench_popup_activation(*m_beauty_entry_button,
        [this](const WorkbenchPopupOrigin& origin) { request_enter_beauty(&origin); });
    m_beauty_entry_button->Disable();
    action_row->Add(m_beauty_entry_button, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(6));

    auto* plate = m_workbench_plate_selector = new WorkbenchChoice(actions);
    plate->use_overview_style(120);
    plate->SetName(_L("切换预览盘"));
    plate->Bind(wxEVT_COMBOBOX_DROPDOWN, [plate](wxCommandEvent& event) {
        auto& list = plate->GetDropDown();
        const auto trigger = plate->GetScreenRect();
        const int display = wxDisplay::GetFromWindow(plate);
        auto area = wxDisplay(display == wxNOT_FOUND ? 0 : display).GetClientArea();
        area.Intersect(wxGetTopLevelParent(plate)->GetScreenRect());
        const auto size = list.GetSize();
        const int top = trigger.y - size.y - plate->FromDIP(4);
        if (top >= area.y && size.x <= area.width)
            list.Move(std::clamp(trigger.x, area.x, area.GetRight() - size.x + 1), top);
        event.Skip();
    });
    plate->Bind(wxEVT_COMBOBOX, [this, plate](wxCommandEvent& event) {
        const int requested = event.GetInt();
        plate->SetSelection(int(m_external_workbench_plate));
        if (requested >= 0) select_external_workbench_plate(size_t(requested));
    });
    action_row->Add(plate, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(6));
    plate->Hide();

    auto* download = m_workbench_download = button(actions, _L("下载"), wxSize(88, 32));
    download->use_keyboard_focus_cue();
    download->SetCornerRadius(FromDIP(16));
    download->set_scaled_icon("figma-ux/workbench-overview-download", 16);
    download->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(49, 49, 55), StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(27, 82, 209), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(67, 131, 255), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(37, 111, 255), StateColor::Normal)));
    download->set_horizontal_gradient(StateColor(
        std::pair<wxColour, int>(wxColour(49, 49, 55), StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(94, 5, 207), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(141, 47, 255), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(120, 9, 255), StateColor::Normal)));
    download->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { download_workbench_model(); });
    download->Disable();
    action_row->Add(download, 0, wxALIGN_CENTER_VERTICAL);
    auto* action_contents = new wxBoxSizer(wxVERTICAL);
    action_contents->Add(action_row, 0, wxALL, FromDIP(8));
    actions->SetSizer(action_contents);
}

void ModelGenerationPanel::refresh_workbench_view_tools(bool can_edit, bool original_available,
                                                        const wxString& original_reason)
{
    if (!m_workbench_view_tools) return;
    const bool ready = m_model_preview_ready && !m_preview_loading && !m_workbench_load_error &&
        m_model_preview->has_model();
    const auto set_state = [this, ready](ViewTool tool, bool selected, bool available = true) {
        const auto index = static_cast<size_t>(tool);
        auto* control = m_workbench_view_buttons[index];
        if (control->IsEnabled() != (ready && available)) control->Enable(ready && available);
        select_view_tool(control, overview_icons[index], selected);
    };
    using Shading = ModelPreview3D::WorkbenchShading;
    const auto shading = m_model_preview->workbench_shading();
    set_state(ViewTool::White, shading == Shading::White);
    set_state(ViewTool::Material, shading == Shading::Material);
    set_state(ViewTool::Normals, shading == Shading::Normals);
    set_state(ViewTool::Wireframe, m_model_preview->wireframe_view());
    set_state(ViewTool::Grid, m_model_preview->workbench_grid_visible());
    set_state(ViewTool::AutoRotate, m_model_preview->auto_rotation());
    set_state(ViewTool::Environment, m_model_preview->workbench_lighting());
    set_state(ViewTool::Original, m_model_preview->original_comparison_enabled(), original_available);
    auto* original = m_workbench_view_buttons[static_cast<size_t>(ViewTool::Original)];
    const wxString original_tip = original_available ? _L("原色对照") : original_reason;
    if (original_tip != original->GetToolTipText()) original->SetToolTip(original_tip);
    std::string base_reason;
    const bool plate_supports_base = !has_external_workbench_model() ||
        external_workbench_supports_base(m_external_workbench_model, m_external_workbench_plate);
    const bool base_available = plate_supports_base && m_model_preview->round_base_preview_available(&base_reason);
    set_state(ViewTool::Base, m_model_preview->round_base_preview_enabled(), can_edit && base_available);
    auto* base = m_workbench_view_buttons[static_cast<size_t>(ViewTool::Base)];
    wxString tip = base_available ? _L("增加或移除 3 mm 圆形底座") : from_u8(base_reason);
    if (!plate_supports_base) {
        const auto& plates = m_external_workbench_model.at("plates");
        if (m_external_workbench_plate >= plates.size() || plates[m_external_workbench_plate].at("members").size() != 1)
            tip = _L("当前预览盘需只有一个可用的模型实例才能添加圆形底座");
        else if (!plates[m_external_workbench_plate].contains("round_base_supported") ||
            !plates[m_external_workbench_plate]["round_base_supported"].is_boolean())
            tip = _L("此历史版本缺少底座兼容信息。重新导入原模型可检查底座资格。");
        else
            tip = _L("已切割或已有底座的模型无法添加圆形底座");
    }
    if (tip != base->GetToolTipText()) base->SetToolTip(tip);
}

void ModelGenerationPanel::refresh_workbench_plate_selector(bool compact)
{
    auto* choice = m_workbench_plate_selector;
    const bool enabled = can_download_workbench_model();
    if (!enabled && choice->GetDropDown().IsShown()) choice->DismissDropdown();
    if (choice->IsEnabled() != enabled) {
        choice->Enable(enabled);
        choice->Refresh(false);
    }
    // Keep the previous selection visible until the history transaction commits.
    if (m_history_open) return;

    const size_t count = has_external_workbench_model() ? m_external_workbench_model["plates"].size() : 0;
    if (count < 2) {
        choice->Hide();
        return;
    }
    if (choice->GetCount() != count) {
        choice->DismissDropdown();
        choice->Clear();
        for (size_t i = 0; i < count; ++i) choice->Append(wxEmptyString);
    }

    int width = choice->FromDIP(compact ? 72 : 120);
    for (size_t i = 0; i < count; ++i) {
        const int number = m_external_workbench_model["plates"][i].value("index", int(i)) + 1;
        const auto label = wxString::Format(compact ? _L("盘 %d") : _L("预览盘 %d"), number);
        if (choice->GetString(unsigned(i)) != label) choice->SetString(unsigned(i), label);
        width = std::max(width, choice->GetTextExtent(label).x + choice->FromDIP(38));
    }
    choice->set_minimum_width(choice->ToDIP(width));
    choice->SetSelection(int(m_external_workbench_plate));
    choice->Show();
}

void ModelGenerationPanel::layout_workbench_overview()
{
    if (!m_workbench_overview_actions || !m_model_preview) return;
    const bool overview = m_finishing_workbench && !m_workbench_editing &&
        (m_workbench_presented || m_workbench_preparing);
    const bool comparing = m_model_preview->original_comparison_enabled();
    auto* overlay = m_workbench_overview_actions->GetParent();
    m_model_preview->set_workbench_backdrop(overview, m_workbench_history.panel->IsShown() &&
        m_workbench_history.panel->GetParent() == m_workbench_stage);
    auto* canvas = m_model_preview->workbench_viewport_window();
    const wxRect viewport = canvas->GetRect();
    wxRect visible = viewport;
    visible.Intersect(overlay->GetClientRect());
    visible.Intersect(wxRect(overlay->ScreenToClient(m_workbench_shell->ClientToScreen(wxPoint())),
        m_workbench_shell->GetClientSize()));
    const bool show = overview && !visible.IsEmpty() && canvas->IsShownOnScreen();
    for (auto* item : m_workbench_view_tools->GetChildren()) {
        auto* tool = item->GetWindow();
        if (tool && tool->Show(show) && show) tool->Raise();
    }
    const auto show_card = [](wxWindow* card, bool visible) {
        if (card->Show(visible) && visible) card->Raise();
    };
    show_card(m_workbench_model_info, show && !comparing &&
        m_model_preview_ready && !m_preview_loading && !m_workbench_load_error);
    show_card(m_workbench_check_host, show && !comparing);
    show_card(m_workbench_overview_actions, show);
    auto* status = m_workbench_state_status->GetParent();
    const int margin = overlay->FromDIP(16), gap = overlay->FromDIP(8);
    const int available_width = visible.width - 2 * margin;
    const wxString status_message = m_workbench_state_status->GetLabelText();
    const bool show_status = show && available_width > 2 * gap && !status_message.empty();
    if (!show_status) status->Hide();
    if (!show) {
        m_workbench_plate_selector->DismissDropdown();
        return;
    }
    refresh_workbench_plate_selector(visible.width < overlay->FromDIP(460));

    const auto place = [](wxWindow* window, int x, int y, const wxSize& size) {
        const wxRect bounds(wxPoint(x, y), size);
        if (window->GetRect() != bounds) window->SetSize(bounds);
        window->Layout();
    };
    const wxSize tools = m_workbench_view_tools->CalcMin();
    const int left = visible.x + margin;
    const int tools_y = overlay->FromDIP(18);
    m_workbench_view_tools->SetDimension(wxPoint(left - overlay->FromDIP(2), tools_y), tools);
    int y = std::max(overlay->FromDIP(58), viewport.y + overlay->FromDIP(6));
    if (show_status) {
        const int width = m_workbench_state_status->GetTextExtent(status_message).x + 2 * gap;
        const wxSize size(std::min(available_width, width), status->GetSizer()->CalcMin().y);
        place(status, left, y, size);
        if (status->Show()) status->Raise();
        y += size.y + gap;
    }
    if (comparing) {
        int label_y = std::max(visible.y + gap, tools_y + tools.y + gap);
        if (show_status) label_y = std::max(label_y, y);
        m_model_preview->set_comparison_label_top(label_y - viewport.y);
    } else {
        auto repair = m_workbench_check_host->GetSizer()->CalcMin();
        auto info = m_workbench_model_info->GetSizer()->CalcMin();
        const int card_width = std::max({overlay->FromDIP(178), info.x, repair.x});
        if (m_workbench_model_info->IsShown()) {
            info.x = card_width;
            place(m_workbench_model_info, left, y, info);
            y += info.y + gap;
        }
        repair.x = card_width;
        place(m_workbench_check_host, left, y, repair);
    }

    const wxSize actions = m_workbench_overview_actions->GetSizer()->CalcMin();
    wxRect bar(wxPoint(visible.x + std::max(0, (visible.width - actions.x) / 2),
        viewport.y + viewport.height - actions.y - margin), actions);
    const int navigator = overlay->FromDIP(int(view_navigator_size));
    if (bar.GetRight() >= viewport.GetRight() - navigator + 1)
        bar.y = viewport.y + viewport.height - navigator - actions.y - gap;
    place(m_workbench_overview_actions, bar.x, bar.y, actions);
}

bool ModelGenerationPanel::can_download_workbench_model() const
{
    return m_workbench_presented && m_model_preview_ready && !m_workbench_load_error &&
        !m_beauty_entry_pending && !m_printer_filament_trial_active && !settings_printer_switch_blocked() &&
        can_replace_model_asset() && AI::is_model_artifact(m_displayed_model_path) &&
        m_model_preview && m_model_preview->showing_model(m_displayed_model_path);
}

void ModelGenerationPanel::download_workbench_model()
{
    if (!can_download_workbench_model()) return;
    const auto source = m_displayed_model_path;
    const auto revision = m_sequence;
    const auto presentation = m_workbench_presentation_sequence;
    const auto found = std::find_if(m_library_entries.begin(), m_library_entries.end(),
        [&source](const auto& entry) { return entry.model_path == source; });
    wxString name = found != m_library_entries.end() ? found->title : wxString{};
    for (const wxUniChar ch : wxFileName::GetForbiddenChars(wxPATH_DOS))
        name.Replace(wxString(ch), "_");
    name.Trim().Trim(false);
    while (name.EndsWith(".")) name.RemoveLast();
    if (name.empty()) name = from_path(source.stem());
    if (!name.Lower().EndsWith(".glb")) name += ".glb";

    wxFileDialog dialog(wxGetTopLevelParent(m_workbench_shell), _L("下载模型"),
        wxStandardPaths::Get().GetUserDir(wxStandardPaths::Dir_Downloads), name,
        _L("GLB 模型 (*.glb)|*.glb"), wxFD_SAVE);
    const bool keyboard = m_workbench_download->keyboard_focus();
    while (true) {
        const auto action = dialog.ShowModal();
        m_workbench_download->set_keyboard_focus(keyboard);
        if (action != wxID_OK) return;
        if (!can_download_workbench_model() || m_displayed_model_path != source ||
            m_sequence != revision || m_workbench_presentation_sequence != presentation) {
            wxMessageBox(_L("当前模型已变化，请重新点击「下载」。"), _L("下载模型"),
                wxOK | wxICON_INFORMATION, dialog.GetParent());
            return;
        }
        auto destination = into_path(dialog.GetPath());
        if (AI::model_artifact_format(destination) != "glb") destination += ".glb";
        std::string failure;
        {
            wxBusyCursor busy;
            if (AI::archive_local_model(source, destination, failure)) return;
        }
        boost::system::error_code ec;
        if (boost::filesystem::exists(destination, ec)) {
            wxMessageBox(_L("该文件名已存在，请选择其他文件名。"), _L("下载模型"),
                wxOK | wxICON_INFORMATION, dialog.GetParent());
            continue;
        }
        wxMessageBox(_L("模型保存失败。") + (failure.empty() ? wxString{} : "\n" + from_u8(failure)),
            _L("下载模型"), wxOK | wxICON_ERROR, dialog.GetParent());
        return;
    }
}

wxWindow* ModelGenerationPanel::build_post_generation_workbench(wxWindow* parent)
{
    auto* shell = new WorkbenchScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                             wxHSCROLL | wxBORDER_NONE | wxCLIP_CHILDREN);
    m_workbench_shell = shell;
    // Preserve the viewport and rail widths; narrow windows scroll the body.
    shell->SetMinSize(wxSize(1, 1));
    shell->SetScrollRate(FromDIP(12), 0);
    shell->SetName("ai_workbench_surface");
    shell->SetBackgroundColour(parent->GetBackgroundColour());
    shell->SetFont(wxFontInfo(9).FaceName("HONOR Sans Design"));
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    auto command = [this](wxWindow* owner, wxSizer* sizer, const wxString& label, auto action) {
        auto* button = workbench_button(owner, label);
        button->SetCornerRadius(FromDIP(9));
        button->SetBorderWidth(0);
        button->SetBackgroundColor(StateColor(std::pair<wxColour, int>(wxColour(48, 48, 52), StateColor::Hovered),
            std::pair<wxColour, int>(wxColour(22, 22, 25), StateColor::Normal)));
        button->SetTextColor(StateColor(std::pair<wxColour, int>(wxColour(105, 105, 110), StateColor::Disabled),
            std::pair<wxColour, int>(wxColour(235, 235, 235), StateColor::Normal)));
        button->SetMinSize(FromDIP(wxSize(-1, 38)));
        button->Bind(wxEVT_BUTTON, action);
        sizer->Add(button, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
        return button;
    };
    auto* settings = new WorkbenchPaintedPanel(shell, wxColour(32, 32, 35), 12);
    settings->clip_to_canvas();
    prepare_redesign_restore_background(settings, true);
    m_workbench_settings = settings;
    settings->SetMinSize(FromDIP(wxSize(workbench_overview_settings_width, -1)));
    auto* settings_root = new wxBoxSizer(wxVERTICAL);
    auto* scroll = new WorkbenchScrolledWindow(settings, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL);
    m_workbench_settings_scroll = scroll;
    scroll->SetScrollRate(0, FromDIP(12));
    scroll->SetBackgroundColour(wxColour(32, 32, 35));
    prepare_redesign_restore_background(scroll, true);
    auto* sections = m_workbench_settings_sections = new wxBoxSizer(wxVERTICAL);
    for (auto& group : m_workbench_settings_groups) {
        group = new wxBoxSizer(wxVERTICAL);
        sections->Add(group, 0, wxEXPAND);
    }
    auto* controls = m_workbench_settings_groups.front();

    // Keep the repair interaction modal without covering or hiding the GL
    // viewport. This owned, borderless card floats above the live model and
    // the explicit preview input lock blocks click-through editing.
    if (auto* overlay_host = m_model_preview->workbench_overlay_parent()) {
        auto* card_owner = wxGetTopLevelParent(m_workbench_shell);
        m_workbench_check_card = new WorkbenchFloatingCard(card_owner);
        auto* card_root = new wxBoxSizer(wxVERTICAL);
        m_workbench_check_modal = new WorkbenchPaintedPanel(
            m_workbench_check_card, wxColour(45, 45, 49), 8, wxColour(72, 72, 78));
        m_workbench_check_modal->SetName("ai_content_color");
        m_workbench_check_modal->SetMinSize(FromDIP(wxSize(410, 174)));
        auto* modal_root = new wxBoxSizer(wxVERTICAL);
        m_workbench_check_phase = new WorkbenchLabel(m_workbench_check_modal, _L("检查模型"));
        m_workbench_check_phase->SetName("ai_content_color");
        m_workbench_check_phase->SetFont(wxGetApp().bold_font());
        m_workbench_check_phase->SetForegroundColour(wxColour(238, 240, 244));
        auto* modal_header = new wxBoxSizer(wxHORIZONTAL);
        modal_header->Add(new HonorBrandMark(m_workbench_check_modal), 0,
                          wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(10));
        modal_header->Add(m_workbench_check_phase, 1, wxALIGN_CENTER_VERTICAL);
        modal_root->Add(modal_header, 0, wxEXPAND | wxALL, FromDIP(16));
        m_workbench_check_message = new WorkbenchLabel(m_workbench_check_modal);
        m_workbench_check_message->SetName("ai_content_color");
        m_workbench_check_message->SetForegroundColour(wxColour(238, 240, 244));
        m_workbench_check_message->Wrap(FromDIP(376));
        modal_root->Add(m_workbench_check_message, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
        m_workbench_check_progress = new WorkbenchIndeterminateProgress(m_workbench_check_modal);
        modal_root->Add(m_workbench_check_progress, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
        auto* modal_actions = new wxBoxSizer(wxHORIZONTAL);
        m_workbench_check_cancel_button = new WorkbenchButton(m_workbench_check_modal, _L("取消检查"));
        m_workbench_check_cancel_button->use_centered_label();
        m_workbench_check_continue_button = new WorkbenchButton(m_workbench_check_modal, _L("仍要继续"));
        m_workbench_check_return_button = new WorkbenchButton(m_workbench_check_modal, _L("返回 2D 设计图"));
        m_workbench_check_close_button = new WorkbenchButton(m_workbench_check_modal, _L("保留当前模型"));
        m_workbench_check_details_button = new WorkbenchButton(m_workbench_check_modal, _L("查看详情"));
        for (auto* button : {m_workbench_check_cancel_button, m_workbench_check_continue_button,
                             m_workbench_check_return_button, m_workbench_check_close_button,
                             m_workbench_check_details_button}) {
            button->use_parent_surface();
            button->SetMinSize(FromDIP(wxSize(124, 32)));
            button->SetMaxSize(FromDIP(wxSize(156, 32)));
            button->SetCornerRadius(FromDIP(7));
            button->SetBackgroundColor(StateColor(
                std::pair<wxColour, int>(wxColour(255, 214, 72), StateColor::Hovered),
                std::pair<wxColour, int>(wxColour(255, 194, 39), StateColor::Normal),
                std::pair<wxColour, int>(wxColour(82, 82, 88), StateColor::Disabled)));
            button->SetTextColor(StateColor(wxColour(35, 35, 30)));
        }
        auto* review_actions = new wxBoxSizer(wxHORIZONTAL);
        review_actions->Add(m_workbench_check_details_button, 0, wxRIGHT, FromDIP(8));
        review_actions->Add(m_workbench_check_close_button, 0);
        modal_root->Add(review_actions, 0, wxALIGN_RIGHT | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
        modal_actions->AddStretchSpacer(1);
        modal_actions->Add(m_workbench_check_cancel_button, 0, wxRIGHT, FromDIP(8));
        modal_actions->Add(m_workbench_check_continue_button, 0, wxRIGHT, FromDIP(8));
        modal_actions->Add(m_workbench_check_return_button, 0);
        modal_root->Add(modal_actions, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(16));
        m_workbench_check_modal->SetSizer(modal_root);
        card_root->Add(m_workbench_check_modal, 1, wxEXPAND);
        m_workbench_check_card->SetSizer(card_root);
        m_workbench_check_card->Fit();
        apply_workbench_floating_card_shape(m_workbench_check_card, 8, wxColour(45, 45, 49));
        m_workbench_check_card->Hide();
        m_workbench_check_card->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            apply_workbench_floating_card_shape(m_workbench_check_card, 8, wxColour(45, 45, 49));
            raise_workbench_check_card();
            event.Skip();
        });
        m_workbench_check_card->Bind(wxEVT_CHAR_HOOK, [](wxKeyEvent& event) {
            if (event.GetKeyCode() != WXK_ESCAPE) event.Skip();
        });
        m_workbench_check_card->Bind(wxEVT_CLOSE_WINDOW, [](wxCloseEvent& event) { event.Veto(); });
        m_workbench_check_cancel_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { cancel_workbench_check(); });
        m_workbench_check_continue_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            request_check_workbench(false);
        });
        m_workbench_check_details_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { show_workbench_check_details(); });
        m_workbench_check_close_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            hide_workbench_check_card();
            refresh_post_generation_workbench();
            publish_workbench_state();
        });
        m_workbench_check_return_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            hide_workbench_check_card();
            if (m_workbench_return_to_design) m_workbench_return_to_design();
        });
        m_workbench_card_overlay_host = overlay_host;
        overlay_host->Bind(wxEVT_SIZE, &ModelGenerationPanel::on_workbench_card_overlay_size, this);
        if (card_owner) {
            m_workbench_card_owner = card_owner;
            card_owner->Bind(wxEVT_MOVE, &ModelGenerationPanel::on_workbench_card_owner_move, this);
            card_owner->Bind(wxEVT_ACTIVATE, &ModelGenerationPanel::on_workbench_card_owner_activate, this);
        }
    }
    m_workbench_palette_heading = add_workbench_overview_heading(scroll, controls, _L("多色模型"),
        _L("选择当前模型的配色来源与目标色数"), 16);
    controls->Add(m_model_preview->build_workbench_palette(scroll), 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    auto* palette_details = workbench_button(scroll, _L("色卡详情"));
    style_workbench_overview_action(palette_details, "figma-ux/workbench-overview-palette-details", 14);
    palette_details->use_keyboard_focus_cue();
    palette_details->SetTextColor(StateColor(
        std::pair<wxColour, int>(wxColour(105, 105, 110), StateColor::Disabled),
        std::pair<wxColour, int>(workbench_selected_blue, StateColor::Checked),
        std::pair<wxColour, int>(wxColour(235, 235, 235), StateColor::Normal)));
    bind_workbench_popup_activation(*palette_details, [this](const WorkbenchPopupOrigin& origin) {
        const auto state = post_generation_ui_state();
        if (m_workbench_presented && state.can_edit && m_finishing_candidate.empty())
            m_model_preview->show_workbench_palette_details(origin);
    });
    controls->Add(palette_details, 0, wxEXPAND);
    m_workbench_palette_details = palette_details;
    m_model_preview->set_workbench_palette_details_button(m_workbench_palette_details);
    m_workbench_palette_status = new WorkbenchStaticText(scroll, wxID_ANY, wxEmptyString);
    m_workbench_palette_status->SetForegroundColour(wxColour(170, 170, 176));
    m_model_preview->set_color_trial_changed_callback([this](size_t) {
        if (m_printer_filament_trial_active && m_model_preview &&
            m_model_preview->color_trial_state().source != 1) {
            m_printer_filament_trial_active = false;
            m_printer_filament_trial_geometry.clear();
            m_printer_filament_trial_signature.clear();
            m_workbench_operation_notice = "已退出打印机耗材试色，模型恢复为当前色卡外观。";
        }
        if (m_beauty_controls && m_model_preview)
            m_beauty_controls->synchronize_automatic_basis(
                m_model_preview->automatic_color_basis_signature());
        refresh_post_generation_workbench();
    });
    {
        wxWeakRef<ModelGenerationPanel> weak(this);
        m_model_preview->set_honor_suite_application_callbacks([weak](const HonorFilamentSuite& suite) {
            if (!weak || weak->m_shutdown || !weak->m_model_preview ||
                !wxGetApp().preset_bundle || weak->m_beauty_restore_running ||
                weak->m_workbench_honor_semantic_active) return false;
            const auto& bundle = *wxGetApp().preset_bundle;
            const auto compatibility = PrinterFilamentConfig::honor_suite_compatibility(bundle, suite);
            if (!compatibility.compatible) {
                weak->m_workbench_operation_notice = compatibility.reason;
                weak->refresh_post_generation_workbench();
                return false;
            }
            if (weak->has_external_workbench_model()) return weak->external_workbench_color_texture();
            PrinterFilamentConfig::StagedColorPackImport staged;
            const std::set<size_t> no_reserved_slots;
            std::string error;
            if (!PrinterFilamentConfig::stage_honor_physical_suite_import(
                    bundle, suite, staged, error, &no_reserved_slots)) {
                weak->m_workbench_operation_notice = std::move(error);
                weak->refresh_post_generation_workbench();
                return false;
            }
            if (weak->warn_about_referenced_filaments(WorkbenchFilamentRecipes::changed_project_slots(
                    bundle, *staged.configuration, staged.changes))) return false;

            const auto native_partition = weak->m_model_preview->native_portrait_partition();
            if (workbench_honor_suite_requires_native_partition(suite.id,
                    native_partition && native_partition->valid())) {
                weak->m_honor_suite_partition_pending = true;
                if (!weak->ensure_native_workbench_partition(
                        WorkbenchArtifacts::native_workbench_partition_consumer(
                            NativeWorkbenchPartitionConsumer::HonorSuite))) {
                    weak->m_honor_suite_partition_pending = false;
                    weak->m_workbench_operation_notice =
                        "人物六色需要先建立 Orca 原生原子分区；当前编辑或模型身份不允许建立，已保留原配色。";
                    weak->refresh_post_generation_workbench();
                    weak->publish_workbench_state();
                }
                return false;
            }
            return true;
        }, [weak] {
            weak->m_honor_suite_before = std::make_shared<BeautyCandidateSnapshot>(weak->capture_beauty_candidate());
            weak->m_honor_suite_before->project_config = std::make_shared<DynamicPrintConfig>(wxGetApp().preset_bundle->project_config);
            weak->m_honor_suite_before->project_presets = wxGetApp().preset_bundle->filament_presets;
            weak->m_honor_suite_edit_revision = weak->m_model_preview->leaf_edit_revision();
            weak->m_honor_suite_source_signature = PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature;
        }, [weak](bool colored) {
            if (!weak || weak->m_shutdown || !weak->m_model_preview || !weak->m_honor_suite_before) return;
            auto before = std::move(weak->m_honor_suite_before);
            if (before->geometry_id != weak->m_model_preview->geometry_id()) return;
            const bool same_config = wxGetApp().preset_bundle &&
                PrinterFilamentConfig::capture(*wxGetApp().preset_bundle).signature == weak->m_honor_suite_source_signature;
            // Close the recognition overlay before the normal import gate.
            weak->m_workbench_honor_semantic_active = false;
            weak->update_finishing_selection();
            weak->refresh_model_finishing();
            const auto edit_revision = weak->m_honor_suite_edit_revision;
            auto finish = [weak, before, colored, same_config, edit_revision](bool applied) {
                if (!weak || weak->m_shutdown || !weak->m_model_preview) return;
                if (applied) return;
                const std::string notice = !colored
                    ? (weak->m_model_preview->semantic_error().empty()
                        ? std::string("套装配色未完成或已取消，模型与耗材保持原状。")
                        : weak->m_model_preview->semantic_error().ToStdString(wxConvUTF8))
                    : !same_config ? "识别期间打印机或耗材已变化，套装未提交；请重新选择。"
                    : weak->m_workbench_operation_notice;
                auto report = [weak, notice](bool restored) {
                    if (!weak || weak->m_shutdown) return;
                    if (!restored) BOOST_LOG_TRIVIAL(error) << "Honor suite could not restore its previous appearance";
                    weak->m_workbench_operation_notice = notice;
                    weak->m_workbench_printer_filament_error = notice;
                    weak->refresh_controls(); weak->publish_workbench_state();
                };
                if (weak->m_model_preview->leaf_edit_revision() == edit_revision || colored) {
                    before->project_config.reset(); before->project_presets.clear();
                    weak->restore_beauty_candidate_async(*before, std::move(report));
                } else report(true);
            };
            if (colored && same_config) weak->apply_model_palette_to_filaments(std::move(finish), before);
            else finish(false);
        });
        m_model_preview->set_honor_suite_semantic_progress_callback(
            [weak](const ModelPreview3D::HonorSuiteSemanticPresentation& state) {
                if (!weak || weak->m_shutdown) return;
                if (state.active) {
                    if (!weak->m_finishing_workbench || !weak->m_workbench_presented ||
                        !weak->m_model_preview || state.request_context.empty() || state.geometry_id.empty() ||
                        state.geometry_id != weak->m_model_preview->geometry_id()) return;
                    const bool started = !weak->m_workbench_honor_semantic_active ||
                        weak->m_workbench_honor_semantic_context != state.request_context;
                    weak->m_workbench_honor_semantic_active = true;
                    weak->m_workbench_honor_semantic_progress = std::clamp(state.progress, 0, 100);
                    weak->m_workbench_honor_semantic_context = state.request_context;
                    weak->m_workbench_honor_semantic_geometry = state.geometry_id;
                    weak->m_workbench_honor_semantic_message = state.message;
                    weak->update_workbench_check_card();
                    if (started) {
                        weak->update_finishing_selection();
                        weak->refresh_model_finishing();
                        weak->publish_workbench_state();
                    }
                    return;
                }
                if (!weak->m_workbench_honor_semantic_active ||
                    (!state.request_context.empty() &&
                     weak->m_workbench_honor_semantic_context != state.request_context)) return;
                weak->m_workbench_honor_semantic_active = false;
                weak->m_workbench_honor_semantic_progress = 0;
                weak->m_workbench_honor_semantic_context.clear();
                weak->m_workbench_honor_semantic_geometry.clear();
                weak->m_workbench_honor_semantic_message.clear();
                weak->update_finishing_selection();
                weak->refresh_model_finishing();
                weak->refresh_post_generation_workbench();
                weak->publish_workbench_state();
            });
    }
    controls->Add(m_workbench_palette_status, 0, wxEXPAND | wxTOP, FromDIP(6));
    add_workbench_overview_heading(scroll, controls, _L("打印机耗材"),
        _L("在当前模型配色与切片耗材配置之间映射颜色"));
    m_workbench_apply_project_filaments = workbench_button(scroll, _L("将耗材色映射到模型"));
    style_workbench_overview_action(m_workbench_apply_project_filaments, "figma-ux/workbench-overview-palette-map", 14);
    m_workbench_apply_project_filaments->SetName("workbench_apply_project_filaments");
    m_workbench_apply_project_filaments->SetToolTip(_L("按当前实体耗材与叠色槽重建模型配色，并自动保存为新版本。"));
    m_workbench_apply_project_filaments->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        apply_workbench_printer_filaments();
    });
    controls->Add(m_workbench_apply_project_filaments, 0, wxEXPAND | wxBOTTOM, FromDIP(12));

    m_workbench_printer_filament_trial = workbench_button(scroll, _L("将模型配色导入到耗材"));
    style_workbench_overview_action(m_workbench_printer_filament_trial, "figma-ux/workbench-overview-palette-import", 14);
    m_workbench_printer_filament_trial->SetName("workbench_printer_filament_trial");
    m_workbench_printer_filament_trial->SetToolTip(_L("将当前模型配色生成实体耗材与叠色配方，原子提交后进入试色。"));
    m_workbench_printer_filament_trial->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        toggle_printer_filament_trial();
    });
    controls->Add(m_workbench_printer_filament_trial, 0, wxEXPAND);
    m_workbench_apply_project_filaments->EnableTooltipEvenDisabled();
    m_workbench_printer_filament_trial->EnableTooltipEvenDisabled();
    add_workbench_overview_heading(scroll, controls, _L("耗材丝"),
        _L("点击色块修改耗材颜色，点击材质名称选择预设"));
    m_workbench_project_colors = new wxPanel(scroll, wxID_ANY, wxDefaultPosition,
        wxDefaultSize, wxBORDER_NONE | wxCLIP_CHILDREN);
    m_workbench_project_colors->SetBackgroundColour(scroll->GetBackgroundColour());
    m_workbench_project_colors->SetSizer(new wxBoxSizer(wxVERTICAL));
    controls->Add(m_workbench_project_colors, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
    m_workbench_project_summary = new WorkbenchStaticText(scroll, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE);
    m_workbench_project_summary->SetForegroundColour(wxColour(190, 190, 196));
    controls->Add(m_workbench_project_summary, 0, wxEXPAND | wxBOTTOM, FromDIP(6));
    auto filament_action = [&](const wxString& label, auto handler) {
        auto* button = new WorkbenchButton(scroll,label);
        button->SetMinSize(FromDIP(wxSize(1,36))); button->Bind(wxEVT_BUTTON,handler);
        button->Hide(); return button;
    };
    m_workbench_configure_filaments = filament_action(_L("配置耗材"),[this](wxCommandEvent&){
        if(m_project_color_edit && workbench_snapshot().can_edit_project_colors)m_project_color_edit(size_t(-1));
    });
    m_workbench_add_filament = filament_action(_L("增加耗材"),[this](wxCommandEvent&){
        if(!workbench_snapshot().can_edit_project_colors || !wxGetApp().plater())return;
        if (show_orca_filament_selection(wxGetTopLevelParent(m_workbench_shell),*wxGetApp().plater(),size_t(-1),true,
            m_model_preview ? m_model_preview->configuration_color_sources() : std::vector<FilamentColorPack>{}))
            synchronize_workbench_project_palette(true);
    });
    m_workbench_sync_filaments = filament_action(_L("同步设备耗材"),[this](wxCommandEvent&){
        auto* plater=wxGetApp().plater();
        if(!workbench_snapshot().can_edit_project_colors || !plater || !plater->get_machine_sync_status())return;
        plater->sidebar().sync_ams_list();
        synchronize_workbench_project_palette(true);
    });
    auto* save_filament_pack = filament_action(_L("保存为色卡组合"), [this](wxCommandEvent&) {
        const auto snapshot = workbench_snapshot();
        auto* bundle = wxGetApp().preset_bundle;
        if (!bundle || !snapshot.printer_filaments.ready) {
            wxMessageBox(_L("请先完成并提交所有兼容的打印机耗材配置。"), _L("保存色卡组合"), wxOK | wxICON_INFORMATION, wxGetTopLevelParent(m_workbench_shell));
            return;
        }
        wxTextEntryDialog naming(wxGetTopLevelParent(m_workbench_shell), _L("为当前打印机耗材命名，之后可在配置窗口导入。"), _L("保存色卡组合"));
        if (naming.ShowModal() != wxID_OK || naming.GetValue().Strip(wxString::both).empty()) return;
        const std::string name = into_u8(naming.GetValue().Strip(wxString::both));
        if (is_honor_filament_suite_name(name) || name == u8"上次应用前色卡") {
            wxMessageBox(_L("请使用其他名称，预制色卡和恢复色卡由系统保留。"), _L("保存色卡组合"), wxOK | wxICON_INFORMATION, wxGetTopLevelParent(m_workbench_shell));
            return;
        }
        auto pack = capture_current_filament_color_pack(*bundle, name);
        if (!save_filament_color_pack(pack)) {
            wxMessageBox(_L("色卡组合保存失败，请检查本地配置目录或耗材槽位。"), _L("保存色卡组合"), wxOK | wxICON_ERROR, wxGetTopLevelParent(m_workbench_shell));
            return;
        }
        if (m_model_preview) m_model_preview->refresh_saved_color_packs();
        wxMessageBox(_L("色卡组合已保存，可在“配置耗材”的导入来源中选择：") + "\n" + from_u8(name) +
            "\n\n" + _L("保存位置：") + "\n" + from_u8((boost::filesystem::path(data_dir()) / "filament_color_packs.json").string()),
            _L("保存色卡组合"), wxOK | wxICON_INFORMATION, wxGetTopLevelParent(m_workbench_shell));
    });
    save_filament_pack->SetToolTip(_L("保存已确认的实体耗材颜色和材料预设；混色虚拟槽不会保存。"));
    controls = m_workbench_settings_groups.back();
    controls->Add(build_portrait_optimization(scroll), 0, wxEXPAND);
    auto* native_entry = command(scroll, controls, _L("orca原生"), [this](wxCommandEvent&) {
        request_workbench_color_matching();
    });
    native_entry->SetMinSize(FromDIP(wxSize(-1, 42)));
    native_entry->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(48, 48, 52), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(19, 19, 21), StateColor::Normal)));
    native_entry->set_navigation_assets("workbench_native_emoji", "workbench_native_arrow");
    native_entry->Show(!RedesignFeatureFlags::model_workflow_review_enabled());
    auto* scroll_content = new wxBoxSizer(wxVERTICAL);
    scroll_content->Add(sections, 0, wxEXPAND);
    scroll->SetSizer(scroll_content);
    settings_root->Add(scroll, 1, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(16));
    m_workbench_slicing = command(settings, settings_root, _L("去切片"), [this](wxCommandEvent&) {
        request_workbench_color_matching();
    });
    m_workbench_slicing->Disable();
    m_workbench_slicing->SetToolTip(_L("将当前模型导入切片设置；选择方案后显式启动切片。"));
    auto* slicing = static_cast<WorkbenchButton*>(m_workbench_slicing);
    slicing->SetMinSize(FromDIP(wxSize(-1, 44)));
    slicing->SetCornerRadius(FromDIP(22));
    slicing->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(69, 69, 75), StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(234, 147, 8), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(255, 178, 48), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(254, 165, 17), StateColor::Normal)));
    slicing->set_horizontal_gradient(StateColor(
        std::pair<wxColour, int>(wxColour(69, 69, 75), StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(65, 86, 206), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(105, 136, 255), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(78, 113, 255), StateColor::Normal)));
    settings_root->GetItem(slicing)->SetBorder(FromDIP(12));
    settings_root->GetItem(slicing)->SetFlag(wxEXPAND | wxALL);
    settings->SetSizer(settings_root);
    m_workbench_sync_timer.SetOwner(this, wxWindow::NewControlId());
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        if (m_shutdown || !m_workbench_shell || !m_workbench_shell->IsShownOnScreen()) return;
        auto* owner = wxDynamicCast(wxGetTopLevelParent(m_workbench_shell), wxTopLevelWindow);
        if (owner && owner->IsIconized()) return;
        synchronize_workbench_project_palette();
        // Resume a blocked/missing check through the existing identity gate.
        // Do not read and hash the full model on every UI timer tick.
        queue_workbench_check();
    }, m_workbench_sync_timer.GetId());
    m_workbench_sync_timer.Start(500);
    row->Add(settings, 0, wxEXPAND | wxRIGHT, FromDIP(workbench_overview_panel_gap));

    auto* stage = m_workbench_stage = new WorkbenchPaintedPanel(shell, workbench_overview_card_fill, 16);
    stage->SetName("ai_workbench_surface");
    prepare_redesign_restore_background(stage, true);
#ifdef __WXMSW__
    // WS_EX_COMPOSITED repaints the native GL child through the stage and can
    // cover its swap with a black or stale frame. The painted panels buffer their own paint.
    stage->SetDoubleBuffered(false);
#endif
    stage->clip_to_canvas();
    auto* stage_row = new wxBoxSizer(wxHORIZONTAL);
    stage->SetSizer(stage_row);
    row->Add(stage, 1, wxEXPAND);

    auto* workspace = m_workbench_view_host = new wxPanel(stage, wxID_ANY, wxDefaultPosition,
        wxDefaultSize, wxTAB_TRAVERSAL | wxCLIP_CHILDREN | wxCLIP_SIBLINGS);
    workspace->SetBackgroundColour(workbench_overview_card_fill);
    prepare_redesign_restore_background(workspace, true);
    workspace->SetName("ai_workbench_surface");
    auto* workspace_sizer = new wxBoxSizer(wxVERTICAL);
    m_workbench_footer = new WorkbenchPanel(m_finishing_panel);
    m_workbench_footer->SetBackgroundColour(wxColour(32, 32, 35));
    m_finishing_compare_model->GetContainingSizer()->Detach(m_finishing_compare_model);
    m_finishing_compare_model->Reparent(m_workbench_footer);
    m_beauty_controls->attach_actions(m_workbench_footer, m_finishing_compare_model);
    m_workbench_footer->Hide();
    m_finishing_panel->GetSizer()->Add(m_workbench_footer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
        FromDIP(8));
    workspace->SetSizer(workspace_sizer);
    stage_row->Add(workspace, 1, wxEXPAND);
    stage_row->Add(build_workbench_history(stage, m_workbench_history), 0, wxEXPAND);
    shell->SetSizer(row);
    auto* parameter_host = m_model_preview->workbench_overlay_parent();
    const std::array<wxWindow*, 4> preview_surfaces {m_model_preview, parameter_host->GetParent(),
        parameter_host, m_model_preview->workbench_viewport_window()};
    for (auto* surface : preview_surfaces) {
        surface->SetBackgroundColour(workbench_overview_card_fill);
        prepare_redesign_restore_background(surface, true);
    }
    build_workbench_overview(parameter_host);
    build_beauty_overlay(parameter_host);
    m_model_preview->attach_workbench_navigation(workspace, m_model_preview->workbench_viewport_window());
    // A sibling of the GL canvas stays above it when the drawer collapses.
    auto* history_toggle = new WorkbenchButton(parameter_host, wxEmptyString);
    m_workbench_history_toggle = history_toggle;
    history_toggle->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { toggle_workbench_history(); });
    history_toggle->SetName("ai_content_color");
    history_toggle->SetCornerRadius(0);
    history_toggle->SetBackgroundColour(workbench_overview_card_fill);
    history_toggle->SetPaddingSize(FromDIP(wxSize(0, 0)));
    history_toggle->SetMinSize(FromDIP(workbench_history_handle_size()));
    history_toggle->SetMaxSize(FromDIP(workbench_history_handle_size()));
    history_toggle->set_drawer_assets();
    history_toggle->use_transparent_canvas();
    history_toggle->Hide();
    parameter_host->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        queue_workbench_surface_refresh(); event.Skip();
    });
    shell->set_viewport_layout_callback([this] {
        if (!m_shutdown)
            queue_workbench_surface_refresh();
    });
#ifdef __WXMSW__
    Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
        wxWeakRef<ModelGenerationPanel> weak(this);
        wxGetApp().CallAfter([weak] {
            if (weak && !weak->m_shutdown) weak->rescale_post_generation_workbench();
        });
        event.Skip();
    });
#endif
    shell->Hide();
    return shell;
}
} // namespace Slic3r::GUI
