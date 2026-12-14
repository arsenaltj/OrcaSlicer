#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "slic3r/GUI/Redesign/RedesignMessageDialog.hpp"
#include "ModelGenerationPresentation.hpp"
#include "ModelPreview3D.hpp"
#include "BeautyWorkbenchControls.hpp"
#include "BeautyCandidateSnapshot.hpp"
#include "BeautyWorkbenchTransactionController.hpp"
#include "WorkbenchStyle.hpp"
#include "WorkbenchPopupMotion.hpp"
#include "slic3r/GUI/AI/Model/BeautyDocument.hpp"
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
#include <cmath>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dcbuffer.h>
#include <wx/dcmemory.h>
#include <wx/dcscreen.h>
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
#include <wx/toplevel.h>
#include <wx/weakref.h>
#include <wx/wrapsizer.h>
#include <wx/wupdlock.h>

namespace Slic3r::GUI {
using namespace ModelGenerationPresentation;
namespace {
constexpr int beauty_finishing_tools[] = {4, 1, 3, 5, 1};
using BeautyGesture = ModelPreview3D::SelectionGesture;
constexpr std::array beauty_overlay_gestures{BeautyGesture::LassoPaint, BeautyGesture::Paint,
    BeautyGesture::Eyedropper, BeautyGesture::LassoErase, BeautyGesture::BrushErase};
constexpr int beauty_swatch_dip = 16;
const wxColour beauty_canvas_fill(32, 32, 37);

#ifdef __WXMSW__
class BeautyCanvasCover final : public wxWindow {
public:
    explicit BeautyCanvasCover(wxWindow& canvas)
        : wxWindow(&canvas, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE) {}

    bool AcceptsFocus() const override { return false; }
};
#endif

class BeautyWorkbenchBackdrop final : public wxPanel {
public:
    explicit BeautyWorkbenchBackdrop(wxWindow* parent)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxTAB_TRAVERSAL | wxCLIP_CHILDREN | wxCLIP_SIBLINGS), m_capture_timer(this)
    {
        SetName("beauty-workbench-backdrop");
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        auto* layout = new wxBoxSizer(wxVERTICAL);
        m_top_margin = layout->AddSpacer(0);
        SetSizer(layout);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC buffer(this);
            buffer.SetBackground(wxBrush(wxColour(18, 18, 21)));
            buffer.Clear();
            const auto size = GetClientSize();
            if (!m_snapshot.IsOk() || size.x <= 0 || size.y <= 0) return;
            wxGCDC dc(buffer);
            dc.GetGraphicsContext()->SetInterpolationQuality(wxINTERPOLATION_GOOD);
            dc.GetGraphicsContext()->DrawBitmap(m_snapshot, 0, 0, size.x, size.y);
        });
        wxWeakRef<BeautyWorkbenchBackdrop> weak(this);
        parent->Bind(wxEVT_SIZE, [weak](wxSizeEvent& event) {
            event.Skip();
            if (weak && weak->IsShown()) weak->layout_stage();
        });
        Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
            event.Skip();
            CallAfter([this] { if (IsShown()) layout_stage(); });
        });
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
            auto request = std::exchange(m_capture_pending, {});
            auto current = std::exchange(m_capture_current, {});
            if (!request || !current || !current() || IsShown() || m_origin ||
                request->bounds != GetParent()->GetScreenRect()) return;
            request->bitmap = capture_background(request->bounds);
            if (request->bitmap.IsOk()) m_prepared = std::move(request);
        }, m_capture_timer.GetId());
        m_owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
        if (m_owner) m_owner->Bind(wxEVT_CHAR_HOOK, &BeautyWorkbenchBackdrop::on_open_key, this);
        Hide();
    }

    ~BeautyWorkbenchBackdrop() override
    {
        if (m_owner && !m_owner->IsBeingDeleted())
            m_owner->Unbind(wxEVT_CHAR_HOOK, &BeautyWorkbenchBackdrop::on_open_key, this);
    }

    void prepare_background(const Presentation::PresentationStamp& stamp, std::function<bool()> current)
    {
#ifdef __WXMSW__
        const auto bounds = GetParent()->GetScreenRect();
        if (IsShown() || m_origin || bounds.IsEmpty()) return;
        const auto matches = [&](const auto& background) {
            return background && background->bounds == bounds && background->stamp == stamp;
        };
        if (matches(m_prepared) || matches(m_capture_pending)) return;
        m_capture_pending = Background{bounds, stamp, wxNullBitmap};
        m_capture_current = std::move(current);
        m_capture_timer.StartOnce(160);
#else
        (void)stamp;
        (void)current;
#endif
    }

    void use_background(const Presentation::PresentationStamp& stamp)
    {
        const auto bounds = GetParent()->GetScreenRect();
#ifdef __WXMSW__
        m_snapshot = m_prepared && m_prepared->bounds == bounds && m_prepared->stamp == stamp
            ? m_prepared->bitmap : wxNullBitmap;
#else
        (void)stamp;
        m_snapshot = capture_background(bounds);
#endif
    }

    void remember_origin(const WorkbenchPopupOrigin& origin, std::function<void()> escape)
    {
        m_origin = origin;
        m_escape = std::move(escape);
        m_capture_timer.Stop();
        m_capture_pending.reset();
        m_capture_current = {};
    }

    bool animate_open(std::function<void(bool)> complete)
    {
        if (!m_origin || !m_owner) return false;
        trace_workbench_popup("beauty", "colours-checked", m_origin->clicked);
        auto bounds = GetParent()->GetScreenRect();
        const int margin = FromDIP(10);
        const int top = FromDIP(60);
        bounds.x += margin;
        bounds.y += top;
        bounds.width -= 2 * margin;
        bounds.height -= margin + top;
        if (bounds.width <= 0 || bounds.height <= 0) return false;
        return m_opening.start(*m_owner, *m_origin, bounds, beauty_canvas_fill, 12,
            std::chrono::milliseconds(140), "beauty", std::move(complete));
    }

    void cancel_open()
    {
        m_opening.cancel();
        m_origin.reset();
        m_escape = {};
    }

    void cover_canvas(wxWindow& canvas, std::uint64_t model)
    {
#ifdef __WXMSW__
        if (!m_canvas_cover) {
            auto* cover = new BeautyCanvasCover(canvas);
            cover->SetBackgroundColour(beauty_canvas_fill);
            cover->SetBackgroundStyle(wxBG_STYLE_PAINT);
            cover->Bind(wxEVT_ERASE_BACKGROUND, [cover](wxEraseEvent& event) {
                if (auto* dc = event.GetDC()) {
                    dc->SetBackground(wxBrush(cover->GetBackgroundColour()));
                    dc->Clear();
                }
            });
            cover->Bind(wxEVT_PAINT, [cover](wxPaintEvent&) {
                wxPaintDC dc(cover);
                dc.SetBackground(wxBrush(cover->GetBackgroundColour()));
                dc.Clear();
            });
            wxWeakRef<wxWindow> weak_cover(cover);
            canvas.Bind(wxEVT_SIZE, [weak_cover](wxSizeEvent& event) {
                event.Skip();
                if (weak_cover && weak_cover->IsShown())
                    weak_cover->SetSize(weak_cover->GetParent()->GetClientRect());
            });
            m_canvas_cover = cover;
        }
        m_frame_started = WorkbenchPopupClock::now();
        m_cover_model = model;
        frame_stamp.reset();
        m_canvas_cover->SetSize(canvas.GetClientRect());
        m_canvas_cover->Show();
        m_canvas_cover->Raise();
#else
        (void)canvas;
        (void)model;
#endif
    }

    bool canvas_covered() const { return m_canvas_cover && m_canvas_cover->IsShown(); }
    bool canvas_model_is(std::uint64_t model) const { return model == m_cover_model; }

    void uncover_canvas(bool rendered = false)
    {
        if (rendered) trace_workbench_popup("beauty", "valid-gl-first-frame", m_frame_started);
        if (m_canvas_cover) m_canvas_cover->Hide();
        frame_stamp.reset();
    }

    std::optional<Presentation::PresentationStamp> frame_stamp;

private:
    void on_open_key(wxKeyEvent& event)
    {
        if (event.GetKeyCode() == WXK_ESCAPE && m_escape) {
            auto escape = m_escape;
            escape();
            return;
        }
        event.Skip();
    }

    wxBitmap capture_background(const wxRect& bounds)
    {
        auto* root = GetParent();
        if (!m_owner || !m_owner->IsActive() || !root->IsShownOnScreen() || bounds.IsEmpty()) return wxNullBitmap;
        const int reduction = std::max(1, FromDIP(4));
        const wxSize size(std::max(1, bounds.width / reduction), std::max(1, bounds.height / reduction));
        wxBitmap bitmap(size.x, size.y);
        if (!bitmap.IsOk()) return wxNullBitmap;
        wxMemoryDC memory(bitmap);
        wxScreenDC screen;
        const bool captured = memory.StretchBlit(0, 0, size.x, size.y, &screen,
            bounds.x, bounds.y, bounds.width, bounds.height);
        memory.SelectObject(wxNullBitmap);
        if (!captured) return wxNullBitmap;
        auto image = bitmap.ConvertToImage().Blur(3);
        if (!image.IsOk()) return wxNullBitmap;
        const size_t bytes = size_t(image.GetWidth()) * image.GetHeight() * 3;
        auto* pixels = image.GetData();
        for (size_t i = 0; i < bytes; ++i)
            pixels[i] = static_cast<unsigned char>(8 + pixels[i] * 0.48);
        return wxBitmap(image);
    }

public:
    void present(wxWindow* stage)
    {
        m_stage = stage;
        for (wxWindow* sibling : GetParent()->GetChildren()) {
            if (sibling == this || !sibling->IsShown()) continue;
            m_underlay.emplace_back(sibling);
            sibling->Hide();
        }
        layout_stage();
        Show();
        Raise();
        Refresh(false);
    }

    void dismiss()
    {
        uncover_canvas();
        Hide();
        m_stage = nullptr;
        m_snapshot = wxNullBitmap;
        for (const auto& window : m_underlay)
            if (window) window->Show();
        m_underlay.clear();
        GetParent()->Layout();
    }

private:
    void layout_stage()
    {
        const auto bounds = GetParent()->GetClientRect();
        if (GetRect() != bounds) SetSize(bounds);
        m_top_margin->SetMinSize(wxSize(0, FromDIP(60)));
        if (m_stage)
            if (auto* item = GetSizer()->GetItem(m_stage.get())) item->SetBorder(FromDIP(10));
        Layout();
        if (m_stage) m_stage->Layout();
        Refresh(false);
    }

    wxSizerItem* m_top_margin {nullptr};
    wxWeakRef<wxWindow> m_stage;
    wxBitmap m_snapshot;
    std::vector<wxWeakRef<wxWindow>> m_underlay;
    struct Background {
        wxRect bounds;
        Presentation::PresentationStamp stamp;
        wxBitmap bitmap;
    };
    wxTimer m_capture_timer;
    std::optional<Background> m_prepared, m_capture_pending;
    std::function<bool()> m_capture_current;
    wxWeakRef<wxTopLevelWindow> m_owner;
    WorkbenchPopupMotion m_opening;
    std::optional<WorkbenchPopupOrigin> m_origin;
    std::function<void()> m_escape;
    wxWeakRef<wxWindow> m_canvas_cover;
    std::uint64_t m_cover_model {0};
    WorkbenchPopupClock::time_point m_frame_started;
};

