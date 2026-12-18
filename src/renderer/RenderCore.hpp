#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rendercore {

enum class MergeBlocker : std::size_t {
    UnknownState = 0,
    Parent,
    Shader,
    Camera,
    Grid,
    Transform,
    VertexZ,
    ZOrder,
    Blend,
    TextureLimit,
    Count,
};

constexpr std::size_t kMergeBlockerCount =
    static_cast<std::size_t>(MergeBlocker::Count);

constexpr std::size_t kMaxTexturesPerRange = 6;
constexpr std::size_t kOrderTraceSequenceCapacity = 16;
constexpr std::size_t kOrderTraceUniqueCapacity = 64;

struct BatchOrderTraceEntry {
    std::uint32_t sourceIndex = 0;
    std::int32_t zOrder = 0;
    std::uint32_t parentGroup = 0;
    float vertexZ = 0.f;
};

struct BatchOrderDiagnostics {
    std::uint32_t batchCount = 0;
    std::uint32_t distinctZOrderCount = 0;
    std::uint32_t zOrderTransitions = 0;
    std::uint32_t parentTransitions = 0;
    std::uint32_t distinctParentCount = 0;
    std::uint32_t nonZeroVertexZCount = 0;
    std::uint32_t invalidVertexZCount = 0;
    std::uint32_t sequenceCount = 0;
    bool zOrderNondecreasing = true;
    bool sequenceTruncated = false;
    bool uniqueCountsTruncated = false;
    std::array<BatchOrderTraceEntry, kOrderTraceSequenceCapacity> sequence{};
};

// Summarizes visible, usable entries in PlayLayer::m_batchNodes iteration order.
// This is not a claim about Cocos visit order or actual draw-call order.
class BatchOrderTrace {
public:
    void clear();
    void append(
        std::uint32_t sourceIndex,
        std::int32_t zOrder,
        std::uintptr_t parentIdentity,
        float vertexZ
    );
    BatchOrderDiagnostics const& diagnostics() const { return m_diagnostics; }

private:
    BatchOrderDiagnostics m_diagnostics{};
    std::array<std::int32_t, kOrderTraceUniqueCapacity> m_seenZOrders{};
    std::array<std::uintptr_t, kOrderTraceUniqueCapacity> m_seenParents{};
    std::size_t m_seenZOrderCount = 0;
    std::size_t m_seenParentCount = 0;
    std::int32_t m_previousZOrder = 0;
    std::uintptr_t m_previousParent = 0;
    bool m_hasPrevious = false;
};

struct RenderStateKey {
    std::uintptr_t parentIdentity = 0;
    std::uintptr_t shaderProgramIdentity = 0;
    std::array<float, 9> cameraState{};
    std::uintptr_t gridIdentity = 0;
    std::array<float, 6> transform{};
    float vertexZ = 0.f;
    bool cameraStateKnown = false;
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
    std::uint32_t mergeSavings() const;

    std::uint32_t blockerCount(MergeBlocker reason) const {
        auto const index = static_cast<std::size_t>(reason);
        return index < kMergeBlockerCount ? m_blockerCounts[index] : 0;
    }
    std::array<std::uint32_t, kMergeBlockerCount> const& blockerCounts() const {
        return m_blockerCounts;
    }

private:
    std::vector<DrawRangePlan> m_ranges;
    std::uint32_t m_inputBatchCount = 0;
    std::uint32_t m_rejectedBatchCount = 0;
    std::uint64_t m_inputQuadCount = 0;
    std::array<std::uint32_t, kMergeBlockerCount> m_blockerCounts{};
};

} // namespace rendercore
