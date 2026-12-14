#pragma once

#include <wx/panel.h>
#include <wx/app.h>
#include <wx/control.h>
#include <wx/dialog.h>
#include <wx/clipbrd.h>
#include "slic3r/GUI/Widgets/ClientBufferedPaintDC.hpp"
#include <wx/dcmemory.h>
#include <wx/dcgraph.h>
#include <wx/graphics.h>
#include <wx/region.h>
#include <wx/slider.h>
#include <wx/sizer.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/tglbtn.h>
#include <wx/timer.h>
#include <wx/scrolwin.h>
#include <wx/toplevel.h>
#include <wx/weakref.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#ifdef __WXMSW__
#include <wx/msw/dc.h>
#include <wx/msw/wrapcctl.h>
#include <wx/msw/wrapwin.h>
#endif
#include "slic3r/GUI/Widgets/Button.hpp"
#include "slic3r/GUI/Widgets/ComboBox.hpp"

namespace Slic3r::GUI {

inline const wxColour workbench_overview_card_fill(22, 22, 24);
inline const wxColour workbench_overview_history_fill(17, 17, 19);
inline constexpr int workbench_overview_settings_width = 344;
inline constexpr int workbench_overview_panel_gap = 12;
inline constexpr int workbench_overview_history_width = 284;

// Reused result-page controls retain their original appearance after a
// temporary workbench dialog closes. Color swatches keep their actual colors.
class WorkbenchAppearanceScope final {
public:
    explicit WorkbenchAppearanceScope(wxWindow* root) { apply(root); }
    ~WorkbenchAppearanceScope() {
        for (const auto& saved : m_saved) {
            if (!saved.window) continue;
            saved.window->SetName(saved.name);
            saved.window->SetBackgroundColour(saved.background);
            saved.window->SetForegroundColour(saved.foreground);
            saved.window->Refresh(false);
        }
    }
    WorkbenchAppearanceScope(const WorkbenchAppearanceScope&) = delete;
    WorkbenchAppearanceScope& operator=(const WorkbenchAppearanceScope&) = delete;
    void include(wxWindow* window) {
        const bool tracked = std::any_of(m_saved.begin(), m_saved.end(),
            [window](const auto& saved) { return saved.window == window; });
        if (tracked) {
            const wxColour background(32, 32, 35), foreground(235, 235, 235);
            if (window->GetBackgroundColour() != background || window->GetForegroundColour() != foreground) {
                window->SetBackgroundColour(background);
                window->SetForegroundColour(foreground);
                window->Refresh(false);
            }
            for (wxWindow* child : window->GetChildren()) include(child);
        } else if (window->GetName() != "ai_content_color") {
            apply(window);
            window->Refresh(false);
        }
    }
private:
    struct Appearance {
        wxWeakRef<wxWindow> window;
        wxString name;
        wxColour background;
        wxColour foreground;
    };
    void apply(wxWindow* window) {
        if (window->GetName() == "ai_content_color") return;
        m_saved.push_back({window, window->GetName(), window->GetBackgroundColour(), window->GetForegroundColour()});
        window->SetName("ai_content_color");
        window->SetBackgroundColour(wxColour(32, 32, 35));
        window->SetForegroundColour(wxColour(235, 235, 235));
        for (wxWindow* child : window->GetChildren()) apply(child);
    }
    std::vector<Appearance> m_saved;
};

class WorkbenchScrolledWindow final : public wxScrolledWindow {
public:
    WorkbenchScrolledWindow(wxWindow* parent, wxWindowID id, const wxPoint& position,
                            const wxSize& size, long style)
        : wxScrolledWindow(parent, id, position, size, style | wxCLIP_CHILDREN),
          m_horizontal((style & wxHSCROLL) && !(style & wxVSCROLL)) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
        });
        ShowScrollbars(wxSHOW_SB_NEVER, wxSHOW_SB_NEVER);
        m_bar = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE);
        m_bar->SetName("ai_content_color");
        m_bar->SetBackgroundColour(GetBackgroundColour());
        m_bar->SetBackgroundStyle(wxBG_STYLE_PAINT);
        m_bar->SetCursor(wxCURSOR_HAND);
        m_bar->Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(m_bar);
            dc.SetBackground(wxBrush(GetBackgroundColour())); dc.Clear();
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(wxColour(105, 105, 112)));
            const auto thumb = thumb_rect();
            dc.DrawRoundedRectangle(thumb, FromDIP(2));
        });
        m_bar->Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            const auto thumb = thumb_rect();
            if (thumb.Contains(event.GetPosition())) {
                m_drag_offset = m_horizontal ? event.GetX() - thumb.x : event.GetY() - thumb.y;
                m_bar->CaptureMouse();
            } else {
                int x, y, unit_x, unit_y;
                GetViewStart(&x, &y); GetScrollPixelsPerUnit(&unit_x, &unit_y);
                const int page = m_horizontal ? GetClientSize().x / std::max(1, unit_x)
                                              : GetClientSize().y / std::max(1, unit_y);
                if (m_horizontal)
                    Scroll(std::max(0, x + (event.GetX() < thumb.x ? -page : page)), -1);
                else
                    Scroll(-1, std::max(0, y + (event.GetY() < thumb.y ? -page : page)));
                update_bar();
            }
        });
        m_bar->Bind(wxEVT_MOTION, [this](wxMouseEvent& event) {
            if (!m_bar->HasCapture()) return;
            const auto size = m_bar->GetClientSize();
            const auto thumb = thumb_rect();
            const int travel = m_horizontal ? size.x - thumb.width : size.y - thumb.height;
            int unit_x, unit_y; GetScrollPixelsPerUnit(&unit_x, &unit_y);
            const int range = std::max(0, m_horizontal ? GetVirtualSize().x - GetClientSize().x
                                                     : GetVirtualSize().y - GetClientSize().y);
            const int position = std::clamp((m_horizontal ? event.GetX() : event.GetY()) - m_drag_offset,
                                            0, std::max(0, travel));
            const int unit = std::max(1, m_horizontal ? unit_x : unit_y);
            const int offset = travel > 0 ? int(double(position) * range / travel / unit + .5) : 0;
            if (m_horizontal) Scroll(offset, -1);
            else Scroll(-1, offset);
            update_bar();
        });
        m_bar->Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            if (m_bar->HasCapture()) m_bar->ReleaseMouse();
        });
        m_bar->Bind(wxEVT_MOUSE_CAPTURE_LOST, [](wxMouseCaptureLostEvent&) {});
        m_bar->Bind(wxEVT_MOUSEWHEEL, [this](wxMouseEvent& event) {
            event.Skip(false);
            if (m_horizontal) {
                int x, y, unit_x, unit_y;
                GetViewStart(&x, &y); GetScrollPixelsPerUnit(&unit_x, &unit_y);
                const int lines = event.IsPageScroll()
                    ? GetClientSize().x / std::max(1, unit_x) : event.GetLinesPerAction();
                const int direction = event.GetWheelAxis() == wxMOUSE_WHEEL_HORIZONTAL ? 1 : -1;
                Scroll(std::max(0, x + direction * event.GetWheelRotation() /
                    std::max(1, event.GetWheelDelta()) * lines), -1);
                update_bar();
                return;
            }
            wxMouseEvent forwarded(event); forwarded.SetEventObject(this);
            GetEventHandler()->ProcessEvent(forwarded);
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) { update_bar(); update_shape(); event.Skip(); });
    }
    bool SetBackgroundColour(const wxColour& colour) override {
        const bool changed = wxScrolledWindow::SetBackgroundColour(colour);
        // Native restore snapshots also ask for the indicator's background;
        // its normal paint handler alone does not own those supplied DCs.
        if (m_bar) m_bar->SetBackgroundColour(colour);
        return changed;
    }
    void set_rounded_corners(bool rounded) {
        if (m_rounded == rounded) return;
        m_rounded = rounded;
        update_shape();
    }
    void set_viewport_layout_callback(std::function<void()> callback) {
        m_viewport_layout_callback = std::move(callback);
    }
    bool Layout() override {
        if (m_laying_out) return true;
        if (!GetSizer()) return wxScrolledWindow::Layout();
        // Updating virtual size can synchronously request another layout.
        struct LayoutGuard {
            bool& active;
            explicit LayoutGuard(bool& value) : active(value) { active = true; }
            ~LayoutGuard() { active = false; }
        } guard(m_laying_out);
        const auto client = GetClientSize();
        const auto minimum = GetSizer()->CalcMin();
        const int width = m_horizontal ? std::max(client.x, minimum.x) : client.x;
        const int height = m_horizontal ? client.y : std::max(client.y, minimum.y);
        if (GetVirtualSize() != wxSize(width, height)) SetVirtualSize(width, height);
        int x, y, unit_x, unit_y;
        GetViewStart(&x, &y); GetScrollPixelsPerUnit(&unit_x, &unit_y);
        GetSizer()->SetDimension(-x * unit_x, -y * unit_y,
            m_horizontal ? width : std::max(0, client.x - FromDIP(10)),
            m_horizontal ? std::max(0, height - (width > client.x ? FromDIP(10) : 0)) : height);
        update_bar();
        if (m_viewport_layout_callback) m_viewport_layout_callback();
        else refresh_controls();
        return true;
    }
    void FitInside() override { Layout(); }
    void ScrollWindow(int dx, int dy, const wxRect* rect = nullptr) override {
        wxScrolledWindow::ScrollWindow(dx, dy, rect);
        // The indicator belongs to the viewport, not the scrolling content.
        update_bar();
        if (m_viewport_layout_callback) m_viewport_layout_callback();
        else refresh_controls();
    }
