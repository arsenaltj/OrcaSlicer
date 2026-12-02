#pragma once

#include <chrono>
#include <cstddef>

namespace Slic3r::HonorAccount {

// Once the body is sent, allow the same idle interval for the server's reply.
class UploadIdleTimeout {
public:
    using Clock = std::chrono::steady_clock;
    static constexpr auto interval = std::chrono::seconds(60);

    explicit UploadIdleTimeout(Clock::time_point now = Clock::now()) : m_last_progress(now) {}

    bool expired(std::size_t sent, std::size_t received, Clock::time_point now)
    {
        if (sent > m_sent || received > m_received) {
            m_sent = sent;
            m_received = received;
            m_last_progress = now;
        }
        return now - m_last_progress >= interval;
    }

private:
    Clock::time_point m_last_progress;
    std::size_t m_sent {0}, m_received {0};
};

} // namespace Slic3r::HonorAccount
