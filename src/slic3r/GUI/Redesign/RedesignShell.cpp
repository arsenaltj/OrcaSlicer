#include "RedesignShell.hpp"
#include "CreationIconAction.hpp"
#include "InlineModelGenerationView.hpp"
#include "GenerationCompletionToast.hpp"
#include <wx/frame.h>
#include "ImageHistorySidebar.hpp"
#include "ImageWorkspaceLayout.hpp"
#include "AssetsWorkspace.hpp"
#include "AccountWorkspace.hpp"
#include "PlatformAccountService.hpp"
#include "../AI/ModelGeneration/LibraryWorkspaceService.hpp"
#include "../AI/ModelGeneration/ModelWorkspaceFeatureHost.hpp"
#include "ModelFaceLimitChoice.hpp"
#include "RedesignTheme.hpp"
#include "RedesignFlowGuide.hpp"
#include "RedesignSlicingTools.hpp"
#include "RedesignSlicingControls.hpp"
#include "../BBLTopbar.hpp"
#include "RedesignFeatureFlags.hpp"
#include "RedesignMessageDialog.hpp"
#include "RedesignModelRoute.hpp"
#include "../DiagnosticStageTimer.hpp"
#include "RedesignWidgets.hpp"
#include "SmartCreationControls.hpp"
#include "AdvancedCreationWorkspace.hpp"
#include "../AI/ModelGeneration/AdvancedCreationFeatureHost.hpp"
#include "ModelGenerationStarfieldRenderer.hpp"
#include "PrinterWorkspace.hpp"
#include "../MainFrame.hpp"
#include "../GUI_App.hpp"
#include "../AI/AIDesktopFeatureHost.hpp"
#include "../AI/ModelGeneration/ModelGenerationPresentation.hpp"
#include "../AI/ModelGeneration/WorkbenchOpenRequest.hpp"
#include "../AI/ModelGeneration/ModelPreview3D.hpp"
#include "../AI/SmartSlicing/SmartSlicingFeatureHost.hpp"
#include "../AI/Text/AITextFeatureHost.hpp"
#include "../Plater.hpp"
#include "../AIModelOutputDirectory.hpp"
#include "../ParamsPanel.hpp"
#include "../Widgets/Label.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstring>
#include <functional>
#include <memory>
#include <wx/activityindicator.h>
#include <wx/graphics.h>

#include <boost/log/trivial.hpp>

#include <wx/dnd.h>
#include <wx/button.h>
#include <wx/clipbrd.h>
#include <wx/evtloop.h>
#include <wx/wupdlock.h>
#include <wx/filedlg.h>
#include <wx/filedlgcustomize.h>
#include <wx/colour.h>
#include <wx/font.h>
#include <wx/fontenum.h>
#include <wx/image.h>
#include <wx/msgdlg.h>
#include <wx/panel.h>
#include <wx/popupwin.h>
#include <wx/progdlg.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/stdpaths.h>
#include <wx/textctrl.h>
#include <wx/tglbtn.h>
#include <wx/toplevel.h>
#include <wx/weakref.h>
#include <utility>
#include <wx/window.h>
#include <wx/access.h>
#include <wx/wupdlock.h>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

#include "libslic3r/Utils.hpp"

namespace Slic3r::GUI {
namespace {

int navigation_indicator_width(const wxWindow& window)
{
    return window.FromDIP(2);
}

bool navigation_motion_enabled()
{
#ifdef __WXMSW__
    BOOL animations = TRUE;
    if (::SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animations, 0))
        return animations != FALSE;
#endif
    return true;
}

constexpr int model_details_heading_point_size = 12;

using ImageDiagnosticClock = std::chrono::steady_clock;

long long image_diagnostic_elapsed(ImageDiagnosticClock::time_point started)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(ImageDiagnosticClock::now() - started).count();
}

// Observe the native dialog through wxWidgets' supported hook without adding
// controls, changing dialog flags, or accepting/rejecting a selection.
class ImagePickerDiagnostics final : public wxFileDialogCustomizeHook
{
public:
    explicit ImagePickerDiagnostics(wxFileDialog& dialog) : m_dialog(dialog), m_id(++s_sequence) {}

    void AddCustomControls(wxFileDialogCustomize&) override { log("hook_ready"); }
    void UpdateCustomControls() override
    {
        const wxString selection = m_dialog.GetCurrentlySelectedFilename();
        if (selection == m_selection)
            return;
        m_selection = selection;
        // No image contents, filenames or directories are written to the log.
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] picker=" << m_id
            << " stage=selection_changed has_selection=" << !selection.empty()
            << " path_chars=" << selection.length()
            << " elapsed_ms=" << image_diagnostic_elapsed(m_started);
    }
    void TransferDataFromCustomControls() override { log("file_ok_callback"); }
    void log(const char* stage) const
    {
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] picker=" << m_id << " stage=" << stage
            << " elapsed_ms=" << image_diagnostic_elapsed(m_started);
    }

private:
    inline static std::uint64_t s_sequence = 0; // File dialogs run on the GUI thread.
    wxFileDialog& m_dialog;
    const std::uint64_t m_id;
    const ImageDiagnosticClock::time_point m_started = ImageDiagnosticClock::now();
    wxString m_selection;
};

wxColour background_colour()
{
    return RedesignTheme::background_colour();
}

// The guide artwork uses the Figma canvas token (#313136), which is one blue
// channel lighter than the rest of the redesign shell background.
wxColour flow_background_colour()
{
    return RedesignTheme::flow_background_colour();
}

wxColour panel_colour()
{
    return RedesignTheme::panel_colour();
}

wxColour control_colour()
{
    return RedesignTheme::control_colour();
}

wxColour primary_text_colour()
{
    return RedesignTheme::primary_text_colour();
}

wxColour secondary_text_colour()
{
    return RedesignTheme::secondary_text_colour();
}

wxColour accent_colour()
{
    return RedesignTheme::accent_colour();
}

wxColour divider_colour()
{
    return RedesignTheme::divider_colour();
}

wxString text(const char* value)
{
    return wxString::FromUTF8(value);
}

wxString provider_display_name(const std::string& provider)
{
    if (provider == "gpt") return text("GPT");
    if (provider == "tripo") return text("Tripo");
    if (provider == "yoyoclaw") return text("YOYOClaw");
    return wxString::FromUTF8(provider.c_str());
}

constexpr const char* kRedesignAssetsTabId = "REDESIGN_ASSETS";

void style_text(wxWindow* window, const wxColour& colour, int point_size, bool bold = false)
{
    RedesignTheme::style_text(window, colour, point_size, bold);
}

void style_medium_text(wxWindow* window, const wxColour& colour, int point_size)
{
    RedesignTheme::style_medium_text(window, colour, point_size);
}

class ImageServiceStatusRow final : public wxPanel
{
public:
    explicit ImageServiceStatusRow(wxWindow* parent) : wxPanel(parent, wxID_ANY)
    {
        SetBackgroundColour(parent->GetBackgroundColour());
        auto* sizer = new wxBoxSizer(wxHORIZONTAL);
        SetSizer(sizer);
        m_indicator = new RedesignPaintPanel(this, wxID_ANY);
        m_indicator->SetBackgroundColour(GetBackgroundColour());
        m_indicator->SetBackgroundStyle(wxBG_STYLE_PAINT);
        m_indicator->SetMinSize(FromDIP(wxSize(14, 14)));
        m_indicator->Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(m_indicator);
            dc.SetBackground(wxBrush(m_indicator->GetBackgroundColour()));
            dc.Clear();
            std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
            if (!gc)
                return;
            const wxSize size = m_indicator->GetClientSize();
            const wxColour colour = m_indicator->GetForegroundColour();
            const double diameter = m_indicator->FromDIP(8);
            const double halo = m_indicator->FromDIP(14);
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(colour.Red(), colour.Green(), colour.Blue(), 35)));
            gc->DrawEllipse((size.x - halo) / 2.0, (size.y - halo) / 2.0, halo, halo);
            gc->SetBrush(wxBrush(colour));
            gc->DrawEllipse((size.x - diameter) / 2.0, (size.y - diameter) / 2.0, diameter, diameter);
        });
        sizer->Add(m_indicator, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(7));
        m_label = new wxStaticText(this, wxID_ANY, wxEmptyString);
        style_text(m_label, secondary_text_colour(), 11);
        sizer->Add(m_label, 0, wxALIGN_CENTER_VERTICAL);
        set_status(AIServiceStatus::Checking);
    }

    wxStaticText* label() const { return m_label; }

    void set_geometry_mode(bool geometry_mode) { m_geometry_mode = geometry_mode; }

    void set_status(AIServiceStatus status)
    {
        wxColour colour(156, 156, 163);
        wxString description = text("未连接");
        wxString tooltip;
        switch (status) {
        case AIServiceStatus::Checking:
            description = text("检测中");
            colour = accent_colour();
            break;
        case AIServiceStatus::Reconnecting:
            description = text("重新连接中");
            colour = accent_colour();
            break;
        case AIServiceStatus::Unavailable:
            break;
        case AIServiceStatus::GenerationUnavailable:
            description = text("生成不可用，请检查服务配置");
            colour = accent_colour();
            tooltip = service_name() + text("已连接，但生成功能暂不可用，请检查服务配置。");
            break;
        case AIServiceStatus::Connected:
            description = text("已连接");
            colour = wxColour(122, 205, 153);
            break;
        }
        m_label->SetLabel(service_name() + text(": ") + description);
        m_label->SetForegroundColour(colour);
        m_indicator->SetForegroundColour(colour);
        for (wxWindow* control : {static_cast<wxWindow*>(this),
                                  static_cast<wxWindow*>(m_label),
                                  static_cast<wxWindow*>(m_indicator)}) {
            if (tooltip.empty())
                control->UnsetToolTip();
            else
                control->SetToolTip(tooltip);
        }
        m_indicator->Refresh();
        m_label->Refresh();
        Layout();
        GetParent()->Layout();
    }

    void set_provider_status(const wxString& provider, const wxString& description, bool ready)
    {
        const wxColour colour = ready ? wxColour(122, 205, 153) : accent_colour();
        m_label->SetLabel(service_name() + text("（") + provider + text("）: ") + description);
        m_label->SetForegroundColour(colour);
        m_indicator->SetForegroundColour(colour);
        m_indicator->Refresh();
        m_label->Refresh();
        Layout();
        GetParent()->Layout();
    }

private:
    wxString service_name() const
    {
        return m_geometry_mode ? text("AI 3D 模型生成服务") : text("AI 图片生成服务");
    }

    wxPanel* m_indicator { nullptr };
    wxStaticText* m_label { nullptr };
    bool m_geometry_mode { false };
};

wxBitmap scaled_bitmap(const wxImage& image, const wxSize& bounds, bool allow_upscale = false)
{
    if (!image.IsOk() || bounds.x <= 0 || bounds.y <= 0)
        return wxNullBitmap;
    const double scale = allow_upscale ?
        std::min(double(bounds.x) / image.GetWidth(), double(bounds.y) / image.GetHeight()) :
        std::min(1.0, std::min(double(bounds.x) / image.GetWidth(), double(bounds.y) / image.GetHeight()));
    return wxBitmap(image.Scale(std::max(1, int(std::round(image.GetWidth() * scale))),
                                std::max(1, int(std::round(image.GetHeight() * scale))), wxIMAGE_QUALITY_HIGH));
}

// Alpha-mask just the thumbnail corners; the upload surface itself remains a separate rounded panel.
wxBitmap rounded_thumbnail(const wxImage& source, const wxSize& bounds, int radius,
                           bool allow_upscale = false, bool round_only_when_filled = false)
{
    wxBitmap scaled;
    if (allow_upscale && source.IsOk() && bounds.x > 0 && bounds.y > 0) {
        const double scale = std::min(double(bounds.x) / source.GetWidth(),
                                      double(bounds.y) / source.GetHeight());
        const int width = std::min(bounds.x, std::max(1, int(std::floor(source.GetWidth() * scale))));
        const int height = std::min(bounds.y, std::max(1, int(std::floor(source.GetHeight() * scale))));
        scaled = wxBitmap(source.Scale(width, height,
                                       wxIMAGE_QUALITY_HIGH));
    } else {
        scaled = scaled_bitmap(source, bounds);
    }
    if (!scaled.IsOk()) return wxNullBitmap;
    // Letterboxed previews keep the image's rectangular edges. Allow one pixel
    // of scale rounding when deciding whether it fills the preview bounds.
    if (round_only_when_filled &&
        (scaled.GetWidth() < bounds.x - 1 || scaled.GetHeight() < bounds.y - 1))
        return scaled;
    wxImage image = scaled.ConvertToImage();
    if (!image.HasAlpha()) image.InitAlpha();
    const double r = std::min<double>(radius, std::min(image.GetWidth(), image.GetHeight()) / 2.0);
    for (int y = 0; y < image.GetHeight(); ++y) {
        for (int x = 0; x < image.GetWidth(); ++x) {
            const double px = x + 0.5, py = y + 0.5;
            const double dx = px - std::clamp(px, r, image.GetWidth() - r);
            const double dy = py - std::clamp(py, r, image.GetHeight() - r);
            const double coverage = std::clamp(r + 0.5 - std::hypot(dx, dy), 0.0, 1.0);
            image.SetAlpha(x, y, static_cast<unsigned char>(std::round(image.GetAlpha(x, y) * coverage)));
        }
    }
    return wxBitmap(image);
}

wxBitmap resource_bitmap(wxWindow* window, const char* name, const wxSize& logical_bounds)
{
    if (window == nullptr || logical_bounds.x <= 0 || logical_bounds.y <= 0)
        return wxNullBitmap;

    const wxSize pixel_bounds(window->FromDIP(logical_bounds.x), window->FromDIP(logical_bounds.y));
    wxBitmap bitmap = scaled_bitmap(
        wxImage(wxString::FromUTF8((Slic3r::resources_dir() + "/images/" + name).c_str())),
        pixel_bounds, true);
    if (bitmap.IsOk())
        bitmap.SetScaleFactor(window->GetDPIScaleFactor());
    return bitmap;
}

wxImage resource_image(const char* name)
{
    return wxImage(wxString::FromUTF8((Slic3r::resources_dir() + "/images/" + name).c_str()));
}

constexpr int navigation_account_button_dip = 48;
constexpr int navigation_account_icon_dip = 32;

// Keep Button's mouse capture, keyboard activation and focus handling while
// painting the small, retained navigation controls to match the design.
class ShellNavigationButton final : public Button {
public:
    ShellNavigationButton(wxWindow* parent, const wxString& caption, const char* icon)
        : Button(parent, caption), m_icon_name(icon), m_press_feedback_timer(this)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(RedesignTheme::panel_colour());
        prepare_redesign_restore_background(this, true);
        SetName(caption);
        SetPaddingSize(wxSize(0, 0));
        rescale();
        SetCursor(wxCursor(wxCURSOR_HAND));
        style_text(this, secondary_text_colour(), 9);
        load_icon();
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            const auto size = GetClientSize();
            const int gutter = navigation_indicator_width(*this);
            const int centre = (size.x - gutter) / 2;
            const auto* navigation = static_cast<RoundedPanel*>(GetParent());
            const wxColour face = navigation->face_colour();
            dc.SetBackground(wxBrush(face));
            dc.Clear();
            if (GetValue()) {
                dc.GradientFillLinear(GetClientRect(), wxColour(28, 43, 67),
                                      face, wxEAST);
            } else if (m_press_feedback_timer.IsRunning()) {
                dc.GradientFillLinear(GetClientRect(), wxColour(28, 43, 67), face, wxEAST);
            }
            const auto& icon = GetValue() ? m_selected_icon : m_icon;
            if (icon.IsOk())
                dc.DrawBitmap(icon, centre - icon.GetLogicalWidth() / 2,
                    FromDIP(22) - icon.GetLogicalHeight() / 2, true);
            dc.SetFont(GetFont());
            dc.SetTextForeground(GetValue() ? wxColour(37, 111, 255) : wxColour(140, 140, 143));
            dc.DrawLabel(GetLabel(), wxRect(0, FromDIP(35), size.x - gutter, FromDIP(16)), wxALIGN_CENTER);
            if (HasFocus() && m_keyboard_focus) {
                dc.SetPen(wxPen(wxColour(37, 111, 255), 1, wxPENSTYLE_DOT));
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawRectangle(GetClientRect().Deflate(FromDIP(3)));
            }
        });
        Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
            load_icon();
            rescale();
            event.Skip();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& event) {
            m_keyboard_focus = false;
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
            m_keyboard_focus = true;
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) {
            m_keyboard_focus = true;
            event.Skip();
        });
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { Refresh(false); }, m_press_feedback_timer.GetId());
    }

    void show_press_feedback(RedesignWorkspacePage page)
    {
        DiagnosticStageTimer timing("ORCASLICER_UI_LATENCY_TRACE", "WorkspaceNavigation", std::to_string(int(page)));
        m_press_feedback_timer.StartOnce(120);
        Refresh(false);
        Update();
        timing("feedback-painted");
    }
private:
    void rescale()
    {
        SetMinSize(wxSize(FromDIP(60) - navigation_indicator_width(*this), FromDIP(60)));
    }

    void load_icon()
    {
        const std::string name(m_icon_name);
        const bool vector_icon = name.compare(name.size() - 4, 4, ".svg") == 0;
        if (vector_icon)
            m_icon = create_scaled_bitmap(name.substr(0, name.size() - 4), this, 20);
        else
            m_icon = resource_bitmap(this, m_icon_name, wxSize(24, 24));
        if (!m_icon.IsOk()) {
            m_selected_icon = wxNullBitmap;
            return;
        }
        const auto recolor = [](const wxBitmap& source, const wxColour& color) {
            auto image = source.ConvertToImage();
            if (!image.HasAlpha()) image.InitAlpha();
            image.SetRGB(wxRect(wxPoint(0, 0), image.GetSize()), color.Red(), color.Green(), color.Blue());
            wxBitmap bitmap(image);
            bitmap.SetScaleFactor(source.GetScaleFactor());
            return bitmap;
        };
        m_selected_icon = recolor(m_icon, wxColour(37, 111, 255));
        if (vector_icon)
            m_icon = recolor(m_icon, wxColour(196, 196, 198));
    }

    const char* m_icon_name;
    wxTimer m_press_feedback_timer;
    wxBitmap m_icon, m_selected_icon;
    bool m_keyboard_focus {true};
};

class ShellNavigationIndicator final : public wxPanel {
public:
    explicit ShellNavigationIndicator(RoundedPanel* rail)
        : wxPanel(rail, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE), m_motion(this)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(rail->face_colour());
        rescale();
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
            if (m_marker.IsEmpty()) return;
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(wxColour(37, 111, 255)));
            dc.DrawRectangle(m_marker);
        });
        Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
            rescale();
            event.Skip();
        });
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
            constexpr auto duration = std::chrono::milliseconds(140);
            constexpr auto interval = std::chrono::milliseconds(16);
            const auto now = std::chrono::steady_clock::now();
            const auto delta = m_last_tick ? now - *m_last_tick : interval;
            m_last_tick = now;
            // Keep the slide visible when presenting a page briefly delays
            // the GUI timer. Normal delivery still completes in about 140 ms.
            m_elapsed += std::min(delta, std::chrono::duration_cast<decltype(m_elapsed)>(2 * interval));
            const double fraction = std::min(1., std::chrono::duration<double>(m_elapsed) /
                std::chrono::duration<double>(duration));
            const double remaining = 1. - fraction;
            auto marker = m_target;
            marker.y += int(std::lround((m_source_y - marker.y) * remaining * remaining * remaining));
            set_marker(marker);
            if (fraction == 1.) {
                m_motion.Stop();
                DiagnosticStageTimer("ORCASLICER_UI_LATENCY_TRACE", "WorkspaceNavigationIndicator",
                    {}, m_started)("settled");
            }
        }, m_motion.GetId());
    }

    bool AcceptsFocus() const override { return false; }

    void follow(wxWindow* button, bool animate = true)
    {
        wxRect target;
        if (button && !button->GetRect().IsEmpty())
            target = wxRect(0, button->GetPosition().y - GetPosition().y,
                GetClientSize().x, button->GetSize().y).Intersect(GetClientRect());
        if (target == m_target) return;
        m_target = target;
        m_motion.Stop();
        if (animate && IsShownOnScreen() && !target.IsEmpty() && !m_marker.IsEmpty() && m_marker.y != target.y &&
            navigation_motion_enabled()) {
            m_source_y = m_marker.y;
            m_started = std::chrono::steady_clock::now();
            m_last_tick.reset();
            m_elapsed = {};
            if (m_motion.Start(16)) {
                DiagnosticStageTimer("ORCASLICER_UI_LATENCY_TRACE", "WorkspaceNavigationIndicator",
                    {}, m_started)("started");
                return;
            }
        }
        set_marker(target);
    }

private:
    void rescale()
    {
        SetMinSize(wxSize(navigation_indicator_width(*this), -1));
    }

    void set_marker(const wxRect& marker)
    {
        if (m_marker == marker) return;
        const auto dirty = m_marker.Union(marker);
        m_marker = marker;
        RefreshRect(dirty, false);
    }

    wxTimer m_motion;
    wxRect m_marker, m_target;
    int m_source_y {0};
    std::chrono::steady_clock::time_point m_started;
    std::optional<std::chrono::steady_clock::time_point> m_last_tick;
    std::chrono::steady_clock::duration m_elapsed {};
};

class ShellModeButton final : public Button {
public:
    ShellModeButton(wxWindow* parent, const wxString& caption, bool selected) : Button(parent, caption)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        prepare_redesign_restore_background(this);
        SetName(caption);
        SetPaddingSize(wxSize(0, 0));
        SetCursor(wxCursor(wxCURSOR_HAND));
        SetValue(selected);
        style_text(this, selected ? wxColour(20, 20, 20) : primary_text_colour(), 11, selected);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            CreationModeButtonStyle::paint(*this, GetValue(), m_hovered, m_pressed);
        });
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& event) {
            m_hovered = true;
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& event) {
            m_hovered = m_pressed = false;
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            m_pressed = IsEnabled();
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& event) {
            m_pressed = false;
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent& event) {
            m_pressed = false;
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
    }
private:
    bool m_hovered {false};
    bool m_pressed {false};
};

wxBoxSizer* build_workspace_modes(wxWindow* parent, std::function<void()> show_advanced)
{
    auto* smart = new ShellModeButton(parent, text("智能模式"), true);
    auto* advanced = new ShellModeButton(parent, text("高级模式"), false);
    smart->Bind(wxEVT_BUTTON, [](wxCommandEvent&) {});
    advanced->Bind(wxEVT_BUTTON, [show_advanced](wxCommandEvent&) { if (show_advanced) show_advanced(); });
    return CreationModeButtonStyle::layout(*parent, smart, advanced);
}

class ImageDropTarget final : public wxFileDropTarget
{
public:
    explicit ImageDropTarget(std::function<void(const wxString&)> accept) : m_accept(std::move(accept)) {}

    bool OnDropFiles(wxCoord, wxCoord, const wxArrayString& files) override
    {
        if (files.size() != 1)
            return false;
        m_accept(files[0]);
        return true;
    }

private:
    std::function<void(const wxString&)> m_accept;
};

wxStaticText* label(wxWindow* parent, const char* value, int size, bool bold = false)
{
    auto* result = new wxStaticText(parent, wxID_ANY, text(value));
    style_text(result, primary_text_colour(), size, bold);
    return result;
}

class PromptTextCtrl final : public wxTextCtrl
{
public:
    void set_hint_colour(const wxColour& colour) { m_hint_colour = colour; }
    bool SetForegroundColour(const wxColour& colour) override
    {
        // wx's multiline hint emulator uses wxLIGHT_GREY. Keep its input/value
        // handling intact while matching the smart-mode placeholder colour.
        return wxTextCtrl::SetForegroundColour(m_hint_colour.IsOk() && colour == *wxLIGHT_GREY
            ? m_hint_colour : colour);
    }
    PromptTextCtrl(wxWindow* parent, const wxSize& size)
    {
        Create(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, size,
               wxTE_MULTILINE | wxTE_NO_VSCROLL | wxBORDER_NONE);
#ifdef __WXMSW__
        Bind(wxEVT_MOUSEWHEEL, [this](wxMouseEvent& event) {
            if (event.GetWheelAxis() != wxMOUSE_WHEEL_VERTICAL || event.GetWheelDelta() <= 0) {
                event.Skip();
                return;
            }

            m_wheel_rotation += event.GetWheelRotation();
            const int steps = m_wheel_rotation / event.GetWheelDelta();
            m_wheel_rotation %= event.GetWheelDelta();
            if (event.IsPageScroll()) {
                for (int i = 0; i < std::abs(steps); ++i)
                    ::SendMessageW(GetHandle(), EM_SCROLL, steps > 0 ? SB_PAGEUP : SB_PAGEDOWN, 0);
            } else if (steps != 0) {
                ::SendMessageW(GetHandle(), EM_LINESCROLL, 0, -steps * event.GetLinesPerAction());
            }
        });
#endif
    }

#ifdef __WXMSW__
    WXDWORD MSWGetStyle(long style, WXDWORD* exstyle) const override
    {
        // wxTE_NO_VSCROLL also removes automatic scrolling on MSW.
        return wxTextCtrl::MSWGetStyle(style, exstyle) | ES_AUTOVSCROLL;
    }

private:
    int m_wheel_rotation { 0 };
#endif
private:
    wxColour m_hint_colour;
};

class StylePickerPopup;

wxFont provider_status_font(wxWindow* window)
{
    wxFont font = window->GetFont();
    font.SetPointSize(9);
    font.SetWeight(wxFONTWEIGHT_MEDIUM);
    return font;
}

wxSize provider_status_size(wxWindow* window, const wxString& caption, bool ready)
{
    wxClientDC dc(window);
    dc.SetFont(provider_status_font(window));
    return wxSize(std::max(window->FromDIP(70), dc.GetTextExtent(caption).x +
                          window->FromDIP(16 + (ready ? 18 : 0))), window->FromDIP(22));
}

void paint_provider_status(wxDC& dc, wxGraphicsContext& gc, wxWindow* window,
                           const wxPoint& position, const wxString& caption, bool ready)
{
    // Figma 110:15802: 22 DIP capsule, 8 DIP padding, 14 DIP icon and 4 DIP gap.
    const wxSize size = provider_status_size(window, caption, ready);
    gc.SetPen(*wxTRANSPARENT_PEN);
    gc.SetBrush(wxBrush(wxColour(40, 40, 41)));
    gc.DrawRoundedRectangle(position.x, position.y, size.x, size.y, size.y / 2.0);
    int text_x = position.x + window->FromDIP(8);
    if (ready) {
        static const wxImage icon = resource_image("redesign_provider_configured.png");
        const int icon_size = window->FromDIP(14);
        if (icon.IsOk())
            gc.DrawBitmap(wxBitmap(icon.Scale(icon_size, icon_size, wxIMAGE_QUALITY_HIGH)),
                          text_x, position.y + (size.y - icon_size) / 2.0, icon_size, icon_size);
        text_x += window->FromDIP(18);
    }
    dc.SetFont(provider_status_font(window));
    dc.SetTextForeground(wxColour(204, 204, 204));
    dc.DrawText(caption, text_x, position.y + (size.y - dc.GetTextExtent(caption).y) / 2);
}

