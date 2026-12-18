#include "RenderCore.hpp"

#include <cmath>
#include <limits>

namespace rendercore {
namespace {

MergeBlocker classifyBlocker(
    DrawRangePlan const& range,
    NativeBatchInput const& batch
) {
    auto const& previous = range.state;
    auto const& current = batch.state;

    if (previous.gridIdentity != 0 || current.gridIdentity != 0) return MergeBlocker::Grid;
    if (previous.parentIdentity == 0 || current.parentIdentity == 0
        || previous.parentIdentity != current.parentIdentity) return MergeBlocker::Parent;
    if (previous.shaderProgramIdentity == 0 || current.shaderProgramIdentity == 0
        || previous.shaderProgramIdentity != current.shaderProgramIdentity) return MergeBlocker::Shader;
    if (!previous.cameraStateKnown || !current.cameraStateKnown
        || previous.cameraState != current.cameraState) return MergeBlocker::Camera;
    if (!previous.mergeable || !current.mergeable) return MergeBlocker::UnknownState;
    if (previous.transform != current.transform) return MergeBlocker::Transform;
    if (previous.vertexZ != current.vertexZ) return MergeBlocker::VertexZ;
    if (range.zOrder != batch.zOrder) return MergeBlocker::ZOrder;
    if (range.blendSrc != batch.blendSrc || range.blendDst != batch.blendDst) return MergeBlocker::Blend;
    return MergeBlocker::Count;
}

void incrementSaturated(std::uint32_t& value) {
    if (value < std::numeric_limits<std::uint32_t>::max()) ++value;
}

} // namespace

void BatchOrderTrace::clear() {
    m_diagnostics = {};
    m_diagnostics.zOrderNondecreasing = true;
    m_seenZOrderCount = 0;
    m_seenParentCount = 0;
    m_previousZOrder = 0;
    m_previousParent = 0;
    m_hasPrevious = false;
}

void BatchOrderTrace::append(
    std::uint32_t sourceIndex,
    std::int32_t zOrder,
    std::uintptr_t parentIdentity,
    float vertexZ
) {
    if (m_diagnostics.batchCount == std::numeric_limits<std::uint32_t>::max()) return;

    if (m_hasPrevious) {
        if (zOrder != m_previousZOrder) incrementSaturated(m_diagnostics.zOrderTransitions);
        if (parentIdentity != m_previousParent) incrementSaturated(m_diagnostics.parentTransitions);
        if (zOrder < m_previousZOrder) m_diagnostics.zOrderNondecreasing = false;
    }

    bool seenZ = false;
    for (std::size_t i = 0; i < m_seenZOrderCount; ++i) {
        if (m_seenZOrders[i] == zOrder) { seenZ = true; break; }
    }
    if (!seenZ) {
        if (m_seenZOrderCount < m_seenZOrders.size()) {
            m_seenZOrders[m_seenZOrderCount++] = zOrder;
            incrementSaturated(m_diagnostics.distinctZOrderCount);
        }
        else m_diagnostics.uniqueCountsTruncated = true;
    }

    std::uint32_t parentGroup = std::numeric_limits<std::uint32_t>::max();
    bool seenParent = false;
    for (std::size_t i = 0; i < m_seenParentCount; ++i) {
        if (m_seenParents[i] == parentIdentity) {
            parentGroup = static_cast<std::uint32_t>(i);
            seenParent = true;
            break;
        }
    }
    if (!seenParent) {
        if (m_seenParentCount < m_seenParents.size()) {
            parentGroup = static_cast<std::uint32_t>(m_seenParentCount);
            m_seenParents[m_seenParentCount++] = parentIdentity;
            incrementSaturated(m_diagnostics.distinctParentCount);
        }
        else m_diagnostics.uniqueCountsTruncated = true;
    }

    if (!std::isfinite(vertexZ)) incrementSaturated(m_diagnostics.invalidVertexZCount);
    else if (vertexZ != 0.f) incrementSaturated(m_diagnostics.nonZeroVertexZCount);

    if (m_diagnostics.sequenceCount < kOrderTraceSequenceCapacity) {
        auto& entry = m_diagnostics.sequence[m_diagnostics.sequenceCount++];
        entry.sourceIndex = sourceIndex;
        entry.zOrder = zOrder;
        entry.parentGroup = parentGroup;
        entry.vertexZ = vertexZ;
    }

    incrementSaturated(m_diagnostics.batchCount);
    m_diagnostics.sequenceTruncated = m_diagnostics.batchCount > kOrderTraceSequenceCapacity;
    m_previousZOrder = zOrder;
    m_previousParent = parentIdentity;
    m_hasPrevious = true;
}

void BatchPlanner::clear() {
    m_ranges.clear();
    m_inputBatchCount = 0;
    m_rejectedBatchCount = 0;
    m_inputQuadCount = 0;
    m_blockerCounts.fill(0);
}

bool BatchPlanner::append(NativeBatchInput const& batch) {
    if (batch.textureName == 0 || batch.quadCount == 0) {
        incrementSaturated(m_rejectedBatchCount);
        return false;
    }

    if (m_inputBatchCount == std::numeric_limits<std::uint32_t>::max()) return false;
    ++m_inputBatchCount;
    m_inputQuadCount += batch.quadCount;

    DrawRangePlan* range = m_ranges.empty() ? nullptr : &m_ranges.back();
    bool textureAlreadyPresent = false;
    if (range) {
        auto blocker = classifyBlocker(*range, batch);
        if (blocker == MergeBlocker::Count) {
            for (std::size_t i = 0; i < range->textureCount; ++i) {
                if (range->textures[i] == batch.textureName) {
                    textureAlreadyPresent = true;
                    break;
                }
            }
            if (!textureAlreadyPresent && range->textureCount >= kMaxTexturesPerRange) {
                blocker = MergeBlocker::TextureLimit;
            }
        }
        if (blocker != MergeBlocker::Count) {
            incrementSaturated(m_blockerCounts[static_cast<std::size_t>(blocker)]);
            range = nullptr;
        }
    }

    if (!range) {
        DrawRangePlan next{};
        next.zOrder = batch.zOrder;
        next.blendSrc = batch.blendSrc;
        next.blendDst = batch.blendDst;
        next.state = batch.state;
        next.firstNativeBatch = m_inputBatchCount - 1;
        m_ranges.push_back(next);
        range = &m_ranges.back();
        textureAlreadyPresent = false;
    }

    if (!textureAlreadyPresent) {
        if (range->textureCount >= kMaxTexturesPerRange) return false;
        range->textures[range->textureCount++] = batch.textureName;
    }
    range->quadCount += batch.quadCount;
    incrementSaturated(range->nativeBatchCount);
    return true;
}

std::uint32_t BatchPlanner::mergeSavings() const {
    auto const planned = static_cast<std::uint32_t>(m_ranges.size());
    return m_inputBatchCount > planned ? m_inputBatchCount - planned : 0;
}

} // namespace rendercore
