#pragma once
#include <cmath>
#include <cstdint>
#include <limits>
namespace rendercore {
struct GpuTimeWindowResult {
    double averageMilliseconds = 0.0;
    std::uint32_t sampleCount = 0;
};
class GpuTimeWindow {
public:
    static constexpr std::uint64_t kMaximumFrameNanoseconds = 60'000'000'000ull;
    bool addNanoseconds(std::uint64_t nanoseconds) noexcept {
        if (nanoseconds == 0 || nanoseconds > kMaximumFrameNanoseconds
            || m_sampleCount == std::numeric_limits<std::uint32_t>::max()) return false;
        auto const milliseconds = static_cast<double>(nanoseconds) / 1'000'000.0;
        auto const total = m_totalMilliseconds + milliseconds;
        if (!std::isfinite(milliseconds) || !std::isfinite(total)) return false;
        m_totalMilliseconds = total;
        ++m_sampleCount;
        return true;
    }
    GpuTimeWindowResult consume() noexcept {
        GpuTimeWindowResult result;
        result.sampleCount = m_sampleCount;
        if (m_sampleCount > 0)
            result.averageMilliseconds = m_totalMilliseconds / static_cast<double>(m_sampleCount);
        discard();
        return result;
    }
    void discard() noexcept { m_totalMilliseconds = 0.0; m_sampleCount = 0; }
    std::uint32_t sampleCount() const noexcept { return m_sampleCount; }
private:
    double m_totalMilliseconds = 0.0;
    std::uint32_t m_sampleCount = 0;
};
} // namespace rendercore