class StylePicker final : public RedesignPaintPanel {
public:
    using SelectionChanged = std::function<void(int)>;

    StylePicker(wxWindow* parent, wxArrayString choices, SelectionChanged on_selection,
                bool show_icon = false, int height = 48)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(-1, parent->FromDIP(height)))
        , m_choices(std::move(choices))
        , m_on_selection(std::move(on_selection))
        , m_show_icon(show_icon)
        , m_height(height)
    {
        SetMinSize(wxSize(-1, FromDIP(m_height)));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(panel_colour());
        style_text(this, primary_text_colour(), 10);
        SetCanFocus(true);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) { paint(); });
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& event) {
            m_hovered = true;
            Refresh();
            event.Skip();
        });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& event) {
            m_hovered = false;
            m_pressed = false;
            Refresh();
            event.Skip();
        });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            if (!IsEnabled() || !m_interactive)
                return;
            m_pressed = true;
            SetFocus();
            Refresh();
            event.Skip();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            if (!IsEnabled() || !m_interactive)
                return;
            m_pressed = false;
            SetFocus();
            Refresh();
            toggle_popup();
        });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(); event.Skip(); });
        Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
            if (!IsEnabled() || !m_interactive) {
                event.Skip();
                return;
            }
            switch (event.GetKeyCode()) {
            case WXK_UP:
                set_selection(std::max(0, m_selection - 1));
                break;
            case WXK_DOWN:
                set_selection(std::min(static_cast<int>(m_choices.size()) - 1, m_selection + 1));
                break;
            case WXK_RETURN:
            case WXK_SPACE:
                toggle_popup();
                break;
            case WXK_ESCAPE:
                dismiss_popup();
                break;
            case WXK_TAB:
                dismiss_popup();
                HandleAsNavigationKey(event);
                break;
            default:
                event.Skip();
                break;
            }
        });
    }

    int selection() const { return m_selection; }
    int choice_count() const { return static_cast<int>(m_choices.size()); }

    void set_choices(wxArrayString choices, int selection);
    void set_status(const wxString& caption, bool ready);

    void set_interactive(bool interactive)
    {
        m_interactive = interactive;
        Refresh();
    }

    void set_selection(int selection, bool notify = true)
    {
        if (selection < 0 || selection >= static_cast<int>(m_choices.size()))
            return;
        if (m_selection == selection)
            return;
        m_selection = selection;
        Refresh();
        if (notify && m_on_selection)
            m_on_selection(m_selection);
    }

private:
    void paint()
    {
        ClientBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(panel_colour()));
        dc.Clear();
        const wxSize size = GetClientSize();
        if (size.x <= 0 || size.y <= 0)
            return;

        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
        if (!gc)
            return;
        const bool active = IsEnabled() && m_interactive;
        const wxColour face = !active ? wxColour(40, 40, 43) :
                              m_pressed ? wxColour(47, 47, 51) :
                              m_hovered ? wxColour(35, 35, 39) : control_colour();
        gc->SetPen(FindFocus() == this ? wxPen(accent_colour(), std::max(1, FromDIP(1))) : *wxTRANSPARENT_PEN);
        gc->SetBrush(wxBrush(face));
        gc->DrawRoundedRectangle(FromDIP(1), FromDIP(1), size.x - FromDIP(2), size.y - FromDIP(2), FromDIP(10));

        int text_x = FromDIP(16);
        if (m_show_icon) {
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(255, 255, 255, 38)));
            const int tile_size = std::min(FromDIP(44), size.y - FromDIP(10));
            const wxRect icon_tile(FromDIP(6), (size.y - tile_size) / 2, tile_size, tile_size);
            gc->DrawRoundedRectangle(icon_tile.x, icon_tile.y, icon_tile.width, icon_tile.height, FromDIP(9));
            const wxImage icon_image = resource_image("redesign_skill_emoji.png");
            if (icon_image.IsOk()) {
                const int icon_size = FromDIP(24);
                const wxBitmap icon(icon_image.Scale(icon_size, icon_size, wxIMAGE_QUALITY_HIGH));
                dc.DrawBitmap(icon, icon_tile.x + (icon_tile.width - icon.GetWidth()) / 2,
                              icon_tile.y + (icon_tile.height - icon.GetHeight()) / 2, true);
            }
            text_x = icon_tile.GetRight() + FromDIP(12);
        }

        dc.SetFont(GetFont());
        dc.SetTextForeground(active ? primary_text_colour() : wxColour(255, 255, 255, 82));
        if (m_selection >= 0 && m_selection < static_cast<int>(m_choices.size())) {
            const wxSize extent = dc.GetTextExtent(m_choices[m_selection]);
            dc.DrawText(m_choices[m_selection], text_x, (size.y - extent.y) / 2);
            if (!m_status_caption.empty()) {
                const wxSize badge_size = provider_status_size(this, m_status_caption, m_status_ready);
                paint_provider_status(dc, *gc, this,
                    wxPoint(text_x + extent.x + FromDIP(12), (size.y - badge_size.y) / 2),
                    m_status_caption, m_status_ready);
            }
        }

        const int arrow_x = size.x - FromDIP(20);
        const int centre_y = size.y / 2;
        dc.SetPen(wxPen(active ? secondary_text_colour() : wxColour(255, 255, 255, 70),
                        std::max(1, FromDIP(1))));
        dc.DrawLine(arrow_x - FromDIP(4), centre_y - FromDIP(2), arrow_x, centre_y + FromDIP(2));
        dc.DrawLine(arrow_x, centre_y + FromDIP(2), arrow_x + FromDIP(4), centre_y - FromDIP(2));
    }

    void toggle_popup();
    void dismiss_popup();
    void select_from_popup(int selection);

    wxArrayString m_choices;
    wxString m_status_caption;
    bool m_status_ready { false };
    SelectionChanged m_on_selection;
    int m_selection { 0 };
    StylePickerPopup* m_popup { nullptr };
    bool m_show_icon { false };
    bool m_interactive { true };
    bool m_hovered { false };
    bool m_pressed { false };
    int m_height { 48 };

    friend class StylePickerPopup;
};

class StylePickerPopup final : public wxPopupTransientWindow {
public:
    StylePickerPopup(StylePicker* owner, const wxArrayString& choices)
        : wxPopupTransientWindow(owner, wxBORDER_NONE)
        , m_owner(owner)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(wxColour(38, 38, 38));
        auto* content = new wxBoxSizer(wxVERTICAL);
        content->AddSpacer(owner->FromDIP(10));
        for (std::size_t index = 0; index < choices.size(); ++index) {
            auto* row = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxSize(-1, owner->FromDIP(41)));
            row->SetMinSize(wxSize(-1, owner->FromDIP(41)));
            const bool selected = static_cast<int>(index) == m_owner->selection();
            const wxColour row_face = selected ? wxColour(56, 52, 39) : wxColour(38, 38, 38);
            row->SetBackgroundColour(row_face);
            auto* row_sizer = new wxBoxSizer(wxHORIZONTAL);
            auto* row_label = new wxStaticText(row, wxID_ANY, choices[index], wxDefaultPosition, wxDefaultSize,
                                               wxALIGN_CENTER_VERTICAL);
            row_label->SetBackgroundColour(row_face);
            style_text(row_label, selected ? accent_colour() : primary_text_colour(), 10);
            const bool show_status = selected && !owner->m_status_caption.empty();
            row_sizer->Add(row_label, show_status ? 0 : 1, wxALIGN_CENTER_VERTICAL | wxLEFT, owner->FromDIP(16));
            wxPanel* badge = nullptr;
            if (show_status) {
                badge = new wxPanel(row, wxID_ANY, wxDefaultPosition,
                                    provider_status_size(owner, owner->m_status_caption, owner->m_status_ready));
                badge->SetBackgroundStyle(wxBG_STYLE_PAINT);
                badge->SetBackgroundColour(row_face);
                badge->SetFont(owner->GetFont());
                badge->Bind(wxEVT_PAINT, [badge, caption = owner->m_status_caption,
                                        ready = owner->m_status_ready](wxPaintEvent&) {
                    ClientBufferedPaintDC dc(badge);
                    dc.SetBackground(wxBrush(badge->GetBackgroundColour()));
                    dc.Clear();
                    auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
                    if (gc) paint_provider_status(dc, *gc, badge, wxPoint(0, 0), caption, ready);
                });
                const int selection = static_cast<int>(index);
                badge->Bind(wxEVT_LEFT_UP, [this, selection](wxMouseEvent&) { choose(selection); });
                row_sizer->Add(badge, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, owner->FromDIP(12));
            }
            row->SetSizer(row_sizer);
            const int selection = static_cast<int>(index);
            row->Bind(wxEVT_LEFT_UP, [this, selection](wxMouseEvent&) { choose(selection); });
            row_label->Bind(wxEVT_LEFT_UP, [this, selection](wxMouseEvent&) { choose(selection); });
            auto set_hover = [row, row_label, badge, selected](bool hover) {
                const wxColour face = hover ? wxColour(53, 53, 57) :
                                      selected ? wxColour(56, 52, 39) : wxColour(38, 38, 38);
                row->SetBackgroundColour(face);
                row_label->SetBackgroundColour(face);
                row->Refresh();
                row_label->Refresh();
                if (badge) {
                    badge->SetBackgroundColour(face);
                    badge->Refresh();
                }
            };
            row->Bind(wxEVT_ENTER_WINDOW, [set_hover](wxMouseEvent& event) { set_hover(true); event.Skip(); });
            row->Bind(wxEVT_LEAVE_WINDOW, [set_hover](wxMouseEvent& event) { set_hover(false); event.Skip(); });
            row_label->Bind(wxEVT_ENTER_WINDOW, [set_hover](wxMouseEvent& event) { set_hover(true); event.Skip(); });
            row_label->Bind(wxEVT_LEAVE_WINDOW, [set_hover](wxMouseEvent& event) { set_hover(false); event.Skip(); });
            if (badge) {
                badge->Bind(wxEVT_ENTER_WINDOW, [set_hover](wxMouseEvent& event) { set_hover(true); event.Skip(); });
                badge->Bind(wxEVT_LEAVE_WINDOW, [set_hover](wxMouseEvent& event) { set_hover(false); event.Skip(); });
            }
            content->Add(row, 0, wxEXPAND);
        }
        content->AddSpacer(owner->FromDIP(10));
        SetSizer(content);
        SetSize(wxSize(owner->GetSize().x,
                       owner->FromDIP(20 + static_cast<int>(choices.size()) * 41)));
        Bind(wxEVT_PAINT, [this, owner](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(wxColour(38, 38, 38)));
            dc.Clear();
            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc)
                return;
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(38, 38, 38)));
            const wxSize size = GetClientSize();
            gc->DrawRoundedRectangle(0, 0, size.x, size.y, owner->FromDIP(12));
        });
    }

private:
    void choose(int selection)
    {
        // The selection callback may replace the choices and destroy this popup.
        auto* owner = m_owner;
        Dismiss();
        owner->select_from_popup(selection);
    }

    StylePicker* m_owner;
};

void StylePicker::toggle_popup()
{
    if (m_popup != nullptr) {
        if (m_popup->IsShown()) {
            m_popup->Dismiss();
            return;
        }
        m_popup->Destroy();
        m_popup = nullptr;
    }

    m_popup = new StylePickerPopup(this, m_choices);
    const wxPoint position = ClientToScreen(wxPoint(0, GetClientSize().y + FromDIP(12)));
    m_popup->Position(position, wxSize(0, 0));
    m_popup->Popup(this);
}

void StylePicker::select_from_popup(int selection)
{
    set_selection(selection);
}

void StylePicker::set_choices(wxArrayString choices, int selection)
{
    if (m_choices != choices && m_popup != nullptr) {
        m_popup->Destroy();
        m_popup = nullptr;
    }
    m_choices = std::move(choices);
    if (m_choices.empty())
        m_selection = -1;
    else
        m_selection = std::clamp(selection, 0, static_cast<int>(m_choices.size()) - 1);
    Refresh();
}

void StylePicker::set_status(const wxString& caption, bool ready)
{
    if (m_status_caption == caption && m_status_ready == ready) return;
    if (m_popup != nullptr) {
        m_popup->Destroy();
        m_popup = nullptr;
    }
    m_status_caption = caption;
    m_status_ready = ready;
    Refresh();
}

void StylePicker::dismiss_popup()
{
    if (m_popup != nullptr && m_popup->IsShown())
        m_popup->Dismiss();
}

class FlowArrow final : public RedesignPaintPanel {
public:
    explicit FlowArrow(wxWindow* parent)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(parent->FromDIP(93), parent->FromDIP(259)))
        , m_bitmap(resource_bitmap(parent, "redesign_flow_arrow_right.png", wxSize(93, 93)))
    {
        SetMinSize(wxSize(FromDIP(93), FromDIP(259)));
        SetMaxSize(wxSize(FromDIP(93), FromDIP(259)));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(flow_background_colour());
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(flow_background_colour()));
            dc.Clear();
            if (m_bitmap.IsOk())
                dc.DrawBitmap(m_bitmap, (GetClientSize().x - m_bitmap.GetLogicalWidth()) / 2,
                              FromDIP(56), true);
        });
    }

private:
    wxBitmap m_bitmap;
};

class FlowPromptCard final : public RedesignPaintPanel {
public:
    explicit FlowPromptCard(wxWindow* parent)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(parent->FromDIP(276), parent->FromDIP(160)))
    {
        SetMinSize(wxSize(FromDIP(276), FromDIP(160)));
        SetMaxSize(wxSize(FromDIP(276), FromDIP(160)));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(wxColour(32, 32, 35));

        auto* content = new wxBoxSizer(wxVERTICAL);
        SetSizer(content);
        auto* sample = label(this, "生成一只可爱的小怪兽手办。", 11);
        style_text(sample, wxColour(166, 166, 167), 11);
        content->Add(sample, 0, wxALL, FromDIP(12));
        content->AddStretchSpacer(1);
        auto* count = label(this, "13/800", 11);
        style_text(count, wxColour(166, 166, 167), 11);
        content->Add(count, 0, wxALIGN_RIGHT | wxRIGHT | wxBOTTOM, FromDIP(12));

        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(wxColour(32, 32, 35)));
            dc.Clear();
            dc.SetPen(wxPen(wxColour(98, 98, 101), FromDIP(1), wxPENSTYLE_SHORT_DASH));
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            const wxSize size = GetClientSize();
            dc.DrawRoundedRectangle(0, 0, size.x - 1, size.y - 1, FromDIP(12));
        });
    }
};

class FlowCardImage final : public RedesignPaintPanel {
public:
    FlowCardImage(wxWindow* parent, wxImage image, double rotation_degrees = 0.0,
                  double scale_x = 1.0, double scale_y = 1.0)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(parent->FromDIP(139), parent->FromDIP(177)))
        , m_image(std::move(image)), m_rotation_degrees(rotation_degrees)
        , m_scale_x(scale_x), m_scale_y(scale_y)
    {
        const wxSize size(FromDIP(139), FromDIP(177));
        SetMinSize(size);
        SetMaxSize(size);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(flow_background_colour());
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(flow_background_colour()));
            dc.Clear();
            const wxSize size = GetClientSize();
            if (!m_image.IsOk() || size.x <= 0 || size.y <= 0)
                return;
            const wxSize bitmap_size(
                std::max(1, static_cast<int>(std::round(size.x * m_scale_x))),
                std::max(1, static_cast<int>(std::round(size.y * m_scale_y))));
            const wxImage scaled = m_image.Scale(bitmap_size.x, bitmap_size.y, wxIMAGE_QUALITY_HIGH);
            const wxBitmap bitmap(scaled);
            if (std::abs(m_rotation_degrees) < 0.001) {
                dc.DrawBitmap(bitmap, 0, 0, true);
                return;
            }

            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc) {
                dc.DrawBitmap(bitmap, 0, 0, true);
                return;
            }
            gc->Translate(size.x / 2.0, size.y / 2.0);
            gc->Rotate(m_rotation_degrees * M_PI / 180.0);
            gc->DrawBitmap(bitmap, -bitmap_size.x / 2.0, -bitmap_size.y / 2.0,
                           bitmap_size.x, bitmap_size.y);
        });
    }

private:
    wxImage m_image;
    double m_rotation_degrees { 0.0 };
    double m_scale_x { 1.0 };
    double m_scale_y { 1.0 };
};

class FlowCompositeImage final : public RedesignPaintPanel {
public:
    FlowCompositeImage(wxWindow* parent, wxImage rear, wxImage front)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(parent->FromDIP(208), parent->FromDIP(167)))
        , m_rear(std::move(rear)), m_front(std::move(front))
    {
        const wxSize size(FromDIP(208), FromDIP(167));
        SetMinSize(size);
        SetMaxSize(size);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(flow_background_colour());
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(flow_background_colour()));
            dc.Clear();
            const wxSize size = GetClientSize();
            if (!m_rear.IsOk() || !m_front.IsOk() || size.x <= 0 || size.y <= 0)
                return;

            const wxImage rear = m_rear.Scale(FromDIP(126), FromDIP(145), wxIMAGE_QUALITY_HIGH);
            const wxImage front = m_front.Scale(FromDIP(146), FromDIP(167), wxIMAGE_QUALITY_HIGH);
            dc.DrawBitmap(wxBitmap(rear), 0, FromDIP(11), true);
            dc.DrawBitmap(wxBitmap(front), FromDIP(62), 0, true);
        });
    }

private:
    wxImage m_rear, m_front;
};

}

static void bind_upload_activation(wxWindow* window, std::function<void(wxMouseEvent&)> activate)
{
    auto pressed = std::make_shared<bool>(false);
    window->Bind(wxEVT_LEFT_DOWN, [pressed](wxMouseEvent& event) {
        *pressed = true;
        event.Skip();
    });
    window->Bind(wxEVT_LEAVE_WINDOW, [pressed](wxMouseEvent& event) {
        *pressed = false;
        event.Skip();
    });
    window->Bind(wxEVT_LEFT_UP, [pressed, activate = std::move(activate)](wxMouseEvent& event) {
        // The native model chooser can close between a mouse press and release.
        if (std::exchange(*pressed, false)) activate(event);
    });
}

// Draw image and badge in one control, avoiding native sibling overlap and square button chrome.
class UploadThumbnail final : public RedesignPaintPanel
{
public:
    UploadThumbnail(wxWindow* parent, std::function<void()> remove, std::function<void()> choose, int extent = 150)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(parent->FromDIP(extent), parent->FromDIP(extent)))
        , m_remove(std::move(remove)), m_choose(std::move(choose))
    {
        SetMinSize(wxSize(FromDIP(extent), FromDIP(extent)));
        SetBackgroundColour(parent->GetBackgroundColour());
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
            if (!m_bitmap.IsOk()) return;
            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc) return;
            const wxRect rect = image_rect();
            gc->DrawBitmap(m_bitmap, rect.x, rect.y, rect.width, rect.height);
            const wxPoint centre = close_centre(rect);
            const int radius = FromDIP(7);
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(139, 139, 142)));
            gc->DrawEllipse(centre.x - radius, centre.y - radius, 2 * radius, 2 * radius);
            gc->SetPen(wxPen(*wxWHITE, std::max(1, FromDIP(1))));
            const int arm = std::max(1, FromDIP(2));
            gc->StrokeLine(centre.x - arm, centre.y - arm, centre.x + arm, centre.y + arm);
            gc->StrokeLine(centre.x + arm, centre.y - arm, centre.x - arm, centre.y + arm);
        });
        bind_upload_activation(this, [this](wxMouseEvent& event) {
            const wxPoint centre = close_centre(image_rect());
            const int radius = FromDIP(11);
            const int dx = event.GetX() - centre.x, dy = event.GetY() - centre.y;
            if (dx * dx + dy * dy <= radius * radius) m_remove();
            else m_choose();
        });
    }

    void SetBitmap(const wxBitmap& bitmap) { m_bitmap = bitmap; Refresh(); }

private:
    wxRect image_rect() const
    {
        const wxSize size = GetClientSize(), bitmap_size = m_bitmap.GetSize();
        return wxRect((size.x - bitmap_size.x) / 2, (size.y - bitmap_size.y) / 2,
                      bitmap_size.x, bitmap_size.y);
    }
    wxPoint close_centre(const wxRect& rect) const
    {
        return wxPoint(rect.GetRight() - FromDIP(3), rect.GetTop() + FromDIP(4));
    }
    wxBitmap m_bitmap;
    std::function<void()> m_remove, m_choose;
};

class ImagePreview final : public RedesignPaintPanel
{
public:
    enum class PlaceholderMode { Idle, Generating, Error, Stopped };

    ImagePreview(wxWindow* parent, const wxString& placeholder)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxTAB_TRAVERSAL | wxFULL_REPAINT_ON_RESIZE)
        , m_placeholder(placeholder)
        , m_animation_timer(this)
    {
        paint_owns_background();
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(background_colour());
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            Refresh(false);
            event.Skip();
        });
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
            synchronize_animation();
            if (!m_animation_timer.IsRunning())
                return;
            m_spinner_frame = m_model_generating
                ? static_cast<int>(m_starfield_clock.elapsed(monotonic_seconds()) / 0.09) % 12
                : (m_spinner_frame + 1) % 12;
            Refresh(false);
        }, m_animation_timer.GetId());
        // Parent page visibility changes do not always send Show to the child.
        // Weak references also make these ancestor bindings safe during teardown.
        wxWeakRef<ImagePreview> weak(this);
        auto refresh_animation = [weak] {
            if (weak) weak->CallAfter([weak] {
                if (weak) weak->synchronize_animation();
            });
        };
        for (auto* ancestor = static_cast<wxWindow*>(this); ancestor != nullptr; ancestor = ancestor->GetParent()) {
            ancestor->Bind(wxEVT_SHOW, [refresh_animation](wxShowEvent& event) {
                event.Skip();
                refresh_animation();
            });
        }
        if (auto* top = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow)) {
            top->Bind(wxEVT_ICONIZE, [refresh_animation](wxIconizeEvent& event) {
                event.Skip();
                refresh_animation();
            });
        }
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            ++m_paint_count;
            dc.SetBackground(wxBrush(background_colour()));
            dc.Clear();
            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc) return;
            const wxSize size = GetClientSize();
            if (size.x <= 0 || size.y <= 0)
                return;
            const bool generating = m_placeholder_mode == PlaceholderMode::Generating;
            const wxColour face = m_placeholder_mode == PlaceholderMode::Error ? wxColour(48, 34, 36) :
                                  m_placeholder_mode == PlaceholderMode::Stopped ? wxColour(43, 43, 47) :
                                  control_colour();
            const wxColour foreground = generating ? wxColour(255, 255, 255) :
                                        m_placeholder_mode == PlaceholderMode::Error ? wxColour(237, 174, 176) :
                                        secondary_text_colour();
            gc->SetBrush(wxBrush(face));
            gc->SetPen(wxPen(wxColour(255, 255, 255, 32),
                             std::max(1, FromDIP(1))));
            gc->DrawRoundedRectangle(FromDIP(1), FromDIP(1), size.x - FromDIP(2), size.y - FromDIP(2), FromDIP(11));
            if (m_bitmap.IsOk()) {
                gc->DrawBitmap(m_bitmap, (size.x - m_bitmap.GetWidth()) / 2,
                               (size.y - m_bitmap.GetHeight()) / 2,
                               m_bitmap.GetWidth(), m_bitmap.GetHeight());
                return;
            }
            if (m_model_generating) {
                draw_model_progress(dc, *gc, size);
                return;
            }
            dc.SetFont(GetFont());
            dc.SetTextForeground(foreground);
            wxString placeholder = m_placeholder;
            if (generating && m_design_wait.active())
                placeholder += "\n" + m_design_wait.message(monotonic_seconds());
            wxString wrapped;
            Label::split_lines(dc, std::max(1, size.x - FromDIP(48)), placeholder, wrapped);
            placeholder = std::move(wrapped);
            const wxSize extent = dc.GetMultiLineTextExtent(placeholder);
            int text_y = (size.y - extent.y) / 2;
            if (generating) {
                const double pi = std::acos(-1.0);
                const int radius = FromDIP(20);
                const double start = (m_spinner_frame * 30.0 - 90.0) * pi / 180.0;
                auto path = gc->CreatePath();
                path.AddArc(size.x / 2.0, size.y / 2.0 - FromDIP(28), radius,
                            start, start + pi * 1.45, false);
                gc->SetPen(wxPen(wxColour(255, 255, 255), std::max(2, FromDIP(3))));
                gc->StrokePath(path);
                text_y += FromDIP(28);
            }
            dc.DrawLabel(placeholder, wxRect(0, text_y, size.x, extent.y), wxALIGN_CENTER_HORIZONTAL);
        });
        style_text(this, secondary_text_colour(), 10);
    }

    void SetBitmap(const wxBitmap& bitmap)
    {
        m_design_wait.clear();
        m_model_generating = false;
        m_bitmap = bitmap;
        m_placeholder_mode = PlaceholderMode::Idle;
        synchronize_animation();
        Refresh();
    }

    void SetPlaceholder(const wxString& placeholder, PlaceholderMode mode)
    {
        const bool was_model_generating = m_model_generating;
        m_model_generating = false;
        if (!was_model_generating && !m_bitmap.IsOk() && m_placeholder == placeholder && m_placeholder_mode == mode)
            return;
        m_bitmap = wxNullBitmap;
        m_placeholder = placeholder;
        m_placeholder_mode = mode;
        SetName(placeholder);
        if (mode != PlaceholderMode::Generating)
            m_spinner_frame = 0;
        synchronize_animation();
        Refresh(false);
    }

    // Opt in only for the model page; 2D previews keep their existing spinner
    // and elapsed-time presentation.
    void SetModelGenerationProgress(const wxString& status, int progress)
    {
        if (m_model_generating && m_model_status == status && m_model_progress == progress) return;
        ++m_progress_updates;
        // Do not go through SetPlaceholder: repeated progress updates must not
        // leave model mode and reset the independent animation clock.
        m_bitmap = wxNullBitmap;
        m_placeholder = text("正在生成3D模型...");
        m_placeholder_mode = PlaceholderMode::Generating;
        m_model_generating = true;
        m_model_status = status;
        m_model_progress = progress;
        synchronize_animation();
        SetName(m_placeholder + "\n" + status + "\n" +
            (progress >= 0 ? wxString::Format("%d%%", progress) : text("处理中")));
        Refresh(false);
    }

    void SetDesignTiming(const std::string& job_id, double elapsed, double estimate)
    {
        m_design_wait.synchronize(job_id, elapsed, estimate, monotonic_seconds());
    }
    void ClearDesignTiming() { m_design_wait.clear(); }