class BeautyWorkbenchTitle final : public wxControl {
public:
    explicit BeautyWorkbenchTitle(wxWindow* parent)
        : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE)
    {
        SetName(_L("美颜工作台"));
        SetCanFocus(false);
        SetFont(wxFontInfo(10).FaceName("HONOR Sans Design"));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(beauty_canvas_fill));
            dc.Clear();
            const auto size = GetClientSize();
            const int edge = FromDIP(16);
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(wxColour(68, 68, 72)));
            dc.DrawRectangle(0, (size.y - edge) / 2, FromDIP(1), edge);
            if (m_icon.IsOk()) dc.DrawBitmap(m_icon, FromDIP(15), (size.y - edge) / 2, true);
            dc.SetFont(GetFont());
            dc.SetTextForeground(*wxWHITE);
            dc.DrawText(GetName(), FromDIP(35), (size.y - dc.GetTextExtent(GetName()).y) / 2);
        });
        Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
            event.Skip();
            rescale_icon();
        });
        rescale_icon();
    }

    wxSize DoGetBestSize() const override
    {
        return {FromDIP(35) + GetTextExtent(GetName()).x, FromDIP(32)};
    }

private:
    void rescale_icon()
    {
        m_icon = ScalableBitmap(this, "figma-ux/beauty-workbench-title", 16).bmp();
        InvalidateBestSize();
        Refresh(false);
    }

    wxBitmap m_icon;
};

std::string beauty_slot_label(const PrinterFilamentPreview::NativeColorSlot& swatch)
{
    return (swatch.mixed ? u8"叠色 " : u8"耗材 ") + std::to_string(swatch.slot + 1);
}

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

void apply_workbench_parameter_theme(wxWindow* parameters)
{
    apply_workbench_theme(parameters, true, wxColour(40, 40, 43));
}

}
void ModelGenerationPanel::on_discard(wxCommandEvent&)
{
    if (m_busy || m_finishing_running || !m_finishing_candidate.empty()) return;
    if (m_ready || m_model_preview_ready || m_style_preview_ready) {
        const int answer = show_redesign_confirmation(this,
            _L("要先看看重新设计的建议吗？当前历史模型会保留，图片和描述可继续使用。"),
            _L("重新开始"), {wxYES_NO | wxCANCEL, 105,
                {{wxID_YES, _L("直接重新开始"), true}, {wxID_NO, _L("先看建议")},
                 {wxID_CANCEL, _L("留在当前作品")}}});
        if (answer == wxID_CANCEL) return;
        if (answer == wxID_NO) {
            wxString advice;
            if (m_model_refinement.available && !m_model_refinement.summary.empty())
                advice = _L("已有检查建议：\n") + wxString::FromUTF8(m_model_refinement.summary.c_str());
            else
                advice = _L("尚无这件作品的检查结论。可先按下面的方向对照原图：\n\n"
                    "• 人物不像：使用清晰正面参考，描述中明确五官、发型和姿态。\n"
                    "• 形体不完整：确认图片主体完整、遮挡较少，明确底座和连接部位。\n"
                    "• 颜色杂乱：先在3D美颜里试六色、保留嘴唇和服装等关键色。\n"
                    "• 表面小凹凸：先试局部美颜，通常不需要重新生成。\n\n"
                    "这些是设计建议，未运行新的AI分析。");
            if (show_redesign_confirmation(this, advice, _L("重新设计建议"), {wxOK | wxCANCEL, 105,
                {{wxID_CANCEL, _L("返回调整作品")}, {wxID_OK, _L("继续重新开始"), true}}}) != wxID_OK) return;
        }
    }
    const bool reuse_palette = m_palette_source->GetSelection() == 2 && !current_palette().empty();
    boost::system::error_code reference_error;
    if (!m_reference_image_path.empty() && boost::filesystem::is_regular_file(m_reference_image_path, reference_error)) {
        m_selected_image_path = m_reference_image_path;
        m_selected_image->SetLabel(wxString(m_selected_image_path.filename().wstring()));
    } else if (m_library_model_loaded) {
        m_selected_image_path.clear();
        m_selected_image->SetLabel(_L("未选择图片"));
    }
    if (m_finishing_workbench) set_finishing_workbench(false);
    reset(!m_ready);
    m_palette_recommendation_confirmed = reuse_palette;
    refresh_controls();
    m_prompt->SetFocus();
}

