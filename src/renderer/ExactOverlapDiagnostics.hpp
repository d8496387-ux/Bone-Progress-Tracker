#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace rendercore {
struct ExactOverlapPoint { float x = 0.f; float y = 0.f; float z = 0.f; };
struct ExactOverlapQuadSample {
    std::uintptr_t batchIdentity = 0;
    std::uintptr_t atlasIdentity = 0;
    std::uint32_t drawOrder = 0;
    std::array<ExactOverlapPoint, 4> perimeter{};
    bool vertexAlphaOpaque = false;
    bool textureAlphaKnownOpaque = false;
    bool shaderBlendKnownOpaque = false;
    bool clipStateKnownEquivalent = false;
    bool stableForFrame = false;
};
struct ExactOverlapReport {
    std::uint64_t availableQuads = 0;
    std::uint32_t scannedQuads = 0;
    std::uint32_t validQuads = 0;
    std::uint32_t rejectedUnknownIdentity = 0;
    std::uint32_t rejectedGeometry = 0;
    std::uint32_t duplicateGroups = 0;
    std::uint32_t geometryHiddenQuads = 0;
    std::uint32_t safeHiddenQuads = 0;
    std::uint32_t ambiguousOrderGroups = 0;
    std::uint32_t blockedVertexAlpha = 0;
    std::uint32_t blockedTextureAlpha = 0;
    std::uint32_t blockedShaderBlend = 0;
    std::uint32_t blockedClipState = 0;
    std::uint32_t blockedDynamicState = 0;
    std::uint32_t skippedDirtyAtlases = 0;
    bool scanTruncated = false;
    std::uint64_t unscannedQuads = 0;
};
namespace detail {
struct ExactOverlapGeometryKey {
    std::uintptr_t batchIdentity = 0;
    std::uintptr_t atlasIdentity = 0;
    std::array<std::uint32_t, 12> coordinates{};
    bool operator<(ExactOverlapGeometryKey const& other) const noexcept {
        if (batchIdentity != other.batchIdentity) return batchIdentity < other.batchIdentity;
        if (atlasIdentity != other.atlasIdentity) return atlasIdentity < other.atlasIdentity;
        return coordinates < other.coordinates;
    }
    bool operator==(ExactOverlapGeometryKey const&) const = default;
};
struct ExactOverlapEntry { ExactOverlapGeometryKey key{}; ExactOverlapQuadSample const* sample = nullptr; };
inline std::uint32_t exactFloatBits(float value) noexcept {
    if (value == 0.f) value = 0.f;
    return std::bit_cast<std::uint32_t>(value);
}
inline bool validConvexPerimeter(std::array<ExactOverlapPoint, 4> const& points) noexcept {
    for (auto const& point : points)
        if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z)) return false;
    auto const z = points[0].z;
    for (auto const& point : points) if (point.z != z) return false;
    int orientation = 0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        auto const& a = points[i]; auto const& b = points[(i + 1) % 4]; auto const& c = points[(i + 2) % 4];
        auto const abx = static_cast<double>(b.x) - a.x;
        auto const aby = static_cast<double>(b.y) - a.y;
        auto const bcx = static_cast<double>(c.x) - b.x;
        auto const bcy = static_cast<double>(c.y) - b.y;
        auto const cross = abx * bcy - aby * bcx;
        if (!std::isfinite(cross) || cross == 0.0) return false;
        auto const sign = cross > 0.0 ? 1 : -1;
        if (orientation != 0 && sign != orientation) return false;
        orientation = sign;
    }
    return orientation != 0;
}
inline bool buildExactOverlapKey(ExactOverlapQuadSample const& sample, ExactOverlapGeometryKey& out) noexcept {
    if (!sample.batchIdentity || !sample.atlasIdentity || !validConvexPerimeter(sample.perimeter)) return false;
    out.batchIdentity = sample.batchIdentity; out.atlasIdentity = sample.atlasIdentity;
    std::array<std::uint32_t, 12> best{}; bool hasBest = false;
    for (int reverse = 0; reverse < 2; ++reverse) for (std::size_t start = 0; start < 4; ++start) {
        std::array<std::uint32_t, 12> candidate{};
        for (std::size_t i = 0; i < 4; ++i) {
            auto const index = reverse ? (start + 4 - i) % 4 : (start + i) % 4;
            auto const& point = sample.perimeter[index];
            candidate[i * 3] = exactFloatBits(point.x);
            candidate[i * 3 + 1] = exactFloatBits(point.y);
            candidate[i * 3 + 2] = exactFloatBits(point.z);
        }
        if (!hasBest || candidate < best) { best = candidate; hasBest = true; }
    }
    out.coordinates = best; return hasBest;
}
inline void incrementSaturated(std::uint32_t& value) noexcept {
    if (value < std::numeric_limits<std::uint32_t>::max()) ++value;
}
} // namespace detail

