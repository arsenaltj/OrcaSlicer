#pragma once

#include "RedesignTheme.hpp"
#include "RedesignPaintPanel.hpp"
#include <algorithm>
#include <memory>
#include <wx/panel.h>
#include "../Widgets/ClientBufferedPaintDC.hpp"
#include <wx/graphics.h>
#include <wx/control.h>
#include <wx/sizer.h>

namespace Slic3r::GUI {

class NavigationSelectionMarker final : public RedesignPaintPanel {
public:
    explicit NavigationSelectionMarker(wxWindow* parent)
        : RedesignPaintPanel(parent, wxID_ANY, wxPoint(0, 0), parent->FromDIP(wxSize(3, 70)))
    {
        SetBackgroundColour(wxColour(255, 194, 39));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        preserve_restore_colour();
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(GetBackgroundColour()));
            dc.Clear();
        });
        Bind(wxEVT_DPI_CHANGED, [this](wxDPIChangedEvent& event) {
            SetSize(FromDIP(wxSize(3, 70)));
            Refresh(false);
            event.Skip();
        });
    }
};

class RoundedPanel final : public RedesignPaintPanel {
public:
    RoundedPanel(wxWindow* parent, const wxSize& size, const wxColour& face,
                 const wxColour& surrounding, int radius)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, size)
        , m_face(face), m_surrounding(surrounding), m_radius(radius)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(surrounding);
        Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            ClientBufferedPaintDC dc(this);
            dc.SetBackground(wxBrush(m_surrounding));
            dc.Clear();
            const wxSize size = GetClientSize();
            if (size.x <= 0 || size.y <= 0) return;
            auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
            if (!gc) return;
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(m_face));
            gc->DrawRoundedRectangle(0, 0, size.x, size.y, FromDIP(m_radius));
        });
    }
    const wxColour& face_colour() const { return m_face; }
private:
    wxColour m_face, m_surrounding;
    int m_radius;
};