private:
    std::function<void()> m_viewport_layout_callback;
    void update_shape() {
#ifdef __WXMSW__
        const wxSize size = GetClientSize();
        const int radius = m_rounded ? FromDIP(9) : 0;
        if (size == m_shape_size && radius == m_shape_radius) return;
        if (size.x <= 0 || size.y <= 0) return;
        m_shape_size = size; m_shape_radius = radius;
        HRGN region = radius ? ::CreateRoundRectRgn(0, 0, size.x + 1, size.y + 1, 2 * radius, 2 * radius) : nullptr;
        // Windows owns the region after a successful call, including child clipping.
        if (!::SetWindowRgn(GetHwnd(), region, TRUE)) {
            if (region) ::DeleteObject(region);
            m_shape_size = wxDefaultSize; m_shape_radius = -1;
        }
#endif
    }
    void refresh_controls() {
        // Native trackbars can retain stale pixels after scrolled layout moves.
        Refresh(false);
        refresh_descendants(this);
    }
    static void refresh_descendants(wxWindow* window) {
        for (wxWindow* child : window->GetChildren()) {
            if (!child->IsShownOnScreen()) continue;
            child->Refresh(false);
            refresh_descendants(child);
        }
    }
    wxRect thumb_rect() const {
        const int length = m_horizontal ? m_bar->GetClientSize().x : m_bar->GetClientSize().y;
        const int virtual_length = std::max(1, m_horizontal ? GetVirtualSize().x : GetVirtualSize().y);
        const int visible_length = m_horizontal ? GetClientSize().x : GetClientSize().y;
        const int thumb_length = std::min(length, std::max(FromDIP(24), length * visible_length / virtual_length));
        int x, y, unit_x, unit_y;
        GetViewStart(&x, &y); GetScrollPixelsPerUnit(&unit_x, &unit_y);
        const int range = std::max(1, virtual_length - visible_length);
        const int offset = m_horizontal ? x * unit_x : y * unit_y;
        const int start = std::clamp(int(double(offset) * (length - thumb_length) / range),
                                     0, std::max(0, length - thumb_length));
        return m_horizontal ? wxRect(start, FromDIP(3), thumb_length, FromDIP(4))
                            : wxRect(FromDIP(3), start, FromDIP(4), thumb_length);
    }
    void update_bar() {
        if (!m_bar) return;
        const auto size = GetClientSize();
        const int thickness = FromDIP(10);
        if (m_horizontal)
            m_bar->SetSize(0, std::max(0, size.y - thickness), std::max(0, size.x), thickness);
        else
            m_bar->SetSize(std::max(0, size.x - thickness), 0, thickness, std::max(0, size.y));
        m_bar->Show(m_horizontal ? GetVirtualSize().x > size.x : GetVirtualSize().y > size.y);
        m_bar->Raise(); m_bar->Refresh(false);
    }
    wxPanel* m_bar {nullptr};
    bool m_horizontal {false};
    int m_drag_offset {0};
    bool m_laying_out {false};
    bool m_rounded {false};
#ifdef __WXMSW__
    wxSize m_shape_size {wxDefaultSize};
    int m_shape_radius {-1};
#endif
};

class WorkbenchSwitch final : public wxBitmapToggleButton {
public:
    WorkbenchSwitch(wxWindow* parent, const wxString& name)
        : wxBitmapToggleButton(parent, wxID_ANY, wxNullBitmap, wxDefaultPosition,
                               wxDefaultSize, wxBORDER_NONE | wxBU_EXACTFIT) {
        SetName(name);
        SetLabel(name);
        SetToolTip(name);
        SetBackgroundColour(parent->GetBackgroundColour());
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { rescale_workbench(); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { rescale_workbench(); event.Skip(); });
        rescale_workbench();
    }
    void SetValue(bool value) override {
        wxBitmapToggleButton::SetValue(value);
        rescale_workbench();
    }
    bool Enable(bool enabled = true) override {
        const bool changed = wxBitmapToggleButton::Enable(enabled);
        if (changed) rescale_workbench();
        return changed;
    }
    void rescale_workbench() {
        const wxSize size = FromDIP(wxSize(36, 24));
        wxBitmap bitmap(size.x, size.y);
        wxMemoryDC memory(bitmap);
        memory.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
        memory.Clear();
        {
            wxGCDC dc(memory);
            const wxRect track(FromDIP(2), FromDIP(3), FromDIP(32), FromDIP(18));
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(!IsEnabled() ? wxColour(64, 64, 69)
                : GetValue() ? wxColour(61, 127, 255) : wxColour(98, 98, 104)));
            dc.DrawRoundedRectangle(track, track.height / 2.);
            dc.SetBrush(wxBrush(IsEnabled() ? wxColour(255, 255, 255) : wxColour(135, 135, 141)));
            const int radius = FromDIP(7);
            dc.DrawCircle(wxPoint(GetValue() ? track.GetRight() - FromDIP(9) + 1
                                            : track.x + FromDIP(9),
                                  track.y + track.height / 2), radius);
            if (HasFocus()) {
                dc.SetPen(wxPen(wxColour(235, 235, 235), FromDIP(1)));
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawRoundedRectangle(0, 0, size.x - 1, size.y - 1, FromDIP(4));
            }
        }
        memory.SelectObject(wxNullBitmap);
#ifdef __WXMSW__
        bitmap.SetScaleFactor(GetDPIScaleFactor());
#endif
        SetBitmap(bitmap);
        SetBitmapPressed(bitmap);
        SetBitmapCurrent(bitmap);
        SetBitmapFocus(bitmap);
        SetBitmapDisabled(bitmap);
        SetMinSize(size);
        SetMaxSize(size);
        Refresh(false);
    }
};

// A child HWND over the GL canvas must let the canvas show through its corners.
inline void clip_workbench_corners(wxWindow* window, int radius_dip)
{
#ifdef __WXMSW__
    const wxSize size = window->GetSize();
    if (!window->GetHandle() || size.x <= 0 || size.y <= 0) return;
    const int diameter = std::min({2 * window->FromDIP(radius_dip), size.x, size.y});
    if (diameter <= 0) return;
    HRGN region = ::CreateRoundRectRgn(0, 0, size.x, size.y, diameter, diameter);
    if (region && !::SetWindowRgn(static_cast<HWND>(window->GetHandle()), region, TRUE))
        ::DeleteObject(region);
#endif
}

class WorkbenchPaintedPanel final : public wxPanel {
public:
    WorkbenchPaintedPanel(wxWindow* parent, const wxColour& fill, int radius_dip = 0,
                          const wxColour& border = wxColour())
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxBORDER_NONE | wxCLIP_CHILDREN),
          m_fill(fill), m_border(border), m_radius_dip(radius_dip) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(fill);
#ifdef __WXMSW__
        SetDoubleBuffered(true);
#endif
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC buffer(this);
            const wxColour outside = m_canvas_overlay ? wxColour(32, 32, 37) :
                m_radius_dip > 0 && GetParent() ? GetParent()->GetBackgroundColour() : m_fill;
            buffer.SetBackground(wxBrush(outside));
            buffer.Clear();
            wxGCDC dc(buffer);
            const wxRect bounds = GetClientRect();
            if (bounds.IsEmpty()) return;
            dc.SetBrush(wxBrush(m_fill));
            dc.SetPen(m_border.IsOk() ? wxPen(m_border, std::max(1, FromDIP(1))) : *wxTRANSPARENT_PEN);
            const int inset = m_border.IsOk() ? std::max(1, FromDIP(1)) : 0;
            wxRect face(bounds);
            face.Deflate(inset);
            if (m_radius_dip > 0)
                dc.DrawRoundedRectangle(face, FromDIP(m_radius_dip));
            else
                dc.DrawRectangle(bounds);
        });
    }
    bool SetBackgroundColour(const wxColour&) override {
        // This surface is deliberately dark even when Orca uses its light theme.
        return wxPanel::SetBackgroundColour(m_fill);
    }
    bool HasTransparentBackground() override { return false; }
    const wxColour& fill_colour() const { return m_fill; }
    void clip_to_canvas() {
        m_canvas_overlay = true;
        const auto shape = [this] { clip_workbench_corners(this, m_radius_dip); };
        Bind(wxEVT_SIZE, [shape](wxSizeEvent& event) { shape(); event.Skip(); });
        Bind(wxEVT_DPI_CHANGED, [shape](wxDPIChangedEvent& event) { shape(); event.Skip(); });
        shape();
    }

