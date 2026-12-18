#pragma once

#include <cmath>
#include <cstddef>

namespace rendercore {

struct FpsExtremeIndices {
    bool found = false;
    std::size_t minimumIndex = 0;
    std::size_t maximumIndex = 0;
    std::size_t eligibleCount = 0;
};

// SampleAccessor returns a sample with a numeric .fps field.
// Ties keep the earliest sample; non-finite values are ignored.
template <typename SampleAccessor, typename IsEligible>
FpsExtremeIndices findFpsExtremeIndices(
    std::size_t sampleCount, SampleAccessor sampleAt, IsEligible isEligible
) {
    FpsExtremeIndices result{};
    double minimum = 0.0;
    double maximum = 0.0;

    for (std::size_t i = 0; i < sampleCount; ++i) {
        auto const& sample = sampleAt(i);
        if (!isEligible(sample)) {
            continue;
        }
        auto const fps = static_cast<double>(sample.fps);
        if (!std::isfinite(fps)) {
            continue;
        }

        ++result.eligibleCount;

        if (!result.found) {
            result.found = true;
            result.minimumIndex = i;
            result.maximumIndex = i;
            minimum = fps;
            maximum = fps;
            continue;
        }

        if (fps < minimum) {
            minimum = fps;
            result.minimumIndex = i;
        }
        if (fps > maximum) {
            maximum = fps;
            result.maximumIndex = i;
        }
    }

    return result;
}

} // namespace rendercore