namespace CreationModeButtonStyle {

inline constexpr int width = 150;
inline constexpr int height = 40;
inline constexpr int gap = 6;
inline constexpr int radius = 10;

inline wxBoxSizer* layout(wxWindow& parent, wxWindow* smart, wxWindow* advanced)
{
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    smart->SetBackgroundColour(parent.GetBackgroundColour());
    advanced->SetBackgroundColour(parent.GetBackgroundColour());
    auto* first = row->Add(smart, 0, wxRIGHT, parent.FromDIP(gap));
    row->Add(advanced, 0);
    const auto resize = [&parent, smart, advanced, first] {
        const auto size = parent.FromDIP(wxSize(width, height));
        smart->SetMinSize(size);
        advanced->SetMinSize(size);
        first->SetBorder(parent.FromDIP(gap));
    };
    resize();
    parent.Bind(wxEVT_DPI_CHANGED, [resize](wxDPIChangedEvent& event) {
        resize();
        event.Skip();
    });
    return row;
}

inline void paint(wxWindow& button, bool selected, bool hovered, bool pressed)
{
    ClientBufferedPaintDC dc(&button);
    dc.SetBackground(wxBrush(button.GetBackgroundColour()));
    dc.Clear();
    const auto size = button.GetClientSize();
    const int inset = button.FromDIP(1);
    if (size.x <= 2 * inset || size.y <= 2 * inset) return;
    auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
    if (!gc) return;

    wxColour face;
    wxColour text_colour;
    if (!button.IsEnabled()) {
        face = selected ? wxColour(91, 80, 43) : wxColour(43, 43, 47);
        text_colour = selected ? wxColour(25, 25, 25, 150) : wxColour(255, 255, 255, 78);
    } else if (selected) {
        face = pressed ? wxColour(231, 168, 20) : hovered ? wxColour(255, 207, 76) : RedesignTheme::accent_colour();
        text_colour = wxColour(20, 20, 20);
    } else {
        face = pressed ? wxColour(52, 52, 56) : hovered ? wxColour(47, 47, 51) : RedesignTheme::control_colour();
        text_colour = RedesignTheme::primary_text_colour();
    }
    gc->SetBrush(wxBrush(face));
    gc->SetPen(button.HasFocus() ? wxPen(RedesignTheme::accent_colour(), std::max(1, inset)) : *wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(inset, inset, size.x - 2 * inset, size.y - 2 * inset, button.FromDIP(radius));
    dc.SetFont(button.GetFont());
    dc.SetTextForeground(text_colour);
    const auto caption = wxControl::Ellipsize(button.GetLabel(), dc, wxELLIPSIZE_END,
        std::max(0, size.x - 2 * button.FromDIP(16)));
    const auto extent = dc.GetTextExtent(caption);
    dc.DrawText(caption, (size.x - extent.x) / 2, (size.y - extent.y) / 2);
}

} // namespace CreationModeButtonStyle

class RoundedActionButton final : public RedesignPaintPanel {
public:
    RoundedActionButton(wxWindow* parent, const wxString& caption, bool primary, int height)
        : RedesignPaintPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(-1, parent->FromDIP(height)))
        , m_primary(primary)
    {
        SetLabel(caption);
        SetMinSize(wxSize(-1, FromDIP(height)));
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetBackgroundColour(RedesignTheme::panel_colour());
        SetCanFocus(true);
        RedesignTheme::style_text(this, primary ? wxColour(20, 20, 20) : RedesignTheme::primary_text_colour(), 11, primary);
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
            if (!IsEnabled())
                return;
            m_pressed = true;
            SetFocus();
            Refresh();
            event.Skip();
        });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            if (!IsEnabled() || !m_pressed)
                return;
            m_pressed = false;
            Refresh();
            wxCommandEvent command(wxEVT_BUTTON, GetId());
            command.SetEventObject(this);
            ProcessWindowEvent(command);
        });
        Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
            if (IsEnabled() && (event.GetKeyCode() == WXK_RETURN || event.GetKeyCode() == WXK_SPACE)) {
                wxCommandEvent command(wxEVT_BUTTON, GetId());
                command.SetEventObject(this);
                ProcessWindowEvent(command);
                return;
            }
            event.Skip();
        });
        Bind(wxEVT_SET_FOCUS, [this](wxFocusEvent& event) { Refresh(); event.Skip(); });
        Bind(wxEVT_KILL_FOCUS, [this](wxFocusEvent& event) { Refresh(); event.Skip(); });
    }

    void use_creation_mode_style() { m_creation_mode_style = true; Refresh(false); }
    void set_secondary_face(const wxColour& colour) { m_secondary_face = colour; Refresh(); }
    void set_alignment(int alignment) { m_alignment = alignment; Refresh(); }
    void set_icon(const wxBitmap& icon) { m_icon = icon; Refresh(); }
    void set_icon_on_left(bool value) { m_icon_on_left = value; Refresh(); }
    void set_horizontal_padding(int padding)
    {
        m_horizontal_padding = std::max(0, padding);
        m_icon_horizontal_padding = m_horizontal_padding;
        Refresh();
    }
    void set_text_colour(const wxColour& colour) { m_text_colour = colour; Refresh(); }
    void set_generation_gradient(bool value) { m_generation_gradient = value; Refresh(); }
    void set_corner_radius(int radius) { m_corner_radius = radius; Refresh(); }
    void show_keyboard_focus() { m_show_keyboard_focus = true; }
    // Opt in for the Figma completion pair; existing controls retain their style.
    void set_generation_completion_style(bool primary) {
        m_completion_style = true; m_generation_gradient = primary;
        m_icon_gap = 6; m_horizontal_padding = 12; Refresh();
    }

