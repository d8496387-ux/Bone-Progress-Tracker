#include "RenderCore.hpp"

#include <limits>

namespace rendercore {

void BatchPlanner::clear() {
    m_ranges.clear();
    m_inputBatchCount = 0;
    m_rejectedBatchCount = 0;
    m_inputQuadCount = 0;
}

bool BatchPlanner::append(NativeBatchInput const& batch) {
    if (batch.textureName == 0 || batch.quadCount == 0) {
        if (m_rejectedBatchCount < std::numeric_limits<std::uint32_t>::max()) {
            ++m_rejectedBatchCount;
        }
        return false;
    }

    if (m_inputBatchCount == std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }

    ++m_inputBatchCount;
    m_inputQuadCount += batch.quadCount;

    auto canAppend = [&](DrawRangePlan const& range) {
        return batch.state.mergeable
            && range.state.mergeable
            && range.state == batch.state
            && range.zOrder == batch.zOrder
            && range.blendSrc == batch.blendSrc
            && range.blendDst == batch.blendDst;
    };

    DrawRangePlan* range = m_ranges.empty() ? nullptr : &m_ranges.back();
    bool textureAlreadyPresent = false;

    if (range && canAppend(*range)) {
        for (std::size_t i = 0; i < range->textureCount; ++i) {
            if (range->textures[i] == batch.textureName) {
                textureAlreadyPresent = true;
                break;
            }
        }

        if (!textureAlreadyPresent && range->textureCount >= kMaxTexturesPerRange) {
            range = nullptr;
        }
    }
    else {
        range = nullptr;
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
        // A new range is always empty; this guard protects future changes.
        if (range->textureCount >= kMaxTexturesPerRange) {
            return false;
        }
        range->textures[range->textureCount++] = batch.textureName;
    }

    range->quadCount += batch.quadCount;
    ++range->nativeBatchCount;
    return true;
}

std::uint32_t BatchPlanner::mergeSavings() const {
    auto const planned = static_cast<std::uint32_t>(m_ranges.size());
    return m_inputBatchCount > planned ? m_inputBatchCount - planned : 0;
}

} // namespace rendercore
