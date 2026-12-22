#pragma once

#include <cmath>
#include <cstdint>

namespace rendercore {

struct DynamicMoveDelta {
    float x = 0.f;
    float y = 0.f;
};

inline bool calculateDynamicMoveDelta(
    float rotationDegrees, float scaleXOffset, float scaleYOffset,
    float offsetX, float offsetY, DynamicMoveDelta& out
) noexcept {
    if (!std::isfinite(rotationDegrees) || !std::isfinite(scaleXOffset)
        || !std::isfinite(scaleYOffset) || !std::isfinite(offsetX)
        || !std::isfinite(offsetY)) return false;

    constexpr float radiansPerDegree = 0.017453292f;
    auto const angle = -rotationDegrees * radiansPerDegree;
    auto const sine = std::sin(angle);
    auto const cosine = std::cos(angle);
    auto const rotatedX = cosine * offsetX - sine * offsetY;
    auto const rotatedY = sine * offsetX + cosine * offsetY;
    out.x = (scaleXOffset + 1.f) * rotatedX - offsetX;
    out.y = (scaleYOffset + 1.f) * rotatedY - offsetY;
    return std::isfinite(out.x) && std::isfinite(out.y);
}

constexpr bool shouldApplyMoveDelta(double dx, double dy, bool force) noexcept {
    return force || dx != 0.0 || dy != 0.0;
}

constexpr bool shouldProcessRotationCommand(
    std::int32_t stepStamp, std::int32_t commandIndex, bool alreadyUpdated
) noexcept {
    return stepStamp == commandIndex && !alreadyUpdated;
}

constexpr bool canProcessIsolatedRotation(
    bool moveVectorEmpty, bool moveMapEmpty, bool dynamicMovesEmpty,
    bool moveLookupAEmpty, bool moveLookupBEmpty, bool followVectorEmpty,
    bool playerFollowVectorEmpty, bool transformVectorEmpty
) noexcept {
    return moveVectorEmpty && moveMapEmpty && dynamicMovesEmpty
        && moveLookupAEmpty && moveLookupBEmpty && followVectorEmpty
        && playerFollowVectorEmpty && transformVectorEmpty;
}

} // namespace rendercore