private:
    void synchronize_animation()
    {
        const auto* top = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
        const bool visible = IsShownOnScreen() && (top == nullptr || !top->IsIconized());
        const bool generating = m_placeholder_mode == PlaceholderMode::Generating && !m_bitmap.IsOk();
        m_starfield_clock.synchronize(m_model_generating && generating, visible, monotonic_seconds());
        // Keep the existing 2D spinner cadence. Only 3D uses a visible 24 FPS
        // starfield; its timer stops while the page is hidden or minimized.
        const bool animate = generating && (!m_model_generating || visible);
        const int interval = m_model_generating ? 42 : 90;
        if (animate) {
            if (!m_animation_timer.IsRunning() || m_animation_interval != interval) {
                m_animation_interval = interval;
                m_animation_timer.Start(interval);
            }
        } else {
            if (m_animation_timer.IsRunning() && m_progress_updates && std::getenv("ORCASLICER_UI_LATENCY_TRACE"))
                BOOST_LOG_TRIVIAL(info) << "UiModelProgress: paints=" << m_paint_count
                    << ", erases=" << background_erase_count() << ", progress_updates=" << m_progress_updates;
            m_animation_timer.Stop();
        }
    }

    void draw_model_progress(wxDC& dc, wxGraphicsContext& gc, const wxSize& size)
    {
        const int text_width = std::max(1, std::min(FromDIP(480), size.x - FromDIP(48)));
        wxFont title_font = GetFont();
        title_font.SetPointSize(model_details_heading_point_size);
        title_font.SetWeight(wxFONTWEIGHT_BOLD);
        wxFont detail_font = GetFont();
        detail_font.SetPointSize(11);
        wxString title, status;
        dc.SetFont(title_font);
        const wxSize title_size = Label::split_lines(dc, text_width, m_placeholder, title);
        dc.SetFont(detail_font);
        const wxSize status_size = Label::split_lines(dc, text_width, m_model_status, status);
        const wxString percentage = m_model_progress >= 0
            ? wxString::Format("%d%%", m_model_progress) : text("处理中");
        // Reserve a stable number column, including the unknown-progress label.
        const int number_width = std::max(dc.GetTextExtent("100%").x, dc.GetTextExtent(text("处理中")).x);
        const int row_height = std::max(dc.GetCharHeight(), FromDIP(8));
        const int number_gap = FromDIP(12);
        // Center the bar itself. Reserve matching side margins so the label
        // attached to its right still fits when the viewport is narrow.
        const int bar_width = std::max(1, std::min(FromDIP(280),
            size.x - FromDIP(48) - 2 * (number_width + number_gap)));
        const int title_gap = FromDIP(12), progress_gap = FromDIP(20);
        const int total_height = title_size.y + title_gap + status_size.y + progress_gap + row_height;
        const int top = (size.y - total_height) / 2;
        const int text_left = (size.x - text_width) / 2;
        const wxRect quiet_area(text_left - FromDIP(12), top - FromDIP(12),
                                 text_width + FromDIP(24), total_height + FromDIP(24));
        draw_model_generation_starfield(gc, m_starfield, m_starfield_clock.elapsed(monotonic_seconds()),
                                         size, quiet_area, double(FromDIP(100)) / 100.0);
        dc.SetFont(title_font);
        dc.SetTextForeground(primary_text_colour());
        dc.DrawLabel(title, wxRect(text_left, top, text_width, title_size.y), wxALIGN_CENTER_HORIZONTAL);
        dc.SetFont(detail_font);
        dc.SetTextForeground(secondary_text_colour());
        dc.DrawLabel(status, wxRect(text_left, top + title_size.y + title_gap, text_width, status_size.y),
                     wxALIGN_CENTER_HORIZONTAL);
        const int bar_left = (size.x - bar_width) / 2;
        const int row_top = top + total_height - row_height;
        const int bar_height = FromDIP(6);
        const int bar_top = row_top + (row_height - bar_height) / 2;
        gc.SetPen(*wxTRANSPARENT_PEN);
        gc.SetBrush(wxBrush(wxColour(73, 73, 78)));
        gc.DrawRoundedRectangle(bar_left, bar_top, bar_width, bar_height, bar_height / 2.0);
        gc.SetBrush(wxBrush(accent_colour()));
        if (m_model_progress >= 0) {
            const double filled = bar_width * std::clamp(m_model_progress, 0, 100) / 100.0;
            if (filled > 0)
                gc.DrawRoundedRectangle(bar_left, bar_top, filled, bar_height,
                                        std::min(filled, double(bar_height)) / 2.0);
        } else {
            // Animate activity without inventing a numerical completion value.
            const double segment = bar_width / 4.0;
            const double offset = (bar_width - segment) * (1.0 - std::cos(m_spinner_frame * std::acos(-1.0) / 6.0)) / 2.0;
            gc.DrawRoundedRectangle(bar_left + offset, bar_top, segment, bar_height, bar_height / 2.0);
        }
        dc.SetTextForeground(primary_text_colour());
        dc.DrawLabel(percentage, wxRect(bar_left + bar_width + number_gap, row_top, number_width, row_height),
                     wxALIGN_LEFT | wxALIGN_CENTER_VERTICAL);
    }

    static double monotonic_seconds()
    {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    ModelGenerationPresentation::DesignGenerationWait m_design_wait;
    wxBitmap m_bitmap;
    wxString m_placeholder;
    wxTimer m_animation_timer;
    ModelGenerationStarfield m_starfield;
    ModelGenerationAnimationClock m_starfield_clock;
    int m_animation_interval {0};
    PlaceholderMode m_placeholder_mode { PlaceholderMode::Idle };
    bool m_model_generating { false };
    wxString m_model_status;
    int m_model_progress { -1 };
    int m_spinner_frame { 0 };
    std::uint64_t m_paint_count {0}, m_progress_updates {0};
};

#ifdef __WXMSW__
class RedesignPageFade final : public wxEvtHandler {
public:
    explicit RedesignPageFade(wxWindow& owner) : m_timer(this)
    {
        const auto instance = ::GetModuleHandleW(nullptr);
        static const ATOM window_class = [instance] {
            WNDCLASSW definition {};
            definition.hInstance = instance;
            definition.lpfnWndProc = paint_surface;
            definition.lpszClassName = L"HonorForge.PageFade";
            return ::RegisterClassW(&definition);
        }();
        if (window_class) {
            m_window = ::CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                MAKEINTATOM(window_class), L"", WS_POPUP, 0, 0, 0, 0, owner.GetHandle(), nullptr, instance, nullptr);
        }
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { tick(); }, m_timer.GetId());
    }

    ~RedesignPageFade() override
    {
        stop();
        if (m_window) ::DestroyWindow(m_window);
    }

    void show(wxWindow& page, wxWindow* reserved_viewport, RedesignPageTransition::Token token)
    {
        stop();
        if (!m_window || !navigation_motion_enabled()) return;
        const auto bounds = page.GetScreenRect();
        if (bounds.IsEmpty()) return;
        wxRegion region(0, 0, bounds.width, bounds.height);
        exclude_viewports(page, bounds, region);
        if (reserved_viewport) exclude_viewport(*reserved_viewport, bounds, region);
        if (region.IsEmpty()) return;

        auto shape = ::CreateRectRgn(0, 0, 0, 0);
        if (!shape) return;
        if (::CombineRgn(shape, reinterpret_cast<HRGN>(region.GetHRGN()), nullptr, RGN_COPY) == ERROR ||
            !::SetWindowRgn(m_window, shape, FALSE)) {
            ::DeleteObject(shape);
            return;
        }
        if (!::SetLayeredWindowAttributes(m_window, 0, initial_alpha, LWA_ALPHA) ||
            !::SetWindowPos(m_window, HWND_TOP, bounds.x, bounds.y, bounds.width, bounds.height,
                SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW))
            return;
        m_started = Clock::now();
        m_token = token;
        if (!m_timer.Start(16)) {
            ::ShowWindow(m_window, SW_HIDE);
            return;
        }
        log("started");
    }

    void stop(const char* stage = "cancelled")
    {
        if (!m_timer.IsRunning()) return;
        m_timer.Stop();
        ::ShowWindow(m_window, SW_HIDE);
        log(stage);
    }

private:
    using Clock = std::chrono::steady_clock;
    static constexpr auto duration = std::chrono::milliseconds(120);
    static constexpr BYTE initial_alpha = 38;

    static void fill(HDC dc, const RECT& area)
    {
        const auto colour = RedesignTheme::background_colour();
        ::SetDCBrushColor(dc, RGB(colour.Red(), colour.Green(), colour.Blue()));
        ::FillRect(dc, &area, static_cast<HBRUSH>(::GetStockObject(DC_BRUSH)));
    }

    static LRESULT CALLBACK paint_surface(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
    {
        if (message == WM_NCHITTEST) return HTTRANSPARENT;
        if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (message == WM_PAINT) {
            PAINTSTRUCT paint {};
            if (const auto dc = ::BeginPaint(hwnd, &paint)) fill(dc, paint.rcPaint);
            ::EndPaint(hwnd, &paint);
            return 0;
        }
        if ((message == WM_ERASEBKGND || message == WM_PRINTCLIENT) && wparam) {
            RECT area {};
            ::GetClientRect(hwnd, &area);
            fill(reinterpret_cast<HDC>(wparam), area);
            return message == WM_ERASEBKGND ? 1 : 0;
        }
        return ::DefWindowProcW(hwnd, message, wparam, lparam);
    }

    static void exclude_viewport(wxWindow& viewport, const wxRect& bounds, wxRegion& region)
    {
        auto rect = viewport.GetScreenRect();
        rect.Intersect(bounds);
        if (rect.IsEmpty()) return;
        rect.Offset(-bounds.GetPosition());
        region.Subtract(rect);
    }

    static void exclude_viewports(wxWindow& parent, const wxRect& bounds, wxRegion& region)
    {
        for (auto* child : parent.GetChildren()) {
            if (child->IsTopLevel() || !child->IsShown()) continue;
            if (dynamic_cast<wxGLCanvas*>(child))
                exclude_viewport(*child, bounds, region);
            else exclude_viewports(*child, bounds, region);
        }
    }

    void tick()
    {
        const auto elapsed = Clock::now() - m_started;
        if (elapsed >= duration) return stop("settled");
        if (!navigation_motion_enabled()) return stop();
        const auto remaining = std::chrono::duration<double>(duration - elapsed) / duration;
        if (!::SetLayeredWindowAttributes(m_window, 0, static_cast<BYTE>(initial_alpha * remaining), LWA_ALPHA))
            stop();
    }

    void log(const char* stage)
    {
        DiagnosticStageTimer("ORCASLICER_UI_LATENCY_TRACE", "WorkspacePageFade", std::to_string(m_token), m_started)(stage);
    }

    HWND m_window {nullptr};
    wxTimer m_timer;
    Clock::time_point m_started;
    RedesignPageTransition::Token m_token {0};
};
#endif

wxPanel* RedesignShell::create_slicing_recommendation_source(wxWindow* parent)
{
    auto* picker = new StylePicker(parent, {_L("本地智能推荐"), _L("云端 AI 推荐")},
        [this](int selection) { on_slicing_recommendation_source_changed(selection); }, false, 32);
    picker->SetMinSize(FromDIP(wxSize(164, 32)));
    picker->SetName("slicing-recommendation-source");
    return picker;
}

void RedesignShell::set_slicing_recommendation_source_selection(int selection)
{
    if (m_slice_recommendation_source)
        static_cast<StylePicker*>(m_slice_recommendation_source)->set_selection(selection, false);
}

RedesignShell::RedesignShell(wxWindow* parent, ModelGenerationFeatureHost* model_generation_host, Plater* plater,
                             AITextFeatureHost* text_feature_host)
    : wxPanel(parent)
    , m_sizer(new wxBoxSizer(wxVERTICAL))
    , m_workbench_transition_timer(this)
    , m_preview_resize_timer(this)
    , m_model_generation_host(model_generation_host)
    , m_text_feature_host(text_feature_host)
{
    m_plater = plater;
    SetBackgroundColour(background_colour());
    SetBackgroundStyle(wxBG_STYLE_ERASE);
    SetSizer(m_sizer);
#ifdef __WXMSW__
    wxString fade;
    if (wxGetEnv("ORCASLICER_UI_PAGE_EXIT_FADE", &fade) && fade == "1")
        m_page_fade = std::make_unique<RedesignPageFade>(*wxGetTopLevelParent(this));
#endif
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) { update_preview_bitmap(); }, m_preview_resize_timer.GetId());
    Bind(wxEVT_TIMER, &RedesignShell::update_workbench_presentation, this, m_workbench_transition_timer.GetId());
    build_image_workspace();
    configure_page_lifecycle();
    connect_model_generation_host();
    build_model_workflow();
    Bind(wxEVT_IDLE, &RedesignShell::prewarm_workspace_pages, this);
    m_content_host->Bind(wxEVT_SIZE, [](wxSizeEvent& event) {
        event.Skip();
        wxWakeUpIdle();
    });
    m_account_started = true;
    m_account_workspace->start();
}

RedesignShell::~RedesignShell()
{
    cancel_page_fade();
    Presentation::background_tasks().remove_shutdown_hook(this);
    m_surface_refresh.stop();
    m_design_image_scope.cancel();
    m_page_coordinator.dispose();
    if (m_advanced_workspace) m_advanced_workspace->shutdown();
    if (m_advanced_host) m_advanced_host->shutdown();
    cancel_prompt_polish(true);
    if (m_text_availability_request)
        m_text_availability_request->cancel();
    if (m_print_page != nullptr)
        m_print_page->set_active(false);
    disconnect_model_generation_host();
}

void RedesignShell::configure_page_lifecycle()
{
    Presentation::background_tasks().on_shutdown(this, [this] {
        m_presentation_stopping = true;
        m_surface_refresh.stop();
        m_design_image_scope.cancel();
        m_preview_resize_timer.Stop(); m_workbench_transition_timer.Stop();
        if (m_smart_generation_view) m_smart_generation_view->shutdown();
        if (m_generation_toast) m_generation_toast->dismiss();
        if (m_advanced_workspace) m_advanced_workspace->shutdown();
        if (m_advanced_host) m_advanced_host->shutdown();
        cancel_prompt_polish(true);
        if (m_text_availability_request) m_text_availability_request->cancel();
    });
    using Adapter = RedesignPageCoordinator::Adapter;
    using Dirty = Presentation::Dirty;
    m_surface_refresh.configure([this] {
        auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
        return IsShownOnScreen() && (!owner || !owner->IsIconized());
    }, [this](Dirty flags) { commit_active_page(flags); }, "shell");
    for (const auto page : {Page::Assets, Page::Image, Page::Print, Page::Account}) {
        Adapter adapter;
        if (page == Page::Assets) {
            adapter.presented = [this] { if (m_assets_workspace) m_assets_workspace->set_presented(true); };
            adapter.hidden = [this] { if (m_assets_workspace) m_assets_workspace->set_presented(false); };
        }
        if (page == Page::Print) {
            adapter.presented = [this] { if (m_print_page) m_print_page->set_active(true); };
            adapter.hidden = [this] { if (m_print_page) m_print_page->set_active(false); };
        }
        if (page == Page::Image) {
            adapter.presented = [this] { present_image_page(); };
            adapter.hidden = [this] {
                if (m_model_generation_host) m_model_generation_host->set_smart_creation_presented(false);
                if (m_smart_generation_view) m_smart_generation_view->set_presented(false);
                if (m_generation_toast) m_generation_toast->dismiss();
            };
        }
        m_page_coordinator.register_page(page, ModelView::Workbench, false, std::move(adapter));
    }
    m_page_coordinator.register_page(Page::Model, ModelView::Workbench, false, {});
    for (const auto view : {ModelView::Slicing, ModelView::Preview})
        m_page_coordinator.register_page(Page::Slice, view, false, {});
    Adapter advanced;
    advanced.presented = [this] { if (m_advanced_workspace) m_advanced_workspace->set_presented(true); };
    advanced.hidden = [this] {
        if (m_advanced_workspace) m_advanced_workspace->set_presented(false);
        if (m_generation_toast) m_generation_toast->dismiss();
    };
    m_page_coordinator.register_page(Page::Image, ModelView::Workbench, true, std::move(advanced));
    Bind(wxEVT_SHOW, [this](wxShowEvent& event) {
        event.Skip(); if (event.IsShown()) m_surface_refresh.resume();
    });
}

void RedesignShell::disconnect_model_generation_host()
{
    if (m_smart_generation_view) m_smart_generation_view->shutdown();
    if (m_generation_toast) m_generation_toast->dismiss();
    ++m_creation_navigation_epoch;
    if (m_advanced_workspace) m_advanced_workspace->shutdown();
    if (m_advanced_host) m_advanced_host->shutdown();
    update_print_preview(false, false, true);
    // shutdown(), MainFrame's destructor and this panel's destructor share
    // this cleanup. Child windows may already be gone on subsequent calls.
    if (!m_model_generation_host && !m_slicing_host && !m_plater_mount.active()) return;
    mount_custom_process(false);
    m_native_theme.restore();
    m_slice_tools.reset();
    if (m_slice_stats_overlay) { m_slice_stats_overlay->Destroy(); m_slice_stats_overlay=nullptr; }
    if (m_slice_progress_overlay) { m_slice_progress_overlay->Destroy(); m_slice_progress_overlay=nullptr; }
    if (m_slice_camera_loading) { m_slice_camera_loading->Destroy(); m_slice_camera_loading=nullptr; }
    if (m_plater) {
        m_plater->get_view3D_canvas3D()->set_workbench_plate_focus(false);
        m_plater->get_view3D_canvas3D()->set_workbench_plate_callbacks({}, {});
        m_plater->get_preview_canvas3D()->set_workbench_plate_callbacks({}, {});
        m_plater->get_view3D_canvas3D()->show_native_slicing_tools(false);
        m_plater->get_preview_canvas3D()->show_native_slicing_tools(false);
        m_plater->get_view3D_canvas3D()->use_compact_slicing_tools(false);
        m_plater->get_preview_canvas3D()->use_compact_slicing_tools(false);
        m_plater->get_view3D_canvas3D()->suppress_gcode_window(false);
        m_plater->get_preview_canvas3D()->suppress_gcode_window(false);
        m_plater->get_view3D_canvas3D()->use_workbench_appearance(false);
        m_plater->get_preview_canvas3D()->use_workbench_appearance(false);
        if (m_saved_collapse_toolbar) m_plater->get_collapse_toolbar().set_enabled(*m_saved_collapse_toolbar);
    }
    if (auto* frame = dynamic_cast<MainFrame*>(wxGetTopLevelParent(this))) {
        if (frame->topbar()) {
            frame->topbar()->SetSlicingTitlebarMode(false, false);
        }
        frame->mount_native_workspace_tools(nullptr);
    }
    m_workbench_transition_timer.Stop();
    finish_history_loading();
    if (m_history_loading) {
        m_history_loading->Destroy();
        m_history_loading = nullptr;
    }
    if (m_model_generation_host && m_history_open_request)
        m_model_generation_host->finish_history_model_open(true);
    m_history_open_request = 0;
    m_pending_history_open_event.reset();
    m_pending_workbench_outcome.reset();
    if (m_workbench_transition) {
        if (m_model_generation_host) m_model_generation_host->cancel_workbench_presentation();
        m_page_coordinator.transition().rollback(*m_workbench_transition);
        m_workbench_transition.reset();
        restore_workbench_source_page();
    }
    if (m_workbench_transition_cover) {
        m_workbench_transition_cover->Destroy();
        m_workbench_transition_cover = nullptr;
    }
    m_import_timer.Stop();
    m_slice_camera_retry_timer.Stop();
    m_preview_transition_timer.Stop();
    if (m_preview_transition) m_page_coordinator.transition().rollback(*m_preview_transition);
    m_preview_transition.reset();
    m_preview_frame_gate.finish();
    if (m_preview_transition_cover) {
        m_preview_transition_cover->Destroy();
        m_preview_transition_cover = nullptr;
    }
    m_import_in_progress = false;
    m_slice_camera_loading_pending = false;
    m_slice_camera_waiting_for_frame = false;
    if (m_import_session) m_import_session->invalidate();
    rollback_import_target_view();
    if (m_import_transition) m_page_coordinator.transition().rollback(*m_import_transition);
    m_import_transition.reset();
    release_import_source_page();
    if (m_import_loading) {
        if (m_import_activity) m_import_activity->Stop();
        m_import_loading->Hide();
        m_import_loading->Destroy();
        m_import_loading = nullptr;
        m_import_activity = nullptr;
    }
    if (m_import_transition_cover) {
        m_import_transition_cover->Hide();
        m_import_transition_cover->Destroy();
        m_import_transition_cover = nullptr;
    }
    if (m_print_page != nullptr)
        m_print_page->set_active(false);
    if (m_slicing_host) {
        m_slicing_host->set_workbench_listener({});
        m_slicing_host->set_workbench_active(false);
        m_slicing_host = nullptr;
    }
    if (m_plater && m_plater_mount.active()) {
        if (m_print_plater_mount.active()) m_print_plater_mount.restore();
        m_plater_mount.restore();
        m_plater->collapse_sidebar(m_saved_sidebar_collapsed);
        m_plater->Hide();
    }
    if (m_model_generation_host != nullptr) {
        m_model_generation_host->set_creation_workflow_listener({});
        m_model_generation_host->set_import_navigation_guard({});
        m_model_generation_host->set_creation_history_sidebar(nullptr);
        m_model_generation_host->set_workbench_presented(false);
        m_model_generation_host->set_workbench_listener({});
        m_model_generation_host->set_workbench_return_to_design_handler({});
        m_model_generation_host->set_workbench_import_handler({});
        m_model_generation_host->unmount_workbench();
        m_model_generation_host->set_history_navigation_handler({});
        m_model_generation_host->set_history_model_open_handler({});
        m_model_generation_host->unmount_assets();
        m_model_generation_host->set_state_listener({});
        m_model_generation_host = nullptr;
    }
}

void RedesignShell::set_service_status(AIServiceStatus status)
{
    m_last_service_status = static_cast<int>(status);
    if (m_advanced_workspace) m_advanced_workspace->set_service_available(status == AIServiceStatus::Connected ||
                                                                        status == AIServiceStatus::GenerationUnavailable);
    if (m_advanced_host) m_advanced_host->set_service_available(status == AIServiceStatus::Connected ||
                                                             status == AIServiceStatus::GenerationUnavailable);
    refresh_text_capability(status == AIServiceStatus::Connected ||
                            status == AIServiceStatus::GenerationUnavailable);
    if (m_provider_choice != nullptr) {
        // A successful local discovery does not describe the selected provider.
        if (status == AIServiceStatus::Connected || status == AIServiceStatus::GenerationUnavailable) {
            m_provider_catalog_role.clear();
            refresh_provider_catalog();
            return;
        }
        ++m_provider_catalog_sequence;
        m_provider_catalog_role.clear();
        m_provider_catalog.state = "checking";
        if (m_smart_creation)
            refresh_provider_choice(m_generation_geometry_mode);
    }
    if (!m_sidecar_status)
        return;
    auto* row = static_cast<ImageServiceStatusRow*>(m_sidecar_status->GetParent());
    row->set_geometry_mode(m_generation_geometry_mode);
    row->set_status(status);
}

void RedesignShell::switch_creation_mode(bool advanced)
{
    if (m_model_generation_host && m_model_generation_host->creation_editing_locked()) return;
    if (m_page_coordinator.advanced() && m_advanced_workspace && !m_advanced_workspace->navigation_allowed()) return;
    if (advanced == m_page_coordinator.advanced() || m_import_in_progress || m_page_coordinator.transition().active() ||
        block_workbench_navigation()) return;
    if (advanced && (m_model_generation_state.busy || m_submit_in_progress)) return;
    if (!advanced && m_advanced_host && m_advanced_host->command_pending()) return;
    cancel_prompt_polish(true);
    if (advanced && !m_advanced_host) {
        m_advanced_host = std::make_unique<AdvancedCreationFeatureHost>(this);
        m_advanced_workspace = new AdvancedCreationWorkspace(m_content_host, *m_advanced_host,
            [this] { switch_creation_mode(false); }, *m_model_generation_host, m_text_feature_host,
            [this](const ModelGenerationUIState& state) {
                apply_advanced_model_state(state);
            }, [this](const AdvancedCreation::ModelJobEvent& event) {
                on_advanced_model_job(event);
            }, [this] { open_creation_artifact(CreationSource::Advanced); },
            [this] { show_generation_completion(); },
            [this](const std::string& reason) { show_generation_error(reason); });
        m_advanced_workspace->set_text_polish_available(m_prompt_polish_available);
        m_advanced_workspace->set_creation_return_handler([this] { return_to_image_design(); },
            [this] { return can_return_to_image_design(); });
        add_workspace_page(m_advanced_workspace, Page::Image);
        m_advanced_workspace->Hide();
        const auto status = static_cast<AIServiceStatus>(m_last_service_status);
        m_advanced_workspace->set_service_available(status == AIServiceStatus::Connected ||
                                                   status == AIServiceStatus::GenerationUnavailable);
        m_advanced_host->set_service_available(status == AIServiceStatus::Connected ||
                                                status == AIServiceStatus::GenerationUnavailable);
    }
    auto* source = active_page_focus_root();
    ++m_creation_navigation_epoch;
    if (m_generation_toast) m_generation_toast->dismiss();
    m_page_coordinator.select_mode(advanced);
    if (m_page_coordinator.page() == Page::Image) {
        prepare_workspace_page(Page::Image, ModelView::Workbench);
        show_workspace_page(source, active_page_focus_root());
    }
    if (m_advanced_workspace && advanced) m_advanced_workspace->render();
    refresh_inline_generation();
    present_active_page();
}

void RedesignShell::refresh_account_navigation_icon()
{
    const wxSize dip(navigation_account_icon_dip, navigation_account_icon_dip);
    if (m_platform_account) {
        const auto avatar = AccountAvatar::circle(m_platform_account->avatar().image,
            m_account_nav->FromDIP(navigation_account_icon_dip));
        if (avatar.IsOk()) {
            wxBitmap icon(avatar);
            icon.SetScaleFactor(m_account_nav->GetDPIScaleFactor());
            m_account_nav->set_icon(icon);
            return;
        }
    }
    m_account_nav->set_icon(resource_bitmap(m_account_nav, "account_guest_avatar.png", dip));
}