wxWindow* ModelGenerationPanel::build_model_finishing(wxWindow* parent)
{
    auto* panel = new WorkbenchPanel(parent);
    panel->SetMinSize(wxSize(FromDIP(280), FromDIP(200)));
    panel->SetBackgroundColour(wxColour(32, 32, 35));
    m_finishing_panel = panel;
    auto* panel_sizer = new wxBoxSizer(wxVERTICAL);
    auto* scroll = new WorkbenchScrolledWindow(panel, wxID_ANY, wxDefaultPosition,
        wxSize(FromDIP(280), FromDIP(480)), wxVSCROLL | wxBORDER_NONE);
    m_finishing_scroll = scroll;
    scroll->SetScrollRate(0, FromDIP(12));
    scroll->set_rounded_corners(true);
    scroll->SetBackgroundColour(wxColour(32, 32, 35));
    panel_sizer->Add(scroll, 1, wxEXPAND);
    panel->SetSizer(panel_sizer);
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    auto* title_row = new wxBoxSizer(wxHORIZONTAL);
    auto* title = new wxStaticText(scroll, wxID_ANY, _L("3D 美颜工作台"));
    title->SetFont(wxFontInfo(10).FaceName("HONOR Sans Design").Weight(wxFONTWEIGHT_MEDIUM));
    title_row->Add(title, 1, wxALIGN_CENTER_VERTICAL | wxTOP | wxBOTTOM, FromDIP(8));
    auto* close_editor = workbench_button(scroll, _L("返回"));
    close_editor->SetFont(wxFontInfo(8).FaceName("HONOR Sans Design").Weight(wxFONTWEIGHT_MEDIUM));
    close_editor->SetPaddingSize(FromDIP(wxSize(12, 4)));
    close_editor->SetMinSize(FromDIP(wxSize(45, 27)));
    close_editor->SetCornerRadius(FromDIP(9));
    close_editor->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(96, 96, 100), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(77, 77, 79), StateColor::Normal)));
    close_editor->SetTextColor(StateColor(*wxWHITE));
    close_editor->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        request_return_overview();
    });
    title_row->Add(close_editor, 0, wxTOP | wxBOTTOM, FromDIP(8));
    sizer->AddSpacer(FromDIP(17));
    sizer->Add(title_row, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(12));
    auto* hint = new wxStaticText(scroll, wxID_ANY,
        _L("Alt＋左键旋转，右键平移，滚轮缩放。原件保留，修改可撤销。"));
    wrap_workbench_text(hint, FromDIP(260));
    hint->Hide();
    m_finishing_tool = new wxChoice(scroll, wxID_ANY);
    for (const auto& label : {_L("整体美颜"), _L("局部修整"), _L("多色试色"), _L("网格修复"), _L("统一这块颜色"), _L("清理小杂点")})
        m_finishing_tool->Append(label);
    m_finishing_tool->SetSelection(0);
    sizer->Add(m_finishing_tool, 0, wxEXPAND | wxALL, FromDIP(10));
    m_finishing_gray = new wxCheckBox(scroll, wxID_ANY, _L("灰模观察凹凸（仅显示）"));
    sizer->Add(m_finishing_gray, 0, wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    m_finishing_gray->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { m_model_preview->set_gray_view(m_finishing_gray->GetValue()); });
    m_finishing_selection_section = workbench_button(scroll, _L("选择区域"));
    m_finishing_selection_section->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        m_finishing_selection_open = !m_finishing_selection_open;
        refresh_model_finishing();
    });
    sizer->Add(m_finishing_selection_section, 0, wxEXPAND | wxALL, FromDIP(10));
    m_finishing_selection_controls = new wxPanel(scroll);
    auto* selection = new wxBoxSizer(wxVERTICAL);
    auto* selection_title = new wxStaticText(m_finishing_selection_controls, wxID_ANY, _L("选择区域"));
    selection_title->SetFont(wxGetApp().bold_font());
    selection->Add(selection_title, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
    auto* selection_hint = new wxStaticText(m_finishing_selection_controls, wxID_ANY,
        _L("圈选当前可见表面，再涂抹补选或保护细节。橙色参与处理，蓝色受保护；不穿透背面。"));
    wrap_workbench_text(selection_hint, FromDIP(260));
    selection_hint->Hide();
    m_finishing_selection_operation = workbench_choice(m_finishing_selection_controls);
    for (const auto& label : {_L("圈选要修改的范围"), _L("涂抹补选"), _L("涂抹保护"), _L("点选分区 / 相近颜色"), _L("转动模型"), _L("画笔直接涂色")})
        m_finishing_selection_operation->Append(label);
    m_finishing_selection_operation->SetSelection(0);
    selection->Add(m_finishing_selection_operation, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
    selection->Add(new wxStaticText(m_finishing_selection_controls, wxID_ANY, _L("笔刷大小")), 0);
    m_finishing_radius = new WorkbenchSlider(m_finishing_selection_controls, wxID_ANY, 3, 1, 10,
        wxColour(61, 127, 255), "workbench_parameter_thumb");
    selection->Add(m_finishing_radius, 0, wxEXPAND);
    m_finishing_selection_status = new wxStaticText(m_finishing_selection_controls, wxID_ANY, _L("尚未选区 · 点击模型开始"));
    selection->Add(m_finishing_selection_status, 0, wxEXPAND | wxBOTTOM, FromDIP(8));
    auto* selection_actions = new wxBoxSizer(wxHORIZONTAL);
    auto* undo_selection = workbench_button(m_finishing_selection_controls, _L("撤销选区"));
    auto* clear_selection = workbench_button(m_finishing_selection_controls, _L("清空选区"));
    selection_actions->Add(undo_selection, 0, wxRIGHT, FromDIP(6));
    selection_actions->Add(clear_selection);
    selection->Add(selection_actions);
    auto* redo_selection = workbench_button(m_finishing_selection_controls, _L("重做选区"));
    selection->Add(redo_selection, 0, wxTOP, FromDIP(6));
    redo_selection->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { m_model_preview->redo_selection(); });
    undo_selection->Hide();
    redo_selection->Hide();
    auto* refine_selection = workbench_button(m_finishing_selection_controls, _L("贴合选区边界"));
    refine_selection->SetToolTip(_L("圈选后，在要修改处涂抹补选、在要保留处涂抹保护，再沿颜色和表面边界修正。不会扩大到范围之外。"));
    selection->Add(refine_selection, 0, wxEXPAND | wxTOP, FromDIP(6));
    refine_selection->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { m_model_preview->refine_selection_boundary(); });
    auto* focus_selection = workbench_button(m_finishing_selection_controls, _L("放大选区"));
    focus_selection->SetToolTip(_L("将选中的区域放到画面中央；“完整显示模型”可恢复全貌。"));
    selection->Add(focus_selection, 0, wxEXPAND | wxTOP, FromDIP(8));
    auto* overlay_row = m_finishing_overlay_row = new wxPanel(scroll);
    auto* overlay_layout = new wxBoxSizer(wxHORIZONTAL);
    overlay_layout->Add(new wxStaticText(overlay_row, wxID_ANY, _L("显示选区高亮")),
        1, wxALIGN_CENTER_VERTICAL);
    auto* show_selection = m_finishing_overlay = new WorkbenchSwitch(overlay_row, _L("显示选区高亮"));
    overlay_layout->Add(show_selection, 0, wxALIGN_CENTER_VERTICAL);
    overlay_row->SetSizer(overlay_layout);
    show_selection->SetValue(true);
    show_selection->SetToolTip(_L("关闭可看清选区内原本的颜色和细节；选区仍然有效。"));
    focus_selection->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_model_preview->focus_selection()) {
            m_finishing_status->SetLabel(_L("请先点选模型上的区域，再放大查看。"));
            refresh_model_finishing();
        }
    });
    show_selection->Bind(wxEVT_TOGGLEBUTTON, [this, show_selection](wxCommandEvent&) {
        show_selection->SetValue(show_selection->GetValue());
        m_model_preview->set_selection_preview_suppressed(false);
        m_model_preview->set_selection_overlay_visible(show_selection->GetValue());
    });
    m_finishing_selection_controls->SetSizer(selection);
    sizer->Add(m_finishing_selection_controls, 0, wxEXPAND | wxALL, FromDIP(10));
    sizer->Add(overlay_row, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    m_finishing_selection_operation->Bind(wxEVT_COMBOBOX, [this](wxCommandEvent&) { update_finishing_selection(); });
    m_finishing_radius->Bind(wxEVT_SLIDER, [this](wxCommandEvent&) { update_finishing_selection(); });
    undo_selection->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { m_model_preview->undo_selection(); });
    clear_selection->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { m_model_preview->clear_selection(); });
    m_finishing_preset = new wxChoice(scroll, wxID_ANY);
    for (const auto& label : {_L("轻柔 · 保留细节"), _L("均衡 · 表面柔化"), _L("加强 · 平滑凹凸"), _L("仅修复 · 保留造型")})
        m_finishing_preset->Append(label);
    m_finishing_preset->SetSelection(0);
    sizer->Add(m_finishing_preset, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    m_finishing_smooth = new wxCheckBox(scroll, wxID_ANY, _L("表面美化（保护边界和锐边）"));
    m_finishing_smooth->SetValue(true);
    sizer->Add(m_finishing_smooth, 0, wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    m_finishing_strength = new WorkbenchSlider(scroll, wxID_ANY, 15, 0, 100,
        wxColour(61, 127, 255), "workbench_parameter_thumb");
    m_finishing_cleanup_hint = new wxStaticText(scroll, wxID_ANY,
        _L("先圈住杂点及周围主色，保护眼睛、花纹等细节。只合并孤立小色块；连续条带可用“统一这块颜色”。"));
    wrap_workbench_text(m_finishing_cleanup_hint, FromDIP(260));
    sizer->Add(m_finishing_cleanup_hint, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    // Native wxSL_LABELS creates sibling labels that overlap after tool panels
    // are shown/hidden. Keep the value in our sizer with the rest of the form.
    m_finishing_strength_value = new wxStaticText(scroll, wxID_ANY, _L("处理强度：15%"));
    sizer->Add(m_finishing_strength_value, 0, wxLEFT | wxRIGHT, FromDIP(10));
    m_finishing_strength->Bind(wxEVT_SLIDER, [this](wxCommandEvent&) {
        m_finishing_strength_value->SetLabel(wxString::Format(_L("处理强度：%d%%"), m_finishing_strength->GetValue()));
    });
    m_finishing_strength->SetToolTip(_L("强度越高，柔化越明显。保护轮廓与细小结构；可随时调整并重新预览。"));
    sizer->Add(m_finishing_strength, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    m_finishing_repair = new wxCheckBox(scroll, wxID_ANY, _L("网格清理与面朝向修复"));
    m_finishing_repair->SetValue(false);
    sizer->Add(m_finishing_repair, 0, wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    // Keep action targets stable on narrow side rails. Two columns leave
    // enough room for Chinese labels and let the sizer collapse hidden
    // actions without overlapping adjacent controls.
    auto* actions = new wxGridSizer(0, 2, FromDIP(4), FromDIP(4));
    auto button = [&](wxButton*& target, const wxString& label) {
        target = new wxButton(scroll, wxID_ANY, label);
        actions->Add(target, 0, wxEXPAND);
    };
    button(m_finishing_preview, _L("预览处理效果"));
    button(m_finishing_compare, _L("查看处理前"));
    button(m_finishing_accept, _L("接受并保存新版本"));
    button(m_finishing_discard, _L("放弃预览"));
    button(m_finishing_undo, _L("返回上个版本"));
    button(m_finishing_redo, _L("重做已保存修整"));
    button(m_finishing_cancel, _L("取消处理"));
    sizer->Add(actions, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    m_finishing_status = new wxStaticText(scroll, wxID_ANY, wxEmptyString);
    wrap_workbench_text(m_finishing_status, FromDIP(260));
    wrap_workbench_text(m_finishing_selection_status, FromDIP(240));
    sizer->Add(m_finishing_status, 0, wxEXPAND | wxALL, FromDIP(10));
    m_beauty_controls = new BeautyWorkbenchControls(scroll, m_model_preview, m_palette_provider,
        [this] { if (m_finishing_scroll) { m_finishing_scroll->Layout(); m_finishing_scroll->FitInside(); } });
    m_beauty_controls->on_boundary_adjust = [this] {
        if (m_model_preview) m_model_preview->set_selection_preview_suppressed(false);
        if (m_model_preview) m_model_preview->refine_selection_boundary();
        update_finishing_selection();
    };
    m_beauty_controls->on_operation_changed = [this](int operation) {
        if (!m_finishing_tool) return;
        // Keep the legacy implementation as an internal compatibility facade;
        // Beauty users only see the unified operation selector.
        if (operation < 0 || operation >= int(std::size(beauty_finishing_tools))) return;
        m_finishing_tool->SetSelection(beauty_finishing_tools[operation]);
        m_finishing_smooth->SetValue(beauty_finishing_tools[operation] == 1);
        m_finishing_repair->SetValue(beauty_finishing_tools[operation] == 3);
        refresh_local_recolor_controls();
        update_finishing_selection();
        refresh_model_finishing();
    };
    m_beauty_controls->on_surface_strength_changed = [this](int strength) {
        if (!m_finishing_strength || !m_finishing_preset) return;
        const int value = strength == 0 ? 15 : strength == 2 ? 65 : 35;
        m_finishing_strength->SetValue(value);
        m_finishing_preset->SetSelection(std::clamp(strength, 0, 2));
        m_finishing_strength_value->SetLabel(wxString::Format(_L("处理强度：%d%%"), value));
        refresh_model_finishing();
    };
    m_beauty_controls->on_undo = [this] {
        if (m_beauty_restore_running) return;
        if (m_beauty_transactions && m_beauty_transactions->undo_count()) {
            wxWeakRef<ModelGenerationPanel> weak(this);
            m_beauty_transactions->undo_async([weak](bool restored) {
                if (!weak || weak->m_shutdown) return;
                weak->m_finishing_status->SetLabel(restored ? _L("已撤销上一步修改。") :
                    _L("无法撤销：历史模型文件缺失或已变更，当前预览保持不变。"));
                weak->refresh_model_finishing();
            });
            return;
        }
        if (!m_finishing_undo_path.empty()) undo_model_finishing();
        else if (m_model_preview) m_model_preview->undo_selection();
        refresh_model_finishing();
    };
    m_beauty_controls->on_redo = [this] {
        if (m_beauty_restore_running) return;
        if (m_beauty_transactions && m_beauty_transactions->redo_count()) {
            wxWeakRef<ModelGenerationPanel> weak(this);
            m_beauty_transactions->redo_async([weak](bool restored) {
                if (!weak || weak->m_shutdown) return;
                weak->m_finishing_status->SetLabel(restored ? _L("已重做上一步修改。") :
                    _L("无法重做：历史候选文件缺失或已变更，当前预览保持不变。"));
                weak->refresh_model_finishing();
            });
            return;
        }
        if (!m_finishing_redo_path.empty()) redo_model_finishing();
        else if (m_model_preview) m_model_preview->redo_selection();
        refresh_model_finishing();
    };
    m_beauty_controls->on_auto_match = [this](const std::string& region) {
        if (!m_model_preview) return size_t(0);
        const auto before = m_model_preview->selection_state();
        // If the immutable editor is still being prepared, let the preview's
        // deferred path retain its native selection history. Once ready, the
        // controller owns the operation-level history entry.
        const bool deferred = !m_model_preview->beauty_editor();
        // ColorRegionMajorityV2 establishes boundaries from color first and
        // only then attaches semantic roles by majority vote.  Keep the
        // workbench selection on that exact region identity; the legacy
        // semantic-face selector would split the same-color garment again.
        const size_t count = m_model_preview->has_modern_portrait_color_blocks()
            ? m_model_preview->select_portrait_color_region(region, deferred)
            : m_model_preview->select_semantic_region(region, deferred);
        if (count) m_model_preview->set_selection_preview_suppressed(false);
        if (count && m_beauty_transactions) {
            const auto after = m_model_preview->selection_state();
            m_beauty_transactions->record({
                BeautyWorkbenchTransactionController::OperationKind::Selection,
                "semantic region selection",
                [this, before] { if (m_model_preview) m_model_preview->restore_selection_state(before); },
                [this, after] { if (m_model_preview) m_model_preview->restore_selection_state(after); }
            });
        }
        return count;
    };
    m_beauty_controls->on_auto_detail_match = [this](const std::string& detail) {
        if (!m_model_preview) return size_t(0);
        const auto before = m_model_preview->selection_state();
        const bool deferred = !m_model_preview->beauty_editor();
        const size_t count = m_model_preview->has_modern_portrait_color_blocks()
            ? m_model_preview->select_portrait_color_region(detail, deferred)
            : m_model_preview->select_semantic_detail(
                detail, deferred, m_beauty_controls && m_beauty_controls->preview_protected_details());
        if (count) m_model_preview->set_selection_preview_suppressed(false);
        if (count && m_beauty_transactions) {
            const auto after = m_model_preview->selection_state();
            m_beauty_transactions->record({
                BeautyWorkbenchTransactionController::OperationKind::Selection,
                "semantic detail selection",
                [this, before] { if (m_model_preview) m_model_preview->restore_selection_state(before); },
                [this, after] { if (m_model_preview) m_model_preview->restore_selection_state(after); }
            });
        }
        return count;
    };
    m_beauty_controls->on_import_secondary_evidence = [this] {
        if (!m_model_preview) return;
        wxFileDialog dialog(this, _L("导入只读二级证据"), wxEmptyString, wxEmptyString,
            _L("Evidence JSON (*.json)|*.json|所有文件 (*.*)|*.*"), wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        dialog.SetMessage(_L("选择当前模型的二级语义证据 JSON；六视角 render-manifest.json 不能直接导入"));
        if (dialog.ShowModal() != wxID_OK) return;
        std::string error;
        if (!m_model_preview->import_secondary_region_evidence(
                boost::filesystem::path(dialog.GetPath().ToStdWstring()), error)) {
            const wxString message = _L("二级证据未导入：") + wxString::FromUTF8(error);
            m_finishing_status->SetLabel(message);
            wxMessageDialog result(this, message, _L("二级证据导入失败"), wxOK | wxICON_WARNING);
            result.ShowModal();
            refresh_model_finishing();
            return;
        }
        const wxString message = _L("二级证据已只读导入；未修改模型或材料树。\n现在可以选择二级细节，或勾选“预览全部二级证据（忽略授权门控）”。");
        m_finishing_status->SetLabel(message);
        wxMessageDialog result(this, message, _L("二级证据导入成功"), wxOK | wxICON_INFORMATION);
        result.ShowModal();
        refresh_model_finishing();
    };
    m_beauty_controls->on_regenerate_readonly_evidence = [this] {
        if (!m_model_preview) return;
        m_finishing_status->SetLabel(_L("正在生成只读六视角渲染包；模型和材料树保持不变。"));
        refresh_model_finishing();
        boost::filesystem::path output;
        std::string error;
        if (!m_model_preview->regenerate_readonly_evidence(output, error)) {
            const wxString message = _L("证据生成失败：") + wxString::FromUTF8(error);
            m_finishing_status->SetLabel(message);
            wxMessageDialog result(this, message, _L("只读证据生成失败"), wxOK | wxICON_WARNING);
            result.ShowModal();
        } else {
            const wxString message = _L("当前模型的只读六视角渲染包已生成。它还没有二级语义区域，不能直接导入为选区。\n输出目录：") +
                wxString::FromUTF8(output.generic_string());
            m_finishing_status->SetLabel(message);
            wxMessageDialog result(this, message, _L("只读证据已生成"), wxOK | wxICON_INFORMATION);
            result.ShowModal();
        }
        refresh_model_finishing();
    };
    m_beauty_controls->on_reoptimize = {};
    m_beauty_controls->on_save = [this] {
        request_save_and_return();
    };
    m_beauty_controls->on_preview = [this] { preview_model_finishing(); };
    m_beauty_controls->on_accept = [this] { accept_model_finishing(); };
    m_beauty_controls->on_discard = [this] { discard_model_finishing_async(); };
    m_beauty_controls->on_cancel = [this] {
        if (m_beauty_color_gate_state == BeautyColorGateState::Checking) {
            cancel_beauty_color_gate();
            m_beauty_color_gate_state = BeautyColorGateState::Blocked;
            m_beauty_color_gate_message = "已取消配色检查；新增编辑和保存保持暂停。";
            m_workbench_operation_notice = m_beauty_color_gate_message;
            m_finishing_status->SetLabel(wxString::FromUTF8(m_beauty_color_gate_message));
            refresh_model_finishing();
            refresh_post_generation_workbench();
            return;
        }
        if (m_workbench_check_running && m_workbench_check_cancel) {
            m_workbench_check_cancel->store(true);
            return;
        }
        if (m_beauty_controls && m_beauty_controls->partitioning()) {
            m_beauty_controls->cancel_partition();
            if (m_beauty_transactions) m_beauty_transactions->request_cancel();
            m_finishing_status->SetLabel(_L("正在取消自动划区，原有分区和候选保持不变。"));
            refresh_model_finishing();
            return;
        }
        if (m_model_preview && m_model_preview->cancel_selection_calculation()) {
            m_finishing_status->SetLabel(_L("已取消选区边界计算，原有选区和候选保持不变。"));
            refresh_model_finishing();
            return;
        }
        const bool transaction_processing = m_beauty_transactions && m_beauty_transactions->processing();
        const bool semantic_processing = m_model_preview && m_model_preview->semantic_processing();
        const bool portrait_processing = m_portrait_task && m_portrait_task->snapshot().running();
        if (m_finishing_canceled) m_finishing_canceled->store(true);
        if (m_beauty_transactions) m_beauty_transactions->request_cancel();
        if (!m_finishing_running && semantic_processing) {
            m_model_preview->cancel_semantic_request();
            refresh_model_finishing();
            return;
        }
        if (!m_finishing_running && !portrait_processing && transaction_processing) {
            // Every live Beauty operation is handled above. If the controller
            // is still processing here, its owner disappeared during a model
            // or sidebar refresh; do not leave CancelRequested as a permanent
            // interaction lock.
            m_beauty_transactions->finish(false, false, "orphaned operation cancelled");
            m_finishing_status->SetLabel(_L("已取消处理，当前模型和历史保持不变。"));
            refresh_model_finishing();
            refresh_post_generation_workbench();
            return;
        }
        if (!beauty_workbench_has_active_processing(m_finishing_running, semantic_processing,
                                                     portrait_processing, transaction_processing)) {
            m_finishing_status->SetLabel(_L("当前没有正在处理的任务，已恢复编辑。"));
            refresh_model_finishing();
            refresh_post_generation_workbench();
            return;
        }
        m_finishing_status->SetLabel(_L("正在取消，本次处理不会替换当前模型。"));
    };
    m_beauty_controls->on_partition_semantics_finished = [this] {
        // The semantic timer completes outside the parent panel's normal
        // refresh path. Synchronize the live worker state before the sidebar
        // attempts to start its automatic partition transaction.
        refresh_model_finishing();
        refresh_post_generation_workbench();
    };
    m_beauty_controls->on_partition_started = [this] {
        if (!post_generation_ui_state().can_edit) return false;
        if (m_beauty_transactions && !m_beauty_transactions->begin(
                BeautyWorkbenchTransactionController::OperationKind::Selection)) return false;
        m_finishing_status->SetLabel(_L("正在划分模型区域，可旋转、缩放、查看和取消。"));
        refresh_model_finishing();
        return true;
    };
    m_beauty_controls->on_partition_finished = [this](bool success) {
        if (m_beauty_transactions) m_beauty_transactions->finish(success, false,
            success ? std::string {} : "partition canceled or failed");
        m_finishing_status->SetLabel(success ? _L("分区已就绪；点击模型上的区域，再补选、保护、改色或拉伸。")
            : _L("分区未完成，原有分区保持不变。"));
        refresh_model_finishing();
    };
    m_beauty_controls->on_pick_mode = [this] {
        if (!post_generation_ui_state().can_edit) return;
        m_model_preview->set_selection_preview_suppressed(false);
        m_finishing_selection_operation->SetSelection(3);
        update_region_mode();
        m_model_preview->set_selection_enabled(true);
    };
    m_beauty_controls->on_add_mode = [this] {
        if (!post_generation_ui_state().can_edit || !m_finishing_selection_operation) return;
        m_finishing_selection_operation->SetSelection(int(ModelPreview3D::SelectionGesture::Brush));
        update_region_mode();
        m_model_preview->set_selection_enabled(true);
        m_model_preview->set_selection_preview_suppressed(false);
    };
    m_beauty_controls->on_protect_mode = [this] {
        if (!post_generation_ui_state().can_edit || !m_finishing_selection_operation) return;
        m_finishing_selection_operation->SetSelection(int(ModelPreview3D::SelectionGesture::Protect));
        update_region_mode();
        m_model_preview->set_selection_enabled(true);
        m_model_preview->set_selection_preview_suppressed(false);
    };
    m_beauty_controls->on_restore_region_color = [this] { restore_beauty_entry_color(); };
    m_beauty_controls->on_more_repair = [this](int repair) {
        if (!post_generation_ui_state().can_edit || m_finishing_running) return;
        const int task = m_beauty_controls ? m_beauty_controls->operation_index() : 0;
        m_finishing_tool->SetSelection(repair == 0 ? 3 : 5);
        preview_model_finishing();
        if (task >= 0 && task < 2) m_finishing_tool->SetSelection(beauty_finishing_tools[task]);
    };
    m_beauty_controls->on_fill_color = [this] {
        if (m_model_preview) {
            m_finishing_tool->SetSelection(4);
            paint_beauty_color(m_model_preview->selected_face_indices());
        }
    };
    m_beauty_controls->on_paint_mode = [this] {
        if (!post_generation_ui_state().can_edit) return;
        m_finishing_selection_open = true;
        m_finishing_selection_operation->SetSelection(int(ModelPreview3D::SelectionGesture::Paint));
        update_finishing_selection();
        refresh_model_finishing();
        m_finishing_status->SetLabel(_L("拖动画笔直接涂色；Alt＋左键旋转，右键平移，滚轮缩放。每笔可撤销。"));
    };
    m_model_preview->set_paint_commit_callback([this](const std::vector<size_t>& faces, bool erase) {
        paint_beauty_color(faces, erase);
    });
    m_model_preview->set_beauty_history_callback([this](bool redo) {
        if (m_workbench_editing && m_beauty_overlay_bar) {
            move_beauty_overlay_history(redo);
            return;
        }
        if (!m_beauty_controls) return;
        if (redo) m_beauty_controls->on_redo(); else m_beauty_controls->on_undo();
    });
    m_beauty_controls->on_color_blocks_change=[this](bool before) {
        if(before) {
            if (!m_beauty_session->source() && m_finishing_candidate.empty())
                m_beauty_session->start_draft(std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate()));
            return;
        }
        m_beauty_manual_color_dirty=m_beauty_controls && m_beauty_controls->has_changes();
        if(!m_finishing_candidate.empty()) {
            m_finishing_candidate_semantic_faces=m_model_preview->import_face_color_overrides(true);
            m_finishing_candidate_semantic_subfaces=m_model_preview->import_subface_color_overrides(true);
        }
        refresh_model_finishing();
    };
    m_beauty_controls->on_record = [this](const std::string& label,
        std::function<void()> undo, std::function<void()> redo) {
        if (m_beauty_transactions) m_beauty_transactions->record({
            BeautyWorkbenchTransactionController::OperationKind::Selection,
            label, std::move(undo), std::move(redo)
        });
        if (m_beauty_controls) {
            const auto state = post_generation_ui_state();
            m_beauty_controls->set_history_permissions(state.can_undo, state.can_redo);
        }
    };
    m_beauty_controls->on_available_colors = [this] { return local_recolor_palette(); };
    m_beauty_controls->on_color_slot_changed = [this](size_t slot) { m_region_color_index = int(slot); };
    sizer->Insert(1, m_beauty_controls, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(10));
    scroll->SetSizer(sizer);
    m_finishing_preview->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { preview_model_finishing(); });
    m_finishing_accept->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { accept_model_finishing(); });
    m_finishing_discard->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { discard_model_finishing_async(); });
    m_finishing_undo->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { undo_model_finishing(); });
    m_finishing_redo->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { redo_model_finishing(); });
    m_finishing_strength->Bind(wxEVT_SCROLL_THUMBRELEASE, [this](wxScrollEvent&) {
        if (!m_busy && m_finishing_workbench && (m_finishing_tool->GetSelection() < 2 || m_finishing_tool->GetSelection() == 5)) preview_model_finishing();
    });
    // These controls belong to the separate post-generation workbench and
    // are created after this legacy finishing panel. Bindings are installed
    // when the controls are created; keep this panel safe during construction.
    m_finishing_tool->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        const int tool = m_finishing_tool->GetSelection();
        m_finishing_smooth->SetValue(tool != 3 && tool != 5);
        m_finishing_repair->SetValue(tool == 3);
        if (tool == 5) {
            m_finishing_strength->SetValue(35);
        }
        // Color tools must show the surface colors, even when the previous
        // geometry tool was inspected as a gray model.
        if (tool == 2 || tool == 4 || tool == 5) {
            m_finishing_gray->SetValue(false);
            m_model_preview->set_gray_view(false);
        }
        m_finishing_status->SetLabel(tool == 2 ? _L("在模型下方试色，可切回原色。选定方案会带入导入配色，最终按实际耗材确认。")
            : tool == 5 ? _L("适用于衣物、头发、皮肤、底座等区域。先保护需要保留的细节，再预览清理结果。")
            : tool == 4 ? _L("点选模型，再用右侧工具换色。改色保存为新版本，原件保留。")
            : tool == 1 ? _L("先点选局部区域，再调整强度。边缘渐变柔化，未选区域保持原样。")
            : tool == 3 ? _L("清理重复／退化面并校正面朝向；不自动补洞或删除部件。")
            : _L("保守柔化整体小凹凸；按当前强度预览后可对比。"));
        refresh_local_recolor_controls(); update_finishing_selection(); refresh_model_finishing();
    });
    m_finishing_cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_beauty_restore_running) m_beauty_restore_scope.cancel();
        if (m_beauty_color_gate_state == BeautyColorGateState::Checking) {
            cancel_beauty_color_gate();
            m_beauty_color_gate_state = BeautyColorGateState::Blocked;
            m_beauty_color_gate_message = "已取消配色检查；新增编辑和保存保持暂停。";
            m_workbench_operation_notice = m_beauty_color_gate_message;
            m_finishing_status->SetLabel(wxString::FromUTF8(m_beauty_color_gate_message));
            refresh_model_finishing();
            refresh_post_generation_workbench();
            return;
        }
        if (m_finishing_canceled) m_finishing_canceled->store(true);
        if (m_beauty_transactions && m_beauty_transactions->processing() && !m_finishing_running && m_model_preview)
            m_model_preview->cancel_semantic_request();
        if (m_beauty_transactions) m_beauty_transactions->request_cancel();
        m_finishing_status->SetLabel(_L("正在取消，本次处理不会替换当前模型。"));
        m_finishing_cancel->Disable();
    });
    auto compare = [this](wxCommandEvent&) {
        if (m_busy || m_beauty_restore_running || (m_beauty_transactions && m_beauty_transactions->processing())) return;
        wxWeakRef<ModelGenerationPanel> weak(this);
        if (!m_finishing_candidate.empty()) {
            const bool before = !m_finishing_before;
            show_finishing_version_async(before ? m_finishing_source : m_finishing_candidate, [weak, before](bool restored) {
                if (!weak || weak->m_shutdown || !restored) return;
                weak->m_finishing_before = before;
                if (!before && weak->m_beauty_manual_color_dirty && weak->m_beauty_controls)
                    weak->m_beauty_controls->set_dirty(true);
                weak->m_finishing_compare->SetLabel(before ? _L("查看处理后") : _L("查看处理前"));
                weak->m_finishing_compare_model->SetLabel(weak->m_finishing_compare->GetLabel());
                weak->m_model_preview_message->SetLabel(before
                    ? _L("处理前 · 当前已保存版本") : _L("处理后 · 尚未接受"));
                weak->refresh_model_finishing();
            });
            return;
        }
        if (m_finishing_workbench && m_workbench_editing && m_beauty_session->source() && beauty_session_has_changes()) {
            const bool before = !m_finishing_before;
            auto draft = before ? std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate()) : m_beauty_compare_draft;
            if (!draft) return;
            auto target = before ? beauty_comparison_baseline(*m_beauty_session->source(), *draft) : *draft;
            restore_beauty_candidate_async(std::move(target), [weak, before, draft](bool restored) {
                if (!weak || weak->m_shutdown || !restored) return;
                weak->m_beauty_compare_draft = before ? draft : nullptr;
                weak->m_finishing_before = before;
                weak->m_finishing_compare->SetLabel(before ? _L("查看修改后") : _L("修改前后对比"));
                weak->m_finishing_compare_model->SetLabel(weak->m_finishing_compare->GetLabel());
                weak->m_model_preview_message->SetLabel(before
                    ? _L("修改前 · 进入美颜时") : _L("修改后 · 尚未保存"));
                weak->refresh_model_finishing();
            });
        }
    };
    m_finishing_compare->Bind(wxEVT_BUTTON, compare);
    m_finishing_compare_model->Bind(wxEVT_BUTTON, [this, compare](wxCommandEvent& event) {
        if (m_finishing_workbench) compare(event);
    });
    m_finishing_compare_model->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
        if (m_finishing_workbench) { event.Skip(); return; }
        if (m_busy || m_beauty_restore_running || m_finishing_candidate.empty() || m_finishing_before) return;
        m_finishing_compare_held = true;
        m_finishing_compare_model->CaptureMouse();
        wxWeakRef<ModelGenerationPanel> weak(this);
        show_finishing_version_async(m_finishing_source, [weak](bool restored) {
            if (!weak || weak->m_shutdown || !weak->m_finishing_compare_held) return;
            if (restored) {
                weak->m_model_preview_message->SetLabel(_L("处理前 · 松开恢复处理后"));
                weak->refresh_model_finishing();
            } else {
                weak->m_finishing_compare_held = false;
                if (weak->m_finishing_compare_model->HasCapture()) weak->m_finishing_compare_model->ReleaseMouse();
            }
        }, [weak] { return weak && !weak->m_shutdown && weak->m_finishing_compare_held; });
    });
    auto release_compare = [this] {
        if (!m_finishing_compare_held) return;
        m_finishing_compare_held = false;
        if (m_finishing_compare_model->HasCapture()) m_finishing_compare_model->ReleaseMouse();
        if (m_beauty_restore_running) {
            // A release can precede parsing. The source must never install
            // after capture has ended; keep the busy gate until it drains.
            m_beauty_restore_scope.cancel();
        } else if (!m_shutdown && !m_finishing_candidate.empty() &&
                   !m_model_preview->showing_model(m_finishing_candidate)) {
            wxWeakRef<ModelGenerationPanel> weak(this);
            show_finishing_version_async(m_finishing_candidate, [weak](bool) {
                if (weak && !weak->m_shutdown) weak->refresh_model_finishing();
            });
        }
        m_model_preview_message->SetLabel(_L("处理后 · 尚未保存"));
        refresh_model_finishing();
    };
    m_finishing_compare_model->Bind(wxEVT_LEFT_UP, [this, release_compare](wxMouseEvent& event) {
        if (m_finishing_workbench) event.Skip();
        else release_compare();
    });
    m_finishing_compare_model->Bind(wxEVT_MOUSE_CAPTURE_LOST, [release_compare](wxMouseCaptureLostEvent&) { release_compare(); });
    m_finishing_smooth->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { refresh_model_finishing(); });
    m_finishing_preset->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        const int preset = m_finishing_preset->GetSelection();
        m_finishing_smooth->SetValue(preset != 3);
        m_finishing_repair->SetValue(preset == 3 && m_finishing_tool->GetSelection() != 1);
        m_finishing_strength->SetValue(preset == 0 ? 15 : preset == 2 ? 65 : 35);
        refresh_model_finishing();
    });
    scroll->Bind(wxEVT_SIZE, [this, hint](wxSizeEvent& event) {
        const int width = std::max(FromDIP(80), m_finishing_scroll->GetClientSize().x - FromDIP(34));
        wrap_workbench_text(hint, width); wrap_workbench_text(m_finishing_status, width); event.Skip();
    });
    for (wxWindow* child : scroll->GetChildren())
        child->SetMaxSize(wxSize(FromDIP(280), -1));
    for (wxWindow* child : m_finishing_selection_controls->GetChildren())
        child->SetMaxSize(wxSize(FromDIP(260), -1));
    close_editor->SetMaxSize(FromDIP(wxSize(45, 27)));
    panel->Hide();
    // The old selector remains as an internal compatibility facade. Beauty
    // users choose operations from BeautyWorkbenchControls below.
    m_finishing_tool->Hide();
    return panel;
}

