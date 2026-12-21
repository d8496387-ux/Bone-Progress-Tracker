#pragma once

#include <cstddef>
#include <cstdint>

namespace rendercore {

// The observed stress level exposes 112 entries in PlayLayer::m_batchNodes.
// Track the full list without changing the native draw path.
constexpr std::size_t kGpuBatchProfileCapacity = 112;
constexpr std::size_t kNoGpuBatchProfileIndex = kGpuBatchProfileCapacity;

// Attempt each timer-query category at most once per eligible frame.
// A failed begin still counts as an attempt, avoiding repeated polling of a busy pool.
constexpr bool shouldAttemptGpuRegionProbe(
    bool captureEnabled,
    bool sceneWideSample,
    bool alreadyAttemptedThisFrame
) noexcept {
    return captureEnabled && !sceneWideSample && !alreadyAttemptedThisFrame;
}

constexpr std::size_t gpuBatchProbeIndex(
    std::uint64_t sequence,
    std::size_t availableBatchCount
) noexcept {
    auto const trackedCount = availableBatchCount < kGpuBatchProfileCapacity
        ? availableBatchCount : kGpuBatchProfileCapacity;
    return trackedCount == 0
        ? kNoGpuBatchProfileIndex
        : static_cast<std::size_t>(sequence % trackedCount);
}

constexpr bool isGpuBatchProbeIndex(
    std::size_t batchIndex,
    std::size_t targetIndex,
    std::size_t availableBatchCount
) noexcept {
    auto const trackedCount = availableBatchCount < kGpuBatchProfileCapacity
        ? availableBatchCount : kGpuBatchProfileCapacity;
    return trackedCount > 0 && batchIndex < trackedCount
        && targetIndex < trackedCount && batchIndex == targetIndex;
}

} // namespace rendercore
