#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rendercore {

// GLES 2.0 shadow planner. This is analysis only: it never submits draw calls.
// A range may combine only contiguous batches with an identical known state.
constexpr std::size_t kMaxTexturesPerRange = 6;

struct RenderStateKey {
    std::uintptr_t parentIdentity = 0;
    std::uintptr_t shaderProgramIdentity = 0;
    std::uintptr_t cameraIdentity = 0;
    std::uintptr_t gridIdentity = 0;
    std::array<float, 6> transform{};
    float vertexZ = 0.f;
    bool mergeable = false;

    bool operator==(RenderStateKey const&) const = default;
};

struct NativeBatchInput {
    std::int32_t zOrder = 0;
    std::uint32_t textureName = 0;
    std::uint16_t blendSrc = 0;
    std::uint16_t blendDst = 0;
    std::uint32_t quadCount = 0;
    RenderStateKey state{};
};

struct DrawRangePlan {
    std::int32_t zOrder = 0;
    std::uint16_t blendSrc = 0;
    std::uint16_t blendDst = 0;
    RenderStateKey state{};
    std::array<std::uint32_t, kMaxTexturesPerRange> textures{};
    std::uint8_t textureCount = 0;
    std::uint64_t quadCount = 0;
    std::uint32_t firstNativeBatch = 0;
    std::uint32_t nativeBatchCount = 0;
};

class BatchPlanner {
public:
    void clear();
    bool append(NativeBatchInput const& batch);

    std::vector<DrawRangePlan> const& ranges() const { return m_ranges; }
    std::uint32_t inputBatchCount() const { return m_inputBatchCount; }
    std::uint32_t rejectedBatchCount() const { return m_rejectedBatchCount; }
    std::uint64_t inputQuadCount() const { return m_inputQuadCount; }

    // Potential adjacent draw reductions in the shadow plan, not measured FPS.
    std::uint32_t mergeSavings() const;

private:
    std::vector<DrawRangePlan> m_ranges;
    std::uint32_t m_inputBatchCount = 0;
    std::uint32_t m_rejectedBatchCount = 0;
    std::uint64_t m_inputQuadCount = 0;
};

} // namespace rendercore