void RedesignShell::build_image_workspace()
{
    auto* workspace = new wxBoxSizer(wxHORIZONTAL);
    m_sizer->Add(workspace, 1, wxEXPAND | wxALL, FromDIP(16));

    auto* navigation = new RoundedPanel(this, wxDefaultSize, wxColour(33, 33, 35), background_colour(), 12);
    m_navigation_rail = navigation;
    navigation->SetMinSize(wxSize(FromDIP(60), -1));
    auto* navigation_sizer = new wxBoxSizer(wxVERTICAL);
    navigation->SetSizer(navigation_sizer);
    workspace->Add(navigation, 0, wxEXPAND | wxRIGHT, FromDIP(8));

    auto* logo = new wxStaticBitmap(navigation, wxID_ANY,
                                    resource_bitmap(navigation, "honor_navigation_logo.png", wxSize(36, 36)));
    navigation_sizer->Add(logo, 0, wxALIGN_CENTER | wxTOP, FromDIP(16));
    navigation_sizer->AddStretchSpacer(1);

    auto* navigation_tabs = new wxBoxSizer(wxHORIZONTAL);
    auto* navigation_buttons = new wxBoxSizer(wxVERTICAL);
    m_navigation_indicator = new ShellNavigationIndicator(navigation);
    navigation_tabs->Add(m_navigation_indicator, 0, wxEXPAND);
    navigation_tabs->Add(navigation_buttons, 1, wxEXPAND);
    navigation_sizer->Add(navigation_tabs, 0, wxEXPAND);
    for (std::size_t index = 0; index < redesign_navigation_items.size(); ++index) {
        const auto& navigation_item = redesign_navigation_items[index];
        auto* item = new ShellNavigationButton(navigation, text(navigation_item.label), navigation_item.icon);
        m_nav_buttons[index] = item;
        navigation_buttons->Add(item, 0, wxEXPAND | wxBOTTOM,
            FromDIP(index + 1 == redesign_navigation_items.size() ? 0 : 4));
        const Page page = navigation_item.page;
        item->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            remember_active_page_focus();
            event.Skip();
        });
        item->Bind(wxEVT_BUTTON, [this, item, page](wxCommandEvent&) {
            cancel_page_fade();
            item->show_press_feedback(page);
            if (page == Page::Image)
                navigate_to_impl(page, true, true, NavigationIntent::Sidebar);
            else if (page == Page::Model)
                navigate_to_workbench(true, NavigationIntent::Sidebar);
            else if (page == Page::Slice)
                navigate_to_slice(true, NavigationIntent::Sidebar);
            else
                navigate_to_impl(page, false, true, NavigationIntent::Sidebar);
        });
    }
    const auto position_indicator = [this] {
        wxWeakRef<RedesignShell> weak(this);
        CallAfter([weak] {
            if (!weak || !weak->m_navigation_indicator) return;
            auto* indicator = static_cast<ShellNavigationIndicator*>(weak->m_navigation_indicator);
            const auto page = weak->m_page_coordinator.navigation_page();
            for (std::size_t i = 0; i < redesign_navigation_items.size(); ++i) {
                if (redesign_navigation_items[i].page == page) {
                    indicator->follow(weak->m_nav_buttons[i], false);
                    return;
                }
            }
            indicator->follow(nullptr, false);
        });
    };
    m_navigation_indicator->Bind(wxEVT_SIZE, [position_indicator](wxSizeEvent& event) {
        event.Skip();
        position_indicator();
    });
    navigation->Bind(wxEVT_SIZE, [position_indicator](wxSizeEvent& event) {
        event.Skip();
        position_indicator();
    });
    navigation_sizer->AddStretchSpacer(1);
    m_account_nav = new RoundedActionButton(navigation, wxEmptyString, false, navigation_account_button_dip);
    const auto account_size = navigation->FromDIP(wxSize(navigation_account_button_dip, navigation_account_button_dip));
    m_account_nav->SetMinSize(account_size);
    m_account_nav->SetMaxSize(account_size);
    m_account_nav->SetBackgroundColour(wxColour(33, 33, 35));
    m_account_nav->set_secondary_face(wxColour(33, 33, 35));
    refresh_account_navigation_icon();
    m_account_nav->SetName(text("我的账号"));
#if wxUSE_ACCESSIBILITY
    m_account_nav->SetAccessible(new CreationIconActionAccessible(m_account_nav,
        wxROLE_SYSTEM_PUSHBUTTON, text("打开账号")));
#endif
    m_account_nav->SetToolTip(text("我的账号 · 未登录"));
    m_account_nav->SetCursor(wxCursor(wxCURSOR_HAND));
    m_account_nav->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
        if (m_account_nav->IsEnabled() && event.GetModifiers() == wxMOD_NONE &&
            (event.GetKeyCode() == WXK_RETURN || event.GetKeyCode() == WXK_NUMPAD_ENTER)) {
            navigate_to_impl(Page::Account, false, false, NavigationIntent::Sidebar);
            return;
        }
        event.Skip();
    });
    m_account_nav->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        navigate_to_impl(Page::Account, false, false, NavigationIntent::Sidebar);
    });
    navigation_sizer->Add(m_account_nav, 0, wxALIGN_CENTER | wxBOTTOM, FromDIP(24));

    constexpr std::array<const char*, 3> footer_icons = {
        "redesign_nav_notification.png", "redesign_nav_settings.png", "redesign_nav_help.png"};
    const std::array<wxSize, 3> footer_sizes = {wxSize(29, 29), wxSize(31, 31), wxSize(31, 31)};
    std::array<wxStaticBitmap*, footer_icons.size()> footer_items {};
    for (std::size_t index = 0; index < footer_icons.size(); ++index) {
        auto* item = new wxStaticBitmap(navigation, wxID_ANY,
                                        resource_bitmap(navigation, footer_icons[index], footer_sizes[index]));
        footer_items[index] = item;
        // RoundedPanel paints its face separately from its inherited surrounding colour.
        // Match the child background to the face so transparent icon assets do not show a square.
        item->SetBackgroundColour(wxColour(33, 33, 35));
        if (index == 1) {
            item->SetName(text("设置"));
            item->SetToolTip(text("设置"));
            item->SetCursor(wxCursor(wxCURSOR_HAND));
            item->Bind(wxEVT_LEFT_UP, [](wxMouseEvent&) { wxGetApp().open_preferences(); });
        }
        navigation_sizer->Add(item, 0, wxALIGN_CENTER | wxBOTTOM, FromDIP(index == 2 ? 21 : 40));
    }
    const auto rescale_rail = [this, navigation, logo, footer_items, footer_icons, footer_sizes] {
        logo->SetBitmap(resource_bitmap(logo, "honor_navigation_logo.png", wxSize(36, 36)));
        for (std::size_t index = 0; index < footer_items.size(); ++index)
            footer_items[index]->SetBitmap(resource_bitmap(footer_items[index], footer_icons[index], footer_sizes[index]));
        const auto size = m_account_nav->FromDIP(wxSize(navigation_account_button_dip, navigation_account_button_dip));
        m_account_nav->SetMinSize(size);
        m_account_nav->SetMaxSize(size);
        refresh_account_navigation_icon();
        navigation->Layout();
    };
    navigation->Bind(wxEVT_DPI_CHANGED, [navigation, rescale_rail](wxDPIChangedEvent& event) {
        event.Skip();
        // wxWidgets rescales the native controls and sizer before this pass.
        navigation->CallAfter(rescale_rail);
    });

    m_content_host = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                 wxTAB_TRAVERSAL | wxCLIP_CHILDREN);
    m_content_host->SetBackgroundColour(background_colour());
    m_content_host->SetBackgroundStyle(wxBG_STYLE_ERASE);
    prepare_redesign_restore_background(m_content_host);
    workspace->Add(m_content_host, 1, wxEXPAND);
    auto* content_host_sizer = new wxBoxSizer(wxVERTICAL);
    m_content_host->SetSizer(content_host_sizer);

    m_creation_page = new wxPanel(m_content_host, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxTAB_TRAVERSAL | wxCLIP_CHILDREN);
    m_creation_page->SetBackgroundColour(background_colour());
    prepare_redesign_restore_background(m_creation_page);
    auto* creation_layout = new wxBoxSizer(wxHORIZONTAL);
    m_creation_page->SetSizer(creation_layout);
    add_workspace_page(m_creation_page, Page::Image);
    m_creation_page->Hide();

    const int sidebar_padding = m_smart_creation ? 16 : 21;
    const wxColour input_colour = m_smart_creation ? wxColour(21, 21, 23) : control_colour();
    m_image_settings_panel = new RoundedPanel(m_creation_page, wxDefaultSize, panel_colour(), background_colour(), 12);
    auto* settings_panel = m_image_settings_panel;
    settings_panel->SetBackgroundColour(panel_colour());
    prepare_redesign_restore_background(settings_panel, true);
    settings_panel->SetMinSize(wxSize(FromDIP(m_smart_creation ? 344 : 373), -1));
    auto* settings_sizer = new wxBoxSizer(wxVERTICAL);
    settings_panel->SetSizer(settings_sizer);
    creation_layout->Add(settings_panel, 0, wxEXPAND | wxRIGHT, FromDIP(16));

    m_image_settings_scroll = new wxScrolledWindow(settings_panel, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                                    wxVSCROLL | wxBORDER_NONE | wxCLIP_CHILDREN);
    auto* settings_scroll = m_image_settings_scroll;
    settings_scroll->SetBackgroundColour(panel_colour());
    prepare_redesign_restore_background(settings_scroll, true);
    settings_scroll->SetScrollRate(0, FromDIP(12));
    settings_scroll->ShowScrollbars(wxSHOW_SB_NEVER, wxSHOW_SB_NEVER);
    auto* settings_content_host = m_image_settings_content = new wxPanel(settings_scroll, wxID_ANY);
    settings_content_host->SetBackgroundColour(panel_colour());
    prepare_redesign_restore_background(settings_content_host, true);
    auto* settings_content = new wxBoxSizer(wxVERTICAL);
    settings_content_host->SetSizer(settings_content);
    settings_sizer->Add(settings_scroll, 1, wxEXPAND);

    auto* heading = new wxStaticText(settings_content_host, wxID_ANY,
        text(m_smart_creation ? "生成模型" : "上传图片"));
    style_text(heading, primary_text_colour(), 13, true);
    if (m_smart_creation) {
        style_smart_creation_text(heading, 14, wxColour(255, 255, 255, 230), wxFONTWEIGHT_MEDIUM);
        auto* title_row = new wxBoxSizer(wxHORIZONTAL);
        title_row->SetMinSize(wxSize(-1, FromDIP(20)));
        title_row->Add(heading, 0, wxALIGN_CENTER_VERTICAL);
        auto* info = new wxStaticBitmap(settings_content_host, wxID_ANY,
            create_scaled_bitmap("workbench_info", settings_content_host, 16));
        info->SetToolTip(text("选择图片或文字作为生成模型的输入"));
        title_row->Add(info, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, FromDIP(4));
        settings_content->Add(title_row, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    } else {
        settings_content->Add(heading, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    }
    const wxColour card_colour = smart_creation_opaque_colour(wxColour(0, 0, 0, 77), panel_colour());
    const wxColour tab_colour = smart_creation_opaque_colour(wxColour(0, 0, 0, 77), card_colour);
    const wxColour section_colour = m_smart_creation ? tab_colour : input_colour;
    wxPanel* input_parent = settings_content_host;
    wxBoxSizer* card_sizer = nullptr;
    if (m_smart_creation) {
        auto* card = new RoundedPanel(settings_content_host, wxDefaultSize, card_colour, panel_colour(), 16);
        card_sizer = new wxBoxSizer(wxVERTICAL);
        card->SetSizer(card_sizer);
        input_parent = card;
        auto* card_row = new wxBoxSizer(wxHORIZONTAL);
        card_row->Add(card, 1, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
        settings_content->Add(card_row, 0, wxEXPAND | wxTOP, FromDIP(12));
        auto* tabs = new RoundedPanel(card, wxSize(-1, FromDIP(32)), tab_colour, card_colour, 10);
        auto* tabs_sizer = new wxBoxSizer(wxHORIZONTAL);
        tabs->SetSizer(tabs_sizer);
        const std::array<const char*, 2> names { "图片生成3D模型", "文字生成3D模型" };
        const std::array<const char*, 2> tips { "图生3D模型", "文生3D模型" };
        const std::array<const char*, 2> icons { "smart_input_image", "smart_input_text" };
        for (size_t i = 0; i < m_smart_input_tabs.size(); ++i) {
            auto* button = new RoundedActionButton(tabs, wxEmptyString, false, 28);
            button->SetName(text(names[i]));
#if wxUSE_ACCESSIBILITY
            button->SetAccessible(new CreationIconActionAccessible(button, wxROLE_SYSTEM_PAGETAB,
                text("选择"), [this, i] { return (i == 0) == smart_picture_input_selected(); }));
#endif
            bind_creation_icon_enter(button);
            button->SetToolTip(text(tips[i]));
            button->SetBackgroundColour(tab_colour);
            button->set_corner_radius(9);
            button->show_keyboard_focus();
            button->set_icon(create_scaled_bitmap(icons[i], button, 16));
            button->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) {
                select_smart_input_mode(i == 0 ? SmartCreationInputMode::Image : SmartCreationInputMode::Text);
            });
            m_smart_input_tabs[i] = button;
            if (i != 0) tabs_sizer->AddSpacer(FromDIP(2));
            tabs_sizer->Add(button, 1, wxEXPAND | wxTOP | wxBOTTOM |
                (i == 0 ? wxLEFT : wxRIGHT), FromDIP(2));
        }
        card_sizer->Add(tabs, 0, wxEXPAND | wxALL, FromDIP(8));
    }
    m_upload_surface = new RoundedPanel(input_parent, wxSize(-1, FromDIP(m_smart_creation ? 120 : 160)),
        section_colour, m_smart_creation ? card_colour : panel_colour(), m_smart_creation ? 10 : 8);
    m_upload_surface->SetMinSize(wxSize(-1, FromDIP(m_smart_creation ? 120 : 160)));
    m_upload_surface->SetBackgroundColour(section_colour);
    auto* upload_sizer = new wxBoxSizer(wxVERTICAL);
    m_upload_surface->SetSizer(upload_sizer);
    upload_sizer->AddStretchSpacer(1);
    wxPanel* upload_tile = m_smart_creation
        ? static_cast<wxPanel*>(new SmartUploadTile(m_upload_surface, create_scaled_bitmap("redesign_upload", m_upload_surface, 16)))
        : static_cast<wxPanel*>(new RoundedPanel(m_upload_surface, FromDIP(wxSize(68, 68)), background_colour(), control_colour(), 6));
    upload_tile->SetMinSize(FromDIP(m_smart_creation ? wxSize(40, 40) : wxSize(68, 68)));
    auto* upload_tile_sizer = new wxBoxSizer(wxVERTICAL);
    upload_tile->SetSizer(upload_tile_sizer);
    m_upload_icon = new wxStaticText(upload_tile, wxID_ANY, text("+"), wxDefaultPosition,
                                     wxSize(FromDIP(52), FromDIP(52)), wxALIGN_CENTER);
    m_upload_icon->SetBackgroundColour(background_colour());
    style_text(m_upload_icon, primary_text_colour(), 26);
    upload_tile_sizer->Add(m_upload_icon, 1, wxALIGN_CENTER | wxALL, FromDIP(8));
    if (m_smart_creation) m_upload_icon->Hide();
    upload_sizer->Add(upload_tile, 0, wxALIGN_CENTER);
    m_upload_thumbnail = new UploadThumbnail(m_upload_surface, [this] { clear_image(); },
                                             [this] { choose_image(); }, m_smart_creation ? 106 : 150);
    upload_sizer->Add(m_upload_thumbnail, 0, wxALIGN_CENTER);
    m_upload_status = label(m_upload_surface, "点击、拖拽选择图片", 10);
    if (m_smart_creation) {
        auto* upload_text = new wxBoxSizer(wxHORIZONTAL);
        style_smart_creation_text(m_upload_status, 13, wxColour(255, 255, 255, 204));
        m_upload_status->SetMinSize(wxSize(-1, FromDIP(22)));
        m_upload_link = new wxStaticText(m_upload_surface, wxID_ANY, text("点击上传"));
        style_smart_creation_text(m_upload_link, 13, wxColour(37, 111, 255));
        m_upload_link->SetMinSize(wxSize(-1, FromDIP(22)));
        m_upload_link->SetCursor(wxCursor(wxCURSOR_HAND));
        upload_text->Add(m_upload_status, 0, wxALIGN_TOP);
        upload_text->Add(m_upload_link, 0, wxALIGN_TOP);
        upload_sizer->Add(upload_text, 0, wxALIGN_CENTER | wxTOP, FromDIP(8));
    } else upload_sizer->Add(m_upload_status, 0, wxALIGN_CENTER | wxTOP, FromDIP(7));
    m_upload_filename = label(m_upload_surface, "", 9);
    style_text(m_upload_filename, secondary_text_colour(), 9);
    upload_sizer->Add(m_upload_filename, 0, wxALIGN_CENTER | wxTOP, FromDIP(2));
    m_upload_hint = label(m_upload_surface, "支持：PNG、JPG、JPEG、WebP，最大 20MB", 8);
    style_text(m_upload_hint, secondary_text_colour(), 8);
    if (m_smart_creation) style_smart_creation_text(m_upload_hint, 12, wxColour(255, 255, 255, 102));
    upload_sizer->Add(m_upload_hint, 0, wxALIGN_CENTER | wxBOTTOM | wxTOP, FromDIP(2));
    upload_sizer->AddStretchSpacer(1);
    if (card_sizer) {
        card_sizer->Add(m_upload_surface, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(8));
    } else {
        auto* upload_row = new wxBoxSizer(wxHORIZONTAL);
        upload_row->Add(m_upload_surface, 1, wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
        settings_content->Add(upload_row, 0, wxEXPAND | wxTOP, FromDIP(sidebar_padding));
    }
    const std::array<wxWindow*, 8> upload_targets = {m_upload_surface, upload_tile, m_upload_icon, m_upload_status,
                                                      m_upload_hint, m_upload_filename, m_upload_thumbnail, m_upload_link};
    for (wxWindow* target : upload_targets) {
        if (!target) continue;
        target->SetDropTarget(new ImageDropTarget([this](const wxString& path) { accept_image(path); }));
        if (target != m_upload_thumbnail) bind_upload_click(target);
    }

    wxPanel* prompt_parent = settings_content_host;
    wxBoxSizer* prompt_page_sizer = settings_content;
    if (card_sizer) {
        m_smart_text_page = new wxPanel(input_parent);
        m_smart_text_page->SetBackgroundColour(card_colour);
        prompt_parent = m_smart_text_page;
        prompt_page_sizer = new wxBoxSizer(wxVERTICAL);
        m_smart_text_page->SetSizer(prompt_page_sizer);
        card_sizer->Add(m_smart_text_page, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(8));
        m_smart_text_page->Hide();
    } else {
        auto* prompt_header = new wxBoxSizer(wxHORIZONTAL);
        auto* prompt_label = new wxStaticText(settings_content_host, wxID_ANY, text("描述"));
        style_text(prompt_label, primary_text_colour(), 13, true);
        prompt_header->Add(prompt_label, 0, wxALIGN_CENTER_VERTICAL);
        prompt_header->AddSpacer(FromDIP(12));
        m_prompt_polish_button = new RoundedActionButton(settings_content_host, text("AI润色"), true, 32);
        m_prompt_polish_button->SetMinSize(FromDIP(wxSize(96, 32)));
        m_prompt_polish_button->set_horizontal_padding(10);
        m_prompt_polish_button->set_icon(create_scaled_bitmap("redesign_ai_polish", m_prompt_polish_button, 14));
        m_prompt_polish_button->set_icon_on_left(true);
        prompt_header->Add(m_prompt_polish_button, 0, wxALIGN_CENTER_VERTICAL);
        prompt_header->AddStretchSpacer(1);
        settings_content->Add(prompt_header, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    }

    auto* polish_feedback = new wxBoxSizer(wxVERTICAL);
    if (!m_smart_creation) polish_feedback->AddSpacer(FromDIP(8));
    m_prompt_polish_status = new wxStaticText(prompt_parent, wxID_ANY, wxEmptyString);
    style_text(m_prompt_polish_status, secondary_text_colour(), 9);
    if (m_smart_creation) style_smart_creation_text(m_prompt_polish_status, 12, secondary_text_colour());
    m_prompt_polish_status->Hide();
    polish_feedback->Add(m_prompt_polish_status, 0, wxEXPAND);
    m_restore_prompt = new wxStaticText(prompt_parent, wxID_ANY, text("恢复原文"));
    style_text(m_restore_prompt, accent_colour(), 9, true);
    if (m_smart_creation) style_smart_creation_text(m_restore_prompt, 12, accent_colour(), wxFONTWEIGHT_MEDIUM);
    m_restore_prompt->SetCursor(wxCursor(wxCURSOR_HAND));
    m_restore_prompt->SetToolTip(text("恢复首次润色前的描述"));
    m_restore_prompt->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) { restore_original_prompt(); });
    m_restore_prompt->Hide();
    polish_feedback->Add(m_restore_prompt, 0, wxTOP, FromDIP(4));
    if (!m_smart_creation)
        settings_content->Add(polish_feedback, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(sidebar_padding));

    auto* prompt_surface = new RoundedPanel(prompt_parent, wxDefaultSize, section_colour,
        m_smart_creation ? card_colour : panel_colour(), m_smart_creation ? 12 : 8);
    prompt_surface->SetBackgroundColour(section_colour);
    auto* prompt_sizer = new wxBoxSizer(wxVERTICAL);
    prompt_surface->SetSizer(prompt_sizer);
    m_prompt = new PromptTextCtrl(prompt_surface, wxSize(-1, FromDIP(m_smart_creation ? 22 : 118)));
    m_prompt->SetBackgroundColour(section_colour);
    prepare_redesign_restore_background(m_prompt, true);
    style_text(m_prompt, wxColour(230, 230, 233), 10);
    if (m_smart_creation) {
        prompt_surface->SetMinSize(wxSize(-1, FromDIP(120)));
        style_smart_creation_text(m_prompt, 13, wxColour(230, 230, 233));
        static_cast<PromptTextCtrl*>(m_prompt)->set_hint_colour(
            smart_creation_opaque_colour(wxColour(255, 255, 255, 115), section_colour));
    }
    // wx remembers this colour when emulating a multiline hint.
    m_prompt->SetHint(text(m_smart_creation ? "描述你想创建的3D模型，例如一只可爱的小猫" : "描述你想创作的内容，例如：一只可爱的小猫。"));
    prompt_sizer->Add(m_prompt, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(12));
    m_prompt_count = label(prompt_surface, "", 9);
    style_text(m_prompt_count, secondary_text_colour(), 9);
    if (m_smart_creation) {
        style_smart_creation_text(m_prompt_count, 12, wxColour(255, 255, 255, 115));
        m_prompt_polish_button = new RoundedActionButton(prompt_surface, wxEmptyString, false, 20);
        m_prompt_polish_button->SetName(text("AI润色"));
#if wxUSE_ACCESSIBILITY
        m_prompt_polish_button->SetAccessible(new CreationIconActionAccessible(m_prompt_polish_button,
            wxROLE_SYSTEM_PUSHBUTTON, text("优化当前描述")));
#endif
        bind_creation_icon_enter(m_prompt_polish_button);
        m_prompt_polish_button->SetMinSize(FromDIP(wxSize(20, 20)));
        m_prompt_polish_button->SetBackgroundColour(section_colour);
        m_prompt_polish_button->set_secondary_face(section_colour);
        m_prompt_polish_button->set_corner_radius(4);
        m_prompt_polish_button->show_keyboard_focus();
        m_prompt_polish_button->set_icon(create_scaled_bitmap("smart_input_polish", m_prompt_polish_button, 16));
        m_prompt_polish_button->Bind(wxEVT_DPI_CHANGED, [button = m_prompt_polish_button](wxDPIChangedEvent& event) {
            button->set_icon(create_scaled_bitmap("smart_input_polish", button, 16));
            event.Skip();
        });
        auto* prompt_footer = new wxBoxSizer(wxHORIZONTAL);
        prompt_footer->SetMinSize(wxSize(-1, FromDIP(22)));
        prompt_footer->Add(m_prompt_polish_button, 0, wxALIGN_CENTER_VERTICAL);
        m_prompt_polish_availability_hint = new wxStaticText(prompt_surface, wxID_ANY, text("AI 润色服务暂不可用"));
        style_smart_creation_text(m_prompt_polish_availability_hint, 12, secondary_text_colour());
        m_prompt_polish_availability_hint->Hide();
        prompt_footer->Add(m_prompt_polish_availability_hint, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, FromDIP(6));
        prompt_footer->AddStretchSpacer();
        prompt_footer->Add(m_prompt_count, 0, wxALIGN_CENTER_VERTICAL);
        prompt_sizer->Add(prompt_footer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(12));
    } else prompt_sizer->Add(m_prompt_count, 0, wxALIGN_RIGHT | wxRIGHT | wxBOTTOM, FromDIP(12));
    m_prompt_polish_button->SetToolTip(text("优化当前描述"));
    m_prompt_polish_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_prompt_polish(); });
    m_prompt->Bind(wxEVT_TEXT, [this](wxCommandEvent& event) {
        refresh_prompt_count();
        if (!m_applying_model_generation_state)
            synchronize_generation_input();
        event.Skip();
    });
    if (m_smart_creation) {
        prompt_page_sizer->Add(prompt_surface, 0, wxEXPAND);
        prompt_page_sizer->Add(polish_feedback, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(12));
        m_prompt_limit_warning = label(prompt_parent, "描述内容过长，请精简后再生成。", 9);
        style_smart_creation_text(m_prompt_limit_warning, 12, wxColour(255, 128, 112));
        m_prompt_limit_warning->Hide();
        prompt_page_sizer->Add(m_prompt_limit_warning, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(12));
        refresh_smart_input_tabs();
    } else {
        auto* prompt_row = new wxBoxSizer(wxHORIZONTAL);
        prompt_row->Add(prompt_surface, 1, wxLEFT | wxRIGHT, FromDIP(8));
        settings_content->Add(prompt_row, 0, wxEXPAND | wxTOP, FromDIP(8));
    }

    m_provider_label = new wxStaticText(settings_content_host, wxID_ANY, text("图像模型选择"));
    style_text(m_provider_label, primary_text_colour(), 13, true);
    if (m_smart_creation) style_smart_creation_text(m_provider_label, 14, wxColour(255, 255, 255, 230), wxFONTWEIGHT_MEDIUM);
    settings_content->Add(m_provider_label, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    const wxArrayString provider_choices {text("GPT"), text("YOYOClaw")};
    auto* provider_picker = new StylePicker(settings_content_host, provider_choices, [this](int) {
                                                if (!m_applying_model_generation_state)
                                                    on_generation_option_changed();
                                            });
    if (m_smart_creation) style_smart_creation_text(provider_picker, 14, primary_text_colour());
    provider_picker->SetName("model-provider-choice");
    m_provider_choice = provider_picker;
    settings_content->Add(provider_picker, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));

    const wxArrayString face_limit_choices {text("100 万面（低模，推荐）"), text("200 万面（高模）")};
    auto* face_limit_picker = new StylePicker(settings_content_host, face_limit_choices, [this](int selection) {
        if (m_applying_model_generation_state)
            return;
        const auto choices = model_face_limit_choices(m_generation_options);
        if (selection < 0 || selection >= static_cast<int>(choices.size()))
            return;
        m_generation_options = model_generation_options_for_face_limit(m_generation_options, choices[selection]);
        on_generation_option_changed();
    });
    if (m_smart_creation) style_smart_creation_text(face_limit_picker, 14, primary_text_colour());
    face_limit_picker->SetName("model-face-limit-choice");
    face_limit_picker->SetWindowStyleFlag(face_limit_picker->GetWindowStyleFlag() | wxWANTS_CHARS);
    m_face_limit_choice = face_limit_picker;
    face_limit_picker->Hide();
    auto* face_limit_row = new wxBoxSizer(wxVERTICAL);
    face_limit_row->Add(face_limit_picker, 0, wxEXPAND | wxTOP, FromDIP(12));
    settings_content->Add(face_limit_row, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(sidebar_padding));

    auto* style_label_control = new wxStaticText(settings_content_host, wxID_ANY, text(m_smart_creation ? "模型风格" : "风格"));
    style_text(style_label_control, primary_text_colour(), 13, true);
    if (m_smart_creation) style_smart_creation_text(style_label_control, 14, wxColour(255, 255, 255, 230), wxFONTWEIGHT_MEDIUM);
    if (m_smart_creation) {
        auto* style_header = new wxBoxSizer(wxHORIZONTAL);
        style_header->Add(style_label_control, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(12));
        m_style_selection_label = new wxStaticText(settings_content_host, wxID_ANY, wxEmptyString);
        style_smart_creation_text(m_style_selection_label, 12, secondary_text_colour());
        style_header->Add(m_style_selection_label, 0, wxALIGN_CENTER_VERTICAL);
        settings_content->Add(style_header, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    } else
        settings_content->Add(style_label_control, 0, wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    const wxArrayString style_choices { text("雕塑"), text("多色写实"), text("多色风格化") };
    auto* style_picker = new StylePicker(settings_content_host, style_choices, [this](int selection) {
        if (selection >= 0 && selection <= 2) {
            m_selected_style_id = ModelGenerationPresentation::selected_style(selection, m_last_stylized_style);
            update_generation_style_controls();
            if (!m_applying_model_generation_state)
                synchronize_generation_input();
        }
    }, true, 56);
    style_picker->SetName("image-style-choice");
    m_style_choice = style_picker;
    settings_content->Add(style_picker, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));

    m_stylized_styles_panel = new wxPanel(settings_content_host, wxID_ANY);
    m_stylized_styles_panel->SetBackgroundColour(panel_colour());
    auto* style_grid = new wxGridSizer(2, FromDIP(8), FromDIP(8));
    m_stylized_styles_panel->SetSizer(style_grid);
    for (size_t index = 0; index < ModelGenerationPresentation::STYLIZED_STYLE_IDS.size(); ++index) {
        const char* id = ModelGenerationPresentation::STYLIZED_STYLE_IDS[index];
        auto* button = new RoundedActionButton(m_stylized_styles_panel,
            ModelGenerationPresentation::style_label(id), false, 40);
        button->SetName("image-style-" + wxString::FromUTF8(id));
        button->SetToolTip(button->GetLabel());
        style_text(button, primary_text_colour(), 10);
        button->Bind(wxEVT_BUTTON, [this, index](wxCommandEvent&) {
            if (!generation_input_editable())
                return;
            m_last_stylized_style = static_cast<int>(index);
            m_selected_style_id = ModelGenerationPresentation::selected_style(2, m_last_stylized_style);
            update_generation_style_controls();
            synchronize_generation_input();
        });
        m_stylized_style_buttons[index] = button;
        style_grid->Add(button, 1, wxEXPAND);
    }
    settings_content->Add(m_stylized_styles_panel, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));

    m_custom_style_panel = new wxPanel(settings_content_host, wxID_ANY);
    m_custom_style_panel->SetBackgroundColour(panel_colour());
    auto* custom_sizer = new wxBoxSizer(wxVERTICAL);
    m_custom_style_panel->SetSizer(custom_sizer);
    auto* custom_label = new wxStaticText(m_custom_style_panel, wxID_ANY, text("自定义风格描述"));
    style_text(custom_label, primary_text_colour(), 11);
    if (m_smart_creation) style_smart_creation_text(custom_label, 13, primary_text_colour());
    custom_sizer->Add(custom_label, 0, wxBOTTOM, FromDIP(10));
    auto* custom_surface = new RoundedPanel(m_custom_style_panel, wxDefaultSize,
        control_colour(), panel_colour(), 8);
    custom_surface->SetBackgroundColour(control_colour());
    auto* custom_input_sizer = new wxBoxSizer(wxVERTICAL);
    custom_surface->SetSizer(custom_input_sizer);
    m_custom_style = new PromptTextCtrl(custom_surface, wxSize(-1, FromDIP(76)));
    m_custom_style->SetName("image-custom-style-description");
    m_custom_style->SetBackgroundColour(control_colour());
    style_text(m_custom_style, wxColour(230, 230, 233), 10);
    if (m_smart_creation) style_smart_creation_text(m_custom_style, 13, wxColour(230, 230, 233));
    m_custom_style->SetMaxLength(240);
    m_custom_style->SetHint(text("描述外观即可；系统会保留主体、构图和可见元素"));
    custom_input_sizer->Add(m_custom_style, 1, wxEXPAND | wxALL, FromDIP(12));
    custom_sizer->Add(custom_surface, 0, wxEXPAND);
    auto* custom_hint = new wxStaticText(m_custom_style_panel, wxID_ANY, text("必填，最多 240 字"));
    style_text(custom_hint, secondary_text_colour(), 9);
    if (m_smart_creation) style_smart_creation_text(custom_hint, 12, secondary_text_colour());
    custom_sizer->Add(custom_hint, 0, wxTOP, FromDIP(6));
    m_custom_style->Bind(wxEVT_TEXT, [this](wxCommandEvent& event) {
        if (!m_applying_model_generation_state)
            synchronize_generation_input();
        event.Skip();
    });
    settings_content->Add(m_custom_style_panel, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    m_smart_styles = new wxPanel(settings_content_host);
    m_smart_styles->SetBackgroundColour(panel_colour());
    auto* smart_style_sizer = new wxBoxSizer(wxVERTICAL); m_smart_styles->SetSizer(smart_style_sizer);
    auto* tags = new wxBoxSizer(wxHORIZONTAL);
    const std::array<const char*, 4> tag_labels {"全部", "雕塑", "多色写实", "多色风格化"};
    for (size_t i = 0; i < tag_labels.size(); ++i) {
        auto* tag = new RoundedActionButton(m_smart_styles, text(tag_labels[i]), false, 30);
        tag->set_horizontal_padding(14); tag->set_corner_radius(15);
        style_smart_creation_text(tag, 13, primary_text_colour(), wxFONTWEIGHT_MEDIUM);
        wxClientDC tag_dc(tag); tag_dc.SetFont(tag->GetFont());
        tag->SetMinSize(wxSize(tag_dc.GetTextExtent(tag->GetLabel()).x + FromDIP(28), FromDIP(30)));
        tag->SetName("style-filter-" + wxString::Format("%d", int(i)));
        tag->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { m_style_filter = int(i); update_generation_style_controls(); });
        m_style_filters[i] = tag; tags->Add(tag, 0, wxEXPAND | (i + 1 < tag_labels.size() ? wxRIGHT : 0), FromDIP(6));
    }
    smart_style_sizer->Add(tags, 0, wxEXPAND | wxBOTTOM, FromDIP(12));
    auto* cards = new wxGridSizer(3, FromDIP(12), FromDIP(12));
    for (size_t i = 0; i < smart_creation_styles.size(); ++i) {
        const auto id = smart_creation_styles[i];
        auto* card = new SmartStyleCard(m_smart_styles, id, smart_creation_style_label(id), [this, id] {
            if (!generation_input_editable()) return;
            m_selected_style_id = id; update_generation_style_controls(); synchronize_generation_input();
        });
        m_style_cards[i] = card; cards->Add(card, 1, wxEXPAND);
    }
    smart_style_sizer->Add(cards, 0, wxEXPAND);
    if (!m_smart_creation) {
        m_style_selection_label = new wxStaticText(m_smart_styles, wxID_ANY, wxEmptyString);
        style_smart_creation_text(m_style_selection_label, 12, secondary_text_colour());
        smart_style_sizer->Add(m_style_selection_label, 0, wxEXPAND | wxTOP, FromDIP(8));
    }
    auto* smart_styles_row = new wxBoxSizer(wxHORIZONTAL);
    smart_styles_row->Add(m_smart_styles, 1, wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
    settings_content->Insert(settings_content->GetItemCount() - 1, smart_styles_row, 0, wxEXPAND | wxTOP, FromDIP(12));
    if (!m_smart_creation) settings_content->AddSpacer(FromDIP(16));

    // Keep style controls above provider selection in the sidebar. The
    // controls are built together with the rest of the form, then moved as a
    // group so their existing callbacks and state remain unchanged.
    settings_content->Detach(m_provider_label);
    settings_content->Detach(m_provider_choice);
    settings_content->Detach(face_limit_row);
    settings_content->Add(m_provider_label, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
    auto* provider_row = new wxBoxSizer(wxHORIZONTAL);
    provider_row->Add(m_provider_choice, 1, wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
    settings_content->Add(provider_row, 0, wxEXPAND | wxTOP, FromDIP(m_smart_creation ? 12 : sidebar_padding));
    settings_content->Add(face_limit_row, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
    update_generation_style_controls();

    settings_scroll->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
        layout_image_settings();
        event.Skip();
    });
    layout_image_settings();

    auto* action_panel = new wxPanel(settings_panel, wxID_ANY);
    action_panel->SetBackgroundColour(panel_colour());
    auto* action_sizer = new wxBoxSizer(wxVERTICAL);
    action_panel->SetSizer(action_sizer);
    if (!m_smart_creation) {
        auto* service_status_row = new ImageServiceStatusRow(action_panel);
        m_sidecar_status = service_status_row->label();
        action_sizer->Add(service_status_row, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(sidebar_padding));
        action_sizer->AddSpacer(FromDIP(8));
    }
    m_generate_button = new RoundedActionButton(action_panel, text("生成 2D 设计图"), true, 48);
    if (m_smart_creation) {
        style_smart_creation_text(m_generate_button, 16, *wxWHITE, wxFONTWEIGHT_MEDIUM);
        m_generate_button->SetMinSize(wxSize(-1, FromDIP(44)));
        static_cast<RoundedActionButton*>(m_generate_button)->set_corner_radius(22);
    }
    m_generate_button->SetName("generate-3d-model");
    static_cast<RoundedActionButton*>(m_generate_button)->set_generation_gradient(true);
    m_generate_button->Enable(false);
    m_generate_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_primary_action(); });
    action_sizer->Add(m_generate_button, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
    m_smart_completion_actions = new GenerationCompletionActions(action_panel,
        [this] {
            if (m_model_generation_host && m_model_generation_host->creation_editing_locked()) return_to_image_design();
            else request_primary_action();
        }, [this] { open_creation_artifact(CreationSource::Smart); });
    action_sizer->Add(m_smart_completion_actions, 0, wxEXPAND | wxLEFT | wxRIGHT, FromDIP(sidebar_padding));
    m_secondary_action_button = new RoundedActionButton(action_panel, wxEmptyString, false, 40);
    m_secondary_action_button->SetName("generation-secondary-action");
    m_secondary_action_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { request_secondary_action(); });
    m_secondary_action_button->Hide();
    action_sizer->Add(m_secondary_action_button, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM,
                      FromDIP(sidebar_padding));
    if (m_smart_creation) {
        m_creation_lock_hint = new wxStaticText(action_panel, wxID_ANY, wxEmptyString);
        m_creation_lock_hint->SetName("smart-creation-lock-hint");
        style_smart_creation_text(m_creation_lock_hint, 12, secondary_text_colour());
        m_creation_lock_hint->Hide();
        action_sizer->Add(m_creation_lock_hint, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(sidebar_padding));
        m_smart_action_bottom_padding = action_sizer->AddSpacer(FromDIP(16));
    }
    settings_sizer->Add(action_panel, 0, wxEXPAND);

    m_image_page = new wxPanel(m_creation_page, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                               wxTAB_TRAVERSAL | wxCLIP_CHILDREN);
    m_image_page->SetBackgroundColour(background_colour());
    m_image_page->SetBackgroundStyle(wxBG_STYLE_ERASE);
    prepare_redesign_restore_background(m_image_page);
    // The guide and previews alternate in the flexible center; history stays
    // beside either view and stretches vertically, never below the content.
    auto* content_sizer = new wxBoxSizer(wxHORIZONTAL);
    m_image_page->SetSizer(content_sizer);
    creation_layout->Add(m_image_page, 1, wxEXPAND);

    auto* image_center = new wxPanel(m_image_page, wxID_ANY, wxDefaultPosition, wxDefaultSize,
        wxTAB_TRAVERSAL | wxCLIP_CHILDREN);
    image_center->SetBackgroundColour(background_colour());
    prepare_redesign_restore_background(image_center);
    image_center->SetMinSize(wxSize(0, 0));
    auto* image_center_sizer = new wxBoxSizer(wxVERTICAL);
    image_center->SetSizer(image_center_sizer);
    content_sizer->Add(image_center, 1, wxEXPAND);
    auto* creation_modes = build_workspace_modes(image_center, [this] { switch_creation_mode(true); });
    image_center_sizer->Add(creation_modes, 0, wxALIGN_CENTER | wxBOTTOM, FromDIP(12));

    m_guide_panel = new wxPanel(image_center, wxID_ANY);
    m_guide_panel->SetBackgroundColour(flow_background_colour());
    prepare_redesign_restore_background(m_guide_panel);
    m_guide_panel->SetMinSize(wxSize(FromDIP(ImageWorkspaceLayout::center_min_width), 0));
    auto* guide_sizer = new wxBoxSizer(wxVERTICAL);
    m_guide_panel->SetSizer(guide_sizer);
    auto* title = label(m_guide_panel, "上传图片创建你的专属模型吧！", 28);
    title->SetWindowStyleFlag(title->GetWindowStyleFlag() | wxALIGN_CENTER_HORIZONTAL);
    title->SetMinSize(wxSize(1, -1));
    guide_sizer->AddStretchSpacer(1);
    guide_sizer->Add(title, 0, wxEXPAND | wxBOTTOM, FromDIP(76));

    auto* flow_canvas = new RedesignArtwork::FlowGuideCanvas(m_guide_panel, [this] {
        // The history drawer leaves a 24 DIP handle and 12 DIP sizer border
        // when closed. This width is independent of its current open state.
        return std::max(1, m_image_page->GetClientSize().x - FromDIP(36));
    }, "13/800");
    guide_sizer->Add(flow_canvas, 0, wxEXPAND);
    guide_sizer->AddStretchSpacer(1);
    image_center_sizer->Add(m_guide_panel, 1, wxEXPAND);

    m_preview_host = new wxPanel(image_center, wxID_ANY);
    m_preview_host->SetBackgroundColour(background_colour());
    prepare_redesign_restore_background(m_preview_host);
    m_preview_host->SetMinSize(wxSize(FromDIP(ImageWorkspaceLayout::center_min_width), 0));
    auto* preview_sizer = new wxBoxSizer(wxVERTICAL);
    m_preview_host->SetSizer(preview_sizer);
    preview_sizer->AddStretchSpacer(1);
    auto* preview_row = new wxBoxSizer(wxHORIZONTAL);
    auto create_preview_card = [this, preview_row](const char* title_text, const char* placeholder,
                                                    wxPanel** card_out, ImagePreview** preview_out) {
        auto* card = new wxPanel(m_preview_host, wxID_ANY);
        card->SetBackgroundColour(background_colour());
        auto* card_sizer = new wxBoxSizer(wxVERTICAL);
        card->SetSizer(card_sizer);
        auto* title = new wxStaticText(card, wxID_ANY, text(title_text), wxDefaultPosition,
                                       wxDefaultSize, wxALIGN_CENTER_HORIZONTAL);
        style_text(title, primary_text_colour(), 12, true);
        card_sizer->Add(title, 0, wxALIGN_CENTER | wxBOTTOM, FromDIP(12));
        auto* preview = new ImagePreview(card, text(placeholder));
        card_sizer->Add(preview, 0, wxALIGN_CENTER);
        preview_row->Add(card, 0, wxALIGN_CENTER_VERTICAL);
        *card_out = card;
        *preview_out = preview;
    };
    create_preview_card("平面图", "等待图片", &m_source_preview_card, &m_preview);
    preview_row->AddSpacer(FromDIP(16));
    create_preview_card("2D 设计图", "等待生成", &m_result_preview_card, &m_result_preview);
    preview_sizer->Add(preview_row, 0, wxALIGN_CENTER);
    preview_sizer->AddStretchSpacer(1);
    image_center_sizer->Add(m_preview_host, 1, wxEXPAND);
    m_preview_host->Hide();
    m_smart_generation_view = new InlineModelGenerationView(image_center, {
        [this] { recover_smart_generation(); },
        [this] { refresh_inline_generation(); },
        [this] { show_generation_completion(); }});
    image_center_sizer->Add(m_smart_generation_view, 1, wxEXPAND);
    m_smart_generation_view->Hide();
    if (m_smart_creation) {
        m_smart_model_history_host = new wxPanel(m_image_page, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxTAB_TRAVERSAL | wxCLIP_CHILDREN);
        m_smart_model_history_host->SetBackgroundColour(background_colour());
        prepare_redesign_restore_background(m_smart_model_history_host);
        m_smart_model_history_host->SetSizer(new wxBoxSizer(wxHORIZONTAL));
        content_sizer->Add(m_smart_model_history_host, 0, wxEXPAND | wxLEFT, FromDIP(12));
    } else {
        m_image_history = new ImageHistorySidebar(m_image_page,
            [this](const std::string& id) { return request_open_history(id); },
            [this] { m_preview_resize_timer.StartOnce(1); });
        content_sizer->Add(m_image_history, 0, wxEXPAND | wxLEFT, FromDIP(12));
        // The drawer yields space before either the guide or the image previews
        // become too narrow. Keep its expanded minimum out of the page minimum.
        m_image_page->SetMinSize(wxSize(FromDIP(ImageWorkspaceLayout::center_min_width +
            ImageWorkspaceLayout::history_rail_width + ImageWorkspaceLayout::history_gap), 0));
        m_image_page->Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            m_image_history->fit_to_page_width(event.GetSize().x);
            event.Skip();
        });
        m_image_history->fit_to_page_width(m_image_page->GetClientSize().x);
    }
    // Run after native child repositioning finishes. Sizers can emit forced
    // size events without a size change: ignore those to avoid a layout loop.
    auto resize_center = [this, title, last_size = wxDefaultSize](wxSizeEvent& event) mutable {
        if (event.GetSize() != last_size) {
            last_size = event.GetSize();
            wxClientDC title_dc(title);
            title_dc.SetFont(title->GetFont());
            title->SetLabel(RedesignArtwork::wrap_text(title_dc, text("上传图片创建你的专属模型吧！"),
                std::max(1, m_guide_panel->GetClientSize().x - FromDIP(32))));
            m_preview_resize_timer.StartOnce(1);
        }
        event.Skip();
    };
    m_guide_panel->Bind(wxEVT_SIZE, resize_center);
    m_preview_host->Bind(wxEVT_SIZE, resize_center);
    update_image_state();

    m_platform_account = std::make_shared<PlatformAccountService>(
        HonorAccount::system_store(Slic3r::data_dir()), HonorAccount::application_configuration_store());
    m_assets_page = m_assets_workspace = new AssetsWorkspace(m_content_host);
