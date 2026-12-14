#pragma once

#ifdef __WXMSW__

#include "RedesignRestorePresentation.hpp"
#include "RedesignPaintPanel.hpp"
#include "slic3r/GUI/GUI_Utils.hpp"
#include <boost/log/trivial.hpp>
#include <wx/glcanvas.h>
#include <wx/msw/wrapwin.h>
#include <wx/msw/wrapcctl.h>
#include <wx/timer.h>
#include <wx/weakref.h>
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace Slic3r::GUI {

// The layered child moves with the main HWND in the system animation. Its
// separate surface lets native controls and OpenGL paint behind it.
class RedesignWindowRestore final : public wxEvtHandler {
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::milliseconds;
    using FlushComposition = bool (*)();

public:
    static void attach(wxWindow& owner, wxString waiting_text, FlushComposition flush_composition)
    {
        if (!owner.GetHandle() || find(owner)) return;
        auto restore = std::unique_ptr<RedesignWindowRestore>(
            new RedesignWindowRestore(owner, std::move(waiting_text), flush_composition));
        if (::SetWindowSubclass(owner.GetHandle(), window_proc, subclass_id(),
                reinterpret_cast<DWORD_PTR>(restore.get())))
            restore.release();
    }

    static RedesignWindowRestore* find(wxWindow& owner)
    {
        DWORD_PTR data = 0;
        if (!owner.GetHandle() || !::GetWindowSubclass(owner.GetHandle(), window_proc, subclass_id(), &data))
            return nullptr;
        return reinterpret_cast<RedesignWindowRestore*>(data);
    }

    ~RedesignWindowRestore() override
    {
        cancel();
        if (m_cover) ::DestroyWindow(m_cover);
        if (m_bitmap) {
            ::SelectObject(m_buffer, m_original_bitmap);
            ::DeleteObject(m_bitmap);
        }
        if (m_buffer) ::DeleteDC(m_buffer);
    }

    bool awaiting_layout() const { return m_armed || (m_cover_visible && !m_layout_ready); }

    void layout_finished(bool from_iconize)
    {
        const auto hwnd = m_owner.GetHandle();
        if (::IsIconic(hwnd) || !::IsWindowVisible(hwnd)) return;
        if (m_armed && from_iconize) show_from_restore(client_bounds(hwnd).GetSize(), "cover-after-layout");
        if (!m_cover_visible) {
            remember_insets();
            return;
        }
        update_cover_geometry(client_bounds(hwnd).GetSize(), m_owner.GetDPI().x);
        if (!m_cover_visible || m_layout_ready) return;

        m_layout_ready = true;
        trace("layout-ready");
        // A frame before this layout can have the previous viewport size.
        m_submitted.clear();
        m_observer.begin();
        refresh_viewports(m_owner);
    }

private:
    struct ViewportFrame {
        wxWeakRef<wxWindow> window;
        wxSize size;
        wxSize dpi;
    };

    RedesignWindowRestore(wxWindow& owner, wxString waiting_text, FlushComposition flush_composition)
        : m_owner(owner), m_waiting_text(std::move(waiting_text)), m_flush_composition(flush_composition), m_timer(this),
          m_observer(this, [](void* instance, wxWindow& viewport) {
              static_cast<RedesignWindowRestore*>(instance)->viewport_submitted(viewport);
          })
    {
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { tick(); }, m_timer.GetId());
        remember_insets();
    }

    static UINT_PTR subclass_id() { return reinterpret_cast<UINT_PTR>(window_proc); }

    static wxRect client_bounds(HWND window)
    {
        RECT bounds {};
        if (!::GetClientRect(window, &bounds)) return {};
        POINT origin {};
        if (!::ClientToScreen(window, &origin)) return {};
        return {origin.x, origin.y, bounds.right, bounds.bottom};
    }

    static wxRect clip_to_parents(wxRect bounds, HWND window, HWND owner)
    {
        for (auto parent = ::GetParent(window); parent && !bounds.IsEmpty(); parent = ::GetParent(parent)) {
            bounds.Intersect(client_bounds(parent));
            if (parent == owner) break;
        }
        return bounds;
    }

    void remember_insets()
    {
        WINDOWINFO info {};
        info.cbSize = sizeof(info);
        if (::IsIconic(m_owner.GetHandle()) || !::GetWindowInfo(m_owner.GetHandle(), &info)) return;
        const auto& client = info.rcClient;
        const auto& window = info.rcWindow;
        m_normal_size = {client.right - client.left, client.bottom - client.top};
        m_frame_insets = wxSize(window.right - window.left, window.bottom - window.top) - m_normal_size;
    }

    void remember_focus()
    {
        if (auto* focus = wxWindow::FindFocus(); focus && m_owner.IsDescendant(focus))
            m_focus = focus;
    }

    void iconized()
    {
        m_saw_iconic = true;
        arm_cover();
    }

    bool arm_cover()
    {
        if (m_armed) return false;
        remember_focus();
        m_timer.Stop();
        m_observer.stop();
        m_submitted.clear();
        m_covered_viewports.clear();
        if (m_viewports_only) ::SetWindowRgn(m_cover, nullptr, FALSE);
        m_layout_ready = false;
        m_viewports_only = false;
        m_cover_visible = false;
        m_armed = true;
        m_notice = false;
        m_started = Clock::now();
        if (!prepare_cover() || !place_cover(m_normal_size, m_owner.GetDPI().x)) {
            trace("cover-prepare-failed");
            return false;
        }
        trace("cover-prepared");
        return true;
    }

    void window_position_changing(const WINDOWPOS& position)
    {
        if ((position.flags & SWP_HIDEWINDOW) && !::IsIconic(m_owner.GetHandle())) {
            cancel();
            return;
        }
        const auto hwnd = m_owner.GetHandle();
        const bool iconic = ::IsIconic(hwnd);
        if (!m_armed && !iconic) return;
        RECT proposed {};
        if (!::GetWindowRect(hwnd, &proposed)) return;
        const LONG x = position.flags & SWP_NOMOVE ? proposed.left : position.x;
        const LONG y = position.flags & SWP_NOMOVE ? proposed.top : position.y;
        const LONG w = position.flags & SWP_NOSIZE ? proposed.right - proposed.left : position.cx;
        const LONG h = position.flags & SWP_NOSIZE ? proposed.bottom - proposed.top : position.cy;
        proposed = {x, y, x + w, y + h};
        if (!::MonitorFromRect(&proposed, MONITOR_DEFAULTTONULL)) {
            if (iconic) iconized(); // ShowWindow can bypass SC_MINIMIZE.
            return;
        }
        if (!m_armed || !m_saw_iconic) return;
        const wxSize client = wxSize(w, h) - m_frame_insets;
        if (client.x > 0 && client.y > 0) show_from_restore(client, "cover-before-window-position");
    }

    void show_from_restore(const wxSize& size, const char* stage)
    {
        m_armed = false;
        m_saw_iconic = false;
        m_started = Clock::now();
        m_layout_ready = false;
        m_viewports_only = false;
        m_notice = false;
        if (!prepare_cover() || !place_cover(size, m_owner.GetDPI().x)) {
            trace("cover-failed");
            cancel();
            return;
        }
        m_cover_visible = true;
        trace(stage);
        if (!m_timer.Start(16)) cancel();
    }

    void update_cover_geometry(const wxSize& size, int dpi)
    {
        if (size.x <= 0 || size.y <= 0 || !m_cover_visible) return;
        if (m_cover_size != size || m_dpi != dpi) {
            m_layout_ready = false;
            m_observer.stop();
            m_submitted.clear();
            if (m_viewports_only) {
                m_viewports_only = false;
                ::SetWindowRgn(m_cover, nullptr, FALSE);
            }
        }
        if (!place_cover(size, dpi)) {
            trace("cover-failed");
            cancel();
        }
    }

    bool prepare_cover()
    {
        if (m_cover) return true;
        const auto instance = ::GetModuleHandleW(nullptr);
        static const ATOM window_class = [instance] {
            WNDCLASSW definition {};
            definition.hInstance = instance;
            definition.lpszClassName = L"HonorForge.RestoreCover";
            definition.lpfnWndProc = cover_proc;
            return ::RegisterClassW(&definition);
        }();
        if (!window_class) return false;
        m_cover = ::CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE,
            MAKEINTATOM(window_class), L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0,
            m_owner.GetHandle(), nullptr, instance, nullptr);
        return m_cover != nullptr;
    }

    static LRESULT CALLBACK cover_proc(HWND hwnd, UINT message, WPARAM parameter, LPARAM data)
    {
        if (message == WM_MOUSEACTIVATE) return MA_NOACTIVATEANDEAT;
        if (message == WM_CLOSE) return 0;
        return ::DefWindowProcW(hwnd, message, parameter, data);
    }

    static void fill_background(HDC dc, const RECT& bounds)
    {
        const auto colour = RedesignTheme::background_colour();
        const auto brush = static_cast<HBRUSH>(::GetStockObject(DC_BRUSH));
        const auto former = ::SetDCBrushColor(dc, RGB(colour.Red(), colour.Green(), colour.Blue()));
        ::FillRect(dc, &bounds, brush);
        ::SetDCBrushColor(dc, former);
    }

    bool prepare_pixels(const wxSize& size, int dpi, bool notice)
    {
        if (size.x <= 0 || size.y <= 0) return false;
        if (!m_buffer) m_buffer = ::CreateCompatibleDC(nullptr);
        if (!m_buffer) return false;
        if (!m_bitmap || size != m_pixel_size) {
            BITMAPINFO info {};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = size.x;
            info.bmiHeader.biHeight = -size.y;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;
            void* pixels = nullptr;
            HBITMAP bitmap = ::CreateDIBSection(m_buffer, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
            if (!bitmap) return false;
            const auto previous = ::SelectObject(m_buffer, bitmap);
            if (!previous || previous == HGDI_ERROR) {
                ::DeleteObject(bitmap);
                return false;
            }
            if (m_bitmap) ::DeleteObject(m_bitmap);
            else m_original_bitmap = previous;
            m_bitmap = bitmap;
            m_pixel_size = size;
            m_pixel_dpi = 0;
        }
        if (m_pixel_dpi == dpi && m_pixel_notice == notice) return true;
        RECT rect {0, 0, size.x, size.y};
        fill_background(m_buffer, rect);
        if (notice) {
            auto font = ::CreateFontW(-::MulDiv(14, dpi, 96), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                DEFAULT_PITCH, L"Segoe UI");
            const auto old_font = font ? ::SelectObject(m_buffer, font) : nullptr;
            ::SetTextColor(m_buffer, RGB(212, 212, 216));
            ::SetBkMode(m_buffer, TRANSPARENT);
            ::DrawTextW(m_buffer, m_waiting_text.wc_str(), static_cast<int>(m_waiting_text.length()),
                &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            if (old_font) ::SelectObject(m_buffer, old_font);
            if (font) ::DeleteObject(font);
        }
        m_pixel_dpi = dpi;
        m_pixel_notice = notice;
        return true;
    }

    bool place_cover(const wxSize& size, int dpi)
    {
        const bool notice = m_notice && !m_viewports_only;
        if (size != m_cover_size || dpi != m_dpi || notice != m_composed_notice) {
            if (!prepare_pixels(size, dpi, notice)) return false;
            POINT source {};
            SIZE pixels {size.x, size.y};
            BLENDFUNCTION blend {AC_SRC_OVER, 0, 255, 0};
            if (!::UpdateLayeredWindow(m_cover, nullptr, nullptr, &pixels, m_buffer, &source, 0, &blend, ULW_ALPHA))
                return false;
            m_cover_size = size;
            m_dpi = dpi;
            m_composed_notice = notice;
        }
        if (::IsWindowVisible(m_cover) && ::GetWindow(m_owner.GetHandle(), GW_CHILD) == m_cover) return true;
        return ::SetWindowPos(m_cover, HWND_TOP, 0, 0, 0, 0,
            SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW) != FALSE;
    }

    static void collect_viewports(wxWindow& parent, std::vector<wxWindow*>& viewports)
    {
        for (auto* child : parent.GetChildren()) {
            if (child->IsTopLevel() || !child->IsShown() || child->IsBeingDeleted()) continue;
            if (wxDynamicCast(child, wxGLCanvas) && child->GetClientSize().x > 0 && child->GetClientSize().y > 0)
                viewports.push_back(child);
            collect_viewports(*child, viewports);
        }
    }

    static void refresh_viewports(wxWindow& parent)
    {
        std::vector<wxWindow*> viewports;
        collect_viewports(parent, viewports);
        for (auto* viewport : viewports) viewport->Refresh(false);
    }

    void viewport_submitted(wxWindow& viewport)
    {
        if (!m_layout_ready || !m_owner.IsDescendant(&viewport) || !viewport.IsShownOnScreen()) return;
        const ViewportFrame frame {&viewport, viewport.GetClientSize(), viewport.GetDPI()};
        if (frame.size.x <= 0 || frame.size.y <= 0) return;
        for (auto& previous : m_submitted) {
            if (previous.window.get() != &viewport) continue;
            previous = frame;
            return;
        }
        m_submitted.push_back(frame);
        trace("viewport-frame");
    }

    std::vector<wxRect> waiting_viewports(const std::vector<wxWindow*>& viewports) const
    {
        std::vector<wxRect> waiting;
        const auto owner = m_owner.GetHandle();
        const auto origin = client_bounds(owner).GetPosition();
        for (auto* viewport : viewports) {
            const auto bounds = client_bounds(viewport->GetHandle());
            const auto dpi = viewport->GetDPI();
            if (std::none_of(m_submitted.begin(), m_submitted.end(), [&](const auto& frame) {
                return frame.window.get() == viewport && frame.size == bounds.GetSize() && frame.dpi == dpi;
            })) {
                auto clipped = clip_to_parents(bounds, viewport->GetHandle(), owner);
                if (!clipped.IsEmpty()) {
                    clipped.Offset(-origin.x, -origin.y);
                    waiting.push_back(clipped);
                }
            }
        }
        return waiting;
    }

    bool controls_painted(const std::vector<wxWindow*>& viewports) const
    {
        const auto hwnd = m_owner.GetHandle();
        if (::GetUpdateRect(hwnd, nullptr, FALSE)) return false;
        struct PendingPaint {
            HWND owner;
            HWND cover;
            const std::vector<wxWindow*>& viewports;
            bool ready {true};
        } paint {hwnd, m_cover, viewports};
        ::EnumChildWindows(hwnd, [](HWND child, LPARAM data) -> BOOL {
            auto& paint = *reinterpret_cast<PendingPaint*>(data);
            RECT pending {};
            if (child == paint.cover || !::IsWindowVisible(child) || !::GetUpdateRect(child, &pending, FALSE))
                return TRUE;
            const bool viewport = std::any_of(paint.viewports.begin(), paint.viewports.end(),
                [child](wxWindow* window) { return window->GetHandle() == child; });
            if (viewport) return TRUE;
            ::MapWindowPoints(child, nullptr, reinterpret_cast<POINT*>(&pending), 2);
            if (clip_to_parents(wxRect(pending.left, pending.top, pending.right - pending.left,
                    pending.bottom - pending.top), child, paint.owner).IsEmpty())
                return TRUE;
            paint.ready = false;
            return FALSE;
        }, reinterpret_cast<LPARAM>(&paint));
        return paint.ready;
    }

    bool limit_to_viewports(const std::vector<wxRect>& waiting)
    {
        if (m_viewports_only && waiting == m_covered_viewports) return true;
        const HRGN area = ::CreateRectRgn(0, 0, 0, 0);
        if (!area) return false;
        for (const auto& bounds : waiting) {
            const auto rectangle = ::CreateRectRgn(bounds.x, bounds.y, bounds.x + bounds.width, bounds.y + bounds.height);
            if (!rectangle) {
                ::DeleteObject(area);
                return false;
            }
            const auto combined = ::CombineRgn(area, area, rectangle, RGN_OR);
            ::DeleteObject(rectangle);
            if (combined == ERROR) {
                ::DeleteObject(area);
                return false;
            }
        }
        if (!::SetWindowRgn(m_cover, area, TRUE)) {
            ::DeleteObject(area);
            return false;
        }
        m_covered_viewports = waiting;
        if (!m_viewports_only) {
            m_viewports_only = true;
            if (!place_cover(m_cover_size, m_dpi)) return false;
            restore_focus();
            trace("viewports-only");
        }
        return true;
    }

    void tick()
    {
        if (!m_cover_visible || ::IsIconic(m_owner.GetHandle()) || !::IsWindowVisible(m_owner.GetHandle())) return;
        const auto elapsed = std::chrono::duration_cast<Milliseconds>(Clock::now() - m_started);
        if (!m_viewports_only && !m_notice && elapsed >= Milliseconds(300)) {
            m_notice = true;
            if (!place_cover(m_cover_size, m_dpi)) {
                trace("cover-failed");
                cancel();
                return;
            }
        }
        std::vector<wxRect> waiting;
        bool controls_ready = false;
        if (m_layout_ready && !window_dpi_layout_pending(&m_owner)) {
            std::vector<wxWindow*> viewports;
            collect_viewports(m_owner, viewports);
            waiting = waiting_viewports(viewports);
            controls_ready = m_viewports_only || controls_painted(viewports);
        }
        const auto reveal = restore_reveal(controls_ready, waiting.empty(), elapsed);
        if (reveal == RestoreReveal::Complete || reveal == RestoreReveal::TimedOut) {
            trace(reveal == RestoreReveal::Complete ? "revealed" : "cover-timeout");
            const bool restore_full_focus = !m_viewports_only;
            ::GdiFlush();
            cancel();
            remember_insets();
            if (restore_full_focus) restore_focus();
        } else if (reveal == RestoreReveal::ViewportsOnly && !limit_to_viewports(waiting)) {
            trace("viewport-mask-failed");
            m_viewports_only = false;
            m_covered_viewports.clear();
            ::SetWindowRgn(m_cover, nullptr, FALSE);
        }
    }

    void restore_focus()
    {
        auto* focus = m_focus.get();
        if (!focus || !focus->IsEnabled() || !focus->IsShownOnScreen() ||
            ::GetActiveWindow() != m_owner.GetHandle()) return;
        auto* current = wxWindow::FindFocus();
        if (!current || current == &m_owner || !m_owner.IsDescendant(current))
            focus->SetFocus();
    }

    void cancel()
    {
        m_timer.Stop();
        m_observer.stop();
        if (m_cover) {
            ::ShowWindow(m_cover, SW_HIDE);
            if (m_viewports_only) ::SetWindowRgn(m_cover, nullptr, FALSE);
        }
        m_armed = false;
        m_saw_iconic = false;
        m_cover_visible = false;
        m_layout_ready = false;
        m_viewports_only = false;
        m_covered_viewports.clear();
        m_submitted.clear();
    }

    void trace(const char* phase) const
    {
        if (!redesign_restore_trace_enabled()) return;
        const auto elapsed = std::chrono::duration_cast<Milliseconds>(Clock::now() - m_started);
        BOOST_LOG_TRIVIAL(info) << "[UiRedesignRestore] phase=" << phase << " elapsed_ms=" << elapsed.count();
    }

    static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM parameter, LPARAM data,
        UINT_PTR id, DWORD_PTR context)
    {
        auto* restore = reinterpret_cast<RedesignWindowRestore*>(context);
        switch (message) {
        case WM_NCDESTROY:
            ::RemoveWindowSubclass(hwnd, window_proc, id);
            delete restore;
            break;
        case WM_SYSCOMMAND:
            if ((parameter & 0xfff0) == SC_MINIMIZE && !::IsIconic(hwnd) && ::IsWindowVisible(hwnd)) {
                restore->remember_insets();
                if (restore->arm_cover()) {
                    // Commit the dark child before Windows takes the frame
                    // that starts the native taskbar animation.
                    ::GdiFlush();
                    if (restore->m_flush_composition) restore->m_flush_composition();
                }
                const auto result = ::DefSubclassProc(hwnd, message, parameter, data);
                if (!::IsIconic(hwnd)) {
                    DWORD_PTR current = 0;
                    if (::GetWindowSubclass(hwnd, window_proc, id, &current))
                        reinterpret_cast<RedesignWindowRestore*>(current)->cancel();
                }
                return result;
            }
            break;
        case WM_SIZE:
            if (parameter == SIZE_MINIMIZED) {
                restore->iconized();
            } else if (restore->m_cover_visible) {
                restore->update_cover_geometry(client_bounds(hwnd).GetSize(), restore->m_owner.GetDPI().x);
            }
            break;
        case WM_WINDOWPOSCHANGING:
            if (data) restore->window_position_changing(*reinterpret_cast<const WINDOWPOS*>(data));
            break;
        case WM_WINDOWPOSCHANGED:
            if (!::IsIconic(hwnd) && restore->m_cover_visible)
                restore->update_cover_geometry(client_bounds(hwnd).GetSize(), restore->m_owner.GetDPI().x);
            break;
        case WM_DPICHANGED:
            restore->m_layout_ready = false;
            restore->m_observer.stop();
            restore->m_submitted.clear();
            break;
        case WM_PRINT:
        case WM_PRINTCLIENT:
        case WM_ERASEBKGND:
            if (parameter && (restore->m_armed || (restore->m_cover_visible && !restore->m_viewports_only))) {
                RECT bounds {};
                ::GetClientRect(hwnd, &bounds);
                if (message == WM_PRINT) {
                    RECT frame {};
                    if (::GetWindowRect(hwnd, &frame))
                        bounds = {0, 0,
                            std::max(frame.right - frame.left, static_cast<LONG>(restore->m_normal_size.x + restore->m_frame_insets.x)),
                            std::max(frame.bottom - frame.top, static_cast<LONG>(restore->m_normal_size.y + restore->m_frame_insets.y))};
                }
                fill_background(reinterpret_cast<HDC>(parameter), bounds);
                return message == WM_ERASEBKGND ? 1 : 0;
            }
            break;
        }
        return ::DefSubclassProc(hwnd, message, parameter, data);
    }

    wxWindow& m_owner;
    wxString m_waiting_text;
    FlushComposition m_flush_composition;
    wxTimer m_timer;
    RedesignRestoreFrameObserver m_observer;
    wxWeakRef<wxWindow> m_focus;
    HWND m_cover {nullptr};
    HDC m_buffer {nullptr};
    HBITMAP m_bitmap {nullptr};
    HGDIOBJ m_original_bitmap {nullptr};
    wxSize m_frame_insets;
    wxSize m_normal_size;
    wxSize m_pixel_size;
    wxSize m_cover_size;
    int m_dpi {0};
    int m_pixel_dpi {0};
    bool m_pixel_notice {false};
    bool m_composed_notice {false};
    bool m_armed {false};
    bool m_saw_iconic {false};
    bool m_cover_visible {false};
    bool m_layout_ready {false};
    bool m_notice {false};
    bool m_viewports_only {false};
    Clock::time_point m_started;
    std::vector<ViewportFrame> m_submitted;
    std::vector<wxRect> m_covered_viewports;
};

} // namespace Slic3r::GUI

#endif