private:
    bool m_canvas_overlay {false};
    wxColour m_fill;
    wxColour m_border;
    int m_radius_dip {0};
};

class WorkbenchFloatingCard final : public wxDialog {
public:
    explicit WorkbenchFloatingCard(wxWindow* owner)
        : wxDialog(owner, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
                   wxBORDER_NONE | wxFRAME_NO_TASKBAR | wxFRAME_FLOAT_ON_PARENT | wxFRAME_SHAPED) {
        SetName("ai_workbench_surface");
        SetBackgroundColour(wxColour(45, 45, 49));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
#ifdef __WXMSW__
        SetDoubleBuffered(true);
#endif
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
        });
    }
    bool SetBackgroundColour(const wxColour&) override {
        // The global light-theme conversion maps #2d2d31 back to white.
        return wxDialog::SetBackgroundColour(wxColour(45, 45, 49));
    }
};

inline void apply_workbench_floating_card_shape(wxDialog* card, int radius_dip,
                                                const wxColour& border_colour)
{
    if (!card) return;
    const wxSize size = card->GetSize();
    if (size.x <= 0 || size.y <= 0) return;
    const int radius = std::max(1, card->FromDIP(radius_dip));
#ifdef __WXMSW__
    if (card->GetHandle()) {
        const auto hwnd = static_cast<HWND>(card->GetHandle());
        // wxDialog may retain native dialog-frame styles despite wxBORDER_NONE.
        const LONG_PTR style = ::GetWindowLongPtr(hwnd, GWL_STYLE);
        const LONG_PTR extended = ::GetWindowLongPtr(hwnd, GWL_EXSTYLE);
        if ((style & (WS_BORDER | WS_DLGFRAME)) || (extended & WS_EX_DLGMODALFRAME)) {
            ::SetWindowLongPtr(hwnd, GWL_STYLE, style & ~(WS_BORDER | WS_DLGFRAME));
            ::SetWindowLongPtr(hwnd, GWL_EXSTYLE, extended & ~WS_EX_DLGMODALFRAME);
            ::SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                           SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
        HRGN region = ::CreateRoundRectRgn(0, 0, size.x + 1, size.y + 1,
                                           2 * radius, 2 * radius);
        if (region && !::SetWindowRgn(static_cast<HWND>(card->GetHandle()), region, TRUE))
            ::DeleteObject(region);

        HMODULE library = ::LoadLibraryW(L"dwmapi.dll");
        if (library) {
            using SetAttribute = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
            auto* set_attribute = reinterpret_cast<SetAttribute>(
                ::GetProcAddress(library, "DwmSetWindowAttribute"));
            if (set_attribute) {
                constexpr DWORD border_color_attribute = 34;
                // Windows 11 can suppress its outline; older DWM versions keep
                // the borderless window region and owner-painted dark edge.
                constexpr COLORREF no_border = 0xfffffffe;
                const COLORREF border = RGB(border_colour.Red(), border_colour.Green(), border_colour.Blue());
                if (FAILED(set_attribute(hwnd, border_color_attribute, &no_border, sizeof(no_border))))
                    set_attribute(hwnd, border_color_attribute, &border, sizeof(border));
            }
            ::FreeLibrary(library);
        }
    }
#else
    wxBitmap mask(size.x, size.y, 1);
    wxMemoryDC dc(mask);
    dc.SetBackground(*wxBLACK_BRUSH);
    dc.Clear();
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(*wxWHITE_BRUSH);
    dc.DrawRoundedRectangle(0, 0, size.x, size.y, radius);
    dc.SelectObject(wxNullBitmap);
    card->SetShape(wxRegion(mask, *wxBLACK));
#endif
}

inline void raise_workbench_floating_card(wxDialog* card)
{
    if (!card || !card->IsShown()) return;
    if (!wxTheApp || !wxTheApp->IsActive()) return;
    card->Raise();
#ifdef __WXMSW__
    if (card->GetHandle()) {
        ::SetWindowPos(static_cast<HWND>(card->GetHandle()), HWND_TOP, 0, 0, 0, 0,
                       SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
#endif
}

inline wxColour workbench_owned_surface(wxWindow* parent)
{
    if (auto* painted = dynamic_cast<WorkbenchPaintedPanel*>(parent))
        return painted->fill_colour();
    return parent ? parent->GetBackgroundColour() : wxColour(45, 45, 49);
}

// Keep wxStaticText's sizing, wrapping and accessibility, but own the paint
// palette. MSW's native disabled text adds a light embossed shadow when the
// global theme is light, even though this workbench always has a dark surface.
class WorkbenchStaticText final : public wxStaticText {
public:
    WorkbenchStaticText(wxWindow* parent, wxWindowID id, const wxString& label,
                        const wxPoint& position = wxDefaultPosition,
                        const wxSize& size = wxDefaultSize, long style = 0)
        : wxStaticText(parent, id, label, position, size, style) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
#ifdef __WXMSW__
        SetDoubleBuffered(true);
#endif
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(workbench_owned_surface(GetParent())));
            dc.Clear();
            dc.SetFont(GetFont());
            dc.SetTextForeground(IsEnabled() ? GetForegroundColour() : wxColour(150, 150, 156));
            dc.SetBackgroundMode(wxBRUSHSTYLE_TRANSPARENT);
            const long style = GetWindowStyleFlag();
            const int alignment = style & wxALIGN_RIGHT ? wxALIGN_RIGHT :
                style & wxALIGN_CENTER_HORIZONTAL ? wxALIGN_CENTER_HORIZONTAL : wxALIGN_LEFT;
            const wxString text = IsEllipsized() ? wxControl::RemoveMnemonics(GetEllipsizedLabel()) : GetLabelText();
            dc.DrawLabel(text, GetClientRect(), alignment | wxALIGN_TOP);
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) { Refresh(false); event.Skip(); });
    }
    void SetLabel(const wxString& label) override {
        wxStaticText::SetLabel(label);
        Refresh(false);
    }
};

// Native wxStaticText may erase itself with the system window brush on MSW,
// leaving white rectangles over a dark, owner-painted card. Keep modal text
// in the same buffered paint path as the card so every frame has one explicit
// background and foreground.
class WorkbenchLabel final : public wxControl {
public:
    WorkbenchLabel(wxWindow* parent, const wxString& label = wxEmptyString,
                   int alignment = wxALIGN_LEFT | wxALIGN_TOP)
        : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                    wxBORDER_NONE | wxCLIP_CHILDREN),
          m_background(workbench_owned_surface(parent)), m_alignment(alignment) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(m_background);
#ifdef __WXMSW__
        SetDoubleBuffered(true);
#endif
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(m_background));
            dc.Clear();
            dc.SetFont(GetFont());
            dc.SetTextForeground(GetForegroundColour());
            dc.SetBackgroundMode(wxBRUSHSTYLE_TRANSPARENT);
            dc.DrawLabel(m_display, GetClientRect(), m_alignment);
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            Refresh(false);
            event.Skip();
        });
        SetLabel(label);
    }

    void SetLabel(const wxString& label) override {
        if (wxControl::GetLabel() == label) return;
        wxControl::SetLabel(label);
        rebuild();
    }

    bool SetFont(const wxFont& font) override {
        const bool changed = wxControl::SetFont(font);
        if (changed) rebuild();
        return changed;
    }

    void Wrap(int width) {
        if (m_wrap_width == width) return;
        m_wrap_width = width;
        rebuild();
    }

protected:
    wxSize DoGetBestClientSize() const override { return m_best_size; }

private:
    void rebuild() {
        wxString source = wxControl::GetLabel();
        source.Replace("\r", "");
        if (m_wrap_width > 0) {
            wxString line, wrapped;
            for (wxUniChar character : source) {
                if (character == '\n') {
                    wrapped += line + "\n";
                    line.clear();
                    continue;
                }
                wxString next = line;
                next += character;
                if (!line.empty() && GetTextExtent(next).x > m_wrap_width) {
                    wrapped += line + "\n";
                    line.clear();
                }
                line += character;
            }
            m_display = wrapped + line;
        } else {
            m_display = source;
        }
        wxClientDC dc(this);
        dc.SetFont(GetFont());
        const wxSize measured = dc.GetMultiLineTextExtent(m_display);
        m_best_size = wxSize(std::max(FromDIP(1), measured.x),
                             std::max(FromDIP(1), measured.y + FromDIP(2)));
        InvalidateBestSize();
        Refresh(false);
    }

    wxString m_display;
    wxSize m_best_size {1, 1};
    int m_wrap_width {-1};
    wxColour m_background;
    int m_alignment {wxALIGN_LEFT | wxALIGN_TOP};
};