void ModelGenerationPanel::prepare_beauty_backdrop()
{
#ifdef __WXMSW__
    if (!m_beauty_overlay_root || !m_beauty_overlay_bar || !m_model_preview || !m_workbench_presented || m_workbench_editing ||
        !m_model_preview_ready || m_preview_loading || m_beauty_entry_pending) return;
    if (!m_beauty_backdrop) m_beauty_backdrop = new BeautyWorkbenchBackdrop(m_beauty_overlay_root.get());
    const auto stamp = m_model_preview->presentation_stamp(m_workbench_presentation_sequence, m_workbench_surface_revision);
    wxWeakRef<ModelGenerationPanel> weak(this);
    const auto model = m_sequence;
    static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get())->prepare_background(stamp, [weak, stamp, model] {
        return weak && !weak->m_shutdown && weak->m_workbench_presented && !weak->m_workbench_editing &&
            !weak->m_beauty_entry_pending && !weak->m_preview_loading && weak->m_sequence == model && weak->m_model_preview &&
            stamp == weak->m_model_preview->presentation_stamp(
                weak->m_workbench_presentation_sequence, weak->m_workbench_surface_revision);
    });
#endif
}

void ModelGenerationPanel::remember_beauty_popup(const WorkbenchPopupOrigin& origin)
{
    if (!m_beauty_overlay_root || !m_beauty_entry_button) return;
    if (!m_beauty_backdrop) m_beauty_backdrop = new BeautyWorkbenchBackdrop(m_beauty_overlay_root.get());
    auto* backdrop = static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get());
    wxWeakRef<ModelGenerationPanel> weak(this);
    backdrop->remember_origin(origin, [weak] {
        if (!weak || !weak->m_beauty_entry_pending) return;
        weak->cancel_beauty_color_gate();
        weak->refresh_model_finishing();
        weak->refresh_post_generation_workbench();
        if (weak->m_beauty_entry_button->IsShownOnScreen() && weak->m_beauty_entry_button->IsEnabled())
            weak->m_beauty_entry_button->SetFocus();
    });
    m_beauty_entry_button->Enable(false);
    m_beauty_entry_button->Refresh(false);
    m_beauty_entry_button->Update();
    trace_workbench_popup("beauty", "button-feedback", origin.clicked);
}

