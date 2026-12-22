#pragma once

#include <algorithm>
#include <cstdint>

namespace rendercore {

struct AtlasBufferIdentity {
    std::uintptr_t atlas = 0;
    std::uintptr_t quadData = 0;
    std::uintptr_t context = 0;
    std::uint32_t totalQuads = 0;
    std::uint32_t capacity = 0;
    std::uint32_t vertexBuffer = 0;
};

struct AtlasDirtyRangePlan {
    std::uint32_t firstQuad = 0;
    std::uint32_t quadCount = 0;
    bool partial = false;
};

// Tracks only updates performed through CCTextureAtlas::updateQuad after a
// complete VBO upload. Structural edits invalidate the state; direct mutable
// quad-array access permanently disables partial uploads for that atlas.
class AtlasDirtyRangeTracker {
public:
    void invalidate() noexcept {
        m_synchronized = false;
        m_hasRange = false;
        m_min = 0;
        m_max = 0;
    }

    void markRawAccess() noexcept {
        m_rawAccessUnsafe = true;
        invalidate();
    }

    void markStructuralMutation() noexcept {
        invalidate();
    }

    void markFullUpload(AtlasBufferIdentity const& identity) noexcept {
        if (m_rawAccessUnsafe) return;
        m_identity = identity;
        m_synchronized = identity.atlas != 0
            && identity.quadData != 0
            && identity.vertexBuffer != 0
            && identity.totalQuads <= identity.capacity;
        m_hasRange = false;
        m_min = 0;
        m_max = 0;
    }

    bool noteQuadUpdate(
        AtlasBufferIdentity const& identity,
        std::uint32_t index
    ) noexcept {
        if (!m_synchronized || m_rawAccessUnsafe
            || !sameStorage(identity)
            || index >= identity.totalQuads) {
            invalidate();
            return false;
        }

        if (!m_hasRange) {
            m_min = index;
            m_max = index;
            m_hasRange = true;
        }
        else {
            m_min = std::min(m_min, index);
            m_max = std::max(m_max, index);
        }
        return true;
    }

    AtlasDirtyRangePlan planPartialUpload(
        AtlasBufferIdentity const& identity,
        std::uint32_t maxSpanPercent = 75
    ) const noexcept {
        AtlasDirtyRangePlan plan{};
        if (!m_synchronized || m_rawAccessUnsafe || !m_hasRange
            || !sameStorage(identity)
            || identity.context == 0
            || identity.context != m_identity.context
            || maxSpanPercent == 0 || maxSpanPercent > 100) {
            return plan;
        }

        auto const span = m_max - m_min + 1u;
        if (span == 0
            || static_cast<std::uint64_t>(span) * 100u
                > static_cast<std::uint64_t>(identity.totalQuads) * maxSpanPercent) {
            return plan;
        }

        plan.firstQuad = m_min;
        plan.quadCount = span;
        plan.partial = true;
        return plan;
    }

    void completePartialUpload() noexcept {
        m_hasRange = false;
        m_min = 0;
        m_max = 0;
    }

    bool synchronized() const noexcept { return m_synchronized; }
    bool rawAccessUnsafe() const noexcept { return m_rawAccessUnsafe; }
    bool hasPendingRange() const noexcept { return m_hasRange; }

private:
    bool sameStorage(AtlasBufferIdentity const& identity) const noexcept {
        return identity.atlas == m_identity.atlas
            && identity.quadData == m_identity.quadData
            && identity.totalQuads == m_identity.totalQuads
            && identity.capacity == m_identity.capacity
            && identity.vertexBuffer == m_identity.vertexBuffer;
    }

    AtlasBufferIdentity m_identity{};
    std::uint32_t m_min = 0;
    std::uint32_t m_max = 0;
    bool m_synchronized = false;
    bool m_hasRange = false;
    bool m_rawAccessUnsafe = false;
};

} // namespace rendercore
