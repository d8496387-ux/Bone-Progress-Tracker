#pragma once
namespace rendercore {
struct DirtySubtreeState {
    bool dirty = true;
    bool ancestorsMarked = false;
    bool markDirty() noexcept {
        if (dirty && ancestorsMarked) return false;
        dirty = true; ancestorsMarked = true; return true;
    }
    void beginTraversal() noexcept { dirty = false; ancestorsMarked = false; }
    void resetForPrime() noexcept { dirty = true; ancestorsMarked = false; }
    bool shouldSkip(bool enabled, bool batched, bool priming) const noexcept {
        return enabled && batched && !priming && !dirty;
    }
};
} // namespace rendercore
