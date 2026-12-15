#pragma once

#include <array>

namespace Slic3r::GUI {

enum class RedesignWorkspacePage { Assets, Image, Model, Slice, Print, Account, Count };
enum class RedesignModelView { Workbench, Slicing, Preview };
enum class RedesignNavigationIntent { Programmatic, Sidebar };
enum class SlicePreviewNavigation { UseNormalRouting, KeepWaiting, CancelWait };

inline SlicePreviewNavigation slice_preview_navigation(RedesignNavigationIntent intent,
    RedesignWorkspacePage target, bool preview_wait_active)
{
    if (intent != RedesignNavigationIntent::Sidebar || !preview_wait_active)
        return SlicePreviewNavigation::UseNormalRouting;
    return target == RedesignWorkspacePage::Slice ? SlicePreviewNavigation::KeepWaiting
                                                : SlicePreviewNavigation::CancelWait;
}

inline bool creation_history_sidebar_active(RedesignWorkspacePage page, bool smart_creation, bool advanced)
{
    return page == RedesignWorkspacePage::Image && smart_creation && !advanced;
}

struct RedesignWorkbenchRoute
{
    RedesignWorkspacePage page;
    RedesignModelView view;
};

struct RedesignNavigationItem
{
    RedesignWorkspacePage page;
    const char* label;
    const char* icon;
};

// Visual navigation is independent of the retained pages and legacy tab IDs.
inline constexpr std::array<RedesignNavigationItem, 5> redesign_navigation_items {{
    {RedesignWorkspacePage::Assets, "模型库", "figma-ux/honor_navigation_library.svg"},
    {RedesignWorkspacePage::Image, "AI创作", "figma-ux/honor_navigation_creation.png"},
    {RedesignWorkspacePage::Model, "工作台", "figma-ux/honor_navigation_workbench.svg"},
    {RedesignWorkspacePage::Slice, "切片", "figma-ux/honor_navigation_slice.svg"},
    {RedesignWorkspacePage::Print, "打印", "figma-ux/honor_navigation_print.svg"}
}};

inline bool workbench_print_preparation_allowed(bool gcode_ready, bool busy, bool transition_active)
{
    return gcode_ready && !busy && !transition_active;
}

// Monitor and media routes remain accessible without a printable project.
inline RedesignModelView workbench_return_view(bool gcode_ready)
{
    return gcode_ready ? RedesignModelView::Preview : RedesignModelView::Slicing;
}

inline RedesignModelView retained_slice_view(RedesignModelView view, bool gcode_ready)
{
    return view == RedesignModelView::Preview && gcode_ready ? view : RedesignModelView::Slicing;
}

} // namespace Slic3r::GUI
