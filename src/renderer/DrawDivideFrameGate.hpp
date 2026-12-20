#pragma once

#include "MobileRenderOptimizations.hpp"

namespace rendercore {

struct DrawDivideFrameContext {
    bool enabled = false;
    bool inGameplay = false;
    bool paused = false;
    bool sceneTransitionPending = false;
    bool interactionCooldown = false;
    bool forceFullDraw = false;
    bool cachedSceneReady = false;
    bool sceneSupportsReplay = true;
    bool sceneVisible = true;
    unsigned int directorFrame = 0;
    double elapsedSeconds = 0.0;
    double refreshHz = 0.0;
    double targetHz = 0.0;
};

// Decides only whether the scene traversal may show a previously captured image.
// The caller must still execute CCDirector::drawScene() on every loop iteration;
// that preserves the native delta calculation, scheduler, gameplay and input order.
class DrawDivideFrameGate {
public:
    bool shouldReplayCachedScene(DrawDivideFrameContext const& context) noexcept {
        if (!context.enabled
            || !context.inGameplay
            || context.paused
            || context.sceneTransitionPending
            || context.interactionCooldown
            || context.forceFullDraw
            || !context.cachedSceneReady
            || !context.sceneSupportsReplay
            || !context.sceneVisible
            || context.directorFrame < kWarmupFrames) {
            reset();
            return false;
        }

        return !m_pacer.shouldRender(
            context.elapsedSeconds,
            context.refreshHz,
            context.targetHz
        );
    }

    void reset() noexcept {
        m_pacer.reset();
    }

    static constexpr unsigned int kWarmupFrames = 150;
private:
    DrawDividePacer m_pacer{};
};

} // namespace rendercore
