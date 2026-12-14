#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <wx/colour.h>
#include <wx/gdicmn.h>
#include <wx/timer.h>
#include <wx/weakref.h>

class wxTopLevelWindow;
class wxWindow;

namespace Slic3r::GUI {

using WorkbenchPopupClock = std::chrono::steady_clock;

struct WorkbenchPopupOrigin {
    wxPoint position;
    wxRect owner_bounds;
    double dpi;
    WorkbenchPopupClock::time_point clicked;
};

void bind_workbench_popup_activation(wxWindow& button, std::function<void(const WorkbenchPopupOrigin&)> open);
void trace_workbench_popup(const char* popup, const char* stage, WorkbenchPopupClock::time_point started);

// Owns a temporary, non-activating surface. The caller owns the destination
// and presents it when the animation or its immediate fallback completes.
class WorkbenchPopupMotion final : private wxEvtHandler {
public:
    WorkbenchPopupMotion();
    ~WorkbenchPopupMotion() override;

    bool start(wxTopLevelWindow& owner, const WorkbenchPopupOrigin& origin, const wxRect& destination,
        const wxColour& colour, int radius_dip, std::chrono::milliseconds duration, const char* popup,
        std::function<void(bool)> complete);
    bool active() const { return bool(m_complete); }
    void cancel();

private:
    void tick();
    void finish(bool show_destination, const char* stage);

    struct Native;
    std::unique_ptr<Native> m_native;
    wxTimer m_timer;
    wxWeakRef<wxTopLevelWindow> m_owner;
    wxRect m_owner_bounds, m_initial, m_destination;
    double m_dpi {0};
    std::chrono::milliseconds m_duration {0};
    WorkbenchPopupClock::time_point m_started;
    const char* m_popup {nullptr};
    std::function<void(bool)> m_complete;
};

} // namespace Slic3r::GUI
