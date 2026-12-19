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

enum class DrawDivideProfile : std::uint8_t {
    Adaptive = 0,
    NativeRefresh,
    Fixed60,
    Fixed45,
    Fixed30,
};

// Adaptive mode starts at min(display refresh, 60 FPS). If rendered FPS stays
// below 85% of the current target for two 0.5s samples, it steps down to 45
// and then 30 FPS. It never oscillates upward mid-level; reset at next level.
class DrawDivideTargetGovernor {
public:
    double update(double measuredFps, double refreshHz, DrawDivideProfile profile) noexcept {
        if (!std::isfinite(refreshHz) || refreshHz < 30.0 || refreshHz > 360.0) {
            reset();
            return 0.0;
        }

        if (!m_configurationReady || profile != m_profile
            || std::abs(refreshHz - m_refreshHz) >= 0.1) {
            m_level = 0;
            m_lowFpsSamples = 0;
            m_profile = profile;
            m_refreshHz = refreshHz;
            m_configurationReady = true;
        }

        switch (profile) {
            case DrawDivideProfile::NativeRefresh:
                return refreshHz;
            case DrawDivideProfile::Fixed60:
                return std::min(refreshHz, 60.0);
            case DrawDivideProfile::Fixed45:
                return std::min(refreshHz, 45.0);
            case DrawDivideProfile::Fixed30:
                return std::min(refreshHz, 30.0);
            case DrawDivideProfile::Adaptive:
                break;
        }

        constexpr std::array<double, 3> kTargets{60.0, 45.0, 30.0};
        auto const baseTarget = std::min(refreshHz, kTargets[0]);
        auto const currentTarget = std::min(baseTarget, kTargets[static_cast<std::size_t>(m_level)]);

        if (std::isfinite(measuredFps) && measuredFps > 0.0
            && m_level < 2 && currentTarget > 30.0) {
            if (measuredFps < currentTarget * 0.85) {
                if (m_lowFpsSamples < 255) ++m_lowFpsSamples;
                if (m_lowFpsSamples >= 2) {
                    ++m_level;
                    m_lowFpsSamples = 0;
                }
            }
            else {
                m_lowFpsSamples = 0;
            }
        }
        else {
            m_lowFpsSamples = 0;
        }

        return std::min(baseTarget, kTargets[static_cast<std::size_t>(m_level)]);
    }

    void reset() noexcept {
        m_level = 0;
        m_lowFpsSamples = 0;
        m_refreshHz = 0.0;
        m_configurationReady = false;
    }

    std::uint8_t reductionLevel() const noexcept { return m_level; }

private:
    DrawDivideProfile m_profile = DrawDivideProfile::Adaptive;
    std::uint8_t m_level = 0;
    std::uint8_t m_lowFpsSamples = 0;
    double m_refreshHz = 0.0;
    bool m_configurationReady = false;
};

// Frame pacer for Draw Divide. Call once per director loop with the monotonic
// wall-time interval between hook entries. Do not feed getActualDeltaTime here:
// the Director clock is not advanced by a skipped native drawScene call.
// Invalid rates and long stalls fail open; refresh/target changes re-anchor.
class DrawDividePacer {
public:
    bool shouldRender(double deltaSeconds, double refreshHz, double requestedTargetHz = 0.0) {
        if (!std::isfinite(refreshHz) || refreshHz < 30.0 || refreshHz > 360.0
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