class WorkbenchIndeterminateProgress final : public wxPanel {
public:
    explicit WorkbenchIndeterminateProgress(wxWindow* parent)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, parent->FromDIP(wxSize(-1, 8)),
                  wxBORDER_NONE | wxCLIP_CHILDREN),
          m_background(workbench_owned_surface(parent)) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(m_background);
#ifdef __WXMSW__
        SetDoubleBuffered(true);
#endif
        m_timer.SetOwner(this);
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
            m_phase = (m_phase + 1) % 120;
            Refresh(false);
        }, m_timer.GetId());
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(m_background));
            dc.Clear();
            const wxRect client = GetClientRect();
            if (client.IsEmpty()) return;
            const int height = std::max(FromDIP(4), std::min(client.height, FromDIP(6)));
            const wxRect track(0, (client.height - height) / 2, client.width, height);
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(wxColour(76, 76, 82)));
            dc.DrawRoundedRectangle(track, height / 2.0);
            if (m_progress) {
                const int width = track.width * std::clamp(*m_progress, 0, 100) / 100;
                if (width > 0) {
                    dc.SetBrush(wxBrush(wxColour(255, 194, 39)));
                    dc.DrawRoundedRectangle(track.x, track.y, width, track.height,
                                            track.height / 2.0);
                }
                return;
            }
            const int segment = std::max(FromDIP(42), track.width / 4);
            const int travel = std::max(1, track.width + segment);
            const int x = track.x - segment + (travel * m_phase) / 120;
            wxDCClipper clip(dc, track);
            dc.SetBrush(wxBrush(wxColour(255, 194, 39)));
            dc.DrawRoundedRectangle(x, track.y, segment, track.height, track.height / 2.0);
        });
    }
    ~WorkbenchIndeterminateProgress() override { m_timer.Stop(); }

    void set_running(bool running) {
        if (m_running == running) {
            update_timer();
            return;
        }
        m_running = running;
        if (running) m_phase = 0;
        update_timer();
        Refresh(false);
    }

    void set_progress(std::optional<int> progress) {
        if (progress) progress = std::clamp(*progress, 0, 100);
        if (m_progress == progress) return;
        m_progress = progress;
        update_timer();
        Refresh(false);
    }

private:
    void update_timer() {
        const bool animate = m_running && !m_progress;
        if (animate && !m_timer.IsRunning()) m_timer.Start(70);
        else if (!animate && m_timer.IsRunning()) m_timer.Stop();
    }

    wxTimer m_timer;
    int m_phase {0};
    bool m_running {false};
    std::optional<int> m_progress;
    wxColour m_background;
};

#ifdef __WXMSW__
inline bool workbench_slider_owns_custom_draw(WXHWND slider, const NMHDR& notification)
{
    return notification.code == NM_CUSTOMDRAW &&
           notification.hwndFrom == reinterpret_cast<HWND>(slider);
}
#endif

class WorkbenchSlider final : public wxSlider {
public:
    WorkbenchSlider(wxWindow* parent, wxWindowID id, int value, int minimum, int maximum,
                    const wxColour& accent = wxColour(255, 194, 39),
                    std::string thumb_asset = {})
        : wxSlider(parent, id, value, minimum, maximum), m_accent(accent), m_thumb_asset(std::move(thumb_asset)) {
        SetBackgroundColour(parent->GetBackgroundColour());
    }
    void use_beauty_size_style() {
        // Leave room for the thumb and its focus ring at both ends of the rail.
        const auto resize = [this] {
            SetMinSize(FromDIP(wxSize(142, 28)));
            Refresh(false);
        };
        resize();
        Bind(wxEVT_DPI_CHANGED, [resize](wxDPIChangedEvent& event) { resize(); event.Skip(); });
#ifdef __WXMSW__
        m_beauty_size = true;
        // Own the entire paint pass, including the background. The native
        // trackbar still handles dragging, focus, keyboard and accessibility.
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            paint_beauty_size(dc);
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
#endif
    }
    bool HasTransparentBackground() override { return false; }
    bool Enable(bool enable = true) override {
        const bool changed = wxSlider::Enable(enable);
        if (changed) Refresh(false);
        return changed;
    }
    void SetValue(int value) override {
        wxSlider::SetValue(value);
        Refresh(false);
    }
#ifdef __WXMSW__
protected:
    bool MSWOnScroll(int orientation, WXWORD parameter, WXWORD position, WXHWND control) override {
        const bool handled = wxSlider::MSWOnScroll(orientation, parameter, position, control);
        // Native trackbars invalidate only the thumb; our filled track changes too.
        Refresh(false);
        return handled;
    }
    bool MSWOnNotify(int id, WXLPARAM parameter, WXLPARAM* result) override {
        const auto* header = reinterpret_cast<const NMHDR*>(parameter);
        if (!workbench_slider_owns_custom_draw(GetHwnd(), *header))
            return wxSlider::MSWOnNotify(id, parameter, result);
        auto* draw = reinterpret_cast<NMCUSTOMDRAW*>(parameter);
        if (draw->dwDrawStage == CDDS_PREPAINT) {
            wxDCTemp dc(draw->hdc, GetClientSize());
            if (m_beauty_size) {
                paint_beauty_size(dc);
                *result = CDRF_SKIPDEFAULT;
                return true;
            }
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(GetBackgroundColour()));
            dc.DrawRectangle(GetClientRect());
            // Paint the complete track in one stage: partial native item
            // notifications can omit the channel after parent scrolling.
            RECT channel {}, thumb {};
            ::SendMessage(GetHwnd(), TBM_GETCHANNELRECT, 0, reinterpret_cast<LPARAM>(&channel));
            ::SendMessage(GetHwnd(), TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&thumb));
            const wxColour accent = IsEnabled() ? m_accent : wxColour(105, 105, 110);
            {
                const auto& rect = channel;
                const int height = std::max(1, int(std::lround(FromDIP(9) / 2.)));
                const int y = (rect.top + rect.bottom - height) / 2;
                dc.SetBrush(wxBrush(wxColour(92, 92, 98)));
                dc.DrawRoundedRectangle(rect.left, y, rect.right - rect.left, height, height / 2.);
                dc.SetBrush(wxBrush(accent));
                const int width = (rect.right - rect.left) * (GetValue() - GetMin()) / (GetMax() - GetMin());
                if (width > 0) dc.DrawRoundedRectangle(rect.left, y, width, height, height / 2.);
            }
            {
                const auto& rect = thumb;
                dc.SetBrush(wxBrush(IsEnabled() ? wxColour(255, 255, 255) : wxColour(135, 135, 141)));
                const int radius = FromDIP(7);
                const wxPoint center((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
                if (m_thumb_asset.empty()) dc.DrawCircle(center, radius);
                else {
                    const int edge = FromDIP(20);
                    if (!m_thumb_bitmap.IsOk() || m_thumb_edge != edge) {
                        m_thumb_bitmap = ScalableBitmap(this, m_thumb_asset, 20).bmp();
                        m_thumb_edge = edge;
                    }
                    dc.DrawBitmap(m_thumb_bitmap, center.x - edge / 2, center.y - edge / 2, true);
                }
                if (HasFocus()) {
                    dc.SetBrush(*wxTRANSPARENT_BRUSH);
                    dc.SetPen(wxPen(wxColour(235, 235, 235), FromDIP(1)));
                    dc.DrawCircle(center, radius + FromDIP(2));
                }
            }
            *result = CDRF_SKIPDEFAULT;
            return true;
        }
        return wxSlider::MSWOnNotify(id, parameter, result);
    }
    WXHBRUSH DoMSWControlColor(WXHDC dc, wxColour, WXHWND window) override {
        // wxSlider caches a parent-themed background across reparenting.
        // Use this control's brush while preserving native input/accessibility.
        return wxControl::DoMSWControlColor(dc, GetBackgroundColour(), window);
    }
#endif
private:
#ifdef __WXMSW__
    void paint_beauty_size(wxDC& buffer) {
        buffer.SetBackground(wxBrush(workbench_owned_surface(GetParent())));
        buffer.Clear();
        const auto size = GetClientSize();
        const int halo = FromDIP(18), rail_height = FromDIP(6);
        const int rail_width = std::min(FromDIP(120), size.x - halo);
        if (rail_width <= 0 || size.y < halo) return;

        const int left = (size.x - rail_width) / 2, right = left + rail_width;
        const int top = (size.y - rail_height) / 2;
        RECT thumb {};
        ::SendMessage(GetHwnd(), TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&thumb));
        const int center = std::clamp(int((thumb.left + thumb.right) / 2), left, right);
        const bool enabled = IsEnabled();
        const wxColour accent = enabled ? m_accent : wxColour(112, 112, 122);
        auto* graphics = wxGraphicsContext::CreateFromNativeHDC(buffer.GetHDC());
        if (!graphics) return;
        wxGCDC dc(graphics);
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(wxColour(255, 255, 255, enabled ? 26 : 16)));
        dc.DrawRoundedRectangle(left, top, rail_width, rail_height, rail_height / 2.);
        const int filled = GetValue() == GetMax() ? rail_width : center - left;
        if (filled > 0 && GetValue() > GetMin()) {
            dc.SetBrush(wxBrush(accent));
            dc.DrawRoundedRectangle(left, top, filled, rail_height, std::min(filled, rail_height) / 2.);
        }
        dc.SetBrush(wxBrush(wxColour(accent.Red(), accent.Green(), accent.Blue(), 102)));
        dc.DrawEllipse(center - halo / 2, (size.y - halo) / 2, halo, halo);
        const int dot = FromDIP(10);
        dc.SetBrush(wxBrush(accent));
        dc.DrawEllipse(center - dot / 2, (size.y - dot) / 2, dot, dot);
        if (enabled && HasFocus()) {
            const int ring = FromDIP(20);
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            dc.SetPen(wxPen(wxColour(100, 153, 255), FromDIP(1)));
            dc.DrawEllipse(center - ring / 2, (size.y - ring) / 2, ring, ring);
        }
    }
    bool m_beauty_size {false};
