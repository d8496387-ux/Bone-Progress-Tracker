#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace rendercore {

inline constexpr int kAstralDivinityLevelId = 58811846;
inline constexpr std::size_t kMaxGlowOptimizationCount = 64;
inline constexpr std::size_t kHeavyLevelObjectThreshold = 50000;

enum class DevicePerformanceTier : std::uint8_t { Low, Medium, High };

struct MaximumPowerPreset {
    double shaderLayerScale = 0.42;
    std::uint32_t particleCap = 24;
    std::uint8_t particleUpdateInterval = 3;
};

constexpr MaximumPowerPreset maximumPowerPreset(DevicePerformanceTier tier) noexcept {
    switch (tier) {
        case DevicePerformanceTier::Low: return {0.30, 16, 4};
        case DevicePerformanceTier::High: return {0.58, 48, 3};
        case DevicePerformanceTier::Medium:
        default: return {0.42, 24, 3};
    }
}

constexpr bool shouldEnableShaderRenderTargetCap(
    bool manualEnabled, bool maximumPower, bool automaticDeviceProfile,
    bool faulted
) noexcept {
    return !faulted
        && (manualEnabled || (maximumPower && automaticDeviceProfile));
}

inline bool isAstralDivinityLevel(int levelId) noexcept {
    return levelId == kAstralDivinityLevelId;
}

inline bool shouldEnableAstralDivinityUltraLdm(
    int levelId, bool enabled
) noexcept {
    return enabled && isAstralDivinityLevel(levelId);
}

// Dense levels receive twice the configured glow budget, capped at 64.
// Only glow sprites are changed by the caller, never gameplay objects.
inline std::size_t effectiveGlowBudget(
    std::size_t configuredLimit,
    std::size_t loadedObjectCount,
    bool adaptive,
    bool maximumPower = false
) noexcept {
    auto const base = std::min(configuredLimit, kMaxGlowOptimizationCount);
    auto const densityMultiplier =
        adaptive && loadedObjectCount >= kHeavyLevelObjectThreshold ? 2u : 1u;
    auto const powerMultiplier = maximumPower ? 2u : 1u;
    return std::min(
        kMaxGlowOptimizationCount,
        base * densityMultiplier * powerMultiplier
    );
}

// Keeps the highest-scoring Capacity entries in a fixed min-heap.
// Selection is O(N log K), bounded by Capacity, with no per-entry allocation.
// Call sortDescending() once after insertion and before reading entries.
template <typename Value, std::size_t Capacity>
class TopScoreSelector {
public:
    struct Entry {
        Value value{};
        double score = 0.0;
        std::uint64_t inputOrder = 0;
    };

    bool insert(Value value, double score) {
        if (!std::isfinite(score) || score <= 0.0) return false;
        if constexpr (Capacity == 0) {
            return false;
        }
        else {
            Entry incoming{std::move(value), score, m_nextInputOrder++};
            if (m_size < Capacity) {
                m_entries[m_size] = std::move(incoming);
                siftUp(m_size);
                ++m_size;
                return true;
            }

            // The root is the lowest-priority (worst) retained entry.
            // Strict comparison preserves earlier input items when scores tie.
            if (!isBetter(incoming, m_entries[0])) return false;
            m_entries[0] = std::move(incoming);
            siftDown(0);
            return true;
        }
    }

    void sortDescending() {
        std::sort(
            m_entries.begin(),
            m_entries.begin() + static_cast<std::ptrdiff_t>(m_size),
            [](Entry const& left, Entry const& right) {
                return isBetter(left, right);
            }
        );
    }

    std::size_t size() const { return m_size; }
    Entry const& at(std::size_t index) const { return m_entries[index]; }

private:
    static bool isBetter(Entry const& left, Entry const& right) {
        if (left.score != right.score) return left.score > right.score;
        return left.inputOrder < right.inputOrder;
    }

    static bool isWorse(Entry const& left, Entry const& right) {
        return isBetter(right, left);
    }

    void siftUp(std::size_t index) {
        while (index > 0) {
            auto const parent = (index - 1) / 2;
            if (!isWorse(m_entries[index], m_entries[parent])) break;
            std::swap(m_entries[index], m_entries[parent]);
            index = parent;
        }
    }

    void siftDown(std::size_t index) {
        for (;;) {
            auto worst = index;
            auto const left = index * 2 + 1;
            auto const right = left + 1;
            if (left < m_size && isWorse(m_entries[left], m_entries[worst])) {
                worst = left;
            }
            if (right < m_size && isWorse(m_entries[right], m_entries[worst])) {
                worst = right;
            }
            if (worst == index) break;
            std::swap(m_entries[index], m_entries[worst]);
            index = worst;
        }
    }

    std::array<Entry, Capacity> m_entries{};
    std::size_t m_size = 0;
    std::uint64_t m_nextInputOrder = 0;
};

// Frame pacer for Draw Divide's scene replay path. The native Director and scheduler
// still run on every loop; only the scene traversal is replaced by a cached frame.
// Invalid rates and long stalls fail open; refresh/target changes re-anchor.
class DrawDividePacer {
public:
    bool shouldRender(double deltaSeconds, double refreshHz, double requestedTargetHz = 0.0) {
        if (!std::isfinite(refreshHz) || refreshHz < 30.0 || refreshHz > 1000.0
            || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0
            || !std::isfinite(requestedTargetHz) || requestedTargetHz < 0.0
            || requestedTargetHz > 1000.0
            || (requestedTargetHz > 0.0 && requestedTargetHz < 20.0)) {
            reset();
            return true;
        }

        auto const targetHz = requestedTargetHz == 0.0
            ? refreshHz : std::min(refreshHz, requestedTargetHz);
        if (m_targetHz <= 0.0 || std::abs(targetHz - m_targetHz) >= 0.1) {
            // Every target/display change starts with a full native draw.
            m_targetHz = targetHz;
            m_accumulatedSeconds = 0.0;
            return true;
        }

        auto const targetInterval = 1.0 / m_targetHz;
        if (deltaSeconds > targetInterval * 4.0) {
            // After a hitch, draw immediately instead of bursting through a
            // backlog of stale frames.
            m_accumulatedSeconds = 0.0;
            return true;
        }

        m_accumulatedSeconds += deltaSeconds;
        if (m_accumulatedSeconds >= targetInterval) {
            m_accumulatedSeconds = std::fmod(
                m_accumulatedSeconds, targetInterval
            );
            return true;
        }
        return false;
    }

    void reset() {
        m_accumulatedSeconds = 0.0;
        m_targetHz = 0.0;
    }

private:
    double m_accumulatedSeconds = 0.0;
    double m_targetHz = 0.0;
};

} // namespace rendercore
