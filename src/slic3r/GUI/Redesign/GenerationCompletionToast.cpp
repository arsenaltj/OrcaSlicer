#include "GenerationCompletionToast.hpp"
#include "RedesignTheme.hpp"
#include "../wxExtensions.hpp"
#include <wx/dcbuffer.h>
#include <wx/dcclient.h>
#include <wx/display.h>
#include <wx/graphics.h>
#include <wx/toplevel.h>
#include <wx/weakref.h>
#include <algorithm>
#include <cmath>
#include <boost/log/trivial.hpp>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

namespace Slic3r::GUI {
namespace {
constexpr int text_dip = 14;
constexpr int icon_dip = 20;
constexpr int line_dip = 24;

#ifdef __WXMSW__
bool set_layered_text_font(wxGraphicsContext& gc, const wxWindow& window)
{
    // The layered bitmap is already in physical pixels. Its DC has no window DPI.
    const auto font = gc.CreateFont(window.FromDIP(text_dip), RedesignTheme::logical_font(text_dip).GetFaceName(),
                                    wxFONTFLAG_DEFAULT, *wxWHITE);
    if (font.IsNull()) return false;
    gc.SetFont(font);
    return true;
}
#endif
}

GenerationCompletionToast::GenerationCompletionToast(wxWindow* owner)
    : wxPopupWindow(owner, wxBORDER_NONE), m_owner(owner), m_timer(this) {
    SetName("model-generation-completion-toast"); SetBackgroundStyle(wxBG_STYLE_PAINT);
    update_layout();
    SetSize(m_body + FromDIP(wxSize(20, 22)));
    Bind(wxEVT_TIMER,[this](wxTimerEvent&) {
        const int remaining = m_timing.remaining_ms(GenerationToastTiming::Clock::now());
        if (IsShown() && remaining > 0) m_timer.StartOnce(remaining);
        else dismiss();
    },m_timer.GetId());
    Bind(wxEVT_PAINT,[this](wxPaintEvent&) {
        if (m_layered) { wxPaintDC dc(this); return; }
        wxAutoBufferedPaintDC dc(this); dc.SetBackground(wxBrush(RedesignTheme::background_colour())); dc.Clear();
        auto gc=std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc)); if(!gc) return;
        draw_bubble(*gc);
        const auto& window = *layout_window();
        const int line_height = window.FromDIP(line_dip);
        dc.DrawBitmap(m_icon, window.FromDIP(26), window.FromDIP(10) + (m_body.y - window.FromDIP(icon_dip)) / 2, true);
        dc.SetFont(RedesignTheme::logical_font(text_dip)); dc.SetTextForeground(*wxWHITE);
        for (std::size_t i = 0; i < m_lines.size(); ++i)
            dc.DrawLabel(m_lines[i], wxRect(window.FromDIP(54), window.FromDIP(22) + static_cast<int>(i) * line_height,
                m_body.x - window.FromDIP(60), line_height), wxALIGN_CENTER_VERTICAL);
    });
    wxWeakRef<GenerationCompletionToast> weak(this);
    const auto owner_geometry_changed = [weak](auto& event) {
        event.Skip();
        if (!weak || !weak->IsShown()) return;
        // Follow the host in the native move loop, where a posted update may be delayed.
        if (weak->m_timing.remaining_ms(GenerationToastTiming::Clock::now()) > 0) weak->position();
        else weak->dismiss();
    };
    owner->Bind(wxEVT_SIZE, owner_geometry_changed);
    owner->Bind(wxEVT_SHOW, [weak](wxShowEvent& event) {
        event.Skip(); if (weak && !event.IsShown()) weak->dismiss();
    });
    if (auto* top = wxDynamicCast(wxGetTopLevelParent(owner), wxTopLevelWindow)) {
        top->Bind(wxEVT_MOVE, owner_geometry_changed);
        top->Bind(wxEVT_ICONIZE, [weak](wxIconizeEvent& event) {
            event.Skip(); if (weak && event.IsIconized()) weak->dismiss();
        });
        top->Bind(wxEVT_SHOW, [weak](wxShowEvent& event) {
            event.Skip(); if (weak && !event.IsShown()) weak->dismiss();
        });
        top->Bind(wxEVT_CLOSE_WINDOW, [weak](wxCloseEvent& event) {
            if (weak) weak->dismiss(); event.Skip();
        });
        top->Bind(wxEVT_DPI_CHANGED, [weak](wxDPIChangedEvent& event) {
            event.Skip();
            if (weak) weak->queue_position();
        });
    }
}
wxWindow* GenerationCompletionToast::layout_window()
{
#ifdef __WXMSW__
    if (m_kind != Kind::GenerationComplete) return m_owner;
#endif
    return this;
}