#endif
    wxColour m_accent;
    std::string m_thumb_asset;
    wxBitmap m_thumb_bitmap;
    int m_thumb_edge {0};
};

inline void bind_workbench_choice_escape(ComboBox* choice)
{
    const auto dismiss = [choice](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_ESCAPE && choice->is_drop_down()) {
            choice->DismissDropdown();
            choice->SetFocus();
        } else {
            event.Skip();
        }
    };
    // Mouse and keyboard opening can focus different windows.
    choice->Bind(wxEVT_KEY_DOWN, dismiss);
    choice->GetDropDown().Bind(wxEVT_KEY_DOWN, dismiss);
}

inline const wxColour workbench_selector_fill(19, 19, 21);
inline const wxColour workbench_selector_border(51, 51, 51);
inline const wxColour workbench_focus_blue(122, 150, 255);
inline const wxColour workbench_selected_blue(107, 159, 255);

inline wxBitmap workbench_rotate_icon(wxWindow* owner, const wxBitmap& bitmap)
{
    if (!bitmap.IsOk()) return wxNullBitmap;
    wxBitmap rotated(bitmap.ConvertToImage().Rotate90());
#ifdef __WXMSW__
    rotated.SetScaleFactor(owner->GetDPIScaleFactor());
#endif
    return rotated;
}

class WorkbenchChoice final : public ComboBox {
public:
    explicit WorkbenchChoice(wxWindow* parent)
        : ComboBox(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
                   0, nullptr, wxCB_READONLY) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(wxColour(22, 22, 25));
        auto& dropdown = GetDropDown();
        dropdown.SetBackgroundColour(wxColour(32, 32, 35));
        dropdown.SetTextColor(StateColor(wxColour(235, 235, 235)));
        dropdown.SetSelectorBackgroundColor(StateColor(wxColour(49, 49, 54)));
        dropdown.SetUseContentWidth(true, true);
        bind_workbench_choice_escape(this);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC buffer(this);
            buffer.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
            buffer.Clear();
            wxGCDC dc(buffer);
            const auto size = GetClientSize();
            const int inset = FromDIP(m_outlined ? 9 : 10), edge = FromDIP(12);
            const bool expanded = IsEnabled() && GetDropDown().IsShown();
            const wxColour outline = (m_outlined ? expanded : HasFocus()) ? workbench_focus_blue
                : IsEnabled() && GetScreenRect().Contains(wxGetMousePosition())
                    ? wxColour(83, 83, 88) : workbench_selector_border;
            dc.SetPen(m_outlined || HasFocus() ? wxPen(outline, FromDIP(1)) : *wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(m_outlined ? workbench_selector_fill : wxColour(22, 22, 25)));
            dc.DrawRoundedRectangle(0, 0, size.x - 1, size.y - 1, FromDIP(8));
            int text_x = inset;
            const int selected = GetSelection();
            const wxBitmap swatch = selected >= 0 && unsigned(selected) < GetCount()
                ? GetItemBitmap(unsigned(selected)) : wxNullBitmap;
            if (swatch.IsOk()) {
                const auto swatch_size = swatch.GetLogicalSize();
                dc.DrawBitmap(swatch, inset, (size.y - swatch_size.y) / 2, true);
                text_x += swatch_size.x + FromDIP(6);
            } else if (m_leading_swatch) {
                const int square = FromDIP(16);
                dc.SetPen(*wxTRANSPARENT_PEN);
                dc.SetBrush(wxBrush(IsEnabled() ? *wxWHITE : wxColour(105, 105, 110)));
                dc.DrawRoundedRectangle(inset, (size.y - square) / 2, square, square, FromDIP(3));
                text_x += square + FromDIP(6);
            }
            dc.SetFont(GetFont());
            dc.SetTextForeground(IsEnabled() ? wxColour(235, 235, 235) : wxColour(105, 105, 110));
            const auto text = wxControl::Ellipsize(GetLabel(), dc, wxELLIPSIZE_END,
                std::max(0, size.x - text_x - inset - edge - FromDIP(6)));
            dc.DrawText(text, text_x, (size.y - dc.GetTextExtent(text).y) / 2);
            if (m_arrow.IsOk())
                dc.DrawBitmap(IsEnabled() ? m_arrow : m_disabled_arrow,
                              size.x - inset - edge, (size.y - edge) / 2, true);
        });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& event) { if (m_outlined) Refresh(false); event.Skip(); });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& event) { if (m_outlined) Refresh(false); event.Skip(); });
        Rescale();
    }
    void use_overview_style(int minimum_width = 1, bool leading_swatch = false) {
        m_outlined = true;
        m_leading_swatch = leading_swatch;
        m_minimum_width = minimum_width;
        auto& dropdown = GetDropDown();
        dropdown.SetUseContentWidth(false);
        dropdown.SetBorderColor(StateColor(workbench_selector_border));
        dropdown.SetTextColor(StateColor(
            std::pair<wxColour, int>(wxColour(105, 105, 110), StateColor::Disabled),
            std::pair<wxColour, int>(workbench_selected_blue, StateColor::Checked),
            std::pair<wxColour, int>(wxColour(235, 235, 235), StateColor::Normal)));
        for (const auto& event_type : {wxEVT_COMBOBOX_DROPDOWN, wxEVT_COMBOBOX_CLOSEUP})
            Bind(event_type, [this](wxCommandEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            if (GetDropDown().IsShown()) DismissDropdown();
            else event.Skip();
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            DismissDropdown();
            GetDropDown().Invalidate();
            event.Skip();
        });
        SetMinSize(wxDefaultSize);
        Refresh(false);
    }
    void set_minimum_width(int dip) {
        if (m_minimum_width == dip) return;
        m_minimum_width = dip;
        SetMinSize(wxDefaultSize);
    }
    void SetMinSize(const wxSize&) override {
        ComboBox::SetMinSize(FromDIP(wxSize(m_minimum_width, 32)));
    }
    void Rescale() override {
        ComboBox::Rescale();
        auto arrow = ScalableBitmap(this, "workbench_palette_arrow", 12).bmp().ConvertToImage().Rotate90();
        m_arrow = wxBitmap(arrow);
        m_disabled_arrow = wxBitmap(arrow.ConvertToGreyscale());
#ifdef __WXMSW__
        m_arrow.SetScaleFactor(GetDPIScaleFactor());
        m_disabled_arrow.SetScaleFactor(GetDPIScaleFactor());
#endif
        SetMinSize(wxDefaultSize);
        Refresh(false);
    }
private:
    bool m_outlined {false};
    bool m_leading_swatch {false};
    int m_minimum_width {1};
    wxBitmap m_arrow, m_disabled_arrow;
};

inline ComboBox* workbench_choice(wxWindow* parent)
{
    return new WorkbenchChoice(parent);
}

