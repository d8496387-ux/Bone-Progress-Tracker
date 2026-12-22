#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <vector>

namespace rendercore {

 // A quad is removable only when its four finite vertices contain at most
 // two distinct XYZ positions. Every possible triangle then has a repeated
 // vertex and zero area. This deliberately misses other uncertain degeneracy.
struct BatchQuadPosition {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

constexpr bool sameBatchQuadPosition(
    BatchQuadPosition const& left,
    BatchQuadPosition const& right
) noexcept {
    return left.x == right.x && left.y == right.y && left.z == right.z;
}

inline bool isDegenerateBatchQuad(
    BatchQuadPosition const& topLeft,
    BatchQuadPosition const& bottomLeft,
    BatchQuadPosition const& topRight,
    BatchQuadPosition const& bottomRight
) noexcept {
    auto const isFinite = [](BatchQuadPosition const& point) {
        return std::isfinite(point.x) && std::isfinite(point.y)
            && std::isfinite(point.z);
    };
    if (!isFinite(topLeft) || !isFinite(bottomLeft)
        || !isFinite(topRight) || !isFinite(bottomRight)) {
        return false;
    }

    // Fast common case: ordinary quads usually expose a third distinct
    // position at topRight, so reject after only two comparisons. Degenerate
    // quads need at most one alternate position; no temporary arrays/loops.
    BatchQuadPosition const* second = nullptr;
    if (!sameBatchQuadPosition(bottomLeft, topLeft)) {
        second = &bottomLeft;
    }
    else if (!sameBatchQuadPosition(topRight, topLeft)) {
        second = &topRight;
    }
    else if (!sameBatchQuadPosition(bottomRight, topLeft)) {
        second = &bottomRight;
    }

    if (!second) return true;

    // Every vertex must equal the anchor or the one alternate position.
    // This is exactly the same conservative <=2-unique-XYZ condition.
    return (sameBatchQuadPosition(bottomLeft, topLeft)
            || sameBatchQuadPosition(bottomLeft, *second))
        && (sameBatchQuadPosition(topRight, topLeft)
            || sameBatchQuadPosition(topRight, *second))
        && (sameBatchQuadPosition(bottomRight, topLeft)
            || sameBatchQuadPosition(bottomRight, *second));
}

inline constexpr std::size_t kBatchQuadFilterMaxRuns = 4;
inline constexpr std::uint32_t kBatchQuadFilterMinTotal = 256;
inline constexpr std::uint32_t kBatchQuadFilterMinHidden = 32;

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

// Build contiguous ranges of non-degenerate quads in original atlas order.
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
    if (scan.tooFragmented
        || total < kBatchQuadFilterMinTotal
        || scan.hidden < kBatchQuadFilterMinHidden
        || scan.visible + scan.hidden != total) {
        return false;
    }

    // More disjoint ranges mean more GL submissions. Demand a larger removed
    // fraction to amortize each extra native atlas draw.
    auto const requiredPercent = scan.runCount == 0
        ? 100u
        : 10u + static_cast<std::uint32_t>(scan.runCount) * 15u;
    return static_cast<std::uint64_t>(scan.hidden) * 100u
        >= static_cast<std::uint64_t>(total) * requiredPercent;
}


inline constexpr std::uint32_t kCompactAtlasMaxQuads = 16383;
inline constexpr std::uint32_t kCompactAtlasMinTotal = 256;
inline constexpr std::uint32_t kCompactAtlasMinHidden = 32;

struct BatchQuadIndexScan {
    std::uint32_t visible = 0;
    std::uint32_t hidden = 0;
};

// Build one compact element-index stream in original atlas order. readIndex
// returns the atlas' native index at (quad, element), so the compact path keeps
// the exact source triangles instead of rebuilding or reordering their vertices.
template <class IsCollapsed, class ReadIndex>
BatchQuadIndexScan buildCollapsedQuadIndices(
    std::uint32_t total,
    IsCollapsed&& isCollapsed,
    ReadIndex&& readIndex,
    std::vector<std::uint16_t>& indices
) {
    BatchQuadIndexScan result{};
    indices.clear();
    if (total > kCompactAtlasMaxQuads) return result;
    indices.reserve(static_cast<std::size_t>(total) * 6u);

    for (std::uint32_t quad = 0; quad < total; ++quad) {
        if (isCollapsed(quad)) {
            ++result.hidden;
            continue;
        }
        ++result.visible;
        for (std::uint32_t element = 0; element < 6; ++element) {
            indices.push_back(static_cast<std::uint16_t>(readIndex(quad, element)));
        }
    }
    return result;
}

// The compact route still submits exactly one draw regardless of fragmentation,
// so a fixed 25% removal threshold is used to amortize the CPU scan and client-index
// stream. It is opt-in and separately gated from the original four-run experiment.
constexpr bool shouldUseCompactAtlasIndices(
    std::uint32_t total,
    BatchQuadIndexScan const& scan,
    std::size_t indexCount
) noexcept {
    if (total < kCompactAtlasMinTotal || total > kCompactAtlasMaxQuads
        || scan.hidden < kCompactAtlasMinHidden
        || scan.visible + scan.hidden != total
        || indexCount != static_cast<std::size_t>(scan.visible) * 6u) {
        return false;
    }
    return static_cast<std::uint64_t>(scan.hidden) * 100u
        >= static_cast<std::uint64_t>(total) * 25u;
}

} // namespace rendercore
