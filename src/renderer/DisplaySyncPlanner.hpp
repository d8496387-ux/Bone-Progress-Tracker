#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rendercore {
inline constexpr double kMinDisplayRefreshHz = 30.0;
inline constexpr double kMaxDisplayRefreshHz = 1000.0;
inline constexpr double kMinPlannedTargetHz = 20.0;

enum class DrawDivideProfile : std::uint8_t {
    Adaptive = 0,
    NativeRefresh,
    Fixed60,
    Fixed45,
    Fixed30,
    Fixed90,
    Fixed120,
    Fixed144,
    Fixed240,
    Fixed360,
    Fixed480,
    Custom,
};

struct DisplaySyncPlan {
    double displayRefreshHz = 0.0;
    double requestedTargetHz = 0.0;
    double targetHz = 0.0;
    std::uint16_t refreshDivisor = 0;
    bool valid = false;
    bool clampedToDisplay = false;
    bool refreshAligned = false;
};

// Pure planning only: no Director, scheduler, renderer, platform display API, or gameplay access.
class DisplaySyncPlanner {
public:
    DisplaySyncPlan update(double measuredFps, double refreshHz, DrawDivideProfile profile, double customTargetHz = 60.0) noexcept {
        if (!std::isfinite(refreshHz) || refreshHz < kMinDisplayRefreshHz || refreshHz > kMaxDisplayRefreshHz
            || (profile == DrawDivideProfile::Custom && (!std::isfinite(customTargetHz)
                || customTargetHz < kMinPlannedTargetHz || customTargetHz > kMaxDisplayRefreshHz))) {
            reset(); return {};
        }
        auto const requestedTarget = requestedTargetFor(refreshHz, profile, customTargetHz);
        auto const trackedCustomTarget = profile == DrawDivideProfile::Custom ? customTargetHz : 0.0;
        if (!m_configurationReady || profile != m_profile || std::abs(refreshHz - m_refreshHz) >= 0.1
            || std::abs(trackedCustomTarget - m_customTargetHz) >= 0.1) {
            m_profile = profile; m_refreshHz = refreshHz; m_customTargetHz = trackedCustomTarget;
            m_baseDivisor = std::max(1u, static_cast<unsigned int>(std::ceil(refreshHz / 60.0)));
            m_refreshDivisor = m_baseDivisor; m_lowFpsSamples = 0; m_configurationReady = true;
        }
        double targetHz = std::min(refreshHz, requestedTarget);
        if (profile == DrawDivideProfile::Adaptive) {
            targetHz = refreshHz / static_cast<double>(m_refreshDivisor);
            if (std::isfinite(measuredFps) && measuredFps > 0.0 && targetHz > kMinPlannedTargetHz) {
                if (measuredFps < targetHz * 0.85) {
                    if (m_lowFpsSamples < 255) ++m_lowFpsSamples;
                    if (m_lowFpsSamples >= 2) {
                        auto const nextDivisor = m_refreshDivisor + 1u;
                        auto const nextTarget = refreshHz / static_cast<double>(nextDivisor);
                        if (nextTarget >= kMinPlannedTargetHz) { m_refreshDivisor = nextDivisor; targetHz = nextTarget; }
                        m_lowFpsSamples = 0;
                    }
                } else { m_lowFpsSamples = 0; }
            } else { m_lowFpsSamples = 0; }
        } else { m_lowFpsSamples = 0; }
        auto const ratio = refreshHz / targetHz;
        auto const nearestDivisor = std::round(ratio);
        bool const aligned = nearestDivisor >= 1.0 && std::abs(ratio - nearestDivisor)
            <= std::max(0.005, std::abs(ratio) * 0.0001);
        DisplaySyncPlan plan{};
        plan.displayRefreshHz = refreshHz; plan.requestedTargetHz = requestedTarget; plan.targetHz = targetHz;
        plan.refreshDivisor = aligned ? static_cast<std::uint16_t>(nearestDivisor) : 0;
        plan.valid = std::isfinite(targetHz) && targetHz >= kMinPlannedTargetHz && targetHz <= refreshHz;
        plan.clampedToDisplay = requestedTarget > refreshHz + 0.01; plan.refreshAligned = aligned;
        if (!plan.valid) { reset(); return {}; }
        return plan;
    }

    void reset() noexcept {
        m_profile = DrawDivideProfile::Adaptive; m_refreshHz = 0.0; m_customTargetHz = 0.0;
        m_baseDivisor = 1; m_refreshDivisor = 1; m_lowFpsSamples = 0; m_configurationReady = false;
    }
    std::uint8_t reductionLevel() const noexcept {
        auto const difference = m_refreshDivisor >= m_baseDivisor ? m_refreshDivisor - m_baseDivisor : 0u;
        return static_cast<std::uint8_t>(std::min(difference, 255u));
    }

private:
    static double requestedTargetFor(double refreshHz, DrawDivideProfile profile, double customTargetHz) noexcept {
        switch (profile) {
            case DrawDivideProfile::NativeRefresh: return refreshHz;
            case DrawDivideProfile::Fixed60: return 60.0;
            case DrawDivideProfile::Fixed45: return 45.0;
            case DrawDivideProfile::Fixed30: return 30.0;
            case DrawDivideProfile::Fixed90: return 90.0;
            case DrawDivideProfile::Fixed120: return 120.0;
            case DrawDivideProfile::Fixed144: return 144.0;
            case DrawDivideProfile::Fixed240: return 240.0;
            case DrawDivideProfile::Fixed360: return 360.0;
            case DrawDivideProfile::Fixed480: return 480.0;
            case DrawDivideProfile::Custom: return customTargetHz;
            case DrawDivideProfile::Adaptive: return 60.0;
        }
        return 60.0;
    }
    DrawDivideProfile m_profile = DrawDivideProfile::Adaptive;
    double m_refreshHz = 0.0; double m_customTargetHz = 0.0;
    unsigned int m_baseDivisor = 1; unsigned int m_refreshDivisor = 1;
    std::uint8_t m_lowFpsSamples = 0; bool m_configurationReady = false;
};

} // namespace rendercore