inline ExactOverlapReport analyzeExactOverlapQuads(
    std::vector<ExactOverlapQuadSample> const& quads,
    std::uint64_t availableQuads = 0,
    std::uint32_t skippedDirtyAtlases = 0,
    bool scanTruncated = false
) {
    ExactOverlapReport report{};
    report.availableQuads = availableQuads ? availableQuads : quads.size();
    report.skippedDirtyAtlases = skippedDirtyAtlases;
    report.scanTruncated = scanTruncated;
    report.scannedQuads = static_cast<std::uint32_t>(std::min<std::size_t>(quads.size(), std::numeric_limits<std::uint32_t>::max()));
    report.unscannedQuads = report.availableQuads > report.scannedQuads ? report.availableQuads - report.scannedQuads : 0;
    std::vector<detail::ExactOverlapEntry> entries;
    entries.reserve(quads.size());
    for (auto const& quad : quads) {
        if (!quad.batchIdentity || !quad.atlasIdentity) { detail::incrementSaturated(report.rejectedUnknownIdentity); continue; }
        detail::ExactOverlapGeometryKey key{};
        if (!detail::buildExactOverlapKey(quad, key)) { detail::incrementSaturated(report.rejectedGeometry); continue; }
        entries.push_back({key, &quad});
    }
    report.validQuads = static_cast<std::uint32_t>(std::min<std::size_t>(entries.size(), std::numeric_limits<std::uint32_t>::max()));
    std::sort(entries.begin(), entries.end(), [](auto const& left, auto const& right) {
        if (left.key < right.key) return true;
        if (right.key < left.key) return false;
        return left.sample->drawOrder < right.sample->drawOrder;
    });
    std::size_t begin = 0;
    while (begin < entries.size()) {
        std::size_t end = begin + 1;
        while (end < entries.size() && entries[end].key == entries[begin].key) ++end;
        if (end - begin > 1) {
            detail::incrementSaturated(report.duplicateGroups);
            bool ambiguousOrder = false;
            for (std::size_t i = begin + 1; i < end; ++i)
                if (entries[i - 1].sample->drawOrder == entries[i].sample->drawOrder) { ambiguousOrder = true; break; }
            if (ambiguousOrder) {
                detail::incrementSaturated(report.ambiguousOrderGroups);
                begin = end; continue;
            }
            auto const hidden = end - begin - 1;
            auto const room = std::numeric_limits<std::uint32_t>::max() - report.geometryHiddenQuads;
            report.geometryHiddenQuads += static_cast<std::uint32_t>(std::min<std::size_t>(hidden, room));
            auto const& occluder = *entries[end - 1].sample;
            for (std::size_t i = begin; i + 1 < end; ++i) {
                auto const& covered = *entries[i].sample;
                if (!occluder.vertexAlphaOpaque) detail::incrementSaturated(report.blockedVertexAlpha);
                else if (!occluder.textureAlphaKnownOpaque) detail::incrementSaturated(report.blockedTextureAlpha);
                else if (!occluder.shaderBlendKnownOpaque) detail::incrementSaturated(report.blockedShaderBlend);
                else if (!occluder.clipStateKnownEquivalent) detail::incrementSaturated(report.blockedClipState);
                else if (!occluder.stableForFrame || !covered.stableForFrame) detail::incrementSaturated(report.blockedDynamicState);
                else detail::incrementSaturated(report.safeHiddenQuads);
            }
        }
        begin = end;
    }
    return report;
}
} // namespace rendercore