void ModelGenerationPanel::present_beauty_popup()
{
    wxWeakRef<ModelGenerationPanel> weak(this);
    const auto request = m_beauty_color_gate_request;
    const auto model = m_sequence;
    auto reveal = [weak, request, model](bool presented) {
        if (!weak || weak->m_shutdown || !weak->m_beauty_entry_pending ||
            weak->m_beauty_color_gate_request != request || weak->m_sequence != model) return;
        weak->cancel_beauty_popup();
        if (!presented || !weak->m_workbench_presented) {
            weak->cancel_beauty_color_gate();
            weak->refresh_model_finishing();
            weak->refresh_post_generation_workbench();
        } else if (!weak->beauty_color_match_current()) {
            weak->request_beauty_color_gate(true);
        } else {
            weak->complete_beauty_popup();
        }
    };
    auto* backdrop = static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get());
    if (!backdrop || !backdrop->animate_open(reveal)) {
        cancel_beauty_popup();
        complete_beauty_popup();
    }
}

void ModelGenerationPanel::complete_beauty_popup()
{
    const auto started = WorkbenchPopupClock::now();
    m_beauty_entry_pending = false;
    if (m_beauty_overlay_bar && !mount_beauty_overlay_host()) {
        m_status->SetLabel(_L("无法打开美颜工作台，请重试。"));
        refresh_model_finishing();
        refresh_post_generation_workbench();
        return;
    }
    // Region restore, discard and history share the baseline before the
    // canvas or the tools accept the first edit.
    m_beauty_compare_draft.reset();
    m_beauty_session->start_draft(std::make_shared<BeautyCandidateSnapshot>(capture_beauty_candidate()));
    m_workbench_editing = true;
    m_finishing_selection_open = false;
    update_finishing_selection();
    refresh_model_finishing();
    refresh_post_generation_workbench();
    trace_workbench_popup("beauty", "tools-shown", started);
}