// Keep ComboBox input and accessibility, while placing the reference arrows
// at the right edge instead of TextInput's leading-icon slot.
class WorkbenchPaletteChoice final : public ComboBox {
public:
    explicit WorkbenchPaletteChoice(wxWindow* parent)
        : ComboBox(parent, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize,
                   0, nullptr, wxCB_READONLY) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(wxColour(22, 22, 25));
        auto& dropdown = GetDropDown();
        dropdown.SetBackgroundColour(wxColour(32, 32, 35));
        dropdown.SetTextColor(StateColor(
            std::pair<wxColour, int>(wxColour(140, 140, 145), StateColor::Disabled),
            std::pair<wxColour, int>(wxColour(235, 235, 235), StateColor::Normal)));
        dropdown.SetSelectorBackgroundColor(StateColor(wxColour(49, 49, 54)));
        dropdown.SetUseContentWidth(true, true);
        bind_workbench_choice_escape(this);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC buffer(this);
            buffer.SetBackground(wxBrush(GetParent()->GetBackgroundColour())); buffer.Clear();
            wxGCDC dc(buffer);
            const auto size = GetClientSize();
            dc.SetPen(HasFocus() ? wxPen(wxColour(105, 105, 112), FromDIP(1)) : *wxTRANSPARENT_PEN);
            dc.SetBrush(wxBrush(GetBackgroundColour()));
            dc.DrawRoundedRectangle(0, 0, size.x - 1, size.y - 1, FromDIP(m_corner_radius));
            dc.SetFont(GetFont());
            dc.SetTextForeground(IsEnabled() ? m_text_colour : wxColour(105, 105, 110));
            const int inset = FromDIP(12);
            const wxString label = wxControl::Ellipsize(GetLabel(), dc, wxELLIPSIZE_END,
                std::max(0, size.x - 2 * inset - FromDIP(16)));
            dc.DrawText(label, inset, (size.y - dc.GetTextExtent(label).y) / 2);
            if (m_down.IsOk()) {
                const int edge = FromDIP(10);
                const int x = size.x - inset - edge;
                dc.DrawBitmap(m_up, x, size.y / 2 - FromDIP(10), true);
                dc.DrawBitmap(m_down, x, size.y / 2 + FromDIP(1), true);
            }
        });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Rescale();
    }
    void SetMinSize(const wxSize&) override {
        ComboBox::SetMinSize(FromDIP(wxSize(1, m_minimum_height)));
    }
    void set_minimum_height(int height) { m_minimum_height=height; SetMinSize(wxDefaultSize); }
    void set_corner_radius(int radius) { m_corner_radius=radius; Refresh(false); }
    void set_text_colour(const wxColour& colour) { m_text_colour=colour; Refresh(false); }
    void Rescale() override {
        ComboBox::Rescale();
        const auto arrow = ScalableBitmap(this, "workbench_palette_arrow", 10).bmp().ConvertToImage();
        m_down = wxBitmap(arrow.Rotate90());
        m_up = wxBitmap(arrow.Rotate90().Mirror(false));
#ifdef __WXMSW__
        m_down.SetScaleFactor(GetDPIScaleFactor());
        m_up.SetScaleFactor(GetDPIScaleFactor());
#endif
        SetMinSize(wxDefaultSize);
        Refresh(false);
    }
private:
    wxBitmap m_up, m_down;
    int m_minimum_height {42};
    int m_corner_radius {9};
    wxColour m_text_colour {235, 235, 235};
};

// Custom Button caches pixel metrics and bitmap-only icons. Keep the workbench's
// source dimensions so those caches can be rebuilt after a monitor DPI change.
class WorkbenchButton final : public Button {
public:
    WorkbenchButton(wxWindow* parent, const wxString& label) : Button(parent, label) {
        SetPaddingSize(FromDIP(wxSize(8, 6)));
    }
    void use_parent_surface() {
        m_parent_surface = true;
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(workbench_owned_surface(GetParent()));
        SetBorderWidth(0);
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(false); event.Skip(); });
    }
    void use_keyboard_focus_cue() {
        m_keyboard_focus_cue = true;
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& event) {
            // Button sends a timestamp-free mouse event for Space and Enter.
            if (event.GetTimestamp() != 0) set_keyboard_focus(false);
            event.Skip();
        });
        Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
            set_keyboard_focus(true);
            event.Skip();
        });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) {
            set_keyboard_focus(true);
            event.Skip();
        });
    }
    bool keyboard_focus() const { return m_keyboard_focus; }
    void set_keyboard_focus(bool keyboard) {
        if (m_keyboard_focus == keyboard) return;
        m_keyboard_focus = keyboard;
        Refresh(false);
    }
    bool SetBackgroundColour(const wxColour& colour) override {
        return Button::SetBackgroundColour(m_canvas_overlay ? wxColour(32, 32, 37)
            : m_parent_surface ? workbench_owned_surface(GetParent()) : colour);
    }
    void clip_to_canvas() {
        m_canvas_overlay = true;
        SetBackgroundColour(wxColour(32, 32, 37));
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) {
            clip_workbench_corners(this, m_radius);
            event.Skip();
        });
        clip_workbench_corners(this, m_radius);
    }
    void use_transparent_canvas() {
#ifdef __WXMSW__
        m_transparent_canvas = true;
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, [this](wxPaintEvent& event) {
            if (!paint_transparent_canvas()) {
                event.Skip();
                return;
            }
            wxPaintDC dc(this);
        });
#endif
    }
    void set_tinted_icon(const std::string& asset, int edge, bool mirror = false) {
        m_tint_icon = true;
        set_scaled_icon(asset, edge, mirror);
    }
    void set_horizontal_gradient(const StateColor& end) {
        m_horizontal_gradient_end = end;
        Refresh(false);
    }
    bool Enable(bool enable = true) override {
        const bool changed = Button::Enable(enable);
        if (changed && m_tint_icon) refresh_icon();
        return changed;
    }
    void SetLabel(const wxString& label) override {
        if (!m_multiline) { Button::SetLabel(label); return; }
        if (wxWindow::GetLabel() == label) return;
        wxWindow::SetLabel(label);
        Refresh(false);
    }
    void use_centered_label() {
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            StaticBox::render(dc);
            dc.SetFont(GetFont());
            auto text_color = GetTextColor();
            dc.SetTextForeground(text_color.colorForStates(state_handler.states()));
            auto bounds = GetClientRect();
            bounds.Deflate(FromDIP(8), 0);
            if (bounds.IsEmpty()) return;
            const auto label = wxControl::Ellipsize(GetLabel(), dc, wxELLIPSIZE_END, bounds.GetWidth());
            dc.DrawLabel(label, bounds, wxALIGN_CENTER);
        });
    }
    void set_multiline_label() {
        m_multiline = true;
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            StaticBox::render(dc);
            dc.SetFont(GetFont());
            dc.SetTextForeground(IsEnabled() ? wxColour(235, 235, 235) : wxColour(125, 125, 130));
            wxRect bounds(GetClientSize());
            bounds.Deflate(FromDIP(8), FromDIP(6));
            wxString label;
            for (const auto& line : wxSplit(GetLabel(), '\n')) {
                if (!label.empty()) label += "\n";
                label += wxControl::Ellipsize(line, dc, wxELLIPSIZE_END, std::max(1, bounds.width));
            }
            dc.SetClippingRegion(bounds);
            dc.DrawLabel(label, bounds, wxALIGN_CENTER);
        });
    }
    void SetMinSize(const wxSize& size) override {
        m_minimum = ToDIP(size);
        Button::SetMinSize(size);
    }
    void SetMaxSize(const wxSize& size) override {
        m_maximum = ToDIP(size);
        Button::SetMaxSize(size);
    }
    void SetPaddingSize(const wxSize& size) {
        m_padding = ToDIP(size);
        Button::SetPaddingSize(size);
    }
    void SetLeftPadding(int size) {
        m_left_padding = ToDIP(size);
        Button::SetLeftPadding(size);
    }
    void SetCornerRadius(double radius) {
        m_radius = ToDIP(int(radius));
        Button::SetCornerRadius(radius);
    }
    void set_scaled_icon(const std::string& asset, int edge, bool mirror = false, bool lighten = false) {
        m_asset = asset; m_edge = edge; m_mirror = mirror; m_lighten = lighten;
        refresh_icon();
    }
    void set_navigation_assets(const std::string& leading, const std::string& trailing,
                               int edge = 18, int inset = 12, bool rotate_trailing = false,
                               bool leading_swatch = false, bool mirror_trailing = false) {
        m_navigation_leading = leading;
        m_navigation_trailing = trailing;
        m_navigation_edge = edge;
        m_navigation_inset = inset;
        m_navigation_rotate_trailing = rotate_trailing;
        m_navigation_mirror_trailing = mirror_trailing;
        refresh_navigation_assets();
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxPaintDC dc(this);
            StaticBox::render(dc);
            dc.SetFont(GetFont());
            const auto size = GetClientSize();
            const int inset = FromDIP(m_navigation_inset);
            const int edge = FromDIP(m_navigation_edge);
            const int arrow_x = size.x - FromDIP(9) - edge;
            const int text_x = inset + (m_navigation_swatch ? FromDIP(22) : 0);
            const auto text = wxControl::Ellipsize(GetLabel(), dc, wxELLIPSIZE_END,
                std::max(1, arrow_x - text_x - FromDIP(6)));
            auto text_color = GetTextColor();
            dc.SetTextForeground(text_color.colorForStates(state_handler.states()));
            dc.DrawText(text, text_x, (size.y - dc.GetTextExtent(text).y) / 2);
            if (m_navigation_swatch) {
                const int square = FromDIP(16);
                dc.SetBrush(wxBrush(IsEnabled() ? *wxWHITE : wxColour(105, 105, 110)));
                dc.SetPen(*wxTRANSPARENT_PEN);
                dc.DrawRoundedRectangle(inset, (size.y - square) / 2, square, square, FromDIP(3));
            }
            // The reference's transparent leading layer shares the text inset.
            if (m_navigation_leading_bitmap.IsOk())
                dc.DrawBitmap(m_navigation_leading_bitmap, inset, (size.y - edge) / 2, true);
            if (m_navigation_trailing_bitmap.IsOk())
                dc.DrawBitmap(m_navigation_trailing_bitmap, arrow_x, (size.y - edge) / 2, true);
        });
        set_navigation_swatch_visible(leading_swatch);
    }
    void set_navigation_swatch_visible(bool show) {
        if (m_navigation_swatch == show) return;
        m_navigation_swatch = show;
        Refresh(false);
    }
    void set_drawer_assets() {
        m_drawer = true;
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        // wxAutoBufferedPaintDC owns this small leaf's buffer. A composited
        // native surface can defer publishing it behind the adjacent GL view.
        refresh_drawer_assets();
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
            const auto size = GetClientSize();
            if (m_drawer_background.IsOk())
                dc.DrawBitmap(m_drawer_background, 0, (size.y - FromDIP(98)) / 2, true);
            if (m_drawer_arrow.IsOk())
                dc.DrawBitmap(m_drawer_arrow, FromDIP(3), (size.y - FromDIP(12)) / 2, true);
            if (HasFocus()) {
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.SetPen(wxPen(wxColour(255, 194, 39)));
                dc.DrawRectangle(FromDIP(2), (size.y - FromDIP(16)) / 2,
                                 FromDIP(15), FromDIP(16));
            }
        });
    }
    void set_drawer_open(bool open) {
        if (m_drawer_open == open) return;
        m_drawer_open = open;
        refresh_drawer_assets();
        Refresh(false);
    }
    void rescale_workbench() {
        Button::SetMaxSize(FromDIP(m_maximum));
        Button::SetPaddingSize(FromDIP(m_padding));
        Button::SetLeftPadding(FromDIP(m_left_padding));
        Button::SetCornerRadius(FromDIP(m_radius));
        if (m_canvas_overlay) clip_workbench_corners(this, m_radius);
        Button::SetMinSize(FromDIP(m_minimum));
        if (!m_asset.empty()) refresh_icon();
        if (!m_navigation_trailing.empty()) refresh_navigation_assets();
        if (m_drawer) refresh_drawer_assets();
        Button::Rescale();
    }
