#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace rendercore {

struct CpuPhaseWindowResult {
    double averageMilliseconds = 0.0;
    double peakMilliseconds = 0.0;
    std::uint32_t sampleCount = 0;
};

class CpuPhaseWindow {
public:
    bool addMilliseconds(double milliseconds) noexcept {
        if (!std::isfinite(milliseconds) || milliseconds <= 0.0
            || m_sampleCount == std::numeric_limits<std::uint32_t>::max()) {
            return false;
        }
        auto const total = m_totalMilliseconds + milliseconds;
        if (!std::isfinite(total)) return false;
        m_totalMilliseconds = total;
        m_peakMilliseconds = m_sampleCount == 0
            ? milliseconds : std::max(m_peakMilliseconds, milliseconds);
        ++m_sampleCount;
        return true;
    }

    CpuPhaseWindowResult consume() noexcept {
        CpuPhaseWindowResult result{};
        result.sampleCount = m_sampleCount;
        result.peakMilliseconds = m_peakMilliseconds;
        if (m_sampleCount > 0) {
            result.averageMilliseconds =
                m_totalMilliseconds / static_cast<double>(m_sampleCount);
        }
        discard();
        return result;
    }

    void discard() noexcept {
        m_totalMilliseconds = 0.0;
        m_peakMilliseconds = 0.0;
        m_sampleCount = 0;
    }

private:
    double m_totalMilliseconds = 0.0;
    double m_peakMilliseconds = 0.0;
    std::uint32_t m_sampleCount = 0;
};

} // namespace rendercore