private:
    void paint()
    {
        if (m_creation_mode_style) {
            CreationModeButtonStyle::paint(*this, m_primary, m_hovered, m_pressed);
            return;
        }
        ClientBufferedPaintDC dc(this);
        dc.SetBackground(wxBrush(GetBackgroundColour()));
        dc.Clear();
        const wxSize size = GetClientSize();
        if (size.x <= 0 || size.y <= 0)
            return;
        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
        if (!gc)
            return;

        wxColour face;
        wxColour foreground;
        if (!IsEnabled()) {
            face = m_primary ? wxColour(91, 80, 43) : wxColour(43, 43, 47);
            foreground = m_primary ? wxColour(25, 25, 25, 150) : wxColour(255, 255, 255, 78);
        } else if (m_primary) {
            face = m_pressed ? wxColour(231, 168, 20) : m_hovered ? wxColour(255, 207, 76) : RedesignTheme::accent_colour();
            foreground = wxColour(20, 20, 20);
        } else {
            face = m_pressed ? wxColour(52, 52, 56) : m_hovered ? wxColour(47, 47, 51) : m_secondary_face;
            foreground = RedesignTheme::primary_text_colour();
        }

        gc->SetBrush(wxBrush(face));
        if (m_generation_gradient) {
            const int alpha = IsEnabled() ? (m_pressed ? 205 : m_hovered ? 255 : 235) : 85;
            gc->SetBrush(gc->CreateLinearGradientBrush(0, 0, size.x, 0,
                wxColour(254, 165, 17, alpha), wxColour(78, 113, 255, alpha)));
            if (m_completion_style) {
                wxGraphicsGradientStops stops(wxColour(254,165,17),wxColour(78,113,255));
                stops.Add(wxColour(106,83,237),0.51923078f);
                // Figma/CSS angle96.702553 degrees, measured clockwise from up.
                const double dx=0.9931657, dy=0.1167152;
                const double half=(size.x*dx+size.y*dy)/2.0;
                gc->SetBrush(gc->CreateLinearGradientBrush(size.x/2.0-dx*half,size.y/2.0-dy*half,
                    size.x/2.0+dx*half,size.y/2.0+dy*half,stops));
                if (!IsEnabled()) gc->SetBrush(gc->CreateLinearGradientBrush(0,0,size.x,0,
                    wxColour(254,165,17,85),wxColour(78,113,255,85)));
            }
            foreground = IsEnabled() ? wxColour(255, 255, 255) : wxColour(175, 175, 180);
        }
        gc->SetPen(FindFocus() == this ? wxPen(RedesignTheme::accent_colour(), std::max(1, FromDIP(1))) : *wxTRANSPARENT_PEN);
        if (m_completion_style && !m_generation_gradient && FindFocus() != this)
            gc->SetPen(wxPen(wxColour(255,255,255,23),std::max(1,FromDIP(1))));
        gc->DrawRoundedRectangle(FromDIP(1), FromDIP(1), size.x - FromDIP(2), size.y - FromDIP(2), FromDIP(m_corner_radius));
        dc.SetFont(GetFont());
        if (IsEnabled() && m_text_colour.IsOk()) foreground = m_text_colour;
        dc.SetTextForeground(foreground);
        const int horizontal_padding = FromDIP(m_horizontal_padding);
        const int icon_horizontal_padding = FromDIP(m_icon_horizontal_padding);
        const int icon_gap = m_icon.IsOk() ? FromDIP(m_icon_gap) : 0;
        const int icon_width = m_icon.IsOk() ? m_icon.GetLogicalWidth() +
            (m_completion_style ? icon_gap : FromDIP(12)) : 0;
        const auto caption = wxControl::Ellipsize(GetLabel(), dc, wxELLIPSIZE_END,
            std::max(0, size.x - 2 * horizontal_padding - icon_width));
        const wxSize extent = dc.GetTextExtent(caption);
        int text_x = m_alignment == wxALIGN_LEFT ? horizontal_padding : (size.x - extent.x) / 2;
        if (m_icon.IsOk() && m_icon_on_left) {
            const int group_width = m_icon.GetLogicalWidth() + icon_gap + extent.x;
            const int group_x = m_alignment == wxALIGN_LEFT ? icon_horizontal_padding : (size.x - group_width) / 2;
            dc.DrawBitmap(m_icon, group_x, (size.y - m_icon.GetLogicalHeight()) / 2, true);
            text_x = group_x + m_icon.GetLogicalWidth() + icon_gap;
        }
        dc.DrawText(caption, text_x, (size.y - extent.y) / 2);
        if (m_icon.IsOk()) {
            const int x = m_icon_on_left ? -1 : GetLabel().empty() ? (size.x - m_icon.GetLogicalWidth()) / 2 :
                size.x - m_icon.GetLogicalWidth() - icon_horizontal_padding;
            if (x >= 0)
                dc.DrawBitmap(m_icon, x, (size.y - m_icon.GetLogicalHeight()) / 2, true);
        }
        if (m_show_keyboard_focus && HasFocus() && IsEnabled()) {
            const int inset = FromDIP(2);
            dc.SetPen(wxPen(wxColour(120, 163, 255), 1, wxPENSTYLE_DOT));
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            dc.DrawRoundedRectangle(inset, inset, size.x - 2 * inset, size.y - 2 * inset,
                FromDIP(std::max(1, m_corner_radius - 2)));
        }
    }

    wxColour m_secondary_face { RedesignTheme::control_colour() };
    wxColour m_text_colour;
    wxBitmap m_icon;
    int m_alignment { wxALIGN_CENTER };
    int m_horizontal_padding { 16 };
    int m_corner_radius { 10 };
    int m_icon_horizontal_padding { 12 };
    int m_icon_gap {7};
    bool m_primary { false };
    bool m_creation_mode_style {false};
    bool m_generation_gradient { false };
    bool m_completion_style {false};
    bool m_show_keyboard_focus {false};
    bool m_icon_on_left { false };
    bool m_hovered { false };
    bool m_pressed { false };
};

} // namespace Slic3r::GUI
