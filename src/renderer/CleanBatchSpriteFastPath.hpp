#pragma once
namespace rendercore {
// Omits only the no-op transform of a tracked, clean batched leaf.
constexpr bool shouldSkipCleanBatchLeafTransform(
    bool enabled, bool subtreeTrackedClean, bool batched, bool priming,
    bool forcedTraversal, bool spriteDirty, bool recursivelyDirty,
    bool hasChildren
) noexcept {
    return enabled && subtreeTrackedClean && batched && !priming
        && !forcedTraversal && !spriteDirty && !recursivelyDirty && !hasChildren;
}
} // namespace rendercore
