#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include <wx/weakref.h>

namespace Slic3r::GUI {

struct WorkbenchSlicingProjectMembers
{
    std::size_t project_id {0};
    // Stable native object, instance and assigned plate IDs. Zero denotes unknown membership.
    std::set<std::array<std::size_t, 3>> instances;

    bool operator==(const WorkbenchSlicingProjectMembers& other) const
    {
        return project_id == other.project_id && instances == other.instances;
    }
};

inline bool can_reuse_workbench_handoff(const WorkbenchSlicingProjectMembers& accepted,
                                        const WorkbenchSlicingProjectMembers& current)
{
    return accepted.project_id != 0 && accepted.project_id == current.project_id &&
        !accepted.instances.empty() &&
        std::none_of(accepted.instances.begin(), accepted.instances.end(), [](const auto& instance) {
            return instance[0] == 0 || instance[1] == 0 || instance[2] == 0;
        }) && std::includes(current.instances.begin(), current.instances.end(),
                            accepted.instances.begin(), accepted.instances.end());
}

// Construct, inspect and destroy on the UI thread. Background handoffs share
// this owner instead of copying wxWeakRef or callbacks that contain one:
// copying those references mutates wxTrackable's unsynchronized tracker list.
template<class Window>
class WorkbenchImportUiGuard
{
public:
    WorkbenchImportUiGuard(Window* window, std::function<bool()> current)
        : m_window(window), m_current(std::move(current)) {}

    WorkbenchImportUiGuard(const WorkbenchImportUiGuard&) = delete;
    WorkbenchImportUiGuard& operator=(const WorkbenchImportUiGuard&) = delete;

    Window* window() const { return m_window.get(); }
    bool current() const { return m_window && m_current && m_current(); }

private:
    wxWeakRef<Window> m_window;
    std::function<bool()> m_current;
};

} // namespace Slic3r::GUI
