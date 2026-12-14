#pragma once

#include <chrono>
#include <cstdint>

class wxWindow;

namespace Slic3r::GUI {

enum class RestoreReveal { Wait, ViewportsOnly, Complete, TimedOut };

inline RestoreReveal restore_reveal(bool controls_ready, bool viewports_ready, std::chrono::milliseconds elapsed)
{
    if (controls_ready && viewports_ready) return RestoreReveal::Complete;
    if (elapsed >= std::chrono::seconds(3)) return RestoreReveal::TimedOut;
    return controls_ready && elapsed >= std::chrono::seconds(1) ? RestoreReveal::ViewportsOnly : RestoreReveal::Wait;
}

// A render records the generation before drawing and reports it after a
// successful swap. The ordinary rendering path only reads a thread-local.
class RedesignRestoreFrameObserver {
public:
    using Generation = std::uint64_t;
    using Callback = void (*)(void*, wxWindow&);

    RedesignRestoreFrameObserver(void* context, Callback callback) : m_context(context), m_callback(callback) {}
    RedesignRestoreFrameObserver(const RedesignRestoreFrameObserver&) = delete;
    RedesignRestoreFrameObserver& operator=(const RedesignRestoreFrameObserver&) = delete;
    ~RedesignRestoreFrameObserver() { stop(); }

    void begin()
    {
        m_generation = ++s_generation;
        s_active = this;
    }

    void stop()
    {
        if (s_active == this) s_active = nullptr;
    }

    static Generation begin_frame()
    {
        return s_active ? s_active->m_generation : 0;
    }

    static void submitted(Generation generation, wxWindow& viewport)
    {
        if (s_active && generation == s_active->m_generation)
            s_active->m_callback(s_active->m_context, viewport);
    }

private:
    void* m_context;
    Callback m_callback;
    Generation m_generation {0};
    static inline thread_local Generation s_generation {0};
    static inline thread_local RedesignRestoreFrameObserver* s_active {nullptr};
};

} // namespace Slic3r::GUI
