#include "RenderCore.hpp"

namespace rendercore {

void BatchPlanner::clear() {
    m_ranges.clear();
    m_inputBatchCount = 0;
    m_inputQuadCount = 0;
}

bool BatchPlanner::append(NativeBatchInput const& batch) {
    if (batch.textureName == 0 || batch.quadCount == 0) return false;

    ++m_inputBatchCount;
    m_inputQuadCount += batch.quadCount;

    auto canAppend = [&](DrawRangePlan const& range) {
        return range.zOrder == batch.zOrder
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
    ++range->nativeBatchCount;
    return true;
}

} // namespace rendercore