protected:
    void doRender(wxDC& dc) override {
        if (m_horizontal_gradient_end.count()) {
            auto* graphics_dc = dynamic_cast<wxGCDC*>(&dc);
            std::unique_ptr<wxGraphicsContext> owned(
                graphics_dc ? nullptr : wxGraphicsContext::CreateFromUnknownDC(dc));
            auto* graphics = graphics_dc ? graphics_dc->GetGraphicsContext() : owned.get();
            if (graphics) {
                const auto size = GetClientSize();
                const int states = state_handler.states();
                graphics->SetPen(*wxTRANSPARENT_PEN);
                graphics->SetBrush(graphics->CreateLinearGradientBrush(0, 0, size.x, 0,
                    background_color.colorForStates(states), m_horizontal_gradient_end.colorForStates(states)));
                graphics->DrawRoundedRectangle(0, 0, size.x, size.y, FromDIP(m_radius));
            } else StaticBox::doRender(dc);
        } else StaticBox::doRender(dc);
        if (m_parent_surface && show_focus_cue()) {
            wxRect focus = GetClientRect();
            focus.Deflate(FromDIP(3));
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            const wxColour colour = m_keyboard_focus_cue ? workbench_focus_blue : wxColour(155, 124, 55);
            dc.SetPen(wxPen(colour, std::max(1, FromDIP(1))));
            dc.DrawRoundedRectangle(focus, std::max(1, FromDIP(m_radius - 2)));
        }
    }
#ifdef __WXMSW__
    WXLRESULT MSWWindowProc(WXUINT message, WXWPARAM parameter, WXLPARAM data) override {
        // Alt+Space belongs to the native system menu, not Button's Space activation.
        if ((message == WM_SYSKEYDOWN || message == WM_SYSKEYUP) && parameter == WXK_SPACE)
            return ::DefWindowProc(GetHwnd(), message, parameter, data);
        return Button::MSWWindowProc(message, parameter, data);
    }
#endif
private:
    bool show_focus_cue() const {
        return IsEnabled() && HasFocus() && (!m_keyboard_focus_cue || m_keyboard_focus);
    }

    StateColor m_horizontal_gradient_end;
#ifdef __WXMSW__
    bool paint_transparent_canvas() {
        const auto size = GetClientSize();
        if (size.x < 1 || size.y < 1) return false;

        wxImage surface(size.x, size.y);
        surface.InitAlpha();
        auto* alpha = surface.GetAlpha();
        const size_t pixels = size_t(size.x) * size.y;
        std::fill_n(alpha, pixels, 0);
        {
            std::unique_ptr<wxGraphicsContext> graphics(wxGraphicsContext::Create(surface));
            if (!graphics) return false;
            graphics->SetPen(*wxTRANSPARENT_PEN);
            const auto draw_icon = [&graphics, size](const wxBitmap& bitmap, bool center_x) {
                if (!bitmap.IsOk()) return;
                const int x = center_x ? (size.x - bitmap.GetWidth()) / 2 : 0;
                graphics->DrawBitmap(bitmap, x, (size.y - bitmap.GetHeight()) / 2,
                    bitmap.GetWidth(), bitmap.GetHeight());
            };
            if (m_drawer) {
                draw_icon(m_drawer_background, false);
                draw_icon(m_drawer_arrow, true);
            } else {
                const wxColour fill = background_color.colorForStates(state_handler.states());
                if (fill.Alpha() > 0) {
                    graphics->SetBrush(wxBrush(fill));
                    graphics->DrawRoundedRectangle(0, 0, size.x, size.y, FromDIP(m_radius));
                }
                draw_icon(m_canvas_icon, true);
            }
            if (show_focus_cue()) {
                const int inset = FromDIP(2);
                const int height = m_drawer ? FromDIP(18) : size.y - 2 * inset;
                graphics->SetBrush(*wxTRANSPARENT_BRUSH);
                const wxColour colour = m_keyboard_focus_cue ? workbench_focus_blue : wxColour(255, 194, 39);
                graphics->SetPen(wxPen(colour, FromDIP(1)));
                graphics->DrawRoundedRectangle(inset, (size.y - height) / 2,
                    size.x - 2 * inset, height, FromDIP(4));
            }
        }

        // Windows hit-tests the alpha channel. Keep a full button target,
        // including the clear space inside and between the icon strokes.
        alpha = surface.GetAlpha();
        std::replace(alpha, alpha + pixels, static_cast<unsigned char>(0), static_cast<unsigned char>(1));
        wxBitmap bitmap(surface, 32);
        if (!bitmap.IsOk()) return false;
        wxMemoryDC source(bitmap);
        const HWND handle = GetHwnd();
        const LONG_PTR style = ::GetWindowLongPtr(handle, GWL_EXSTYLE);
        if (!(style & WS_EX_LAYERED))
            ::SetWindowLongPtr(handle, GWL_EXSTYLE, style | WS_EX_LAYERED);
        SIZE extent {size.x, size.y};
        POINT origin {0, 0};
        BLENDFUNCTION blend {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        if (::UpdateLayeredWindow(handle, nullptr, nullptr, &extent, (HDC)source.GetHDC(),
                &origin, 0, &blend, ULW_ALPHA))
            return true;
        ::SetWindowLongPtr(handle, GWL_EXSTYLE, style & ~WS_EX_LAYERED);
        return false;
    }
#endif
    void refresh_drawer_assets() {
        // Figma's rotated/flipped handle is a horizontal mirror of the source.
        auto background = ScalableBitmap(this, "workbench_drawer_handle", 98).bmp().ConvertToImage().Mirror();
        auto arrow = ScalableBitmap(this, "workbench_page_edge", 12).bmp().ConvertToImage();
        if (!m_drawer_open) arrow = arrow.Mirror();
        m_drawer_background = wxBitmap(background);
        m_drawer_arrow = wxBitmap(arrow);
#ifdef __WXMSW__
        m_drawer_background.SetScaleFactor(GetDPIScaleFactor());
        m_drawer_arrow.SetScaleFactor(GetDPIScaleFactor());
#endif
    }
    void refresh_navigation_assets() {
        m_navigation_leading_bitmap = m_navigation_leading.empty() ? wxNullBitmap
            : ScalableBitmap(this, m_navigation_leading, m_navigation_edge).bmp();
        m_navigation_trailing_bitmap = ScalableBitmap(this, m_navigation_trailing, m_navigation_edge).bmp();
        if (m_navigation_rotate_trailing)
            m_navigation_trailing_bitmap = workbench_rotate_icon(this, m_navigation_trailing_bitmap);
        if (m_navigation_mirror_trailing && m_navigation_trailing_bitmap.IsOk()) {
            const double scale = m_navigation_trailing_bitmap.GetScaleFactor();
            m_navigation_trailing_bitmap = wxBitmap(m_navigation_trailing_bitmap.ConvertToImage().Mirror());
            m_navigation_trailing_bitmap.SetScaleFactor(scale);
        }
    }
    void refresh_icon() {
        auto icon = ScalableBitmap(this, m_asset, m_edge).bmp().ConvertToImage();
        if (!icon.IsOk()) return;
        if (m_lighten) icon.Replace(0, 0, 0, 255, 255, 255);
        if (m_tint_icon) {
            const unsigned char gray = IsEnabled() ? 244 : 108;
            const size_t bytes = size_t(icon.GetWidth()) * icon.GetHeight() * 3;
            std::fill_n(icon.GetData(), bytes, gray);
        }
        if (m_mirror) icon = icon.Mirror();
        wxBitmap bitmap(icon);
#ifdef __WXMSW__
        bitmap.SetScaleFactor(GetDPIScaleFactor());
        if (m_transparent_canvas) m_canvas_icon = bitmap;
#endif
        Button::SetIcon(bitmap);
    }
    wxSize m_minimum {wxDefaultSize};
    wxSize m_maximum {wxDefaultSize};
    wxSize m_padding {8, 6};
    int m_left_padding {0};
    int m_radius {8};
    std::string m_asset;
    int m_edge {16};
    bool m_mirror {false};
    bool m_lighten {false};
    bool m_tint_icon {false};
    bool m_canvas_overlay {false};
#ifdef __WXMSW__
    bool m_transparent_canvas {false};
    wxBitmap m_canvas_icon;
#endif
    std::string m_navigation_leading, m_navigation_trailing;
    int m_navigation_edge {18};
    int m_navigation_inset {12};
    bool m_navigation_rotate_trailing {false};
    bool m_navigation_mirror_trailing {false};
    bool m_navigation_swatch {false};
    wxBitmap m_navigation_leading_bitmap, m_navigation_trailing_bitmap;
    bool m_drawer {false};
    bool m_parent_surface {false};
    bool m_keyboard_focus_cue {false};
    bool m_keyboard_focus {true};
    bool m_multiline {false};
    bool m_drawer_open {true};
    wxBitmap m_drawer_background, m_drawer_arrow;
};

