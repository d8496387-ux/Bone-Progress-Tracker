#pragma once

#include <cstddef>

namespace rendercore {

constexpr bool shouldProcessMoveActions(
    std::size_t actionVectorCount,
    std::size_t actionMapCount
) noexcept {
    return actionVectorCount != 0 || actionMapCount != 0;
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

} // namespace rendercore
