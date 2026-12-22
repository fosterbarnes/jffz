#pragma once

#include <array>
#include <chrono>
#include <deque>
#include <optional>

// Decides whether the engine starts again after it stopped on its own, and how long to wait first.
// Each stop within the window waits longer than the last; one stop too many means it keeps crashing.
class EngineRestartPolicy
{
public:
    using Clock = std::chrono::steady_clock;

    static constexpr std::array<std::chrono::seconds, 5> Delays{
        std::chrono::seconds(1),
        std::chrono::seconds(2),
        std::chrono::seconds(4),
        std::chrono::seconds(8),
        std::chrono::seconds(16),
    };
    static constexpr std::chrono::minutes Window{ 5 };

    // Returns the delay before the next start, or nothing when it is time to give up.
    std::optional<std::chrono::seconds> OnStopped(Clock::time_point now)
    {
        while (!m_stops.empty() && now - m_stops.front() > Window)
        {
            m_stops.pop_front();
        }

        if (m_stops.size() >= Delays.size())
        {
            return std::nullopt;
        }

        m_stops.push_back(now);
        return Delays[m_stops.size() - 1];
    }

private:
    std::deque<Clock::time_point> m_stops;
};
