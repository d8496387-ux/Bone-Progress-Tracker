#pragma once

#include <cmath>

namespace rendercore {

// The caller measures total PlayLayer::updateVisibility time and the time
// spent in selected internal calls. The remainder keeps the uninstrumented
// object/color/fade path visible without pretending those calls were timed.
inline double visibilityRemainderMilliseconds(
    double totalMilliseconds,
    double preVisibilityMilliseconds,
    double areaEffectsMilliseconds,
    double enterEffectsMilliseconds,
    double particleUpdateMilliseconds
) noexcept {
    if (!std::isfinite(totalMilliseconds) || totalMilliseconds <= 0.0) {
        return 0.0;
    }

    double measuredMilliseconds = 0.0;
    double const phases[] = {
        preVisibilityMilliseconds,
        areaEffectsMilliseconds,
        enterEffectsMilliseconds,
        particleUpdateMilliseconds
    };
    for (double phase : phases) {
        if (std::isfinite(phase) && phase > 0.0) {
            measuredMilliseconds += phase;
            if (!std::isfinite(measuredMilliseconds)) return 0.0;
        }
    }

    return measuredMilliseconds < totalMilliseconds
        ? totalMilliseconds - measuredMilliseconds
        : 0.0;
}

} // namespace rendercore