#ifdef __WXMSW__
    // Individual image controls buffer their own paint. Whole-page Windows
    // compositing exposes a pale intermediate surface when the page restores.
    m_assets_page->SetDoubleBuffered(true);
#endif
    add_workspace_page(m_assets_page, Page::Assets);
    m_assets_page->Hide();
    m_pages[static_cast<std::size_t>(Page::Assets)] = m_assets_page;
    m_pages[static_cast<std::size_t>(Page::Image)] = m_creation_page;
    // The actual editing root is registered by build_model_workflow().
    m_print_page = new PrinterWorkspace(m_content_host, m_plater);
    m_print_page->set_interactive_preview_handler([this](bool active, bool layers, bool support) {
        return update_print_preview(active && m_page_coordinator.page() == Page::Print, layers, support);
    });
#ifdef __WXMSW__
    // WS_EX_COMPOSITED hides the native OpenGL child after Plater is mounted
    // here. The GL canvas and individual painted controls own their buffers.
    m_print_page->SetDoubleBuffered(false);
#endif
    m_pages[static_cast<std::size_t>(Page::Print)] = m_print_page;
    add_workspace_page(m_print_page, Page::Print);
    m_print_page->Hide();
    m_account_workspace = new AccountWorkspace(m_content_host,
        [this](const HonorAccount::Snapshot& state, const wxBitmap&) {
            const bool initial_ready = m_account_startup && !state.busy();
            const bool login_completed = m_account_was_exchanging && state.state == HonorAccount::State::SignedIn;
            m_account_was_exchanging = state.state == HonorAccount::State::Exchanging;
            const wxString label = text(state.has_identity() ?
                (state.identity.name.empty() ? "荣耀用户" : state.identity.name.c_str()) : "未登录");
            m_account_nav->SetName(text("我的账号 · ") + label);
            m_account_nav->SetToolTip(text("我的账号 · ") + label +
                (state.state == HonorAccount::State::Offline ? text("（离线，待验证）") : wxEmptyString));
            refresh_account_navigation_icon();
            if (initial_ready) {
                m_account_startup = false;
                if (state.state == HonorAccount::State::SignedIn || state.state == HonorAccount::State::Offline)
                    navigate_to_image_view();
            } else if (login_completed && m_page_coordinator.page() == Page::Account) {
                if (m_account_return_assets) { m_account_return_assets=false; navigate_to(Page::Assets); }
                else navigate_to_image_view();
            }
        }, [this] {
            if (m_account_return_assets) {m_account_return_assets=false; navigate_to(Page::Assets);}
            else navigate_to_image_view();
        }, m_platform_account);
    m_pages[static_cast<std::size_t>(Page::Account)] = m_account_workspace;
    add_workspace_page(m_account_workspace, Page::Account);
    m_account_workspace->Hide();
    // Start on the image workspace while the account session refreshes in
    // the background; its initial result must not change the selected page.
    m_account_startup = false;
    navigate_to(Page::Image);
}

bool RedesignShell::import_library_model(const boost::filesystem::path& path,
                                        const std::function<bool(int)>& progress)
{
    if (!m_plater || m_presentation_stopping) return false;
    // The native loader can select Prepare before returning.
    const bool was_fitted = m_slice_camera_fitted;
    request_initial_slicing_camera();
    auto next_yield = std::chrono::steady_clock::time_point{};
    wxEventBlocker block_close(wxGetTopLevelParent(this), wxEVT_CLOSE_WINDOW);
    if (!m_plater->import_library_model(path, [&](int percent) {
        const auto now = std::chrono::steady_clock::now();
        if (percent >= 99 || now >= next_yield) {
            if (auto* loop = wxEventLoopBase::GetActive(); loop && !loop->IsYielding())
                loop->YieldFor(wxEVT_CATEGORY_UI | wxEVT_CATEGORY_USER_INPUT);
            next_yield = now + std::chrono::milliseconds(25);
        }
        return progress(percent);
    })) {
        request_initial_slicing_camera();
        m_slice_camera_fitted = was_fitted;
        refresh_workflow_layout();
        return false;
    }
    return show_model_view(ModelView::Slicing);
}

void RedesignShell::connect_model_generation_host()
{
    if (m_model_generation_host == nullptr) {
        apply_model_generation_state({});
        return;
    }

    if (m_model_generation_host->snapshot().job_id.empty()) {
        auto input = m_model_generation_host->snapshot().input; input.style = "realistic";
        m_model_generation_host->synchronize_input(input);
    }
    apply_model_generation_state(m_model_generation_host->snapshot());
    wxWeakRef<RedesignShell> weak(this);
    auto library=m_model_generation_host->workspace_capabilities().capabilities().library;
    m_asset_service=std::make_shared<LibraryWorkspaceService>(m_platform_account,library,
        LibraryWorkspaceService::Ports {
            [this] {m_account_return_assets=true;navigate_to(Page::Account);},
            [this] {
                const auto root=ai_model_output_directory().root();
                boost::system::error_code ec;boost::filesystem::create_directories(root,ec);
                if(!ec) wxLaunchDefaultApplication(from_path(root)+wxFileName::GetPathSeparator());
            },
            [this] {save_print_project();},
            [this](const boost::filesystem::path& path, const std::function<bool(int)>& progress) {
                return import_library_model(path, progress);
            },
            [](const std::string& model) {
                wxClipboardLocker lock;
                if (!lock) return false;
                return wxTheClipboard->SetData(new wxTextDataObject("https://forge.cutelion.top/models/" + wxString::FromUTF8(model)));
            },
            [weak] {
                if (weak && weak->m_model_generation_host) weak->m_model_generation_host->request_refresh_history();
            }});
    m_model_generation_host->set_history_native_import_handler([weak](const boost::filesystem::path& path) {
        if (!weak || weak->m_presentation_stopping) return;
        bool cancelled = false;
        auto* parent = wxGetTopLevelParent(weak.get());
        bool imported;
        {
            wxProgressDialog progress(_L("导入模型"), _L("正在导入切片…"), 100, parent,
                wxPD_APP_MODAL | wxPD_CAN_ABORT | wxPD_AUTO_HIDE);
            imported = weak->import_library_model(path, [&](int percent) {
                cancelled = !progress.Update(std::min(99, percent));
                return !cancelled;
            });
        }
        if (weak && !imported && !cancelled)
            wxMessageBox(_L("无法导入这个模型，请检查文件后重试。"), _L("导入未完成"),
                wxOK | wxICON_ERROR, parent);
    });
    m_assets_workspace->attach(m_asset_service,[weak](bool detail) {
        if (weak && weak->m_navigation_rail && weak->m_navigation_rail->Show(!detail)) weak->Layout();
    });
    m_model_generation_host->set_smart_creation_presentation(m_smart_creation);
    m_model_generation_host->set_creation_workflow_listener([weak] {
        if (weak && !weak->m_presentation_stopping) weak->refresh_creation_workflow();
    });
    m_model_generation_host->set_import_navigation_guard([weak]() -> std::function<bool()> {
        const auto epoch = weak ? weak->m_page_coordinator.epoch() : 0;
        return [weak, epoch] {
            return weak && !weak->m_presentation_stopping && weak->m_page_coordinator.epoch() == epoch;
        };
    });
    m_model_generation_host->set_creation_history_sidebar(m_smart_model_history_host);
    m_model_generation_host->set_history_navigation_handler([weak](bool design) {
        if (!weak || !weak->m_model_generation_host) return;
        if (!design && weak->m_smart_creation && !weak->m_page_coordinator.advanced() &&
            weak->m_page_coordinator.page() == Page::Image)
            weak->cancel_prompt_polish(true);
        if (design) weak->navigate_to_image_view();
        if (!design) weak->show_model_view(ModelView::Workbench);
    });
    m_model_generation_host->set_history_model_open_handler([weak](const ModelHistoryOpenEvent& event) {
        return weak && weak->handle_history_model_open(event);
    });
    m_model_generation_host->set_state_listener([weak](const ModelGenerationUIState& state) {
        if (!weak || weak->m_model_generation_host == nullptr)
            return;
        weak->CallAfter([weak, state] {
            if (!weak || weak->m_model_generation_host == nullptr ||
                state.revision < weak->m_model_generation_state.revision)
                return;
            weak->apply_model_generation_state(state);
        });
    });
}