void GenerationCompletionToast::draw_bubble(wxGraphicsContext& gc) {
    const auto& window = *layout_window();
    gc.SetPen(*wxTRANSPARENT_PEN);
    // Figma shadow: #00197E at 10%, offset(0,2), CSS blur10.
    for (int i=10; i>0; --i) {
        gc.SetBrush(wxBrush(wxColour(0,25,126,2)));
        gc.DrawRoundedRectangle(window.FromDIP(10-i),window.FromDIP(12-i),
            m_body.x+window.FromDIP(2*i),m_body.y+window.FromDIP(2*i),window.FromDIP(12+i));
    }
    gc.SetBrush(*wxBLACK_BRUSH);
    gc.DrawRoundedRectangle(window.FromDIP(10),window.FromDIP(10),m_body.x,m_body.y,window.FromDIP(12));
}
#ifdef __WXMSW__
void GenerationCompletionToast::restore_plain_window()
{
    if (!m_layered) return;
    SetWindowLongPtr(reinterpret_cast<HWND>(GetHandle()), GWL_EXSTYLE, m_plain_extended_style);
    m_layered = false;
}

bool GenerationCompletionToast::update_native_surface() {
    const auto hwnd = reinterpret_cast<HWND>(GetHandle());
    const auto size = GetSize();
    const auto& window = *layout_window();
    const int icon_size = window.FromDIP(icon_dip);
    const int line_height = window.FromDIP(line_dip);
    wxImage surface(size.x,size.y);
    surface.InitAlpha();
    std::fill_n(surface.GetAlpha(),static_cast<std::size_t>(size.x)*size.y,0);
    {
        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(surface));
        if (!gc || !set_layered_text_font(*gc, window)) return false;
        draw_bubble(*gc);
        gc->DrawBitmap(m_icon, window.FromDIP(26), window.FromDIP(10) + (m_body.y - icon_size) / 2,
                       icon_size, icon_size);
        for (std::size_t i = 0; i < m_lines.size(); ++i) {
            double width, height;
            gc->GetTextExtent(m_lines[i], &width, &height);
            gc->DrawText(m_lines[i], window.FromDIP(54), window.FromDIP(22) + i * line_height + (line_height - height) / 2);
        }
    } // The image renderer writes RGBA back when the context is destroyed.
    BITMAPINFO info {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = size.x;
    info.bmiHeader.biHeight = -size.y;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    const HDC dc = CreateCompatibleDC(nullptr);
    const HBITMAP bitmap = CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    if (!dc || !bitmap || !pixels) {
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        return false;
    }
    auto* target = static_cast<unsigned char*>(pixels);
    const auto* rgb = surface.GetData();
    const auto* alpha = surface.GetAlpha();
    for (std::size_t i=0; i<static_cast<std::size_t>(size.x)*size.y; ++i) {
        target[4*i] = static_cast<unsigned char>((rgb[3*i+2]*alpha[i]+127)/255);
        target[4*i+1] = static_cast<unsigned char>((rgb[3*i+1]*alpha[i]+127)/255);
        target[4*i+2] = static_cast<unsigned char>((rgb[3*i]*alpha[i]+127)/255);
        target[4*i+3] = alpha[i];
    }
    const auto previous = SelectObject(dc,bitmap);
    if (!m_layered) {
        m_plain_extended_style = GetWindowLongPtr(hwnd,GWL_EXSTYLE);
        SetWindowLongPtr(hwnd,GWL_EXSTYLE,m_plain_extended_style | WS_EX_LAYERED | WS_EX_TRANSPARENT);
        m_layered = true;
    }
    const auto point = GetScreenPosition();
    POINT destination {point.x,point.y}, origin {0,0};
    SIZE extent {size.x,size.y};
    BLENDFUNCTION blend {AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    const bool updated = UpdateLayeredWindow(hwnd,nullptr,&destination,&extent,dc,&origin,0,&blend,ULW_ALPHA) != FALSE;
    SelectObject(dc,previous); DeleteObject(bitmap); DeleteDC(dc);
    return updated;
}
#endif

bool GenerationCompletionToast::update_layout([[maybe_unused]] bool use_layered_text) {
    auto* window = layout_window();
    m_icon = create_scaled_bitmap(m_kind == Kind::Error ? "inline_generation_error" : "inline_generation_success", window, icon_dip);
    if (m_kind == Kind::GenerationComplete) {
        m_body = window->FromDIP(wxSize(298, 48));
        m_lines = {wxString::FromUTF8("模型生成完成啦～快去工作台编辑吧！")};
        return false;
    }

    const int display_index = wxDisplay::GetFromWindow(m_owner);
    const int screen_width = wxDisplay(static_cast<unsigned>(display_index == wxNOT_FOUND ? 0 : display_index)).GetClientArea().width;
    const int limit = std::max(window->FromDIP(80), std::min({window->FromDIP(560),
        m_owner->GetClientSize().x - window->FromDIP(32), screen_width - window->FromDIP(32)}));
    const int text_padding = window->FromDIP(60);
    const auto layout = [&](const auto& measure) {
        const int width = std::min(limit, std::max(window->FromDIP(229), measure(m_message) + text_padding));
        m_lines = generation_toast_lines(m_message, std::max(1, width - text_padding), measure);
        m_body = wxSize(width, window->FromDIP(line_dip) * (1 + static_cast<int>(m_lines.size())));
    };
#ifdef __WXMSW__
    if (use_layered_text) {
        auto* renderer = wxGraphicsRenderer::GetDefaultRenderer();
        auto gc = std::unique_ptr<wxGraphicsContext>(renderer ? renderer->CreateMeasuringContext() : nullptr);
        if (gc && set_layered_text_font(*gc, *window)) {
            layout([&](const wxString& text) {
                double width, height;
                gc->GetTextExtent(text, &width, &height);
                return static_cast<int>(std::ceil(width));
            });
            return true;
        }
    }
#endif
    wxClientDC dc(window);
    dc.SetFont(RedesignTheme::logical_font(text_dip));
    layout([&](const wxString& text) { return dc.GetTextExtent(text).x; });
    return false;
}

void GenerationCompletionToast::place_window() {
    const auto& window = *layout_window();
    const auto size = m_body + window.FromDIP(wxSize(20, 22));
    const auto origin = m_owner->ClientToScreen(wxPoint(0, 0));
    wxPoint point(origin.x + (m_owner->GetClientSize().x - size.x) / 2, origin.y + window.FromDIP(m_kind == Kind::Error ? 64 : 6));
    if (m_kind != Kind::GenerationComplete) {
        const int display_index = wxDisplay::GetFromWindow(m_owner);
        const auto area = wxDisplay(static_cast<unsigned>(display_index == wxNOT_FOUND ? 0 : display_index)).GetClientArea();
        point.x = std::clamp(point.x, area.x, std::max(area.x, area.GetRight() - size.x + 1));
        point.y = std::clamp(point.y, area.y, std::max(area.y, area.GetBottom() - size.y + 1));
    }
#ifdef __WXMSW__
    if (m_kind != Kind::GenerationComplete) {
        // Apply the final physical bounds after the move's DPI notification.
        if (GetScreenPosition() != point) Move(point);
        const wxRect bounds(point, size);
        if (GetScreenRect() != bounds) SetSize(bounds);
        return;
    }
#endif
    SetSize(size);
    Move(point);
}

void GenerationCompletionToast::queue_position() {
    if (!IsShown() || m_queued_position == m_presentation) return;
    const unsigned presentation = m_presentation;
    m_queued_position = presentation;
    wxWeakRef<GenerationCompletionToast> weak(this);
    CallAfter([weak, presentation] {
        if (!weak || weak->m_queued_position != presentation) return;
        weak->m_queued_position.reset();
        if (!weak->IsShown() || weak->m_presentation != presentation) return;
        if (weak->m_timing.remaining_ms(GenerationToastTiming::Clock::now()) > 0) weak->position();
        else weak->dismiss();
    });
}

void GenerationCompletionToast::position() {
    auto* top = wxDynamicCast(wxGetTopLevelParent(m_owner), wxTopLevelWindow);
    if (!m_owner->IsShownOnScreen() || (top && top->IsIconized())) { dismiss(); return; }
    [[maybe_unused]] const bool layered_text = update_layout();
#ifdef __WXMSW__
    if (!layered_text) restore_plain_window();
#endif
    place_window();
#ifdef __WXMSW__
    if (layered_text && !update_native_surface()) {
        restore_plain_window();
        update_layout(false);
        place_window();
    }
#endif
    Refresh(false);
}
void GenerationCompletionToast::present() {
    m_kind = Kind::GenerationComplete; m_message.clear(); show_for_interval();
}
void GenerationCompletionToast::present_error(const wxString& message) {
    m_kind = Kind::Error; m_message = message; show_for_interval();
}
void GenerationCompletionToast::present_info(const wxString& message) {
    m_kind = Kind::Info; m_message = message; show_for_interval();
}
void GenerationCompletionToast::show_for_interval() {
    if (!m_owner->IsShownOnScreen()) return;
    auto* top = wxDynamicCast(wxGetTopLevelParent(m_owner), wxTopLevelWindow);
    if (top && top->IsIconized()) return;
    m_timer.Stop(); position(); Show(); Raise(); Refresh(false); Update();
    m_timing.restart(GenerationToastTiming::Clock::now()); ++m_presentation;
    m_timer.StartOnce(3000); trace("present");
}
void GenerationCompletionToast::dismiss() {
    m_queued_position.reset();
    m_timer.Stop();
    if (IsShown()) trace("dismiss");
    m_timing.cancel(); Hide();
}
void GenerationCompletionToast::trace(const char* action) const {
    wxString enabled;
    if (wxGetEnv("ORCASLICER_UI_LATENCY_TRACE", &enabled) && enabled == "1")
        BOOST_LOG_TRIVIAL(info) << "[UiGenerationToast] action=" << action
            << " kind=" << (m_kind == Kind::Error ? "error" : m_kind == Kind::Info ? "info" : "success")
            << " presentation=" << m_presentation
            << " elapsed_ms=" << m_timing.elapsed_ms(GenerationToastTiming::Clock::now())
            << " body_width_dip=" << ToDIP(m_body.x) << " body_height_dip=" << ToDIP(m_body.y);
}
}
