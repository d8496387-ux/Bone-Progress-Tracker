#pragma once

#include <cstddef>

namespace rendercore {

// The native Move pass iterates two independent vectors. Either one
// containing work requires the unmodified original processing path.
constexpr bool shouldProcessMoveActions(
    std::size_t dynamicMoveCalculationCount,
    std::size_t moveActionVectorCount
) noexcept {
    return dynamicMoveCalculationCount != 0 || moveActionVectorCount != 0;
}

constexpr bool shouldProcessRotationActions(
    std::size_t actionVectorCount,
    std::size_t actionMapCount,
    std::size_t centerActionMapCount
) noexcept {
    return actionVectorCount != 0
        || actionMapCount != 0
        || centerActionMapCount != 0;
}

// The native Follow pass has no work outside this action vector's loop.
constexpr bool shouldProcessFollowActions(std::size_t followActionCount) noexcept {
    return followActionCount != 0;
}

} // namespace rendercore