void ModelGenerationPanel::cancel_beauty_popup()
{
    if (m_beauty_backdrop)
        static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get())->cancel_open();
}

void ModelGenerationPanel::watch_beauty_canvas_frame()
{
    auto* backdrop = static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get());
    if (!backdrop || !backdrop->canvas_covered() || !m_workbench_editing || !m_model_preview) return;
    if (!backdrop->canvas_model_is(m_sequence)) {
        backdrop->uncover_canvas();
        m_model_preview->observe_presentation_frame({});
        return;
    }
    const auto current = m_model_preview->presentation_stamp(m_workbench_presentation_sequence, m_workbench_surface_revision);
    if (backdrop->frame_stamp && *backdrop->frame_stamp == current) return;
    const auto stamp = std::make_shared<Presentation::PresentationStamp>();
    wxWeakRef<ModelGenerationPanel> weak(this);
    wxWeakRef<BeautyWorkbenchBackdrop> covered(backdrop);
    m_model_preview->observe_presentation_frame([weak, covered, stamp](bool rendered) {
        if (!weak || weak->m_shutdown || !weak->m_model_preview || !covered ||
            !covered->canvas_covered() || !weak->m_workbench_editing ||
            !weak->m_workbench_presented || !covered->canvas_model_is(weak->m_sequence)) return;
        if (!(*stamp == weak->m_model_preview->presentation_stamp(
                weak->m_workbench_presentation_sequence, weak->m_workbench_surface_revision))) {
            weak->request_workbench_viewport_refresh();
            return;
        }
        weak->m_model_preview->observe_presentation_frame({});
        covered->uncover_canvas(rendered);
        if (!rendered) {
            const bool returned = !weak->m_finishing_before && !weak->beauty_session_has_changes() &&
                weak->request_return_overview();
            if (!weak || weak->m_shutdown || !weak->m_workbench_presented) return;
            RedesignConfirmationOptions options;
            options.actions = {{wxID_OK, _L("关闭"), true}};
            show_redesign_confirmation(weak.get(),
                returned ? _L("美颜预览未能绘制。请在模型总览重新打开美颜工作台。")
                         : _L("美颜预览未能绘制。可使用返回按钮处理当前修改。"),
                _L("美颜预览失败"), options);
            return;
        }
        auto* owner = wxDynamicCast(wxGetTopLevelParent(weak.get()), wxTopLevelWindow);
        if (owner && owner->IsActive()) weak->m_model_preview->focus_beauty_canvas();
    });
    *stamp = m_model_preview->presentation_stamp(m_workbench_presentation_sequence, m_workbench_surface_revision);
    backdrop->frame_stamp = *stamp;
}

bool ModelGenerationPanel::mount_beauty_overlay_host()
{
    if (m_beauty_overlay_mount.active()) return true;
    if (!m_beauty_overlay_root || !m_workbench_stage) return false;
    if (!m_beauty_backdrop) m_beauty_backdrop = new BeautyWorkbenchBackdrop(m_beauty_overlay_root.get());
    auto* backdrop = static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get());
    backdrop->use_background(m_model_preview->presentation_stamp(
        m_workbench_presentation_sequence, m_workbench_surface_revision));
    if (auto* canvas = m_model_preview->workbench_viewport_window()) backdrop->cover_canvas(*canvas, m_sequence);
    if (!m_beauty_overlay_mount.mount(m_workbench_stage, backdrop, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
            backdrop->FromDIP(10))) {
        backdrop->dismiss();
        return false;
    }
    backdrop->present(m_workbench_stage);
    return true;
}

void ModelGenerationPanel::restore_beauty_overlay_host()
{
    cancel_beauty_popup();
    if (!m_beauty_overlay_mount.active() || !m_beauty_backdrop) return;
    auto* backdrop = static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get());
    if (backdrop->canvas_covered() && m_model_preview)
        m_model_preview->observe_presentation_frame({});
    if (m_beauty_overlay_mount.restore()) {
        backdrop->dismiss();
        m_workbench_shell->Layout();
    }
}

void ModelGenerationPanel::build_beauty_overlay(wxWindow* viewport)
{
    const wxColour surface(24, 24, 27);
    const auto button = [this](wxWindow* parent, const wxString& label, int width, const char* icon = nullptr) {
        auto* control = workbench_button(parent, label);
        control->use_keyboard_focus_cue();
        control->SetCornerRadius(FromDIP(8));
        control->SetMinSize(FromDIP(wxSize(width, 32)));
        control->SetPaddingSize(FromDIP(wxSize(6, 0)));
        if (icon) control->set_scaled_icon(icon, 18);
        if (parent == m_beauty_overlay_history) control->SetPaddingSize(wxSize(0, 0));
        return control;
    };

    m_beauty_overlay_back = button(viewport, _L("返回"), 74);
    m_beauty_overlay_back->SetCornerRadius(FromDIP(16));
    m_beauty_overlay_back->SetFont(wxFontInfo(10.5).FaceName("HONOR Sans Design"));
    m_beauty_overlay_back->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(38, 38, 44), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(59, 59, 67), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(45, 45, 52), StateColor::Normal),
        std::pair<wxColour, int>(wxColour(35, 35, 39), StateColor::Disabled)));
    const auto update_back_icon = [back = m_beauty_overlay_back] {
        back->SetIcon(workbench_rotate_icon(back, ScalableBitmap(back, "figma-ux/beauty-back-chevron", 16).bmp()));
        back->SetIconSpacing(back->FromDIP(2));
    };
    update_back_icon();
    m_beauty_overlay_back->Bind(wxEVT_DPI_CHANGED, [update_back_icon](wxDPIChangedEvent& event) {
        event.Skip();
        update_back_icon();
    });
    m_beauty_overlay_back->clip_to_canvas();
    m_beauty_overlay_back->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_return_overview(); });
    m_beauty_overlay_title = new BeautyWorkbenchTitle(viewport);
    m_beauty_overlay_apply = button(viewport, _L("应用"), 76);
    m_beauty_overlay_apply->clip_to_canvas();
    m_beauty_overlay_apply->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(66, 132, 255), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(57, 123, 255), StateColor::Normal),
        std::pair<wxColour, int>(wxColour(68, 68, 76), StateColor::Disabled)));
    m_beauty_overlay_apply->SetTextColor(StateColor(*wxWHITE));
    m_beauty_overlay_apply->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_save_and_return(); });

    const wxColour history_surface(26, 26, 29);
    m_beauty_overlay_history = new WorkbenchPaintedPanel(viewport, history_surface, 19, wxColour(72, 72, 76));
    m_beauty_overlay_history->clip_to_canvas();
    auto* history = new wxBoxSizer(wxHORIZONTAL);
    history->AddStretchSpacer();
    m_beauty_overlay_undo = button(m_beauty_overlay_history, wxEmptyString, 32);
    m_beauty_overlay_redo = button(m_beauty_overlay_history, wxEmptyString, 32);
    m_beauty_overlay_reset_view = button(m_beauty_overlay_history, wxEmptyString, 32);
    m_beauty_overlay_undo->set_tinted_icon("figma-ux/beauty-undo", 14);
    m_beauty_overlay_redo->set_tinted_icon("figma-ux/beauty-redo", 14, true);
    m_beauty_overlay_reset_view->set_tinted_icon("figma-ux/beauty-reset_view", 20);
    m_beauty_overlay_undo->SetName(_L("撤销"));
    m_beauty_overlay_redo->SetName(_L("重做"));
    m_beauty_overlay_reset_view->SetName(_L("重置视角"));
    m_beauty_overlay_undo->SetToolTip(_L("撤销（Ctrl+Z）"));
    m_beauty_overlay_redo->SetToolTip(_L("重做（Ctrl+Y）"));
    m_beauty_overlay_reset_view->SetToolTip(_L("重置视角"));
    m_beauty_overlay_undo->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { move_beauty_overlay_history(false); });
    m_beauty_overlay_redo->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { move_beauty_overlay_history(true); });
    m_beauty_overlay_reset_view->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_beauty_reset_view) m_beauty_reset_view();
        m_model_preview->focus_beauty_canvas();
    });
    for (auto* control : {m_beauty_overlay_undo, m_beauty_overlay_redo, m_beauty_overlay_reset_view}) {
        control->SetMinSize(FromDIP(wxSize(32, 28)));
        control->SetBackgroundColor(StateColor(
            std::pair<wxColour, int>(wxColour(47, 47, 53), StateColor::Pressed),
            std::pair<wxColour, int>(wxColour(39, 39, 44), StateColor::Hovered),
            std::pair<wxColour, int>(history_surface, StateColor::Normal)));
        history->Add(control, 0, wxALIGN_CENTER_VERTICAL);
    }
    history->AddStretchSpacer();
    m_beauty_overlay_history->SetSizer(history);

    m_beauty_overlay_bar = new WorkbenchPaintedPanel(viewport, surface, 20);
    m_beauty_overlay_bar->clip_to_canvas();
    auto* tools = new wxWrapSizer(wxHORIZONTAL, wxWRAPSIZER_DEFAULT_FLAGS);
    const std::array labels{_L("套索"), _L("画笔"), _L("吸色"), _L("套索擦除"), _L("橡皮擦")};
    constexpr std::array icons{"figma-ux/beauty-lasso", "figma-ux/beauty-brush", "figma-ux/beauty-eyedropper",
        "figma-ux/beauty-lasso_erase", "figma-ux/beauty-eraser"};
    constexpr std::array widths{74, 74, 74, 100, 88};
    for (size_t i = 0; i < labels.size(); ++i) {
        auto* tool = m_beauty_overlay_tools[i] = button(m_beauty_overlay_bar, labels[i], widths[i], icons[i]);
        tool->SetName(labels[i]);
        tool->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { select_beauty_overlay_tool(i); });
        tools->Add(tool, 0, wxALL, FromDIP(3));
    }

    auto* size = new WorkbenchPaintedPanel(m_beauty_overlay_bar, surface);
    size->SetName("ai_workbench_surface");
    auto* size_row = new wxBoxSizer(wxHORIZONTAL);
    auto* size_label = new WorkbenchLabel(size, _L("大小"), wxALIGN_CENTER_VERTICAL);
    size_label->DisableFocusFromKeyboard();
    size_label->SetForegroundColour(wxColour(220, 220, 225));
    auto* slider = new WorkbenchSlider(size, wxID_ANY, 11, 3, 100, wxColour(26, 102, 255));
    slider->use_beauty_size_style();
    slider->SetName(_L("画笔和橡皮擦大小"));
    m_beauty_overlay_size = slider;
    m_beauty_overlay_size_value = new WorkbenchLabel(size, "11", wxALIGN_RIGHT | wxALIGN_CENTER_VERTICAL);
    m_beauty_overlay_size_value->DisableFocusFromKeyboard();
    m_beauty_overlay_size_value->SetMinSize(FromDIP(wxSize(28, -1)));
    m_beauty_overlay_size_value->SetForegroundColour(wxColour(220, 220, 225));
    slider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& event) {
        m_beauty_overlay_size_value->SetLabel(wxString::Format("%d", event.GetInt()));
        if (m_workbench_editing && !m_model_preview->beauty_edit_input_pending())
            m_model_preview->set_selection_gesture(beauty_overlay_gestures[m_beauty_overlay_tool],
                m_model_preview->FromDIP(event.GetInt()));
    });
    size_row->Add(size_label, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(7));
    size_row->Add(slider, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(4));
    size_row->Add(m_beauty_overlay_size_value, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(4));
    size->SetSizer(size_row);
    tools->Add(size, 0, wxALL, FromDIP(3));
    m_beauty_overlay_color = button(m_beauty_overlay_bar, _L("颜色"), 74);
    m_beauty_overlay_color->SetName(_L("耗材颜色"));
    m_beauty_overlay_color->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { open_beauty_overlay_palette(); });
    tools->Add(m_beauty_overlay_color, 0, wxALL, FromDIP(3));
    m_beauty_overlay_bar->SetSizer(tools);

    for (wxWindow* window : std::array<wxWindow*, 5>{m_beauty_overlay_bar, m_beauty_overlay_history,
             m_beauty_overlay_back, m_beauty_overlay_apply, m_beauty_overlay_title})
        window->Hide();
    viewport->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) { layout_beauty_overlay(); event.Skip(); });

    m_model_preview->set_eyedropper_callback([this](size_t slot) {
        if (!m_workbench_editing || !post_generation_ui_state().can_edit) return;
        const auto palette = m_model_preview->beauty_surface_palette();
        if (std::none_of(palette.begin(), palette.end(), [slot](const auto& swatch) { return swatch.slot == slot; }))
            return;
        m_beauty_overlay_slot = slot;
        select_beauty_overlay_tool(m_beauty_overlay_paint_tool);
    });
    m_model_preview->set_beauty_paint_history_callback([this](auto undo, auto redo) {
        const auto refresh_dirty = [this] {
            m_beauty_manual_color_dirty = m_model_preview->beauty_surface_paint_dirty();
            if (m_beauty_controls) m_beauty_controls->set_dirty(m_beauty_manual_color_dirty);
        };
        BeautyWorkbenchTransactionController::Entry history;
        history.kind = BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor;
        history.label = "manual surface paint";
        history.restore_undo = [undo = std::move(undo), refresh_dirty] {
            if (!undo()) return false;
            refresh_dirty();
            return true;
        };
        history.restore_redo = [redo = std::move(redo), refresh_dirty] {
            if (!redo()) return false;
            refresh_dirty();
            return true;
        };
        m_beauty_session->record_manual_edit(std::move(history));
        refresh_dirty();
        m_finishing_status->SetLabel(wxEmptyString);
        refresh_model_finishing();
    });
}

