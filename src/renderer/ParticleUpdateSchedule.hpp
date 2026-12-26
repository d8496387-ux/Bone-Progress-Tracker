#pragma once

#include <cstdint>

namespace rendercore {

// Spread particle-system updates across distinct interval phases. The first
// due update is offset by the system ordinal; later updates keep that cadence.
// The caller accumulates dt and passes the full elapsed time to native simulation,
// smoothing bursts without dropping simulation time.
class ParticleUpdateSchedule {
public:
    constexpr bool shouldUpdate(std::uint8_t interval, std::uint32_t systemOrdinal) noexcept {
        if (interval <= 1) { reset(); return true; }
        if (interval > 4) interval = 4;
        if (!m_initialized || m_interval != interval) {
            m_initialized = true;
            m_interval = interval;
            m_elapsedFrames = 0;
            m_firstUpdateDelay = static_cast<std::uint8_t>(interval - (systemOrdinal % interval));
        }
        ++m_elapsedFrames;
        if (m_firstUpdateDelay != 0) {
            if (m_elapsedFrames < m_firstUpdateDelay) return false;
            m_firstUpdateDelay = 0;
            m_elapsedFrames = 0;
            return true;
        }
        if (m_elapsedFrames < m_interval) return false;
        m_elapsedFrames = 0;
        return true;
    }

    constexpr void reset() noexcept {
        m_interval = 1;
        m_elapsedFrames = 0;
        m_firstUpdateDelay = 0;
        m_initialized = false;
    }

private:
    std::uint8_t m_interval = 1;
    std::uint8_t m_elapsedFrames = 0;
    std::uint8_t m_firstUpdateDelay = 0;
    bool m_initialized = false;
};

} // namespace rendercore