inline WorkbenchButton* workbench_button(wxWindow* parent, const wxString& label)
{
    auto* button = new WorkbenchButton(parent, label);
    button->use_parent_surface();
    button->SetCornerRadius(parent->FromDIP(8));
    button->SetBorderWidth(0);
    button->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(48, 48, 52), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(22, 22, 25), StateColor::Normal)));
    button->SetTextColor(StateColor(
        std::pair<wxColour, int>(wxColour(105, 105, 110), StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(235, 235, 235), StateColor::Normal)));
    button->SetPaddingSize(parent->FromDIP(wxSize(8, 6)));
    button->SetMinSize(parent->FromDIP(wxSize(-1, 32)));
    return button;
}

inline void style_workbench_overview_action(WorkbenchButton* button, const char* image, int icon_size)
{
    button->SetMinSize(button->FromDIP(wxSize(-1, 32)));
    button->SetPaddingSize(button->FromDIP(wxSize(6, 0)));
    button->SetIconSpacing(button->FromDIP(4));
    button->SetFont(wxFontInfo(10).FaceName("HONOR Sans Design"));
    button->SetBackgroundColor(StateColor(
        std::pair<wxColour, int>(wxColour(42, 42, 46), StateColor::Disabled),
        std::pair<wxColour, int>(wxColour(66, 66, 71), StateColor::Pressed),
        std::pair<wxColour, int>(wxColour(61, 61, 66), StateColor::Hovered),
        std::pair<wxColour, int>(wxColour(52, 52, 55), StateColor::Normal)));
    button->set_scaled_icon(image, icon_size);
}

inline wxStaticText* add_workbench_overview_heading(wxWindow* parent, wxSizer* sizer,
                                                   const wxString& title, const wxString& hint, int margin_top = 12)
{
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    auto* text = new WorkbenchStaticText(parent, wxID_ANY, title);
    text->SetFont(wxFontInfo(10).FaceName("HONOR Sans Design").Weight(wxFONTWEIGHT_MEDIUM));
    text->SetForegroundColour(wxColour(230, 230, 233));
    row->Add(text, 0, wxALIGN_CENTER_VERTICAL);
    auto* info = new wxStaticBitmap(parent, wxID_ANY, create_scaled_bitmap("workbench_info", parent, 16));
    info->SetToolTip(hint);
    auto* icon = row->Add(info, 0, wxALIGN_CENTER_VERTICAL | wxLEFT);
    auto* top = sizer->AddSpacer(0);
    auto* heading = sizer->Add(row, 0, wxEXPAND | wxBOTTOM);
    const auto size_heading = [info, row, icon, top, heading, margin_top] {
        row->SetMinSize(-1, info->FromDIP(20));
        icon->SetBorder(info->FromDIP(4));
        top->SetMinSize(0, info->FromDIP(margin_top));
        heading->SetBorder(info->FromDIP(12));
    };
    size_heading();
    info->Bind(wxEVT_DPI_CHANGED, [info, size_heading](wxDPIChangedEvent& event) {
        info->SetBitmap(create_scaled_bitmap("workbench_info", info, 16));
        size_heading();
        event.Skip();
    });
    return text;
}

class WorkbenchPanel final : public wxPanel {
public:
    explicit WorkbenchPanel(wxWindow* parent, bool clip_children = false)
        : wxPanel(parent), m_clip_children(clip_children) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(wxColour(32, 32, 35));
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC buffer(this);
            buffer.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
            buffer.Clear();
            wxGCDC dc(buffer);
            dc.SetBrush(wxBrush(GetBackgroundColour()));
            dc.SetPen(m_selected ? wxPen(wxColour(255, 194, 39), FromDIP(1)) : *wxTRANSPARENT_PEN);
            const auto size = GetClientSize();
            dc.DrawRoundedRectangle(0, 0, size.x - 1, size.y - 1, FromDIP(m_radius));
        });
        Bind(wxEVT_SIZE, [this](wxSizeEvent& event) { update_shape(); event.Skip(); });
    }
    void set_selected(bool selected) { m_selected = selected; Refresh(false); }
    void set_corner_radius(int radius) { m_radius=radius; update_shape(); Refresh(false); }
    void SetMinSize(const wxSize& size) override {
        m_minimum = ToDIP(size);
        wxPanel::SetMinSize(size);
    }
    void rescale_workbench() {
        wxPanel::SetMinSize(FromDIP(m_minimum));
        update_shape();
    }
private:
    void update_shape() {
#ifdef __WXMSW__
        if (!m_clip_children) return;
        const wxSize size = GetClientSize();
        const int radius = FromDIP(m_radius);
        if (size.x <= 0 || size.y <= 0 || (size == m_shape_size && radius == m_shape_radius)) return;
        HRGN region = ::CreateRoundRectRgn(0, 0, size.x + 1, size.y + 1, 2 * radius, 2 * radius);
        if (!region) return;
        // The region clips opaque child backgrounds as well as the panel paint.
        if (::SetWindowRgn(GetHwnd(), region, TRUE)) {
            m_shape_size = size;
            m_shape_radius = radius;
        } else {
            ::DeleteObject(region);
        }
#endif
    }
    bool m_selected {false};
    int m_radius {9};
    bool m_clip_children {false};
    wxSize m_minimum {wxDefaultSize};
#ifdef __WXMSW__
    wxSize m_shape_size {wxDefaultSize};
    int m_shape_radius {-1};
#endif
};

} // namespace Slic3r::GUI
