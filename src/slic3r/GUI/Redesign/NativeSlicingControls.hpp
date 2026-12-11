#pragma once

#include <algorithm>

namespace Slic3r::GUI {

// Measured at the requested icon size, before any reduction to fit the viewport.
struct NativeSlicingToolbarFit {
    bool separate_rows;
    float icon_scale;
};

inline NativeSlicingToolbarFit fit_native_slicing_toolbars(float available, float main, float gizmos,
                                                           float main_spacing, float gizmo_spacing)
{
    if (main + gizmos <= available || main <= 0 || gizmos <= 0)
        return {false, 1.0f};
    const auto fit = [available](float width, float spacing) {
        if (width <= available) return 1.0f;
        return std::clamp((available - spacing) / std::max(1.0f, width - spacing), 0.1f, 1.0f);
    };
    return {true, std::min(fit(main, main_spacing), fit(gizmos, gizmo_spacing))};
}

struct WorkbenchSlicingControls {
    bool compact;
    bool native;
    bool gizmos;
    bool focus_plate;
};

inline WorkbenchSlicingControls workbench_slicing_controls(bool slicing, bool printing, bool native_mode, bool preparing)
{
    const bool compact = slicing || printing;
    const bool native = slicing && native_mode;
    return {compact, native, compact && !printing, slicing && !native && preparing};
}

struct NativeSlicingToolbarRow {
    float x;
    float y;
    float width;
    float height;

    bool contains(float mouse_x, float mouse_y) const
    {
        return x <= mouse_x && mouse_x <= x + width && y <= mouse_y && mouse_y <= y + height;
    }
};

inline NativeSlicingToolbarRow native_slicing_toolbar_row(float canvas_width, float width, float height, float y)
{
    return {std::max(0.0f, (canvas_width - width) * 0.5f), y, width, height};
}

inline bool mouse_in_wrapped_native_slicing_toolbar(const NativeSlicingToolbarRow& main,
    const NativeSlicingToolbarRow& gizmos, float mouse_x, float mouse_y)
{
    return (mouse_y < gizmos.y ? main : gizmos).contains(mouse_x, mouse_y);
}

} // namespace Slic3r::GUI
