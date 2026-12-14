#include "WorkbenchPopupMotion.hpp"

#include "slic3r/GUI/DiagnosticStageTimer.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <wx/button.h>
#include <wx/display.h>
#include <wx/toplevel.h>
#include <wx/utils.h>
#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

namespace Slic3r::GUI {

void bind_workbench_popup_activation(wxWindow& button, std::function<void(const WorkbenchPopupOrigin&)> open)
{
    auto pointer = std::make_shared<std::optional<wxPoint>>();
    button.Bind(wxEVT_LEFT_UP, [&button, pointer](wxMouseEvent& event) {
        pointer->reset();
        // Button synthesizes mouse events without a timestamp for Space/Enter.
        if (event.GetTimestamp() && button.GetClientRect().Contains(event.GetPosition()))
            *pointer = button.ClientToScreen(event.GetPosition());
        button.CallAfter([pointer] { pointer->reset(); });
        event.Skip();
    });
    button.Bind(wxEVT_BUTTON, [&button, pointer, open = std::move(open)](wxCommandEvent&) {
        auto* owner = wxGetTopLevelParent(&button);
        if (!owner) return;
        const auto mouse = std::exchange(*pointer, std::nullopt);
        open({mouse.value_or(button.ClientToScreen(wxPoint(button.GetClientSize().x / 2,
            button.GetClientSize().y / 2))), owner->GetScreenRect(), owner->GetDPIScaleFactor(),
            WorkbenchPopupClock::now()});
    });
}

void trace_workbench_popup(const char* popup, const char* stage, WorkbenchPopupClock::time_point started)
{
    DiagnosticStageTimer("ORCASLICER_UI_LATENCY_TRACE", "WorkbenchPopup", popup, started)(stage);
}

#ifdef __WXMSW__
namespace {

bool animations_enabled()
{
    wxString setting;
    if (wxGetEnv("ORCASLICER_UI_WORKBENCH_POPUP_MOTION", &setting) && setting == "0") return false;
    BOOL enabled = TRUE;
    return !::SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0) || enabled;
}

wxRect interpolate_bounds(const wxRect& start, const wxRect& end, double t)
{
    const double remaining = 1.0 - t;
    const double eased = 1.0 - remaining * remaining * remaining;
    const auto interpolate = [eased](int from, int to) {
        return int(std::lround(from + (to - from) * eased));
    };
    return {interpolate(start.x, end.x), interpolate(start.y, end.y), interpolate(start.width, end.width),
        interpolate(start.height, end.height)};
}

} // namespace
#endif

struct WorkbenchPopupMotion::Native {
#ifdef __WXMSW__
    static constexpr auto class_name = L"HonorForge.WorkbenchPopupMotion";
    HWND window {nullptr};
    COLORREF colour {0};
    int radius {0};
    wxRect last_bounds;

    ~Native() { if (window) ::DestroyWindow(window); }

    static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM parameter, LPARAM data)
    {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(data);
            ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        auto* surface = reinterpret_cast<Native*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (surface && message == WM_NCDESTROY) surface->window = nullptr;
        if (message == WM_NCHITTEST) return HTTRANSPARENT;
        if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (surface && message == WM_PAINT) {
            PAINTSTRUCT paint {};
            if (const auto dc = ::BeginPaint(hwnd, &paint)) surface->fill(dc, paint.rcPaint);
            ::EndPaint(hwnd, &paint);
            return 0;
        }
        if (surface && (message == WM_ERASEBKGND || message == WM_PRINTCLIENT) && parameter) {
            RECT bounds {};
            ::GetClientRect(hwnd, &bounds);
            surface->fill(reinterpret_cast<HDC>(parameter), bounds);
            return message == WM_ERASEBKGND ? 1 : 0;
        }
        return ::DefWindowProcW(hwnd, message, parameter, data);
    }

    void fill(HDC dc, const RECT& bounds) const
    {
        ::SetDCBrushColor(dc, colour);
        ::FillRect(dc, &bounds, static_cast<HBRUSH>(::GetStockObject(DC_BRUSH)));
    }

    bool create(wxTopLevelWindow& owner, const wxColour& fill_colour, int radius_pixels)
    {
        const auto instance = ::GetModuleHandleW(nullptr);
        static const bool registered = [instance] {
            WNDCLASSW definition {};
            definition.hInstance = instance;
            definition.lpfnWndProc = window_proc;
            definition.lpszClassName = class_name;
            return ::RegisterClassW(&definition) != 0;
        }();
        if (!registered) return false;
        colour = RGB(fill_colour.Red(), fill_colour.Green(), fill_colour.Blue());
        radius = radius_pixels;
        window = ::CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
            class_name, L"", WS_POPUP, 0, 0, 0, 0, owner.GetHandle(), nullptr, instance, this);
        return window && ::SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
    }

    bool set_bounds(const wxRect& bounds, bool first = false)
    {
        if (!first && bounds == last_bounds) return true;
        const int diameter = std::min({2 * radius, bounds.width, bounds.height});
        const auto region = ::CreateRoundRectRgn(0, 0, bounds.width + 1, bounds.height + 1, diameter, diameter);
        if (!region) return false;
        if (!::SetWindowRgn(window, region, TRUE)) {
            ::DeleteObject(region);
            return false;
        }
        const UINT flags = SWP_NOACTIVATE | SWP_NOOWNERZORDER | (first ? SWP_SHOWWINDOW : SWP_NOZORDER);
        if (!::SetWindowPos(window, first ? HWND_TOP : nullptr, bounds.x, bounds.y, bounds.width, bounds.height, flags))
            return false;
        last_bounds = bounds;
        return true;
    }