void RedesignShell::apply_model_generation_state(const ModelGenerationUIState& state)
{
    if (m_presentation_stopping) return;
    const auto route_action = model_generation_route_action(state, m_model_generation_state);
    if (route_action == RedesignModelRouteAction::Ignore)
        return;
    // Workbench assets have a separate host. The retained creator is the
    // authoritative source even after a history visit or a workbench handoff.
    const auto& displayed_input = state.input;
    // A smart submit advances the task session while retaining the editor's other draft.
    const bool restore_input = image_design_restores_input(state, m_model_generation_state) &&
        (!m_smart_creation || !m_submit_in_progress);
    const bool keep_input = m_smart_creation && image_design_preserves_edit(
        state, m_model_generation_state, m_generation_input_rejected, m_submit_in_progress);
    const bool keep_options = m_smart_creation && image_design_preserves_edit(
        state, m_model_generation_state, m_generation_options_rejected, m_submit_in_progress);
    if (restore_input && state.job_id != m_model_generation_state.job_id &&
        (!m_model_generation_state.job_id.empty() || !(current_generation_input() == state.input)))
        cancel_prompt_polish(true);
    if (restore_input)
        restore_image_input(state.input);
    m_image_design_draft.observe(state);
    const auto image_stage = m_image_design_draft.stage(state);
    const bool history_changed = image_design_refreshes_history(state, m_model_generation_state) ||
        (m_smart_creation && (state.job_id != m_model_generation_state.job_id ||
         state.job_state != m_model_generation_state.job_state));
    // An invalid draft must survive a host snapshot while the user edits it.
    // Loading another job still replaces the form with that job's input.
    bool preserve_over_limit_prompt = false;
    if (m_prompt && !state.busy && state.job_id == m_model_generation_state.job_id) {
        const auto encoded = m_prompt->GetValue().ToUTF8();
        preserve_over_limit_prompt = encoded && encoded.length() > ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES;
    }
    m_model_generation_state = state;
    if (m_image_history) {
        m_image_history->set_busy(state.busy || m_submit_in_progress || m_image_page_view_only);
        if (state.design_ready) m_image_history->set_selected(state.job_id);
        if (history_changed) m_image_history->refresh_history();
    }
    if (state.busy)
        m_submit_in_progress = false;

    m_applying_model_generation_state = true;
    if (m_prompt != nullptr && (m_smart_creation ? restore_input : !keep_input && !preserve_over_limit_prompt) &&
        m_prompt->GetValue().ToStdString(wxConvUTF8) != displayed_input.prompt)
        m_prompt->ChangeValue(wxString::FromUTF8(displayed_input.prompt.c_str()));
    refresh_prompt_count();
    if (m_style_choice != nullptr && !keep_input) {
        const int style_selection = ModelGenerationPresentation::style_selection(displayed_input.style);
        static_cast<StylePicker*>(m_style_choice)->set_selection(style_selection);
        m_selected_style_id = displayed_input.style;
        if (style_selection == 2)
            m_last_stylized_style = ModelGenerationPresentation::stylized_style_selection(displayed_input.style);
    }
    if (m_custom_style != nullptr && !keep_input && m_custom_style->GetValue().ToStdString(wxConvUTF8) != displayed_input.custom_style)
        m_custom_style->ChangeValue(wxString::FromUTF8(displayed_input.custom_style));
    m_generation_geometry_mode = m_smart_creation || redesign_primary_action(state, image_stage) == RedesignPrimaryAction::Model;
    if (!keep_options) apply_generation_options(state.options);
    m_applying_model_generation_state = false;
    m_input_sync_ok = m_model_generation_host != nullptr && current_generation_input() == state.input;
    m_option_sync_ok = m_model_generation_host != nullptr && current_generation_options() == state.options;
    if (!m_smart_creation && !m_image_design_draft.pending() && state.design_ready && !state.design_image_path.empty())
        ensure_design_image(state.design_image_path);
    else
        clear_design_image();

    if (restore_input)
        update_image_state();

    const bool editable = generation_input_editable();
    if (m_upload_surface != nullptr)
        m_upload_surface->Enable(editable);
    if (m_prompt != nullptr)
        m_prompt->Enable(editable);
    if (m_style_choice != nullptr) {
        auto* picker = static_cast<StylePicker*>(m_style_choice);
        picker->Enable(editable);
        picker->set_interactive(editable);
    }
    update_generation_style_controls();
    const bool provider_visible = true;
    if (m_provider_label != nullptr)
        m_provider_label->Show(provider_visible);
    const bool options_editable = editable && state.stage != ModelGenerationUIStage::GeneratingDesign &&
                                  state.stage != ModelGenerationUIStage::Saving3DOptions &&
                                  state.stage != ModelGenerationUIStage::Stopping;
    if (m_provider_choice != nullptr) {
        auto* picker = static_cast<StylePicker*>(m_provider_choice);
        picker->Show(provider_visible);
        picker->Enable(options_editable);
        picker->set_interactive(options_editable);
    }
    if (m_face_limit_choice != nullptr) {
        auto* picker = static_cast<StylePicker*>(m_face_limit_choice);
        const bool face_limit_editable = options_editable && picker->choice_count() > 1;
        picker->Show(provider_visible && m_generation_geometry_mode && state.options.provider == "tripo");
        picker->Enable(face_limit_editable);
        picker->set_interactive(face_limit_editable);
    }
    const auto selected_provider_ready = [this]() {
        if (m_provider_choice == nullptr)
            return true;
        const int selection = static_cast<StylePicker*>(m_provider_choice)->selection();
        const bool yoyoclaw = selection == 1;
        const auto& model = m_generation_geometry_mode ? m_generation_options.geometry_model :
                                                         m_generation_options.design_model;
        return m_provider_catalog.role == (m_generation_geometry_mode ? "geometry" : "image") &&
            m_provider_catalog.provider == (m_generation_geometry_mode ? m_generation_options.provider : m_generation_options.design_provider) &&
            m_provider_catalog.supports_model(yoyoclaw ? model : std::string()) &&
            (!m_smart_creation || !m_generation_geometry_mode || !yoyoclaw || m_provider_catalog.single_image);
    };

    wxString primary_label = m_image_design_draft.replaces_design()
        ? text("重新生成 2D 设计图") : text("生成 2D 设计图");
    // The host validates both prompt-only and image inputs; editability still
    // blocks submission while an image is loading.
    bool primary_enabled = m_input_sync_ok && m_option_sync_ok && state.can_generate_design && editable &&
                           selected_provider_ready();
    m_secondary_action = SecondaryAction::None;
    wxString secondary_label;
    wxString placeholder = text("等待生成");
    ImagePreview::PlaceholderMode placeholder_mode = ImagePreview::PlaceholderMode::Idle;
    bool show_design_bitmap = false;
    const auto update_design_preview = [&]() {
        if (state.design_image_path.empty()) {
            placeholder = text("当前模型没有关联设计图");
            placeholder_mode = ImagePreview::PlaceholderMode::Idle;
        } else if (m_design_image_state == ImageState::Failed) {
            placeholder = text("2D 设计图无法显示");
            placeholder_mode = ImagePreview::PlaceholderMode::Error;
        } else if (m_design_image_state == ImageState::Loading) {
            placeholder = text("正在加载 2D 设计图");
            placeholder_mode = ImagePreview::PlaceholderMode::Generating;
        } else {
            placeholder = text("2D 设计图已生成");
            show_design_bitmap = m_design_image_state == ImageState::Ready;
        }
    };

    switch (image_stage) {
    case ModelGenerationUIStage::Saving3DOptions:
        primary_enabled = false;
        update_design_preview();
        break;
    case ModelGenerationUIStage::GeneratingDesign:
        primary_label = text("生成中...");
        primary_enabled = false;
        placeholder = text("正在生成 2D 设计图");
        placeholder_mode = ImagePreview::PlaceholderMode::Generating;
        if (state.can_stop) {
            m_secondary_action = SecondaryAction::Stop;
            secondary_label = text("停止生成");
        }
        break;
    case ModelGenerationUIStage::Stopping:
        primary_label = text("正在停止");
        primary_enabled = false;
        placeholder = text("正在停止");
        placeholder_mode = ImagePreview::PlaceholderMode::Stopped;
        if (state.can_stop) {
            m_secondary_action = SecondaryAction::Stop;
            secondary_label = text("再次停止");
        }
        break;
    case ModelGenerationUIStage::Failed:
        if (state.model_generation_context)
            update_design_preview();
        else {
            placeholder = text("2D 设计图生成失败");
            placeholder_mode = ImagePreview::PlaceholderMode::Error;
        }
        if (state.can_retry_service) {
            m_secondary_action = SecondaryAction::RetryService;
            secondary_label = text("重新检测服务");
        } else if (state.can_restore_latest) {
            m_secondary_action = SecondaryAction::RestoreLatest;
            secondary_label = text("恢复上次任务");
        }
        break;
    case ModelGenerationUIStage::Stopped:
        if (state.model_generation_context)
            update_design_preview();
        else {
            primary_label = text("重新生成 2D 设计图");
            primary_enabled = m_input_sync_ok && m_option_sync_ok && state.can_generate_design && editable &&
                              selected_provider_ready();
            placeholder = text("生成已停止");
            placeholder_mode = ImagePreview::PlaceholderMode::Stopped;
        }
        if (state.can_restore_latest) {
            m_secondary_action = SecondaryAction::RestoreLatest;
            secondary_label = text("恢复上次任务");
        }
        break;
    case ModelGenerationUIStage::DesignReady:
        if (!state.inputs_match_job) {
            primary_label = text("重新生成 2D 设计图");
            update_design_preview();
        } else {
            primary_label = text("生成 3D 模型");
            primary_enabled = m_option_sync_ok && state.can_generate_model &&
                              m_design_image_state == ImageState::Ready && editable &&
                              selected_provider_ready();
            update_design_preview();
            if (state.can_restart) {
                m_secondary_action = SecondaryAction::Restart;
                secondary_label = text("重新开始");
            }
        }
        break;
    case ModelGenerationUIStage::GeneratingModel:
        primary_label = text("3D 模型生成中...");
        primary_enabled = false;
        update_design_preview();
        if (state.can_stop) {
            m_secondary_action = SecondaryAction::Stop;
            secondary_label = text("停止生成");
        }
        break;
    case ModelGenerationUIStage::LoadingModel:
        primary_label = text("正在加载 3D 模型...");
        primary_enabled = false;
        placeholder = text("正在加载 3D 模型");
        placeholder_mode = ImagePreview::PlaceholderMode::Generating;
        break;
    case ModelGenerationUIStage::ModelReady:
        if (redesign_primary_action(state, image_stage) == RedesignPrimaryAction::Model) {
            primary_label = text("生成 3D 模型");
            primary_enabled = m_input_sync_ok && m_option_sync_ok && state.can_generate_model &&
                              m_design_image_state == ImageState::Ready && editable &&
                              selected_provider_ready();
        } else {
            primary_label = state.design_image_path.empty() ? text("生成 2D 设计图") : text("重新生成 2D 设计图");
            primary_enabled = m_input_sync_ok && m_option_sync_ok && state.can_generate_design && editable &&
                              selected_provider_ready();
        }
        update_design_preview();
        break;
    case ModelGenerationUIStage::Input:
        if (!m_smart_creation && state.can_restore_latest) {
            m_secondary_action = SecondaryAction::RestoreLatest;
            secondary_label = text("恢复上次任务");
        }
        break;
    }

    if (m_smart_creation) {
        primary_label = text("生成3D模型");
        primary_enabled = state.can_click_generate_smart && editable &&
            (!m_smart_generation_view || !m_smart_generation_view->loading());
        const bool ambiguous_submission_blocked = state.busy && state.provider_error_ambiguous && state.inputs_match_job;
        if (ambiguous_submission_blocked) primary_enabled = false;
        m_generate_button->SetToolTip(primary_enabled ? text("自动准备输入并生成3D模型") :
            ambiguous_submission_blocked ? text("上次提交结果待核对，当前不会重复创建任务") :
            text("请填写有效输入，并检查GPT准备服务、3D模型配置和当前工作台状态"));
    }
    if (m_image_page_view_only) {
        primary_label = text("返回工作台");
        primary_enabled = true;
        m_secondary_action = SecondaryAction::ReturnToDesign;
        secondary_label = (m_smart_creation ? text("返回AI创作") : text("返回图像设计"));
    }

    if (m_creation_lock_hint) {
        wxString hint;
        if (m_image_page_view_only) {
            hint = can_return_to_image_design() ? text("当前为只读查看，点击“返回AI创作”恢复编辑") :
                text("当前为只读查看，工作台处理中，完成后可返回AI创作");
        } else if (state.busy) {
            hint = state.stage == ModelGenerationUIStage::Stopping ? text("正在停止生成，请稍候") :
                (state.stage == ModelGenerationUIStage::GeneratingDesign || state.stage == ModelGenerationUIStage::GeneratingModel) ? text("模型生成中，暂不可编辑") :
                state.busy ? text("模型正在加载或导入，暂不可编辑") :
                can_return_to_image_design() ? text("当前为只读查看，点击“返回AI创作”恢复编辑") :
                text("工作台正在处理，暂不可恢复编辑");
        }
        m_creation_lock_hint->SetLabel(hint);
        m_creation_lock_hint->Wrap(FromDIP(312));
        m_creation_lock_hint->Show(!hint.empty());
    }

    if (show_design_bitmap)
        update_preview_bitmap();
    else if (m_result_preview != nullptr) {
        m_design_bitmap_cache.reset();
        m_result_preview->SetPlaceholder(placeholder, placeholder_mode);
    }
    if (m_result_preview != nullptr) {
        if (image_stage == ModelGenerationUIStage::GeneratingDesign)
            m_result_preview->SetDesignTiming(state.job_id, state.design_elapsed_seconds, state.design_estimated_seconds);
        else
            m_result_preview->ClearDesignTiming();
    }
    if (m_generate_button != nullptr) {
        if (m_generate_button->GetLabel() != primary_label || m_generate_button->IsEnabled() != primary_enabled) {
            m_generate_button->SetLabel(primary_label);
            m_generate_button->Enable(primary_enabled);
            m_generate_button->Refresh(false);
        }
    }
    if (m_secondary_action_button != nullptr) {
        const bool enabled = m_secondary_action != SecondaryAction::None &&
            (m_secondary_action != SecondaryAction::ReturnToDesign || can_return_to_image_design());
        const bool shown = m_secondary_action != SecondaryAction::None;
        if (m_secondary_action_button->GetLabel() != secondary_label ||
            m_secondary_action_button->IsEnabled() != enabled || m_secondary_action_button->IsShown() != shown) {
            m_secondary_action_button->SetLabel(secondary_label);
            m_secondary_action_button->Enable(enabled);
            m_secondary_action_button->Show(shown);
            m_secondary_action_button->Refresh(false);
        }
    }

    // Connection presentation is owned by set_service_status(). Generation
    // availability only gates actions; it must not overwrite a connected service.
    refresh_prompt_polish_controls();
    apply_smart_inline_generation();
    update_image_state();
    if (m_image_settings_panel != nullptr)
        m_image_settings_panel->Layout();
    layout_image_settings();
}

void RedesignShell::update_generation_style_controls()
{
    const auto display = std::make_tuple(m_smart_creation, m_style_filter, m_selected_style_id,
                                        generation_input_editable());
    if (m_applied_style_controls == display) return;

    wxWindowUpdateLocker style_updates;
    if (m_smart_creation && m_applied_style_controls &&
        std::get<1>(*m_applied_style_controls) != m_style_filter &&
        m_image_settings_scroll && m_image_settings_scroll->IsShownOnScreen()) {
        // Keep card visibility and the scroll layout in the same repaint.
        style_updates.Lock(m_image_settings_scroll);
    }
    m_applied_style_controls = display;
    if (m_smart_styles) {
        m_smart_styles->Show(m_smart_creation);
        // wxGridSizer counts hidden items when calculating its row count.
        // Rebuild its items so a filtered category does not reserve empty rows.
        auto* cards = m_smart_styles->GetSizer()->GetItem(size_t(1))->GetSizer();
        cards->Clear(false);
        for (size_t i = 0; i < m_style_cards.size(); ++i) {
            const int family = ModelGenerationPresentation::style_selection(smart_creation_styles[i]) + 1;
            const bool visible = m_smart_creation && (m_style_filter == 0 || m_style_filter == family);
            m_style_cards[i]->Show(visible);
            if (visible) cards->Add(m_style_cards[i], 1, wxEXPAND);
            m_style_cards[i]->Enable(generation_input_editable());
            static_cast<SmartStyleCard*>(m_style_cards[i])->set_selected(m_selected_style_id == smart_creation_styles[i]);
        }
        for (size_t i = 0; i < m_style_filters.size(); ++i) {
            const bool selected = int(i) == m_style_filter;
            auto* tag = static_cast<RoundedActionButton*>(m_style_filters[i]);
            tag->set_secondary_face(selected ? wxColour(37, 111, 255) : wxColour(57, 57, 60));
            tag->set_text_colour(selected ? *wxWHITE :
                smart_creation_opaque_colour(wxColour(255, 255, 255, 179), wxColour(57, 57, 60)));
            tag->SetFont(smart_creation_font(13, selected ? wxFONTWEIGHT_MEDIUM : wxFONTWEIGHT_NORMAL));
        }
        m_style_selection_label->SetLabel(text("已选：") + smart_creation_style_label(m_selected_style_id));
        m_style_selection_label->Show(m_smart_creation ? !m_selected_style_id.empty() :
            m_style_filter != 0 && ModelGenerationPresentation::style_selection(m_selected_style_id) + 1 != m_style_filter);
        m_smart_styles->Layout();
    }
    if (m_style_choice) m_style_choice->Show(!m_smart_creation);
    const bool stylized = !m_smart_creation && ModelGenerationPresentation::style_selection(m_selected_style_id) == 2;
    const bool editable = generation_input_editable();
    if (m_stylized_styles_panel != nullptr) {
        m_stylized_styles_panel->Show(stylized);
        for (size_t index = 0; index < m_stylized_style_buttons.size(); ++index) {
            auto* button = static_cast<RoundedActionButton*>(m_stylized_style_buttons[index]);
            const bool selected = m_selected_style_id == ModelGenerationPresentation::STYLIZED_STYLE_IDS[index];
            button->set_secondary_face(selected ? wxColour(73, 61, 29) : control_colour());
            button->set_text_colour(selected ? accent_colour() : primary_text_colour());
            button->Enable(editable);
        }
    }
    if (m_custom_style_panel != nullptr) {
        m_custom_style_panel->Show(m_selected_style_id == "custom");
        m_custom_style->Enable(editable);
    }
    layout_image_settings();
}

void RedesignShell::layout_image_settings()
{
    if (m_image_settings_scroll == nullptr || m_image_settings_content == nullptr)
        return;
    const wxSize client = m_image_settings_scroll->GetClientSize();
    const int width = std::max(FromDIP(330), client.x);
    const int height = std::max(client.y, m_image_settings_content->GetSizer()->CalcMin().y);
    // Keep the content in scrolled coordinates when expanding a style section.
    int x = 0, y = 0;
    m_image_settings_scroll->CalcScrolledPosition(0, 0, &x, &y);
    m_image_settings_content->SetSize(x, y, width, height);
    m_image_settings_content->Layout();
    m_image_settings_scroll->SetVirtualSize(width, height);
}

ModelGenerationUIInput RedesignShell::current_generation_input() const
{
    ModelGenerationUIInput input;
    if (!m_selected_image_path.empty()) {
        const wxScopedCharBuffer encoded = wxString(m_selected_image_path.wstring()).ToUTF8();
        if (encoded)
            input.image_path.assign(encoded.data(), encoded.length());
    }
    if (m_prompt != nullptr) {
        const wxScopedCharBuffer encoded = m_prompt->GetValue().ToUTF8();
        if (encoded)
            input.prompt.assign(encoded.data(), encoded.length());
    }
    input.style = m_selected_style_id;
    if (m_custom_style != nullptr)
        input.custom_style = m_custom_style->GetValue().ToStdString(wxConvUTF8);
    if (m_smart_creation)
        input = smart_creation_submission_input(std::move(input), m_smart_input_mode, m_image_state == ImageState::Ready);
    return image_design_input_for_editing(std::move(input));
}

ModelGenerationUIOptions RedesignShell::current_generation_options() const
{
    ModelGenerationUIOptions options = m_generation_options;
    if (m_smart_creation) { options.design_provider = "gpt"; options.design_model.clear(); }
    if (m_provider_choice != nullptr) {
        const int provider = static_cast<StylePicker*>(m_provider_choice)->selection();
        if (m_generation_geometry_mode)
            options.provider = provider == 1 ? "yoyoclaw" : "tripo";
        else
            options.design_provider = provider == 1 ? "yoyoclaw" : "gpt";
    }
    if (options.provider == "yoyoclaw") {
        options.face_limit = 0;
        options.geometry_quality = "standard";
        options.texture_quality = "standard";
    } else if (options.face_limit == 0) {
        options.face_limit = 1000000;
    }
    return options;
}

void RedesignShell::apply_generation_options(const ModelGenerationUIOptions& options)
{
    m_generation_options = options;
    refresh_provider_choice(m_generation_geometry_mode);
    if (m_provider_choice != nullptr) {
        auto* provider = static_cast<StylePicker*>(m_provider_choice);
        const int selection = m_generation_geometry_mode
            ? options.provider == "yoyoclaw" ? 1 : 0
            : options.design_provider == "yoyoclaw" ? 1 : 0;
        provider->set_selection(selection);
    }
    refresh_provider_catalog();
    if (m_provider_catalog.state != "checking" &&
        m_provider_catalog_role == (m_generation_geometry_mode ? "geometry" : "image"))
        apply_provider_catalog(m_provider_catalog);
    if (m_face_limit_choice != nullptr) {
        auto* picker = static_cast<StylePicker*>(m_face_limit_choice);
        wxArrayString choices;
        int selection = 0;
        for (const int face_limit : model_face_limit_choices(options)) {
            if (face_limit == options.face_limit)
                selection = static_cast<int>(choices.size());
            choices.Add(face_limit == 0 ? text("供应商默认面数") : face_limit == 2000000 ? text("200 万面（高模）") :
                        face_limit == 300000 ? text("30 万面（历史设置）") : text("100 万面（低模，推荐）"));
        }
        picker->set_choices(std::move(choices), selection);
    }
}

void RedesignShell::refresh_provider_choice(bool geometry_mode)
{
    if (m_provider_choice == nullptr)
        return;
    m_generation_geometry_mode = geometry_mode;
    wxArrayString choices = geometry_mode
        ? wxArrayString {text("Tripo"), text("YOYOClaw")}
        : wxArrayString {text("GPT"), text("YOYOClaw")};
    auto* provider = static_cast<StylePicker*>(m_provider_choice);
    const int current = provider->selection();
    const int selection = current == 1 ? 1 : 0;
    wxString status_text;
    bool status_ready = false;
    if (m_smart_creation && geometry_mode) {
        const std::string selected_provider = selection == 1 ? "yoyoclaw" : "tripo";
        switch (static_cast<AIServiceStatus>(m_last_service_status)) {
        case AIServiceStatus::Checking: status_text = text("检测中"); break;
        case AIServiceStatus::Reconnecting: status_text = text("重新连接中"); break;
        case AIServiceStatus::Unavailable: status_text = text("未连接"); break;
        case AIServiceStatus::Connected:
        case AIServiceStatus::GenerationUnavailable:
            if (m_provider_catalog.role != "geometry" || m_provider_catalog.provider != selected_provider ||
                m_provider_catalog.state.empty() || m_provider_catalog.state == "checking")
                status_text = text("检测中");
            else if (m_provider_catalog.ready()) {
                const bool protocol_ready = selected_provider != "yoyoclaw" || m_provider_catalog.single_image;
                status_text = protocol_ready ? (m_provider_catalog.remotely_connected() ? text("已连接") : text("已配置")) :
                    text("单图生成不可用");
                status_ready = protocol_ready;
            }
            else if (m_provider_catalog.state == "not_configured")
                status_text = text("未配置");
            else if (m_provider_catalog.state == "empty")
                status_text = text("无可用模型");
            else
                status_text = text("不可用");
            break;
        }
    }
    provider->set_choices(choices, selection);
    provider->set_status(status_text, status_ready);
    if (m_provider_label != nullptr)
        m_provider_label->SetLabel(geometry_mode ? text("3D模型选择") : text("图像模型选择"));
}

void RedesignShell::refresh_provider_catalog()
{
    if (m_provider_choice == nullptr)
        return;
    if (m_sidecar_status != nullptr) {
        auto* row = dynamic_cast<ImageServiceStatusRow*>(m_sidecar_status->GetParent());
        if (row != nullptr) row->set_geometry_mode(m_generation_geometry_mode);
    }
    const auto* provider = static_cast<StylePicker*>(m_provider_choice);
    const int selection = provider->selection();
    const std::string selected_provider = m_generation_geometry_mode
        ? selection == 1 ? "yoyoclaw" : "tripo"
        : selection == 1 ? "yoyoclaw" : "gpt";
    const std::string role = m_generation_geometry_mode ? "geometry" : "image";
    if (role == m_provider_catalog_role && selected_provider == m_provider_catalog_provider &&
        (m_provider_catalog.state == "checking" || m_provider_catalog.state == "ready" || m_provider_catalog.state == "empty" ||
         m_provider_catalog.state == "not_configured" || m_provider_catalog.state == "error")) {
        return;
    }
    m_provider_catalog_role = role;
    m_provider_catalog_provider = selected_provider;
    const std::uint64_t sequence = ++m_provider_catalog_sequence;
    m_provider_catalog = {role, selected_provider, "checking", "", {}, "", "", false};
    if (m_smart_creation && m_generation_geometry_mode)
        refresh_provider_choice(true);
    if (m_sidecar_status != nullptr) {
        auto* row = dynamic_cast<ImageServiceStatusRow*>(m_sidecar_status->GetParent());
        if (row != nullptr) row->set_provider_status(provider_display_name(selected_provider), text("检测中"), false);
    }
    if (m_model_generation_host == nullptr) {
        apply_provider_catalog(m_provider_catalog, "Model generation host is unavailable.");
        return;
    }
    wxWeakRef<RedesignShell> weak(this);
    m_model_generation_host->get_provider_catalog(
        role, selected_provider,
        [weak, sequence, role, selected_provider](AIModelGenerationClient::ProviderCatalog catalog) mutable {
            // The feature host delivers catalog callbacks on the UI thread.
            if (!weak || sequence != weak->m_provider_catalog_sequence ||
                role != weak->m_provider_catalog_role || selected_provider != weak->m_provider_catalog_provider)
                return;
            weak->apply_provider_catalog(catalog);
        },
        [weak, sequence, role, selected_provider](std::string error) {
            if (!weak || sequence != weak->m_provider_catalog_sequence ||
                role != weak->m_provider_catalog_role || selected_provider != weak->m_provider_catalog_provider)
                return;
            weak->apply_provider_catalog(
                AIModelGenerationClient::ProviderCatalog{role, selected_provider, "error", "", {}, "", "", false}, error);
        });
}

void RedesignShell::apply_provider_catalog(const AIModelGenerationClient::ProviderCatalog& catalog,
                                           const std::string& error)
{
    m_provider_catalog = catalog;
    const bool geometry = m_generation_geometry_mode;
    const bool ready = error.empty() && catalog.ready();
    if (catalog.provider == "yoyoclaw") {
        const std::string model = ready && catalog.supports_model(catalog.default_model)
            ? catalog.default_model : std::string();
        if (geometry) m_generation_options.geometry_model = model;
        else m_generation_options.design_model = model;
    }
    if (catalog.provider != "yoyoclaw") {
        if (geometry) m_generation_options.geometry_model.clear();
        else m_generation_options.design_model.clear();
    }
    if (m_sidecar_status != nullptr) {
        auto* row = dynamic_cast<ImageServiceStatusRow*>(m_sidecar_status->GetParent());
        if (row != nullptr) {
            row->set_geometry_mode(geometry);
            const wxString description = ready ? (catalog.remotely_connected() ? text("已连接") : text("已配置")) :
                catalog.state == "not_configured" ? text("未配置") :
                catalog.state == "empty" ? text("无可用模型") : text("不可用");
            row->set_provider_status(provider_display_name(catalog.provider), description, ready);
        }
    }
    if (m_smart_creation && geometry)
        refresh_provider_choice(true);
    if (m_model_generation_host != nullptr && !m_applying_model_generation_state)
        synchronize_generation_options();
    if (m_image_settings_content != nullptr) {
        m_image_settings_content->Layout();
        layout_image_settings();
    }
}

