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
inline constexpr std::size_t kHeavyLevelObjectThreshold = 100000;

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
    bool adaptive
) noexcept {
    auto const base = std::min(configuredLimit, kMaxGlowOptimizationCount);
    if (!adaptive || loadedObjectCount < kHeavyLevelObjectThreshold) {
        return base;
    }
    return std::min(kMaxGlowOptimizationCount, base * 2);
}

// Emergency fail-closed suspension after reported camera drift and gray
// pause-screen artifacts. Keep the API for tests/future redesign, but always
// use Geometry Dash's complete native draw path in this release.
inline bool drawDivideMaySkip(
    bool enabled,
    bool inGameplay,
    bool pauseMenuVisible,
    bool sceneTransitionPending,
    bool interactionCooldown,
    bool forceFullDraw
) noexcept {
    (void)enabled;
    (void)inGameplay;
    (void)pauseMenuVisible;
    (void)sceneTransitionPending;
    (void)interactionCooldown;
    (void)forceFullDraw;
    return false;
}


// Keeps the highest-scoring Capacity entries in descending order.
// Equal scores preserve input order; invalid/non-positive scores are ignored.
template <typename Value, std::size_t Capacity>
class TopScoreSelector {
public:
    struct Entry {
        Value value{};
        double score = 0.0;
    };

    bool insert(Value value, double score) {
        if (!std::isfinite(score) || score <= 0.0 || Capacity == 0) {
            return false;
        }

        std::size_t position = 0;
        while (position < m_size && m_entries[position].score >= score) {
            ++position;
        }
        if (position >= Capacity) {
            return false;
        }

        auto const nextSize = std::min(Capacity, m_size + 1);
        for (auto i = nextSize - 1; i > position; --i) {
            m_entries[i] = std::move(m_entries[i - 1]);
        }
        m_entries[position] = Entry{std::move(value), score};
        m_size = nextSize;
        return true;
    }

    std::size_t size() const { return m_size; }
    Entry const& at(std::size_t index) const { return m_entries[index]; }

private:
    std::array<Entry, Capacity> m_entries{};
    std::size_t m_size = 0;
};

// Frame pacer for Draw Divide. Call once per director loop with the monotonic
// wall-time interval between hook entries. Do not feed getActualDeltaTime here:
// the Director clock is not advanced by a skipped native drawScene call.
// Invalid rates and long stalls fail open; refresh/target changes re-anchor.
class DrawDividePacer {
public:
    bool shouldRender(double deltaSeconds, double refreshHz, double requestedTargetHz = 0.0) {
        if (!std::isfinite(refreshHz) || refreshHz < 30.0 || refreshHz > 1000.0
            || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0
            || !std::isfinite(requestedTargetHz) || requestedTargetHz < 0.0
            || requestedTargetHz > 360.0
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