#endif
};

WorkbenchPopupMotion::WorkbenchPopupMotion() : m_timer(this)
{
    Bind(wxEVT_TIMER, [this](wxTimerEvent&) { tick(); }, m_timer.GetId());
}

WorkbenchPopupMotion::~WorkbenchPopupMotion()
{
    cancel();
}

bool WorkbenchPopupMotion::start(wxTopLevelWindow& owner, const WorkbenchPopupOrigin& origin,
    const wxRect& destination, const wxColour& colour, int radius_dip, std::chrono::milliseconds duration,
    const char* popup, std::function<void(bool)> complete)
{
#ifdef __WXMSW__
    cancel();
    if (!animations_enabled() || !owner.IsActive() || owner.IsIconized() || destination.IsEmpty() ||
        owner.GetScreenRect() != origin.owner_bounds || owner.GetDPIScaleFactor() != origin.dpi) return false;
    const int display = wxDisplay::GetFromPoint(origin.position);
    if (display == wxNOT_FOUND) return false;
    const wxRect area = wxDisplay(unsigned(display)).GetClientArea();
    const int side = std::min({owner.FromDIP(16), area.width, area.height});
    if (side < 1) return false;
    m_initial = wxRect(std::clamp(origin.position.x - side / 2, area.x, area.GetRight() + 1 - side),
        std::clamp(origin.position.y - side / 2, area.y, area.GetBottom() + 1 - side), side, side);
    auto native = std::make_unique<Native>();
    if (!native->create(owner, colour, owner.FromDIP(radius_dip)) || !native->set_bounds(m_initial, true))
        return false;
    m_native = std::move(native);
    m_owner = &owner;
    m_owner_bounds = origin.owner_bounds;
    m_dpi = origin.dpi;
    m_destination = destination;
    m_duration = duration;
    m_started = WorkbenchPopupClock::now();
    m_popup = popup;
    m_complete = std::move(complete);
    if (!m_timer.Start(16)) {
        cancel();
        return false;
    }
    ::UpdateWindow(m_native->window);
    trace_workbench_popup(popup, "first-motion-paint", origin.clicked);
    return true;
#else
    (void)owner; (void)origin; (void)destination; (void)colour; (void)radius_dip;
    (void)duration; (void)popup; (void)complete;
    return false;
#endif
}

void WorkbenchPopupMotion::cancel()
{
    if (m_complete) trace_workbench_popup(m_popup, "cancelled", m_started);
    m_complete = {};
    m_timer.Stop();
    m_native.reset();
    m_owner = nullptr;
}

void WorkbenchPopupMotion::finish(bool show_destination, const char* stage)
{
    auto complete = std::exchange(m_complete, {});
    auto surface = std::move(m_native);
    m_timer.Stop();
    m_owner = nullptr;
    trace_workbench_popup(m_popup, stage, m_started);
    // Keep the last frame in place while the destination paints its first frame.
    if (complete) complete(show_destination);
}

void WorkbenchPopupMotion::tick()
{
#ifdef __WXMSW__
    if (!m_owner || !m_owner->IsShownOnScreen() || m_owner->IsIconized() || !m_owner->IsActive()) {
        finish(false, "owner-inactive");
        return;
    }
    if (!animations_enabled() || m_owner->GetScreenRect() != m_owner_bounds ||
        m_owner->GetDPIScaleFactor() != m_dpi) {
        m_native.reset();
        finish(true, "geometry-changed");
        return;
    }
    const auto elapsed = WorkbenchPopupClock::now() - m_started;
    const double progress = std::clamp(std::chrono::duration<double>(elapsed).count() /
        std::chrono::duration<double>(m_duration).count(), 0.0, 1.0);
    if (!m_native->set_bounds(interpolate_bounds(m_initial, m_destination, progress))) {
        m_native.reset();
        finish(true, "native-fallback");
    } else if (progress >= 1.0) finish(true, "motion-finished");
#endif
}

} // namespace Slic3r::GUI