void ModelGenerationPanel::layout_beauty_overlay()
{
    if (!m_beauty_overlay_bar || !m_beauty_overlay_bar->IsShown()) return;
    const auto size = m_beauty_overlay_bar->GetParent()->GetClientSize();
    const int margin = FromDIP(16);
    const auto place = [](wxWindow* window, int x, int y, wxSize size) {
        const wxRect bounds(wxPoint(x, y), size);
        if (window->GetRect() != bounds) window->SetSize(bounds);
    };
    const wxSize back = m_beauty_overlay_back->GetMinSize();
    const wxSize title = m_beauty_overlay_title->GetBestSize();
    const int title_x = 2 * margin + back.x;
    const auto apply = FromDIP(wxSize(m_save_and_return ? 92 : 76, 32));
    const wxSize history = FromDIP(wxSize(108, 38));
    place(m_beauty_overlay_back, margin, margin, back);
    place(m_beauty_overlay_title, title_x, margin, title);
    const int apply_x = size.x - apply.x - margin;
    place(m_beauty_overlay_apply, apply_x, margin, apply);
    const int history_x = (size.x - history.x) / 2;
    const int header_gap = FromDIP(8);
    const bool wrap_header = history_x < title_x + title.x + header_gap ||
        history_x + history.x + header_gap > apply_x;
    place(m_beauty_overlay_history, history_x, wrap_header ? margin + back.y + header_gap : margin, history);
    m_beauty_overlay_history->Layout();
    const auto& items = m_beauty_overlay_bar->GetSizer()->GetChildren();
    int natural_width = 0;
    for (auto* item : items) natural_width += item->CalcMin().x;
    const int width = std::min(natural_width, std::max(1, size.x - 2 * margin));
    int height = 0, row_width = 0, row_height = 0;
    for (auto* item : items) {
        const auto minimum = item->CalcMin();
        if (row_width && row_width + minimum.x > width) {
            height += row_height;
            row_width = row_height = 0;
        }
        row_width += minimum.x;
        row_height = std::max(row_height, minimum.y);
    }
    height += row_height;
    wxRect toolbar((size.x - width) / 2, size.y - height - margin, width, height);
    const int navigator = FromDIP(int(view_navigator_size));
    if (toolbar.GetRight() >= size.x - navigator)
        toolbar.y = size.y - navigator - height - FromDIP(8);
    place(m_beauty_overlay_bar, toolbar.x, toolbar.y, toolbar.GetSize());
    m_beauty_overlay_bar->Layout();
}

void ModelGenerationPanel::select_beauty_overlay_tool(size_t tool)
{
    if (!m_workbench_editing || tool >= m_beauty_overlay_tools.size() ||
        m_model_preview->beauty_edit_input_pending()) return;
    m_beauty_overlay_tool = tool;
    if (tool < 2) m_beauty_overlay_paint_tool = tool;
    m_model_preview->set_selection_gesture(beauty_overlay_gestures[tool],
        m_model_preview->FromDIP(m_beauty_overlay_size->GetValue()));
    refresh_beauty_overlay();
    m_model_preview->focus_beauty_canvas();
}

namespace {
wxBitmap beauty_swatch(const wxColour& color, double scale)
{
    const int edge = wxRound(beauty_swatch_dip * scale);
    wxImage image(edge, edge);
    image.SetRGB(wxRect(0, 0, edge, edge), color.Red(), color.Green(), color.Blue());
    image.InitAlpha();
    const double radius = edge / 2.;
    for (int y = 0; y < edge; ++y) {
        for (int x = 0; x < edge; ++x) {
            const double distance = std::hypot(x + 0.5 - radius, y + 0.5 - radius);
            const double coverage = std::clamp(radius + 0.5 - distance, 0., 1.);
            image.SetAlpha(x, y, wxRound(255 * coverage));
        }
    }
    wxBitmap bitmap(image);
    bitmap.SetScaleFactor(scale);
    return bitmap;
}
}

void ModelGenerationPanel::open_beauty_overlay_palette()
{
    if (!m_workbench_editing || !post_generation_ui_state().can_edit ||
        m_model_preview->beauty_edit_input_pending()) return;
    wxMenu palette_menu;
    const auto palette = m_model_preview->beauty_surface_palette();
    for (const auto& swatch : palette) {
        const int id = wxWindow::NewControlId();
        auto* item = new wxMenuItem(&palette_menu, id, from_u8(beauty_slot_label(swatch)));
        const auto hex = PrinterFilamentPreview::rgb8_hex(PrinterFilamentPreview::rgb8(swatch.color));
        item->SetBitmap(beauty_swatch(wxColour(from_u8(hex)), m_beauty_overlay_color->GetDPIScaleFactor()));
        palette_menu.Append(item);
        palette_menu.Bind(wxEVT_MENU, [this, slot = swatch.slot](wxCommandEvent&) {
            if (!m_workbench_editing || !beauty_color_match_current()) return;
            m_beauty_overlay_slot = slot;
            select_beauty_overlay_tool(m_beauty_overlay_paint_tool);
        }, id);
    }
    if (!palette.empty()) {
        const bool keyboard = m_beauty_overlay_color->keyboard_focus();
        m_beauty_overlay_color->PopupMenu(&palette_menu,
            wxPoint(0, -m_beauty_overlay_color->FromDIP(4 + 24 * int(palette.size()))));
        m_beauty_overlay_color->set_keyboard_focus(keyboard);
    }
}

void ModelGenerationPanel::move_beauty_overlay_history(bool redo)
{
    if (!m_workbench_editing || m_model_preview->beauty_edit_input_pending() ||
        !post_generation_ui_state().can_edit ||
        !(redo ? m_beauty_session->can_redo_manual_edit() : m_beauty_session->can_undo_manual_edit())) return;
    if (!(redo ? m_beauty_transactions->redo() : m_beauty_transactions->undo()))
        m_finishing_status->SetLabel(_L("无法恢复本次编辑记录。"));
    else m_finishing_status->SetLabel(wxEmptyString);
    refresh_model_finishing();
    m_model_preview->focus_beauty_canvas();
}

