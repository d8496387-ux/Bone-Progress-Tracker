#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rendercore {

struct SceneResolutionInput {
    bool enabled = false;
    bool adaptive = true;
    int requestedPercent = 80;
    int minimumPercent = 20;
    double frameBudgetHz = 60.0;
    double frameMilliseconds = 0.0;
};

// Changes render-target scale slowly enough to avoid allocation churn and
// quality oscillation. It observes completed scene intervals, not gameplay dt,
// and never touches the simulation scheduler or object state.
class SceneResolutionController {
public:
    int update(SceneResolutionInput const& input) noexcept {
        if (!input.enabled) {
            reset();
            return 100;
        }

        int const requested = std::clamp(input.requestedPercent, 20, 100);
        int const minimum = std::clamp(input.minimumPercent, 20, requested);
        if (!m_initialized) {
            m_initialized = true;
            m_percent = requested;
            m_averageFrameMs = 0.0;
            m_pressureFrames = 0;
            m_calmFrames = 0;
            m_cooldown = 0;
            return m_percent;
        }

        if (requested < m_percent) m_percent = requested;

        if (!input.adaptive) {
            m_percent = requested;
            m_averageFrameMs = 0.0;
            m_pressureFrames = 0;
            m_calmFrames = 0;
            m_cooldown = 0;
            return m_percent;
        }

        if (!std::isfinite(input.frameBudgetHz)
            || input.frameBudgetHz < 20.0 || input.frameBudgetHz > 1000.0
            || !std::isfinite(input.frameMilliseconds)
            || input.frameMilliseconds < 1.0 || input.frameMilliseconds > 250.0) {
            return m_percent;
        }

        m_averageFrameMs = m_averageFrameMs > 0.0
            ? (m_averageFrameMs * 0.82) + (input.frameMilliseconds * 0.18)
            : input.frameMilliseconds;

        if (m_cooldown > 0) {
            --m_cooldown;
            m_pressureFrames = 0;
            m_calmFrames = 0;
            return m_percent;
        }

        double const budgetMs = 1000.0 / input.frameBudgetHz;
        if (m_averageFrameMs > budgetMs * 1.06) {
            m_pressureFrames = std::min<std::uint8_t>(3, m_pressureFrames + 1);
            m_calmFrames = 0;
        }
        else if (m_averageFrameMs < budgetMs * 0.90) {
            m_calmFrames = std::min<std::uint16_t>(120, m_calmFrames + 1);
            m_pressureFrames = 0;
        }
        else {
            m_pressureFrames = 0;
            m_calmFrames = 0;
        }

        if (m_pressureFrames >= 3 && m_percent > minimum) {
            m_percent = std::max(minimum, m_percent - 10);
            m_pressureFrames = 0;
            m_calmFrames = 0;
            m_cooldown = 12;
        }
        else if (m_calmFrames >= 120 && m_percent < requested) {
            m_percent = std::min(requested, m_percent + 5);
            m_pressureFrames = 0;
            m_calmFrames = 0;
            m_cooldown = 12;
        }
        return m_percent;
    }

    void reset() noexcept {
        m_initialized = false;
        m_percent = 100;
        m_averageFrameMs = 0.0;
        m_pressureFrames = 0;
        m_calmFrames = 0;
        m_cooldown = 0;
    }

    int percent() const noexcept { return m_percent; }

private:
    int m_percent = 100;
    double m_averageFrameMs = 0.0;
    std::uint16_t m_calmFrames = 0;
    std::uint8_t m_pressureFrames = 0;
    std::uint8_t m_cooldown = 0;
    bool m_initialized = false;
};

} // namespace rendercore
