#pragma once

#include <cstdint>

namespace rendercore {

// Per-particle-system cache shared by update and draw.
// Unknown or expired verdicts always fall back to native processing.
class ParticleUpdateCullCache {
public:
    constexpr bool needsRefresh(std::uint32_t currentFrame, std::uint32_t refreshInterval) const noexcept {
        return !m_valid || static_cast<std::uint32_t>(currentFrame - m_checkedFrame) >= refreshInterval;
    }
    constexpr bool shouldSkip(std::uint32_t currentFrame, std::uint32_t refreshInterval) const noexcept {
        return m_valid && m_offscreen && !needsRefresh(currentFrame, refreshInterval);
    }
    constexpr void store(std::uint32_t frame, bool completelyOffscreen) noexcept {
        m_checkedFrame = frame;
        m_offscreen = completelyOffscreen;
        m_valid = true;
    }
    constexpr void reset() noexcept {
        m_checkedFrame = 0;
        m_offscreen = false;
        m_valid = false;
    }
    constexpr bool valid() const noexcept { return m_valid; }
    constexpr bool offscreen() const noexcept { return m_offscreen; }
    constexpr std::uint32_t checkedFrame() const noexcept { return m_checkedFrame; }
private:
    std::uint32_t m_checkedFrame = 0;
    bool m_offscreen = false;
    bool m_valid = false;
};

} // namespace rendercore
