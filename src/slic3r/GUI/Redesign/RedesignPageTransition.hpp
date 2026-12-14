#pragma once

#include <cstdint>
#include <optional>

namespace Slic3r::GUI {

struct RedesignPageRoute
{
    int page {-1};
    int view {-1};

    bool operator==(const RedesignPageRoute& other) const
    {
        return page == other.page && view == other.view;
    }
};

// A small generation-checked coordinator for retained redesign pages. The UI
// owns preparation and visibility; this class makes late callbacks harmless.
class RedesignPageTransition
{
public:
    using Token = std::uint64_t;
    enum class Phase { Idle, Preparing, Ready, Revealing };

    std::optional<Token> begin(RedesignPageRoute source, RedesignPageRoute target, bool fade = false)
    {
        if (active()) return std::nullopt;
        m_phase = Phase::Preparing;
        m_source = source;
        m_target = target;
        m_fade = fade;
        return ++m_generation;
    }

    bool current(Token token) const { return active() && token == m_generation; }
    bool active() const { return m_phase != Phase::Idle; }
    bool ready() const { return m_phase == Phase::Ready || m_phase == Phase::Revealing; }
    Phase phase() const { return m_phase; }
    RedesignPageRoute source() const { return m_source; }
    RedesignPageRoute target() const { return m_target; }
    bool fade_requested() const { return m_fade; }
    void cancel_fade() { m_fade = false; }

    bool mark_ready(Token token)
    {
        if (!current(token)) return false;
        if (m_phase == Phase::Preparing) m_phase = Phase::Ready;
        return true;
    }

    bool begin_reveal(Token token)
    {
        if (!current(token) || m_phase != Phase::Ready) return false;
        m_phase = Phase::Revealing;
        return true;
    }

    bool commit(Token token)
    {
        if (!current(token) || !ready()) return false;
        m_phase = Phase::Idle;
        return true;
    }

    bool rollback(Token token)
    {
        if (!current(token)) return false;
        m_phase = Phase::Idle;
        return true;
    }

private:
    Token m_generation {0};
    Phase m_phase {Phase::Idle};
    RedesignPageRoute m_source;
    RedesignPageRoute m_target;
    bool m_fade {false};
};

} // namespace Slic3r::GUI