void RedesignShell::on_generation_option_changed()
{
    if (m_model_generation_host == nullptr || m_applying_model_generation_state || m_provider_choice == nullptr)
        return;
    refresh_provider_choice(m_generation_geometry_mode);
    const auto options = current_generation_options();
    apply_generation_options(options);
    const bool valid = options.face_limit != 2000000 || options.geometry_quality == "detailed";
    if (!valid) {
        m_option_sync_ok = false;
        m_generation_options_rejected = true;
        if (m_smart_creation) apply_model_generation_state(m_model_generation_host->snapshot());
        else if (m_generate_button != nullptr &&
            m_model_generation_state.stage == ModelGenerationUIStage::DesignReady)
            m_generate_button->Enable(false);
        return;
    }
    synchronize_generation_options();
}

bool RedesignShell::synchronize_generation_input()
{
    if (m_model_generation_host == nullptr || m_applying_model_generation_state)
        return false;
    m_generation_input_rejected = true;
    m_input_sync_ok = m_model_generation_host->synchronize_input(current_generation_input());
    m_generation_input_rejected = !m_input_sync_ok;
    apply_model_generation_state(m_model_generation_host->snapshot());
    return m_input_sync_ok;
}

bool RedesignShell::synchronize_generation_options()
{
    if (m_model_generation_host == nullptr || m_applying_model_generation_state)
        return false;
    m_generation_options_rejected = true;
    m_option_sync_ok = m_model_generation_host->synchronize_options(current_generation_options());
    m_generation_options_rejected = !m_option_sync_ok;
    if (m_option_sync_ok)
        apply_model_generation_state(m_model_generation_host->snapshot());
    return m_option_sync_ok;
}

void RedesignShell::refresh_prompt_count()
{
    if (!m_prompt || !m_prompt_count) return;
    const auto encoded = m_prompt->GetValue().ToUTF8();
    const size_t bytes = encoded ? encoded.length() : 0;
    const bool over_limit = bytes > ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES;
    if (m_smart_creation) {
        m_prompt_count->SetLabel(wxString::Format("%zu/%zu", bytes,
            ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES));
        m_prompt_count->SetForegroundColour(over_limit ? wxColour(255, 128, 112) :
            smart_creation_opaque_colour(wxColour(255, 255, 255, 115), m_prompt->GetBackgroundColour()));
        m_prompt_count->SetToolTip(text("上限 2000 字符，以输入框容量计数为准。超限保留全文，请精简后生成。"));
        m_prompt_count->Refresh();
        if (m_prompt_limit_warning) m_prompt_limit_warning->Show(over_limit);
    } else m_prompt_count->SetLabel(wxString::Format("%zu/%zu", bytes,
        ModelGenerationPresentation::MAX_MODEL_INPUT_BYTES) + text(" 字符") +
        (over_limit ? text("（已超限）") : wxString()));
    if (!m_smart_creation) {
        m_prompt_count->SetForegroundColour(over_limit ? wxColour(255, 128, 112) : secondary_text_colour());
        m_prompt_count->SetToolTip(text("以输入框容量计数为准。超限时保留完整文字，请精简后生成。"));
    }
    m_prompt_count->GetParent()->Layout();
    if (m_smart_creation) layout_image_settings();
    refresh_prompt_polish_controls();
}

void RedesignShell::refresh_text_capability(bool sidecar_compatible)
{
    const std::uint64_t sequence = ++m_text_availability_sequence;
    if (m_text_availability_request) {
        m_text_availability_request->cancel();
        m_text_availability_request.reset();
    }
    if (!sidecar_compatible || m_text_feature_host == nullptr) {
        m_prompt_polish_available = false;
        if (m_advanced_workspace) m_advanced_workspace->set_text_polish_available(false);
        m_prompt_polish_unavailable_reason = "sidecar_unavailable";
        cancel_prompt_polish(true);
        refresh_prompt_polish_controls();
        return;
    }

    m_prompt_polish_available = false;
    if (m_advanced_workspace) m_advanced_workspace->set_text_polish_available(false);
    m_prompt_polish_unavailable_reason = "checking";
    refresh_prompt_polish_controls();
    wxWeakRef<RedesignShell> weak(this);
    m_text_availability_request = m_text_feature_host->request_image_prompt_polish_availability(
        [weak, sequence](AITextClient::Availability availability) mutable {
            if (!weak)
                return;
            weak->CallAfter([weak, sequence, availability = std::move(availability)]() mutable {
                if (!weak || sequence != weak->m_text_availability_sequence)
                    return;
                weak->m_text_availability_request.reset();
                weak->m_prompt_polish_available = availability.available;
                if (weak->m_advanced_workspace) weak->m_advanced_workspace->set_text_polish_available(availability.available);
                weak->m_prompt_polish_unavailable_reason = availability.reason;
                weak->refresh_prompt_polish_controls();
            });
        },
        [weak, sequence](AITextClient::Error error) mutable {
            if (!weak)
                return;
            weak->CallAfter([weak, sequence, error = std::move(error)]() mutable {
                if (!weak || sequence != weak->m_text_availability_sequence)
                    return;
                weak->m_text_availability_request.reset();
                weak->m_prompt_polish_available = false;
                weak->m_prompt_polish_unavailable_reason = error.code;
                weak->refresh_prompt_polish_controls();
            });
        });
}

void RedesignShell::request_prompt_polish()
{
    if (m_text_feature_host == nullptr || m_prompt == nullptr || !m_prompt_polish_available ||
        m_prompt_polish_state.active() || m_image_state == ImageState::Loading ||
        (m_smart_creation && smart_picture_input_selected()) || !generation_input_editable())
        return;
    const wxScopedCharBuffer encoded = m_prompt->GetValue().ToUTF8();
    const std::string prompt = encoded ? std::string(encoded.data(), encoded.length()) : std::string();
    if (!AITextClient::valid_description(prompt)) {
        m_prompt_polish_status->SetLabel(prompt.size() > AITextClient::MAX_TEXT_BYTES ?
            text("描述超过 2000 字符，请精简后再润色。") : text("请先填写描述内容。"));
        refresh_prompt_polish_controls();
        return;
    }

    const std::uint64_t sequence = m_prompt_polish_state.begin();
    const std::uint64_t image_generation = m_image_request_generation;
    const bool has_reference_image = !m_smart_creation && m_image_state == ImageState::Ready;
    const boost::filesystem::path reference_image_path =
        has_reference_image ? m_selected_image_path : boost::filesystem::path();
    const std::string job_id = m_model_generation_state.job_id;
    const std::uint64_t model_session = m_model_generation_state.model_generation_session;
    m_prompt_polish_status->SetLabel(text("正在优化描述..."));
    refresh_prompt_polish_controls();

    wxWeakRef<RedesignShell> weak(this);
    m_prompt_polish_request = m_text_feature_host->polish_image_prompt(
        {has_reference_image, reference_image_path, prompt},
        [weak, sequence, prompt, image_generation, has_reference_image, job_id, model_session]
        (AITextClient::PolishResult result) mutable {
            if (!weak)
                return;
            weak->CallAfter([weak, sequence, prompt, image_generation, has_reference_image,
                             job_id, model_session, result = std::move(result)]() mutable {
                if (weak)
                    weak->finish_prompt_polish(sequence, prompt, image_generation, has_reference_image,
                                               job_id, model_session, std::move(result));
            });
        },
        [weak, sequence, prompt, image_generation, has_reference_image, job_id, model_session]
        (AITextClient::Error error) mutable {
            if (!weak)
                return;
            weak->CallAfter([weak, sequence, prompt, image_generation, has_reference_image,
                             job_id, model_session, error = std::move(error)]() mutable {
                if (weak)
                    weak->fail_prompt_polish(sequence, prompt, image_generation, has_reference_image,
                                             job_id, model_session, std::move(error));
            });
        });
}

void RedesignShell::finish_prompt_polish(
    std::uint64_t sequence, const std::string& prompt, std::uint64_t image_generation,
    bool has_reference_image, const std::string& job_id, std::uint64_t model_session,
    AITextClient::PolishResult result)
{
    if (m_prompt == nullptr)
        return;
    if (!m_prompt_polish_state.active() || sequence != m_prompt_polish_state.sequence())
        return;
    if (!prompt_polish_request_matches(prompt, image_generation, has_reference_image, job_id, model_session)) {
        const bool task_changed = job_id != m_model_generation_state.job_id ||
            model_session != m_model_generation_state.model_generation_session;
        discard_stale_prompt_polish(sequence, task_changed);
        return;
    }

    m_prompt_polish_request.reset();
    wxString feedback;
    for (const auto& warning : result.warnings) {
        if (!feedback.empty())
            feedback += "\n";
        feedback += wxString::FromUTF8(warning);
    }
    if (result.status == "success") {
        if (!m_prompt_polish_state.finish(sequence, prompt))
            return;
        m_prompt->ChangeValue(wxString::FromUTF8(result.optimized_prompt));
        synchronize_generation_input();
        if (feedback.empty())
            feedback = text("已完成润色。");
    } else {
        m_prompt_polish_state.fail(sequence);
        if (feedback.empty())
            feedback = result.status == "needs_input" ? text("请补充描述内容。") :
                                                        text("描述存在歧义，请补充后重试。");
    }
    m_prompt_polish_status->SetLabel(feedback);
    refresh_prompt_count();
    refresh_prompt_polish_controls();
}

void RedesignShell::fail_prompt_polish(
    std::uint64_t sequence, const std::string& prompt, std::uint64_t image_generation,
    bool has_reference_image, const std::string& job_id, std::uint64_t model_session,
    AITextClient::Error error)
{
    if (!m_prompt_polish_state.active() || sequence != m_prompt_polish_state.sequence())
        return;
    if (!prompt_polish_request_matches(prompt, image_generation, has_reference_image, job_id, model_session)) {
        const bool task_changed = job_id != m_model_generation_state.job_id ||
            model_session != m_model_generation_state.model_generation_session;
        discard_stale_prompt_polish(sequence, task_changed);
        return;
    }
    if (!m_prompt_polish_state.fail(sequence))
        return;
    m_prompt_polish_request.reset();
    wxString message = error.code == "description_too_long" ? text("描述超过 2000 字符，请精简后再润色。") :
        error.code == "result_too_long" ? text("润色结果超过 2000 字符，已保留原描述。") :
        wxString::FromUTF8(error.message);
    if (!error.diagnostic_id.empty())
        message += text(" 诊断编号：") + wxString::FromUTF8(error.diagnostic_id);
    m_prompt_polish_status->SetLabel(message);
    refresh_prompt_polish_controls();
}

bool RedesignShell::prompt_polish_request_matches(
    const std::string& prompt, std::uint64_t image_generation, bool has_reference_image,
    const std::string& job_id, std::uint64_t model_session) const
{
    if (m_prompt == nullptr)
        return false;
    const wxScopedCharBuffer encoded = m_prompt->GetValue().ToUTF8();
    const std::string current = encoded ? std::string(encoded.data(), encoded.length()) : std::string();
    return current == prompt && image_generation == m_image_request_generation &&
        (!m_smart_creation || !smart_picture_input_selected()) &&
        has_reference_image == (!m_smart_creation && m_image_state == ImageState::Ready) &&
        job_id == m_model_generation_state.job_id &&
        model_session == m_model_generation_state.model_generation_session;
}

void RedesignShell::discard_stale_prompt_polish(std::uint64_t sequence, bool clear_original)
{
    if (!m_prompt_polish_state.active() || sequence != m_prompt_polish_state.sequence())
        return;
    m_prompt_polish_request.reset();
    m_prompt_polish_state.cancel(clear_original);
    if (m_prompt_polish_status)
        m_prompt_polish_status->SetLabel(wxEmptyString);
    refresh_prompt_polish_controls();
}

void RedesignShell::cancel_prompt_polish(bool clear_original)
{
    if (m_prompt_polish_request) {
        m_prompt_polish_request->cancel();
        m_prompt_polish_request.reset();
    }
    m_prompt_polish_state.cancel(clear_original);
    if (m_prompt_polish_status)
        m_prompt_polish_status->SetLabel(wxEmptyString);
    refresh_prompt_polish_controls();
}

void RedesignShell::restore_original_prompt()
{
    if (m_prompt_polish_state.active() || m_prompt == nullptr || !generation_input_editable())
        return;
    const auto original = m_prompt_polish_state.restore();
    if (!original)
        return;
    m_prompt->ChangeValue(wxString::FromUTF8(*original));
    m_prompt_polish_status->SetLabel(wxEmptyString);
    synchronize_generation_input();
    refresh_prompt_count();
    refresh_prompt_polish_controls();
}

void RedesignShell::refresh_prompt_polish_controls()
{
    if (m_prompt == nullptr || m_prompt_polish_button == nullptr)
        return;
    const bool active = m_prompt_polish_state.active();
    const bool editable = generation_input_editable();
    const wxScopedCharBuffer encoded = m_prompt->GetValue().ToUTF8();
    const std::string value = encoded ? std::string(encoded.data(), encoded.length()) : std::string();
    const bool valid_prompt = AITextClient::valid_description(value);

    if (!m_smart_creation)
        m_prompt_polish_button->SetLabel(active ? text("润色中...") : text("AI润色"));
    m_prompt_polish_button->Enable(!active && editable && (!m_smart_creation || !smart_picture_input_selected()) &&
                                   m_prompt_polish_available && valid_prompt);
    const auto unavailable_hint = m_prompt_polish_unavailable_reason == "preferred_text_model_unavailable"
        ? text("YOYOClaw 文本白名单中没有可用的 Auto、Qwen 或 GLM 模型")
        : text("YOYOClaw 文本能力当前不可用");
    m_prompt_polish_button->SetToolTip(m_prompt_polish_available ? text("优化当前描述") : unavailable_hint);
    if (m_prompt_polish_availability_hint) {
        // Disabled native controls do not show their tooltips on Windows.
        m_prompt_polish_availability_hint->SetToolTip(unavailable_hint);
        m_prompt_polish_availability_hint->Show(editable && valid_prompt && !m_prompt_polish_available &&
            m_prompt_polish_unavailable_reason != "checking");
    }
    m_prompt->Enable(editable);
    m_prompt->SetEditable(editable && !active);
    if (m_upload_surface)
        m_upload_surface->Enable(editable && !active);
    if (m_generate_button && active)
        m_generate_button->Enable(false);
    if (m_restore_prompt)
        m_restore_prompt->Show(m_prompt_polish_state.can_restore() && !active);
    if (m_prompt_polish_status) {
        m_prompt_polish_status->Show(!m_prompt_polish_status->GetLabel().empty());
        const int width = m_image_settings_content ? m_image_settings_content->GetClientSize().x : FromDIP(330);
        wxClientDC dc(m_prompt_polish_status);
        dc.SetFont(m_prompt_polish_status->GetFont());
        wxString wrapped;
        const wxSize extent = Label::split_lines(dc, std::max(FromDIP(160), width - FromDIP(42)),
                                                 m_prompt_polish_status->GetLabel(), wrapped);
        m_prompt_polish_status->SetLabel(wrapped);
        m_prompt_polish_status->SetMinSize(wxSize(-1, extent.y + FromDIP(2)));
        m_prompt_polish_status->InvalidateBestSize();
    }
    m_prompt_polish_button->Refresh(false);
    if (m_smart_creation) refresh_smart_input_tabs();
    if (m_image_settings_content)
        m_image_settings_content->Layout();
    layout_image_settings();
}

bool RedesignShell::generation_input_editable() const
{
    return m_image_state != ImageState::Loading && !m_submit_in_progress && !m_model_generation_state.busy &&
           !(m_model_generation_host && m_model_generation_host->creation_editing_locked()) &&
           m_model_generation_state.stage != ModelGenerationUIStage::GeneratingDesign &&
           m_model_generation_state.stage != ModelGenerationUIStage::GeneratingModel;
}

bool RedesignShell::request_open_history(const std::string& job_id)
{
    if (!generation_input_editable() || job_id.empty() || !m_model_generation_host ||
        !(m_smart_creation ? m_model_generation_host->request_open_history(job_id) : m_model_generation_host->request_open_image_history(job_id))) return false;
    cancel_prompt_polish(true);
    const auto state = m_model_generation_host->snapshot();
    m_pending_workbench_job.clear();
    apply_model_generation_state(state);
    update_image_state();
    return true;
}

void RedesignShell::restore_image_input(const ModelGenerationUIInput& input)
{
    m_generation_input_rejected = m_generation_options_rejected = false;
    // Explicit context switches replace the source and the design together.
    // Ordinary refreshes must not overwrite an uploaded, unsubmitted draft.
    ++m_image_request_generation;
    ++m_image_content_generation;
    m_selected_image_path = boost::filesystem::path(wxString::FromUTF8(input.image_path).ToStdWstring());
    m_selected_image = wxImage();
    if (!m_selected_image_path.empty()) {
        try {
            m_selected_image.LoadFile(m_selected_image_path.wstring());
        } catch (const boost::filesystem::filesystem_error&) {
        }
    }
    m_image_state = m_selected_image.IsOk() ? ImageState::Ready :
        (m_smart_creation && !m_selected_image_path.empty() ? ImageState::Failed : ImageState::Empty);
    if (m_smart_creation)
        m_smart_input_mode = smart_creation_history_mode(input, m_image_state == ImageState::Ready);
    m_last_preview_bounds = wxDefaultSize;
}

bool RedesignShell::smart_picture_input_selected() const
{
    return !m_smart_creation || m_smart_input_mode == SmartCreationInputMode::Image;
}

void RedesignShell::refresh_smart_input_tabs()
{
    if (!m_smart_text_page) return;
    const bool picture = smart_picture_input_selected();
    const bool editable = generation_input_editable() && !m_prompt_polish_state.active();
    for (size_t i = 0; i < m_smart_input_tabs.size(); ++i) {
        auto* button = m_smart_input_tabs[i];
        const wxColour background = button->GetBackgroundColour();
        button->set_secondary_face((i == 0) == picture ?
            smart_creation_opaque_colour(wxColour(255, 255, 255, 51), background) : background);
        button->Enable(editable);
    }
    if (m_upload_surface->IsShown() != picture) {
        m_upload_surface->Show(picture);
        m_smart_text_page->Show(!picture);
    }
    m_smart_text_page->Layout();
    m_upload_surface->GetParent()->Layout();
}

void RedesignShell::select_smart_input_mode(SmartCreationInputMode mode)
{
    if (!m_smart_creation || mode == m_smart_input_mode || !generation_input_editable() || m_prompt_polish_state.active())
        return;
    m_smart_input_mode = mode;
    if (m_model_generation_host) m_model_generation_host->note_smart_input_tab_changed();
    show_generation_error({});
    refresh_smart_input_tabs();
    synchronize_generation_input();
    update_image_state();
}

void RedesignShell::request_generate_design()
{
    if (m_prompt_polish_state.active() || m_submit_in_progress || !generation_input_editable())
        return;
    if (!m_smart_creation) {
        // The separate image-design page keeps its original interaction.
        m_submit_in_progress = true;
        if (!synchronize_generation_options() || !synchronize_generation_input()) {
            m_submit_in_progress = false;
            apply_model_generation_state(m_model_generation_host->snapshot());
            return;
        }
        m_image_design_draft.begin_submission();
        const bool requested = m_model_generation_host && m_model_generation_host->request_generate_smart();
        m_image_design_draft.end_submission(m_model_generation_host ? m_model_generation_host->snapshot() : ModelGenerationUIState());
        m_submit_in_progress = false;
        apply_model_generation_state(m_model_generation_host ? m_model_generation_host->snapshot() : ModelGenerationUIState());
        if (requested && m_smart_generation_view) m_smart_generation_view->generation_started();
        return;
    }
    if (!m_model_generation_host || !m_model_generation_host->snapshot().can_click_generate_smart ||
        (m_smart_generation_view && m_smart_generation_view->loading())) return;
    // Freeze the selected input before synchronization can publish a host snapshot.
    const auto input = current_generation_input();
    if (const auto* reason = smart_creation_missing_input(input, m_smart_input_mode)) {
        show_generation_error(reason);
        return;
    }
    const auto options = current_generation_options();
    std::string rejection;
    const auto rejected = [&rejection](const std::string& reason) { rejection = reason; };
    m_submit_in_progress = true;
    m_option_sync_ok = m_model_generation_host->synchronize_options(options, rejected);
    m_input_sync_ok = m_option_sync_ok && m_model_generation_host->synchronize_input(input, rejected);
    m_generation_options_rejected = !m_option_sync_ok;
    m_generation_input_rejected = !m_input_sync_ok;
    if (!m_option_sync_ok || !m_input_sync_ok) {
        m_submit_in_progress = false;
        apply_model_generation_state(m_model_generation_host->snapshot());
        show_generation_error(rejection.empty() ? "sync_failed" : rejection);
        return;
    }
    show_generation_error({});
    m_image_design_draft.begin_submission();
    const bool requested = m_model_generation_host->request_generate_smart(rejected);
    m_image_design_draft.end_submission(m_model_generation_host != nullptr ? m_model_generation_host->snapshot() : ModelGenerationUIState());
    if (!requested) {
        m_submit_in_progress = false;
        apply_model_generation_state(m_model_generation_host != nullptr ? m_model_generation_host->snapshot() : ModelGenerationUIState());
        if (!rejection.empty()) show_generation_error(rejection);
        return;
    }
    m_submit_in_progress = false;
    apply_model_generation_state(m_model_generation_host->snapshot());
    if (m_smart_generation_view) m_smart_generation_view->generation_started();
}

void RedesignShell::request_primary_action()
{
    if (m_model_generation_host && m_model_generation_host->creation_editing_locked()) {
        navigate_to_workbench();
        return;
    }
    request_generate_design();
}

void RedesignShell::request_secondary_action()
{
    bool handled = false;
    switch (m_secondary_action) {
    case SecondaryAction::Stop:
        handled = m_model_generation_host != nullptr && m_model_generation_host->request_stop();
        break;
    case SecondaryAction::RetryService:
        handled = m_model_generation_host != nullptr && m_model_generation_host->request_retry_service();
        break;
    case SecondaryAction::RestoreLatest:
        handled = m_model_generation_host != nullptr && m_model_generation_host->request_restore_latest();
        break;
    case SecondaryAction::Restart:
        handled = m_model_generation_host != nullptr && m_model_generation_host->request_restart();
        break;
    case SecondaryAction::ReturnToDesign:
        return_to_image_design();
        return;
    case SecondaryAction::None:
        return;
    }
    if (handled)
        apply_model_generation_state(m_model_generation_host->snapshot());
}

void RedesignShell::ensure_design_image(const std::string& path)
{
    const wxString decoded = wxString::FromUTF8(path.c_str());
    if (decoded.empty()) {
        clear_design_image();
        m_design_image_state = ImageState::Failed;
        return;
    }
    const boost::filesystem::path requested(decoded.ToStdWstring());
    if (requested == m_design_image_path && m_design_image_state != ImageState::Empty)
        return;

    const std::uint64_t generation = ++m_design_image_request_generation;
    m_design_image_path = requested;
    m_design_image = wxImage();
    m_design_image_state = ImageState::Loading;
    const auto task = m_design_image_scope.begin(path);
    wxWeakRef<RedesignShell> weak(this);
    const bool accepted = Presentation::background_tasks().submit(task,
        [requested](const Presentation::TaskContext& context) {
            wxImage image;
            if (!context.canceled()) image.LoadFile(wxString(requested.wstring()));
            return image;
        }, [weak, task, generation](Presentation::TaskResult<wxImage> result) {
            if (!weak || !weak->m_design_image_scope.matches(task) ||
                generation != weak->m_design_image_request_generation) return;
            if (!result.value || !result.value->IsOk()) {
                weak->m_design_image_state = ImageState::Failed;
                weak->apply_model_generation_state(weak->m_model_generation_state); return;
            }
            weak->m_design_image = std::move(*result.value);
            weak->m_design_image_state = ImageState::Ready;
            weak->update_image_state(); weak->m_last_preview_bounds = wxDefaultSize;
            weak->apply_model_generation_state(weak->m_model_generation_state);
        }, Presentation::TaskPriority::Visible);
    if (!accepted) m_design_image_state = ImageState::Failed;

}

void RedesignShell::clear_design_image()
{
    if (m_design_image_state == ImageState::Empty && m_design_image_path.empty())
        return;
    ++m_design_image_request_generation;
    m_design_image_scope.cancel();
    m_design_image = wxImage();
    m_design_image_path.clear();
    m_design_image_state = ImageState::Empty;
}

bool RedesignShell::navigate_to(Page page)
{
    if (page == Page::Model && owns_model_workflow()) return navigate_to_workbench();
    if (page == Page::Slice) return navigate_to_slice();
    return navigate_to_impl(page, false);
}

void RedesignShell::update_navigation()
{
    const auto selected = m_page_coordinator.navigation_page();
    wxWindow* active = nullptr;
    for (std::size_t i = 0; i < m_nav_buttons.size(); ++i) {
        if (!m_nav_buttons[i]) continue;
        const bool current = redesign_navigation_items[i].page == selected;
        static_cast<Button*>(m_nav_buttons[i])->SetValue(current);
        if (current) active = m_nav_buttons[i];
    }
    if (m_navigation_indicator)
        static_cast<ShellNavigationIndicator*>(m_navigation_indicator)->follow(active);
}

wxWindow* RedesignShell::page_route_root(Page page, ModelView) const
{
    if (page == Page::Image && m_page_coordinator.advanced()) return m_advanced_workspace;
    const auto index = static_cast<std::size_t>(page);
    if (index >= m_pages.size()) return nullptr;
    return m_pages[index];
}

wxWindow* RedesignShell::active_page_focus_root() const
{
    return page_route_root(m_page_coordinator.page(), m_page_coordinator.view());
}

void RedesignShell::remember_active_page_focus()
{
    auto* root = active_page_focus_root();
    auto* focus = wxWindow::FindFocus();
    if (!root || !focus || (focus != root && !root->IsDescendant(focus))) return;
    if (m_page_coordinator.page() == Page::Slice)
        m_model_view_focus[static_cast<std::size_t>(m_page_coordinator.view())] = focus;
    else
        m_page_focus[static_cast<std::size_t>(m_page_coordinator.page())] = focus;
}

void RedesignShell::restore_active_page_focus()
{
    auto* root = active_page_focus_root();
    auto* focus = m_page_coordinator.page() == Page::Slice
        ? m_model_view_focus[static_cast<std::size_t>(m_page_coordinator.view())].get()
        : m_page_focus[static_cast<std::size_t>(m_page_coordinator.page())].get();
    if (root && focus && focus->IsEnabled() && focus->IsShownOnScreen() &&
        (focus == root || root->IsDescendant(focus)))
        focus->SetFocus();
}

