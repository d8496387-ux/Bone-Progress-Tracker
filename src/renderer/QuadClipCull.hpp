#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace rendercore {

struct QuadClipPosition {
    double x = 0.0;
    double y = 0.0;
    double w = 1.0;
};

// Conservative XY clip-space reject. Any non-finite vertex or vertex at /
// behind the eye keeps the quad. The bounding rectangle includes all four
// projected corners and rejects only if it lies wholly outside the viewport.
inline bool isQuadFullyOutsideClip(
    std::array<QuadClipPosition, 4> const& vertices,
    double marginNdc = 0.02
) noexcept {
    if (!std::isfinite(marginNdc) || marginNdc < 0.0 || marginNdc > 1.0) {
        return false;
    }

    double minX = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();

    for (auto const& vertex : vertices) {
        if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y)
            || !std::isfinite(vertex.w) || vertex.w <= 1e-6) {
            return false;
        }
        auto const x = vertex.x / vertex.w;
        auto const y = vertex.y / vertex.w;
        if (!std::isfinite(x) || !std::isfinite(y)) return false;
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
    }

    return maxX < -1.0 - marginNdc
        || minX > 1.0 + marginNdc
        || maxY < -1.0 - marginNdc
        || minY > 1.0 + marginNdc;
}

} // namespace rendercore
