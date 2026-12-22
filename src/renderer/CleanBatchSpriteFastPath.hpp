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

// Omits the entire updateTransform call when a batched sprite and all descendants
// are tracked clean. This also avoids entering the native method for clean branches.
constexpr bool shouldSkipCleanBatchSubtreeTransform(
    bool enabled, bool subtreeTrackedClean, bool batched, bool priming,
    bool forcedTraversal, bool spriteDirty, bool recursivelyDirty
) noexcept {
    return enabled && subtreeTrackedClean && batched && !priming
        && !forcedTraversal && !spriteDirty && !recursivelyDirty;
}

constexpr bool shouldUseCleanSubtreeBatchDrawPath(
    bool enabled, bool trackerFaulted, bool priming,
    bool inGameplay, bool inEditor
) noexcept {
    return enabled && !trackerFaulted && !priming
        && inGameplay && !inEditor;
}

// Enable the recursive fast path manually or in maximum-performance mode.
// Unknown tracker state always fails open to the native traversal.
constexpr bool shouldEnableCleanSpriteSubtreeOptimization(
    bool manualEnabled, bool maximumPerformance, bool faulted
) noexcept {
    return (manualEnabled || maximumPerformance) && !faulted;
}
} // namespace rendercore