void RedesignShell::add_workspace_page(wxWindow* root, Page page)
{
    const bool inset = page == Page::Assets || page == Page::Image || page == Page::Account;
    m_content_host->GetSizer()->Add(root, 1, wxEXPAND | (inset ? wxLEFT : 0), inset ? FromDIP(4) : 0);
}

bool RedesignShell::prepare_workspace_page(Page page, ModelView view)
{
    auto* root = page_route_root(page, view);
    if (!root || !m_content_host || root->GetParent() != m_content_host) return false;
    auto bounds = m_content_host->GetClientRect();
    if (bounds.IsEmpty()) return false;
    const auto dpi = m_content_host->GetDPI();
    auto& layout = m_workspace_page_layout[RedesignPageCoordinator::key(page, ModelView::Slicing,
                                                                    m_page_coordinator.advanced())];
    auto* item = m_content_host->GetSizer()->GetItem(root);
    if (!item) return false;
    if (item->GetFlag() & wxLEFT) {
        const int inset = FromDIP(4);
        item->SetBorder(inset);
        bounds.x += inset;
        bounds.width = std::max(0, bounds.width - inset);
    }
    if (layout.bounds == bounds && layout.dpi == dpi && root->GetRect() == bounds) return false;
    layout = {bounds, dpi};
    if (page == Page::Slice) m_presented_preview_size = wxSize();
    const bool size_changed = root->GetSize() != bounds.GetSize();
    if (root->GetRect() != bounds) root->SetSize(bounds);
    if (!size_changed) root->Layout();
    return true;
}

void RedesignShell::prewarm_workspace_pages(wxIdleEvent& event)
{
    event.Skip();
    if (m_presentation_stopping || !IsEnabled() || !IsShownOnScreen() ||
        m_page_coordinator.transition().active()) return;
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    if (owner && owner->IsIconized()) return;
    for (std::size_t i = 0; i < m_pages.size(); ++i) {
        const auto page = static_cast<Page>(i);
        if (prepare_workspace_page(page, m_page_coordinator.view())) {
            if (page == Page::Assets && m_assets_workspace) m_assets_workspace->prepare();
            event.RequestMore();
            break;
        }
    }
}

void RedesignShell::show_workspace_page(wxWindow* source, wxWindow* target)
{
#ifdef __WXMSW__
    if (source != target && m_page_fade) m_page_fade->stop();
#endif
    if (target && !target->IsShown()) {
        target->Raise();
        target->Show();
    }
    if (source && source != target) source->Hide();
}

void RedesignShell::cancel_page_fade()
{
    m_page_coordinator.transition().cancel_fade();
#ifdef __WXMSW__
    if (m_page_fade) m_page_fade->stop();
#endif
}

void RedesignShell::begin_page_fade([[maybe_unused]] RedesignPageTransition::Token token)
{
#ifdef __WXMSW__
    if (!m_page_fade) return;
    auto* root = active_page_focus_root();
    auto* owner = wxDynamicCast(wxGetTopLevelParent(this), wxTopLevelWindow);
    if (!root || !root->IsShownOnScreen() || !owner || !owner->IsActive() || owner->IsIconized()) return;
    // The printing presenter can mount the native canvas after this route
    // commits. Keep its reserved viewport clear even before it is mounted.
    wxWindow* reserved_viewport = m_page_coordinator.page() == Page::Print && m_print_page
        ? m_print_page->preview_host() : nullptr;
    m_page_fade->show(*root, reserved_viewport, token);
#endif
}

void RedesignShell::trace_page_transition(RedesignPageTransition::Token token, const char* stage) const
{
    if (!std::getenv("ORCASLICER_UI_LATENCY_TRACE")) return;
    const auto& transition = m_page_coordinator.transition();
    const auto source = transition.source();
    const auto target = transition.target();
    const auto route = std::to_string(source.page) + "." + std::to_string(source.view) + "-" +
        std::to_string(target.page) + "." + std::to_string(target.view) + "#" + std::to_string(token);
    DiagnosticStageTimer("ORCASLICER_UI_LATENCY_TRACE", "WorkspacePageTransition",
        route, m_page_transition_requested)(stage);
}

bool RedesignShell::navigate_to_impl(Page page, bool allow_locked_image_view, bool fade, NavigationIntent intent)
{
    const auto requested = std::chrono::steady_clock::now();
    if (m_presentation_stopping) return false;
    if (m_page_coordinator.advanced() && m_advanced_workspace && !m_advanced_workspace->navigation_allowed()) return false;
    const bool keeps_presented_workbench = page == Page::Model &&
        m_page_coordinator.page() == Page::Model && m_page_coordinator.view() == ModelView::Workbench;
    wxWeakRef<RedesignShell> weak(this);
    if (block_workbench_navigation(!keeps_presented_workbench, [weak, page, allow_locked_image_view, fade, intent] {
            if (weak) weak->navigate_to_impl(page, allow_locked_image_view, fade, intent);
        })) return false;
    if (handle_preview_sidebar_navigation(page, intent)) return true;
    release_navigation_waits();
    if (m_page_coordinator.transition().active()) {
        m_page_coordinator.queue_navigation(page, ModelView::Workbench, fade);
        return true;
    }
    m_page_coordinator.clear_queued_navigation();
    const std::size_t index = static_cast<std::size_t>(page);
    if (index >= m_pages.size() || m_pages[index] == nullptr)
        return false;

    // Orca may select preview directly when a native slice completes. Remember
    // the visible native subview before hiding it, including that automatic path.
    if (m_native_slicing && native_workspace_visible()) {
        const auto* plate = m_plater->get_partplate_list().get_curr_plate();
        m_page_coordinator.select_route(Page::Slice, m_plater->is_preview_shown() && plate && plate->is_slice_result_valid()
            ? ModelView::Preview : ModelView::Slicing);
    }
    const auto former = m_page_coordinator.page();
    auto* source = active_page_focus_root();
    auto* target = page_route_root(page, ModelView::Workbench);
    if (!target) return false;
    const bool view_only = page == Page::Image && m_model_generation_host &&
        m_model_generation_host->creation_editing_locked();
    if (former == page && target->IsShown() && m_image_page_view_only == view_only)
        return true;

    remember_active_page_focus();
    const auto transition = m_page_coordinator.transition().begin(
        {int(former), int(m_page_coordinator.view())}, {int(page), int(ModelView::Workbench)}, fade);
    if (!transition) return false;
    m_page_transition_requested = requested;
    trace_page_transition(*transition, prepare_workspace_page(page, ModelView::Workbench)
        ? "layout-prepared" : "layout-reused");
    m_page_coordinator.transition().mark_ready(*transition);
    m_image_page_view_only = view_only;
    m_page_coordinator.select_route(page);
    switch (page) {
    case Page::Assets: m_active_tab_id = wxString::FromUTF8(kRedesignAssetsTabId); break;
    case Page::Image: m_active_tab_id = TAB_ID_HOME; break;
    case Page::Model: m_active_tab_id = TAB_ID_GENERATE_3D; break;
    case Page::Print: m_active_tab_id = TAB_ID_MONITOR; break;
    case Page::Account: m_active_tab_id = "honor-account"; break;
    case Page::Slice:
    case Page::Count: break;
    }
    show_workspace_page(source, target);
    if (!end_page_transition(*transition, true)) return false;
    ++m_creation_navigation_epoch;
    refresh_navigation();
    restore_active_page_focus();
    trace_page_transition(*transition, "revealed");

    // Visibility is committed before notifying presenters. State and geometry
    // updates use their existing schedulers and may be coalesced with a new route.
    m_workflow_layout_pending |= former == Page::Slice || former == Page::Print || page == Page::Print;
    m_surface_refresh.request(Presentation::Dirty::Visibility);
    if (m_account_started) m_account_startup = false;
    return true;
}

void RedesignShell::refresh_navigation()
{
    update_navigation();
    if (m_account_nav) m_account_nav->set_secondary_face(m_page_coordinator.page() == Page::Account
        ? wxColour(77, 65, 32) : wxColour(33, 33, 35));
}

bool RedesignShell::navigate_to_image_view()
{
    return navigate_to_impl(Page::Image, true);
}

void RedesignShell::present_image_page()
{
    if (m_smart_history_input && m_page_coordinator.page() == Page::Image && !m_page_coordinator.advanced() &&
        generation_input_editable()) {
        auto input = image_design_input_for_editing(std::move(*m_smart_history_input));
        m_smart_history_input.reset();
        cancel_prompt_polish(true);
        restore_image_input(input);
        m_prompt->ChangeValue(wxString::FromUTF8(input.prompt));
        if (m_custom_style) m_custom_style->ChangeValue(wxString::FromUTF8(input.custom_style));
        m_selected_style_id = input.style;
        if (ModelGenerationPresentation::style_selection(input.style) == 2)
            m_last_stylized_style = ModelGenerationPresentation::stylized_style_selection(input.style);
        m_image_design_draft.begin(m_model_generation_state);
        m_model_generation_host->note_smart_input_tab_changed();
        synchronize_generation_input();
        update_image_state();
    }
    // Live publishers already apply newer snapshots. Returning to an existing
    // page only updates the visibility of its retained preview.
    refresh_inline_generation();
}

bool RedesignShell::navigate_to_tab(const wxString& id)
{
    // Native preset updates replay the current route while publishing the
    // project. The workbench import owns the transition to the slicing view.
    if ((m_restoring_import_project || (m_import_in_progress && m_import_session &&
        m_import_session->phase() == WorkbenchImportPhase::Committing)) &&
        (id.empty() || id == m_active_tab_id || id == TAB_ID_PREPARE || id == TAB_ID_PREVIEW))
        return true;
    release_navigation_waits();
    if (id.empty())
        return true;
    if (owns_model_workflow() && (id == TAB_ID_PREPARE || id == TAB_ID_PREVIEW)) {
        if (id == TAB_ID_PREPARE && m_plater->is_loading_project() && !m_plater->model().objects.empty())
            request_initial_slicing_camera();
        return show_model_view(id == TAB_ID_PREVIEW ? ModelView::Preview : ModelView::Slicing);
    }

    Page page;
    if (id == wxString::FromUTF8(kRedesignAssetsTabId))
        page = Page::Assets;
    else if (id == "honor-account")
        page = Page::Account;
    else if (id == TAB_ID_HOME)
        page = Page::Image;
    else if (id == TAB_ID_GENERATE_3D)
        page = Page::Model;
    else if (id == TAB_ID_PREPARE || id == TAB_ID_PREVIEW || id == TAB_ID_MONITOR ||
             id == TAB_ID_MONITOR_WEB || id == TAB_ID_MULTI_DEVICE || id == TAB_ID_CALIBRATION)
        page = Page::Print;
    else if (id == TAB_ID_PROJECT)
        page = Page::Assets;
    else {
        // A plugin or an older caller may still send a legacy page id while
        // migration is in progress. Keep that request inside the new shell
        // instead of exposing a route back to the legacy notebook.
        BOOST_LOG_TRIVIAL(warning) << "[UiRedesign] unmapped legacy tab routed to Assets: " << id;
        page = Page::Assets;
    }

    if (page == Page::Print && m_print_page != nullptr) {
        if (id == TAB_ID_PREPARE || id == TAB_ID_PREVIEW)
            m_print_page->show_prepare();
        else if (id == TAB_ID_MONITOR || id == TAB_ID_MONITOR_WEB)
            m_print_page->show_monitor();
    }
    const bool navigated = page == Page::Image ? navigate_to_image_view() : navigate_to(page);
    if (!navigated)
        return false;
    // navigate_to() sets the host's canonical id. Restore the original
    // semantic request so command availability and status queries do not
    // mistake Preview/Monitor/Multi-device for Prepare merely because they
    // share the same migration host.
    m_active_tab_id = id;
    return true;
}

void RedesignShell::show_printer_media()
{
    if (block_workbench_navigation() || m_import_in_progress || m_page_coordinator.transition().active() || !m_print_page) return;
    m_print_page->show_media();
    navigate_to(Page::Print);
}

bool RedesignShell::settings_printer_switch_blocked() const
{
    return m_import_in_progress || m_slicing_state.orientation_running ||
        workbench_slice_running(false, m_slicing_state.official.phase) ||
        (m_model_generation_host && m_model_generation_host->settings_printer_switch_blocked());
}

void RedesignShell::settings_printer_switch_applied()
{
    if (m_model_generation_host) m_model_generation_host->settings_printer_switch_applied();
    refresh_printer_state();
    refresh_print_preparation_action();
}

void RedesignShell::refresh_printer_state()
{
    if (m_print_page != nullptr)
        m_print_page->refresh_state();
}

wxString RedesignShell::active_tab_id() const
{
    if (m_page_coordinator.page() == Page::Print && m_print_page != nullptr) {
        // Prepare/Preview belong to the model workflow when it is enabled.
        if (owns_model_workflow() || m_print_page->monitoring())
            return TAB_ID_MONITOR;
        if (m_active_tab_id == TAB_ID_MONITOR)
            return TAB_ID_PREPARE;
    }
    return m_active_tab_id;
}
void RedesignShell::bind_upload_click(wxWindow* window)
{
    bind_upload_activation(window, [this](wxMouseEvent&) { choose_image(); });
}

void RedesignShell::choose_image()
{
    if (m_reference_image_picker_open || m_history_open_request) return;
    if (!smart_picture_input_selected() || m_prompt_polish_state.active() || !generation_input_editable()) {
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] stage=picker_ignored reason=input_not_editable";
        return;
    }
    wxString directory = wxStandardPaths::Get().GetUserDir(wxStandardPaths::Dir_Pictures);
    if (!m_selected_image_path.empty())
        directory = wxString(m_selected_image_path.parent_path().wstring());
    else if (wxGetApp().app_config != nullptr) {
        const std::string saved = wxGetApp().app_config->get("model_generation_image_directory");
        if (!saved.empty() && boost::filesystem::is_directory(saved))
            directory = wxString::FromUTF8(saved);
    }
    // Declare the hook first so it outlives the dialog holding its pointer.
    std::unique_ptr<ImagePickerDiagnostics> diagnostics;
    wxFileDialog dialog(this, text("选择参考图"), directory, wxEmptyString,
                        text("PNG、JPEG 和静态 WebP 图片 (*.png;*.jpg;*.jpeg;*.webp)|*.png;*.jpg;*.jpeg;*.webp"),
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    diagnostics = std::make_unique<ImagePickerDiagnostics>(dialog);
    diagnostics->log(dialog.SetCustomizeHook(*diagnostics) ? "hook_registered" : "hook_unavailable");
    diagnostics->log("show_modal_begin");
    wxWeakRef<RedesignShell> weak(this);
    m_reference_image_picker_open = true;
    const Slic3r::ScopeGuard picker([weak] {
        if (weak) weak->m_reference_image_picker_open = false;
    });
    const int result = dialog.ShowModal();
    diagnostics->log(result == wxID_OK ? "returned_ok" : result == wxID_CANCEL ? "returned_cancel" : "returned_other");
    if (weak && !weak->m_presentation_stopping && result == wxID_OK)
        weak->accept_image(dialog.GetPath());
}

void RedesignShell::accept_image(const wxString& path)
{
    if (!smart_picture_input_selected() || m_prompt_polish_state.active() || !generation_input_editable()) {
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] stage=load_ignored reason=input_not_editable"
            << " already_loading=" << (m_image_state == ImageState::Loading);
        return;
    }
    const ImageState previous_state = m_image_state;
    const std::uint64_t generation = ++m_image_request_generation;
    const auto started = ImageDiagnosticClock::now();
    BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=load_begin";
    m_image_state = ImageState::Loading;
    update_image_state();
    apply_model_generation_state(m_model_generation_state);
    CallAfter([this, path, generation, previous_state, started] {
        if (generation != m_image_request_generation) {
            BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=stale_callback"
                << " elapsed_ms=" << image_diagnostic_elapsed(started);
            return;
        }
        const boost::filesystem::path selected_path(path.ToStdWstring());
        bool valid = false;
        wxImage image;
        try {
            BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=validate_begin"
                << " elapsed_ms=" << image_diagnostic_elapsed(started);
            valid = ModelGenerationPresentation::is_supported_image(selected_path);
            BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=validate_end valid=" << valid
                << " elapsed_ms=" << image_diagnostic_elapsed(started);
            if (valid) {
                BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=decode_begin"
                    << " elapsed_ms=" << image_diagnostic_elapsed(started);
                image.LoadFile(path);
                BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=decode_end valid=" << image.IsOk()
                    << " elapsed_ms=" << image_diagnostic_elapsed(started);
            }
        } catch (const boost::filesystem::filesystem_error& error) {
            BOOST_LOG_TRIVIAL(warning) << "[ImageUpload] load=" << generation << " stage=filesystem_error"
                << " error_code=" << error.code().value() << " category=" << error.code().category().name()
                << " elapsed_ms=" << image_diagnostic_elapsed(started);
            valid = false;
        }
        if (!valid || !image.IsOk()) {
            BOOST_LOG_TRIVIAL(warning) << "[ImageUpload] load=" << generation << " stage=load_rejected"
                << " elapsed_ms=" << image_diagnostic_elapsed(started);
            m_image_state = previous_state == ImageState::Ready ? ImageState::Ready : ImageState::Failed;
            update_image_state();
            apply_model_generation_state(m_model_generation_state);
            wxMessageBox(text("请选择可完整打开、宽高至少 64 px 且不超过 20 MB 的 PNG、JPEG 或静态 WebP 图片。动画 WebP 请先导出为静态图片。"),
                         text("图片不可用"), wxOK | wxICON_ERROR, this);
            return;
        }
        m_selected_image = std::move(image);
        ++m_image_content_generation;
        m_selected_image_path = selected_path;
        m_image_design_draft.begin(m_model_generation_state);
        clear_design_image(); // Invalidates any queued load of the previous 2D result.
        if (wxGetApp().app_config != nullptr)
            wxGetApp().app_config->set("model_generation_image_directory", selected_path.parent_path().string());
        m_image_state = ImageState::Ready;
        m_last_preview_bounds = wxDefaultSize;
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=preview_update_begin"
            << " elapsed_ms=" << image_diagnostic_elapsed(started);
        {
            // Only the synchronous widget handoff is frozen. File decoding and
            // host input synchronization remain outside this short layout scope.
            wxWindowUpdateLocker handoff(m_image_page);
            update_image_state();
        }
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=input_sync_begin"
            << " elapsed_ms=" << image_diagnostic_elapsed(started);
        synchronize_generation_input();
        BOOST_LOG_TRIVIAL(info) << "[ImageUpload] load=" << generation << " stage=load_end input_sync_ok=" << m_input_sync_ok
            << " can_generate_design=" << m_model_generation_state.can_generate_design
            << " input_editable=" << generation_input_editable()
            << " elapsed_ms=" << image_diagnostic_elapsed(started);
    });
}

void RedesignShell::clear_image()
{
    if (!smart_picture_input_selected() || m_prompt_polish_state.active() || !generation_input_editable())
        return;
    ++m_image_request_generation;
    m_preview_resize_timer.Stop();
    m_selected_image = wxImage();
    ++m_image_content_generation;
    m_selected_image_path.clear();
    m_image_state = ImageState::Empty;
    m_last_preview_bounds = wxDefaultSize;
    synchronize_generation_input();
    // Input synchronization also clears the old design result. Lay out the
    // empty workspace only after both image states have been updated.
    update_image_state();
}

void RedesignShell::update_preview_bitmap()
{
    m_preview_resize_timer.Stop();
    // Progress snapshots must not invalidate the native windows covering the
    // inline feedback, or resample an input bitmap that is currently hidden.
    if (!m_image_page || !m_preview_host || !m_preview_host->IsShownOnScreen() || !m_preview ||
        !m_result_preview || !m_source_preview_card || !m_result_preview_card)
        return;
    const bool source_ready = (m_image_state == ImageState::Ready || m_image_state == ImageState::Loading)
                              && m_selected_image.IsOk();
    const wxSize available = m_preview_host->GetClientSize();
    if (available.x < FromDIP(240) || available.y < FromDIP(240))
        return;

    const int gap = FromDIP(16);
    const int maximum_width = std::max(FromDIP(96), source_ready
        && !m_smart_creation ? (available.x - FromDIP(48) - gap) / 2 : available.x - FromDIP(48));
    const int maximum_height = std::max(FromDIP(128), available.y - FromDIP(92));
    const double aspect = 503.0 / 671.0;
    int width = std::min(FromDIP(503), maximum_width);
    int height = static_cast<int>(std::round(width / aspect));
    if (height > std::min(FromDIP(671), maximum_height)) {
        height = std::min(FromDIP(671), maximum_height);
        width = static_cast<int>(std::round(height * aspect));
    }
    const wxSize bounds(std::max(FromDIP(96), width), std::max(FromDIP(128), height));
    const bool bounds_changed = bounds != m_last_preview_bounds;
    m_last_preview_bounds = bounds;
    const wxSize image_bounds(std::max(1, bounds.x - FromDIP(4)), std::max(1, bounds.y - FromDIP(4)));
    if (bounds_changed) {
        m_preview->SetMinSize(bounds);
        m_preview->SetMaxSize(bounds);
        m_result_preview->SetMinSize(bounds);
        m_result_preview->SetMaxSize(bounds);
        const wxSize card_size(bounds.x, bounds.y + FromDIP(36));
        m_source_preview_card->SetMinSize(card_size);
        m_source_preview_card->SetMaxSize(card_size);
        m_result_preview_card->SetMinSize(card_size);
        m_result_preview_card->SetMaxSize(card_size);
    }
    if (bounds_changed) {
        m_preview_host->Layout();
        m_source_preview_card->Layout();
        m_result_preview_card->Layout();
        m_preview_host->Refresh(false);
    }
    const double dpi = GetDPIScaleFactor();
    if (source_ready && !m_source_bitmap_cache.current(m_image_content_generation, image_bounds, dpi)) {
        const auto bitmap = rounded_thumbnail(m_selected_image, image_bounds, FromDIP(10), true, true);
        m_preview->SetBitmap(bitmap);
        if (bitmap.IsOk()) m_source_bitmap_cache.installed(m_image_content_generation, image_bounds, dpi);
        wxString trace;
        if (wxGetEnv("ORCASLICER_UI_LATENCY_TRACE", &trace) && trace == "1")
            BOOST_LOG_TRIVIAL(info) << "[UiCreationPreview] action=source_bitmap content=" << m_image_content_generation;
    } else if (!source_ready && m_source_bitmap_cache.has_bitmap()) {
        m_preview->SetBitmap(wxBitmap());
        m_source_bitmap_cache.reset();
    }
    // Placeholder/spinner repainting must not clear the active task clock.
    if (m_design_image_state == ImageState::Ready && m_design_image.IsOk() &&
        !m_design_bitmap_cache.current(m_design_image_request_generation, image_bounds, dpi)) {
        const auto bitmap = rounded_thumbnail(m_design_image, image_bounds, FromDIP(10), true, true);
        m_result_preview->SetBitmap(bitmap);
        if (bitmap.IsOk()) m_design_bitmap_cache.installed(m_design_image_request_generation, image_bounds, dpi);
    }
}

void RedesignShell::update_image_state()
{
    const bool ready = m_image_state == ImageState::Ready;
    const bool loading = m_image_state == ImageState::Loading;
    bool upload_layout = false, center_layout = false;
    const auto show = [](wxWindow* window, bool value, bool& dirty) {
        if (window && window->IsShown() != value) { window->Show(value); dirty = true; }
    };
    const auto label = [&upload_layout](wxWindow* window, const wxString& value) {
        if (window->GetLabel() != value) { window->SetLabel(value); upload_layout = true; }
    };
    show(m_upload_icon->GetParent(), !ready, upload_layout);
    show(m_upload_thumbnail, ready, upload_layout);
    show(m_upload_status, !ready, upload_layout);
    show(m_upload_link, !ready && !loading && m_image_state != ImageState::Failed, upload_layout);
    show(m_upload_filename, false, upload_layout);
    show(m_upload_hint, !ready, upload_layout);
    if (loading) {
        label(m_upload_icon, text("◌"));
        label(m_upload_status, text("读取中..."));
        label(m_upload_hint, text("本地图片处理中"));
    } else if (m_image_state == ImageState::Failed) {
        label(m_upload_icon, text("+"));
        label(m_upload_status, text("图片不可用，点击重试"));
        label(m_upload_hint, text(m_smart_creation ? "支持：png，jpg，jpeg，webp 最大20MB" : "支持：PNG、JPG、JPEG、WebP，最大 20MB"));
    } else {
        label(m_upload_icon, text("+"));
        label(m_upload_status, text(m_smart_creation ? "将图片拖到此处，或" : "点击、拖拽选择图片"));
        label(m_upload_hint, text(m_smart_creation ? "支持：png，jpg，jpeg，webp 最大20MB" : "支持：PNG、JPG、JPEG、WebP，最大 20MB"));
    }
    if (ready) {
        const int edge = FromDIP(m_smart_creation ? 100 : 134);
        const wxSize bounds(edge, edge);
        if (!m_upload_bitmap_cache.current(m_image_content_generation, bounds, GetDPIScaleFactor())) {
            const wxBitmap thumbnail = rounded_thumbnail(m_selected_image, bounds, FromDIP(8));
            m_upload_thumbnail->SetBitmap(thumbnail);
            if (thumbnail.IsOk()) m_upload_bitmap_cache.installed(m_image_content_generation, bounds, GetDPIScaleFactor());
            m_upload_thumbnail->SetToolTip(wxString(m_selected_image_path.filename().wstring()));
        }
    }
    // Preserve text-only designs and active placeholders while retaining
    // the responsive workspace after its first use.
    const bool source_visible = smart_picture_input_selected() && (ready || (loading && m_selected_image.IsOk()));
    const bool show_preview = source_visible || (!m_smart_creation && (m_design_image_state == ImageState::Ready ||
        m_model_generation_state.stage != ModelGenerationUIStage::Input ||
        m_preview_host->IsShown()));
    show(m_result_preview_card, !m_smart_creation, center_layout);
    show(m_source_preview_card, source_visible, center_layout);
    auto* spacer = m_source_preview_card->GetContainingSizer()->GetItem(size_t(1));
    if (spacer->IsShown() != (source_visible && !m_smart_creation)) {
        spacer->Show(source_visible && !m_smart_creation); center_layout = true;
    }
    const bool inline_model = m_smart_generation_view && m_smart_generation_view->has_content();
    // Retain the source pixels until the feedback's synchronous show/layout
    // handoff is complete; hiding the source first exposes the parent briefly.
    std::unique_ptr<wxWindowUpdateLocker> inline_handoff;
    if (m_smart_generation_view && m_smart_generation_view->IsShown() != inline_model)
        inline_handoff = std::make_unique<wxWindowUpdateLocker>(m_image_page);
    show(m_guide_panel, !inline_model && !show_preview, center_layout);
    show(m_preview_host, !inline_model && show_preview, center_layout);
    refresh_inline_generation();
    if (upload_layout) {
        m_upload_surface->Layout();
        m_upload_surface->GetParent()->Layout();
    }
    if (center_layout) {
        m_image_page->Layout();
        m_image_page->Refresh(false);
        wxString trace;
        if (wxGetEnv("ORCASLICER_UI_LATENCY_TRACE", &trace) && trace == "1")
            BOOST_LOG_TRIVIAL(info) << "[UiCreationPreview] action=center_layout";
    }
    update_preview_bitmap();
}

}
