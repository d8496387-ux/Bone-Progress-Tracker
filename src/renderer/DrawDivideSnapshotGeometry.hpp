#pragma once

#include <cmath>

namespace rendercore {

struct DrawDivideSnapshotGeometry {
    int viewportX = 0;
    int viewportY = 0;
    int viewportWidth = 0;
    int viewportHeight = 0;
    float logicalWidth = 0.f;
    float logicalHeight = 0.f;
};

inline bool isValidDrawDivideSnapshotGeometry(DrawDivideSnapshotGeometry const& geometry) noexcept {
    return geometry.viewportWidth > 0 && geometry.viewportHeight > 0
        && std::isfinite(geometry.logicalWidth) && std::isfinite(geometry.logicalHeight)
        && geometry.logicalWidth > 0.f && geometry.logicalHeight > 0.f;
}

inline bool sameDrawDivideSnapshotGeometry(
    DrawDivideSnapshotGeometry const& left, DrawDivideSnapshotGeometry const& right
) noexcept {
    constexpr float kLogicalSizeTolerance = 0.01f;
    return isValidDrawDivideSnapshotGeometry(left) && isValidDrawDivideSnapshotGeometry(right)
        && left.viewportX == right.viewportX && left.viewportY == right.viewportY
        && left.viewportWidth == right.viewportWidth && left.viewportHeight == right.viewportHeight
        && std::abs(left.logicalWidth - right.logicalWidth) <= kLogicalSizeTolerance
        && std::abs(left.logicalHeight - right.logicalHeight) <= kLogicalSizeTolerance;
}

} // namespace rendercore
