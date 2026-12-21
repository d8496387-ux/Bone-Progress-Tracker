#pragma once

#include <cstddef>
#include <cstdint>

namespace rendercore {

// The observed stress level exposes 112 entries in PlayLayer::m_batchNodes.
// Track the full list without changing the native draw path.
constexpr std::size_t kGpuBatchProfileCapacity = 112;
constexpr std::size_t kNoGpuBatchProfileIndex = kGpuBatchProfileCapacity;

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
