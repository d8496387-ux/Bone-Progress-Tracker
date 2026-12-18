#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rendercore {

// Clean-room GLES 2.0 shadow planner. It groups adjacent native batches only;
// order, Z layers and blend transitions are never rearranged.
constexpr std::size_t kMaxTexturesPerRange = 6;

struct NativeBatchInput {
    std::uint32_t zOrder = 0;
    std::uint32_t textureName = 0;
    std::uint16_t blendSrc = 0;
    std::uint16_t blendDst = 0;
    std::uint32_t quadCount = 0;
};

struct DrawRangePlan {
    std::uint32_t zOrder = 0;
    std::uint16_t blendSrc = 0;
    std::uint16_t blendDst = 0;
    std::array<std::uint32_t, kMaxTexturesPerRange> textures{};
    std::uint8_t textureCount = 0;
    std::uint32_t quadCount = 0;
    std::uint32_t firstNativeBatch = 0;
    std::uint32_t nativeBatchCount = 0;
};

class BatchPlanner {
public:
    void clear();
    bool append(NativeBatchInput const& batch);
    std::vector<DrawRangePlan> const& ranges() const { return m_ranges; }
    std::uint32_t inputBatchCount() const { return m_inputBatchCount; }
    std::uint64_t inputQuadCount() const { return m_inputQuadCount; }

private:
    std::vector<DrawRangePlan> m_ranges;
    std::uint32_t m_inputBatchCount = 0;
    std::uint64_t m_inputQuadCount = 0;
};

} // namespace rendercore
