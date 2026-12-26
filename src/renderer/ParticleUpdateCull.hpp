#pragma once
#include <array>
#include <cstdint>
namespace rendercore {
struct ParticleCullContextKey {
    std::array<double, 12> values{};
    std::uint32_t particleCount = 0;
    std::uint8_t positionMode = 0;
    bool valid = false;
    constexpr bool operator==(ParticleCullContextKey const&) const noexcept = default;
};
class ParticleUpdateCullCache {
public:
    constexpr bool needsRefresh(std::uint32_t frame, std::uint32_t interval) const noexcept {
        return !m_valid || static_cast<std::uint32_t>(frame - m_checkedFrame) >= interval;
    }
    constexpr bool needsRefresh(std::uint32_t frame, std::uint32_t interval,
        ParticleCullContextKey const& context) const noexcept {
        return !m_valid || !context.valid || !(context == m_context)
            || needsRefresh(frame, interval);
    }
    constexpr bool shouldSkip(std::uint32_t frame, std::uint32_t interval) const noexcept {
        return m_valid && m_offscreen && !needsRefresh(frame, interval);
    }
    constexpr bool shouldSkip(std::uint32_t frame, std::uint32_t interval,
        ParticleCullContextKey const& context) const noexcept {
        return m_valid && m_offscreen && context.valid && context == m_context
            && !needsRefresh(frame, interval);
    }
    constexpr void store(std::uint32_t frame, bool offscreen) noexcept {
        m_checkedFrame=frame; m_offscreen=offscreen; m_valid=true; m_context={};
    }
    constexpr void store(std::uint32_t frame, bool offscreen,
        ParticleCullContextKey const& context) noexcept {
        m_checkedFrame=frame; m_offscreen=offscreen; m_context=context;
        m_valid=context.valid;
    }
    constexpr void reset() noexcept {
        m_checkedFrame=0; m_offscreen=false; m_valid=false; m_context={};
    }
    constexpr bool valid() const noexcept { return m_valid; }
    constexpr bool offscreen() const noexcept { return m_offscreen; }
    constexpr std::uint32_t checkedFrame() const noexcept { return m_checkedFrame; }
private:
    std::uint32_t m_checkedFrame=0;
    bool m_offscreen=false;
    bool m_valid=false;
    ParticleCullContextKey m_context{};
};
} // namespace rendercore
