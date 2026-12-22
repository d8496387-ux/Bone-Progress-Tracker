#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rendercore {

inline constexpr std::size_t kBatchQuadFilterMaxRuns = 4;
inline constexpr std::uint32_t kBatchQuadFilterMinTotal = 256;
inline constexpr std::uint32_t kBatchQuadFilterMinHidden = 32;
inline constexpr std::uint32_t kBatchQuadFilterMinHiddenPercent = 25;

struct BatchQuadRun {
    std::uint32_t start = 0;
    std::uint32_t count = 0;
};

struct BatchQuadRunScan {
    std::uint32_t visible = 0;
    std::uint32_t hidden = 0;
    std::size_t runCount = 0;
    bool tooFragmented = false;
};

// Build contiguous ranges of non-collapsed quads in original atlas order.
// The caller supplies a cheap, allocation-free predicate over atlas slots.
template <class IsCollapsed>
BatchQuadRunScan buildCollapsedQuadRuns(
    std::uint32_t total,
    IsCollapsed&& isCollapsed,
    std::array<BatchQuadRun, kBatchQuadFilterMaxRuns>& runs
) {
    BatchQuadRunScan result{};
    bool inRun = false;

    for (std::uint32_t index = 0; index < total; ++index) {
        if (isCollapsed(index)) {
            ++result.hidden;
            inRun = false;
            continue;
        }

        ++result.visible;
        if (!inRun) {
            if (result.runCount == runs.size()) {
                result.tooFragmented = true;
                return result;
            }
            runs[result.runCount++] = BatchQuadRun{index, 1};
            inRun = true;
        }
        else {
            ++runs[result.runCount - 1].count;
        }
    }

    return result;
}

// Require a material amount of work to be removed. A highly fragmented atlas
// falls back to one native draw rather than trading shader work for many draws.
constexpr bool shouldFilterCollapsedQuadRuns(
    std::uint32_t total,
    BatchQuadRunScan const& scan
) noexcept {
    return !scan.tooFragmented
        && total >= kBatchQuadFilterMinTotal
        && scan.hidden >= kBatchQuadFilterMinHidden
        && static_cast<std::uint64_t>(scan.hidden) * 100u
            >= static_cast<std::uint64_t>(total) * kBatchQuadFilterMinHiddenPercent
        && scan.visible + scan.hidden == total;
}

} // namespace rendercore
