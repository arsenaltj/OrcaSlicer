#pragma once

#include "RedesignPageTransition.hpp"
#include "RedesignPresentationDeadline.hpp"
#include <wx/gdicmn.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace Slic3r::GUI {

inline std::optional<wxRect> preview_cover_bounds(const wxRect& canvas, const wxRect& owner)
{
    if (canvas.IsEmpty() || owner.IsEmpty()) return {};
    auto bounds = canvas.Intersect(owner);
    return bounds.IsEmpty() ? std::nullopt : std::optional<wxRect>(bounds);
}

// Plater can announce completion before dropping its running flag, and can
// publish the same completed result through more than one listener.
class SliceCompletionPresentation
{
public:
    bool consume(bool completed, bool running, bool valid, unsigned int result_id)
    {
        if (!completed || running || !valid || (m_last_result && *m_last_result == result_id))
            return false;
        m_last_result = result_id;
        return true;
    }

private:
    std::optional<unsigned int> m_last_result;
};

struct SlicePreviewIdentity
{
    std::size_t plate_id;
    unsigned int result_id;

    bool operator==(const SlicePreviewIdentity& other) const
    {
        return plate_id == other.plate_id && result_id == other.result_id;
    }
};

struct SliceExportMenuState
{
    bool visible;
    bool project_available;
    bool gcode_available;

    bool enabled() const { return project_available || gcode_available; }
};

inline SliceExportMenuState slice_export_menu_state(bool committed_project, bool can_save_project,
                                                     bool gcode_ready, bool export_active)
{
    const bool available = committed_project && !export_active;
    return {committed_project, available && can_save_project, available && gcode_ready};
}

struct SliceExportMenuContext
{
    std::size_t project_id;
    std::uint64_t route_epoch;
    std::optional<SlicePreviewIdentity> preview;

    bool same_project(const SliceExportMenuContext& current) const
    {
        return project_id == current.project_id && route_epoch == current.route_epoch;
    }

    bool same_preview(const SliceExportMenuContext& current) const
    {
        return same_project(current) && preview && preview == current.preview;
    }
};

enum class SlicePreviewTimeoutAction { Ignore, AdjustSlicing, RetryPreview };

inline SlicePreviewTimeoutAction slice_preview_timeout_action(const SlicePreviewIdentity& expected,
    const std::optional<SlicePreviewIdentity>& current, bool has_diagnostic)
{
    if (!current || !(*current == expected)) return SlicePreviewTimeoutAction::Ignore;
    return has_diagnostic ? SlicePreviewTimeoutAction::AdjustSlicing : SlicePreviewTimeoutAction::RetryPreview;
}

class RedesignPreviewFrameGate
{
public:
    using Token = RedesignPageTransition::Token;
    using Clock = std::chrono::steady_clock;
    enum class Status { Stale, Waiting, Ready, TimedOut };

    void begin(Token token, SlicePreviewIdentity result, Clock::time_point now)
    {
        m_token = token;
        m_result = result;
        m_deadline.begin(now); m_paused = false;
        m_frame.reset();
    }

    SlicePreviewIdentity result() const { return m_result; }
    void invalidate_frame() { m_frame.reset(); }
    void finish() { m_token.reset(); m_frame.reset(); }
    void set_paused(bool paused, Clock::time_point now) {
        m_deadline.observe(now, paused);
        if (paused || m_paused != paused) m_frame.reset();
        m_paused = paused;
    }

    Status observe(Token token, unsigned int loaded_result, bool content_ready, bool viewport_ready,
                   int width, int height, std::size_t presented_frames, Clock::time_point now)
    {
        if (!m_token || token != *m_token) return Status::Stale;
        if (m_deadline.observe(now, m_paused)) return Status::TimedOut;
        if (m_paused) return Status::Waiting;
        if (loaded_result != m_result.result_id || !content_ready || !viewport_ready || width <= 0 || height <= 0) {
            m_frame.reset();
            return Status::Waiting;
        }
        // First observe the final loaded/fitted layout, then demand a later
        // SwapBuffers. Old frames and frames at a previous size cannot reveal it.
        if (!m_frame || m_frame->width != width || m_frame->height != height) {
            m_frame = Frame {width, height, presented_frames};
            return Status::Waiting;
        }
        return presented_frames > m_frame->count ? Status::Ready : Status::Waiting;
    }

private:
    struct Frame { int width; int height; std::size_t count; };
    std::optional<Token> m_token;
    SlicePreviewIdentity m_result {0, 0};
    RedesignPresentationDeadline m_deadline;
    bool m_paused {false};
    std::optional<Frame> m_frame;
};

} // namespace Slic3r::GUI
