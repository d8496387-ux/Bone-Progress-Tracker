#pragma once

#include <cstdint>

namespace rendercore {

// Read-only identity and workload snapshot for one original PlayLayer batch index.
struct GpuBatchMetadata {
    std::uintptr_t nodeIdentity = 0;
    std::uint32_t quadCount = 0;
    std::uint32_t atlasCapacity = 0;
    std::uint32_t childCount = 0;
    std::uint32_t descendantCount = 0;
    std::uint32_t textureName = 0;
    std::uint32_t textureWidthPixels = 0;
    std::uint32_t textureHeightPixels = 0;
    bool visible = false;
    bool hasAtlas = false;
    bool hasTexture = false;
};

// GPU timing history is comparable only while the node and measured workload match.
constexpr bool sameGpuBatchWorkload(
    GpuBatchMetadata const& left,
    GpuBatchMetadata const& right
) noexcept {
    return left.nodeIdentity == right.nodeIdentity
        && left.quadCount == right.quadCount
        && left.atlasCapacity == right.atlasCapacity
        && left.childCount == right.childCount
        && left.descendantCount == right.descendantCount
        && left.textureName == right.textureName
        && left.textureWidthPixels == right.textureWidthPixels
        && left.textureHeightPixels == right.textureHeightPixels
        && left.visible == right.visible
        && left.hasAtlas == right.hasAtlas
        && left.hasTexture == right.hasTexture;
}

} // namespace rendercore