void ModelGenerationPanel::refresh_beauty_overlay()
{
    if (!m_beauty_overlay_bar) return;
    const auto ui = post_generation_ui_state();
    const bool active = m_finishing_workbench && m_workbench_editing;
    m_beauty_entry_button->Enable(m_workbench_presented && !active && !m_beauty_entry_pending &&
        ui.can_edit && !m_workbench_check_card_visible && m_finishing_candidate.empty());
    if (m_beauty_overlay_bar->IsShown() != active) {
        for (wxWindow* window : std::array<wxWindow*, 5>{m_beauty_overlay_bar, m_beauty_overlay_history,
                 m_beauty_overlay_back, m_beauty_overlay_apply, m_beauty_overlay_title}) {
            window->Show(active);
            if (active) window->Raise();
        }
        if (active) {
            m_beauty_overlay_original = m_model_preview->original_comparison_enabled();
            m_beauty_overlay_grid = m_model_preview->workbench_grid_visible();
            m_beauty_reset_view = [this, entry_view = m_model_preview->view_state()] {
                m_model_preview->cancel_beauty_edit_input();
                m_model_preview->restore_view(entry_view);
            };
            m_model_preview->set_original_comparison(false);
            m_model_preview->set_workbench_grid_visible(false);
            if (m_beauty_matched_colors) m_model_preview->prepare_beauty_surface_paint(*m_beauty_matched_colors);
            m_model_preview->close_workbench_palette_popups();
            m_model_preview->set_selection_preview_suppressed(true);
            m_finishing_tool->SetSelection(4);
            m_beauty_overlay_slot.reset();
            m_beauty_overlay_size->SetValue(11);
            m_beauty_overlay_size_value->SetLabel("11");
            m_finishing_status->SetLabel(wxEmptyString);
            select_beauty_overlay_tool(0);
            if (!m_beauty_backdrop || !static_cast<BeautyWorkbenchBackdrop*>(m_beauty_backdrop.get())->canvas_covered())
                m_model_preview->focus_beauty_canvas();
            return;
        } else {
            m_model_preview->cancel_beauty_edit_input();
            m_beauty_reset_view = {};
            m_model_preview->end_beauty_surface_paint();
            m_model_preview->set_original_comparison(m_beauty_overlay_original);
            m_model_preview->set_workbench_grid_visible(m_beauty_overlay_grid);
            m_beauty_entry_button->set_keyboard_focus(false);
            m_beauty_entry_button->SetFocus();
        }
    }
    if (!active) return;
    update_finishing_selection();
    const bool waiting = m_model_preview->beauty_edit_input_pending();
    const auto palette = m_model_preview->beauty_surface_palette();
    auto swatch = std::find_if(palette.begin(), palette.end(), [this](const auto& color) {
        return m_beauty_overlay_slot == color.slot;
    });
    if (swatch == palette.end() && !palette.empty()) swatch = palette.begin();
    if (swatch != palette.end()) {
        m_beauty_overlay_slot = swatch->slot;
        const auto hex = PrinterFilamentPreview::rgb8_hex(PrinterFilamentPreview::rgb8(swatch->color));
        const auto description = from_u8(beauty_slot_label(*swatch) + " " + hex);
        const double scale = m_beauty_overlay_color->GetDPIScaleFactor();
        if (m_beauty_overlay_color->GetToolTipText() != description || m_beauty_overlay_swatch_scale != scale) {
            m_beauty_overlay_color->SetIcon(beauty_swatch(wxColour(from_u8(hex)), scale));
            m_beauty_overlay_swatch_scale = scale;
            m_beauty_overlay_color->SetToolTip(description);
        }
    } else {
        m_beauty_overlay_slot.reset();
        if (m_beauty_overlay_swatch_scale != 0) {
            m_beauty_overlay_color->SetIcon(wxNullBitmap);
            m_beauty_overlay_color->SetToolTip(wxEmptyString);
            m_beauty_overlay_swatch_scale = 0;
        }
    }
    m_model_preview->set_beauty_surface_slot(m_beauty_overlay_slot);
    const bool editable = ui.can_edit && !waiting && !m_model_preview->cell_editing() && !palette.empty();
    for (size_t index = 0; index < m_beauty_overlay_tools.size(); ++index) {
        auto* tool = m_beauty_overlay_tools[index];
        tool->SetBackgroundColor(StateColor(
            std::pair<wxColour, int>(wxColour(52, 53, 61), StateColor::Hovered),
            std::pair<wxColour, int>(index == m_beauty_overlay_tool ? wxColour(40, 49, 72) : wxColour(24, 24, 27), StateColor::Normal)));
        tool->SetTextColor(StateColor(
            std::pair<wxColour, int>(wxColour(118, 118, 125), StateColor::Disabled),
            std::pair<wxColour, int>(index == m_beauty_overlay_tool ? wxColour(83, 147, 255) : wxColour(238, 238, 244), StateColor::Normal)));
        tool->Enable(editable);
    }
    m_beauty_overlay_color->Enable(editable);
    m_beauty_overlay_size->Enable(editable && (m_beauty_overlay_tool == 1 || m_beauty_overlay_tool == 4));
    const auto apply_label = m_save_and_return ? _L("保存中…") : _L("应用");
    if (m_beauty_overlay_apply->GetLabel() != apply_label) m_beauty_overlay_apply->SetLabel(apply_label);
    m_beauty_overlay_apply->Enable(ui.can_edit && !waiting && !m_save_and_return);
    m_beauty_overlay_back->Enable(!m_finishing_running && !m_beauty_restore_running);
    m_beauty_overlay_undo->Enable(editable && m_beauty_session->can_undo_manual_edit());
    m_beauty_overlay_redo->Enable(editable && m_beauty_session->can_redo_manual_edit());
    m_beauty_overlay_reset_view->Enable(!m_finishing_running && !m_beauty_restore_running);
    layout_beauty_overlay();
}

void ModelGenerationPanel::show_beauty_save_error(const wxString& message)
{
    if (!m_workbench_editing || !m_beauty_overlay_mount.active() || message.empty()) return;
    wxWeakRef<ModelGenerationPanel> weak(this);
    CallAfter([weak, message, revision = m_sequence, draft = m_beauty_session->revision()] {
        if (!weak || weak->m_shutdown || !weak->m_workbench_presented || !weak->m_workbench_editing ||
            weak->m_save_and_return || weak->m_sequence != revision || !weak->m_beauty_session->is_current(draft))
            return;
        RedesignConfirmationOptions options;
        options.actions = {{wxID_OK, _L("关闭"), true}};
        show_redesign_confirmation(weak->m_beauty_overlay_bar, message, _L("保存模型版本失败"), options);
    });
}

void ModelGenerationPanel::paint_beauty_color(const std::vector<size_t>& faces, bool erase)
{
    if (!m_finishing_workbench || !m_workbench_editing || !post_generation_ui_state().can_edit ||
        !m_model_preview || m_finishing_tool->GetSelection() != 4 || faces.empty() ||
        !m_beauty_matched_colors || !m_beauty_session->source()) return;

    const auto& entry = *m_beauty_session->source();
    if (!entry.matched_colors) return;
    const auto palette = local_recolor_palette();
    const bool color_available = m_region_color_index >= 0 && size_t(m_region_color_index) < palette.size();
    if (!erase && !color_available) return;

    const auto geometry = m_model_preview->beauty_geometry_id();
    const bool leaves = m_model_preview->leaf_editing();
    const auto before_colors = m_model_preview->face_color_overrides();
    const auto before_leaves = m_model_preview->leaf_edit_metadata();
    const auto before_match = *m_beauty_matched_colors;
    const bool before_dirty = m_beauty_controls && m_beauty_controls->has_changes();
    const bool before_manual = m_beauty_manual_color_dirty;

    ModelPreview3D::BeautyPaintResult changed;
    size_t slot = 0;
    if (erase) {
        changed = m_model_preview->restore_beauty_region(faces, entry.face_overrides, entry.leaf_edits,
            before_match, *entry.matched_colors);
    } else {
        const auto& swatch = palette[size_t(m_region_color_index)];
        const auto color = wxColour(from_u8(swatch.color));
        if (!color.IsOk()) return;
        slot = swatch.native_slot;
        changed = m_model_preview->paint_beauty_faces(faces,
            {color.Red() / 255.f, color.Green() / 255.f, color.Blue() / 255.f, 1.f}, slot, before_match);
    }
    if (!changed.changed) return;

    const auto restore = [this, geometry, leaves](const auto& colors, const auto& edits,
        const auto& matched, bool dirty, bool manual_dirty) {
        if (!m_model_preview || m_model_preview->beauty_geometry_id() != geometry ||
            m_model_preview->leaf_editing() != leaves) return false;
        const bool ok = leaves ? m_model_preview->restore_leaf_edits(edits)
                               : m_model_preview->restore_beauty_face_colors(colors);
        if (!ok) return false;
        m_beauty_matched_colors = matched;
        m_beauty_manual_color_dirty = manual_dirty;
        if (m_beauty_controls) m_beauty_controls->set_dirty(dirty);
        if (!m_finishing_candidate.empty()) {
            m_finishing_candidate_face_overrides = m_model_preview->face_color_overrides();
            m_finishing_candidate_semantic_faces = m_model_preview->import_face_color_overrides(true);
            m_finishing_candidate_semantic_subfaces = m_model_preview->import_subface_color_overrides(true);
        }
        return true;
    };

    const BeautyPaintSlotChanges slots{changed.faces, changed.subfaces};
    const bool bound = erase ? restore_beauty_paint_slots(*m_beauty_matched_colors, *entry.matched_colors, slots)
                            : apply_beauty_paint_slot(*m_beauty_matched_colors, slots, slot);
    if (!bound) {
        restore(before_colors, before_leaves, before_match, before_dirty, before_manual);
        m_finishing_status->SetLabel(_L("耗材槽位更新失败，本次修改已撤回。"));
        refresh_model_finishing();
        return;
    }

    const auto after_colors = m_model_preview->face_color_overrides();
    const auto after_leaves = m_model_preview->leaf_edit_metadata();
    const auto after_match = *m_beauty_matched_colors;
    const bool dirty = after_colors != entry.face_overrides || after_leaves != entry.leaf_edits ||
        !same_beauty_surface_slots(after_match, *entry.matched_colors);
    m_beauty_manual_color_dirty = dirty;
    if (m_beauty_controls) m_beauty_controls->set_dirty(dirty);
    if (!m_finishing_candidate.empty()) {
        m_finishing_candidate_face_overrides = after_colors;
        m_finishing_candidate_semantic_faces = m_model_preview->import_face_color_overrides(true);
        m_finishing_candidate_semantic_subfaces = m_model_preview->import_subface_color_overrides(true);
    }
    BeautyWorkbenchTransactionController::Entry history;
    history.kind = BeautyWorkbenchTransactionController::OperationKind::AppearanceRecolor;
    history.label = erase ? "restore entry colors" : "manual color stroke";
    history.restore_undo = [restore, before_colors, before_leaves, before_match, before_dirty, before_manual] {
        return restore(before_colors, before_leaves, before_match, before_dirty, before_manual);
    };
    history.restore_redo = [restore, after_colors, after_leaves, after_match, dirty] {
        return restore(after_colors, after_leaves, after_match, dirty, dirty);
    };
    m_beauty_session->record_manual_edit(std::move(history));
    m_model_preview->set_selection_preview_suppressed(true);
    m_finishing_status->SetLabel(wxEmptyString);
    refresh_model_finishing();
}

void ModelGenerationPanel::restore_beauty_entry_color()
{
    if (m_model_preview) paint_beauty_color(m_model_preview->selected_face_indices(), true);
}
} // namespace Slic3r::GUI
