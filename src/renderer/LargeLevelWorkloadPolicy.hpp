#pragma once

#include <cstdint>

namespace rendercore {

inline constexpr std::uint32_t kLargeLevelObjectThreshold = 50000;
inline constexpr std::uint32_t kVeryLargeLevelObjectThreshold = 100000;
inline constexpr std::uint32_t kExtremeLevelObjectThreshold = 150000;

// Reduce only decorative particle simulation frequency on very dense levels.
// A disabled policy and all levels below 50k retain the configured native cadence.
constexpr std::uint8_t largeLevelParticleInterval(
    std::uint32_t objectCount,
    bool enabled
) noexcept {
    if (!enabled) return 1;
    if (objectCount >= kExtremeLevelObjectThreshold) return 4;
    if (objectCount >= kVeryLargeLevelObjectThreshold) return 3;
    if (objectCount >= kLargeLevelObjectThreshold) return 2;
    return 1;
}

} // namespace rendercore
