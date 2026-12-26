#pragma once

#include "MobileRenderOptimizations.hpp"

#include <algorithm>
#include <cmath>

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

enum class DrawDivideFrameAction { NativeDraw, ReplaySnapshot };

enum class DrawDivideFrameReason {
    Disabled, OutsideGameplay, Paused, SceneTransition, InputCooldown,
    ForcedFullFrame, SnapshotUnavailable, UnsupportedScene, SceneHidden,
    Warmup, InvalidPacing, TargetChanged, LongFrameHitch,
    NativeFrameDue, ReplayInterval
};

struct DrawDivideFrameDecision {
    DrawDivideFrameAction action = DrawDivideFrameAction::NativeDraw;
    DrawDivideFrameReason reason = DrawDivideFrameReason::Disabled;

    constexpr bool shouldReplay() const noexcept {
        return action == DrawDivideFrameAction::ReplaySnapshot;
    }
};

// Only the root scene traversal may be replayed. The caller must still execute
// CCDirector::drawScene() each loop, preserving native time, scheduler, input,
// transitions and gameplay update order.
class DrawDivideEngine {
public:
    DrawDivideFrameDecision decide(DrawDivideFrameContext const& context) noexcept {
        if (!context.enabled) return native(DrawDivideFrameReason::Disabled);
        if (!context.inGameplay) return native(DrawDivideFrameReason::OutsideGameplay);
        if (context.paused) return native(DrawDivideFrameReason::Paused);
        if (context.sceneTransitionPending) return native(DrawDivideFrameReason::SceneTransition);
        if (context.interactionCooldown) return native(DrawDivideFrameReason::InputCooldown);
        if (context.forceFullDraw) return native(DrawDivideFrameReason::ForcedFullFrame);
        if (!context.cachedSceneReady) return native(DrawDivideFrameReason::SnapshotUnavailable);
        if (!context.sceneSupportsReplay) return native(DrawDivideFrameReason::UnsupportedScene);
        if (!context.sceneVisible) return native(DrawDivideFrameReason::SceneHidden);
        if (context.directorFrame < kWarmupFrames) return native(DrawDivideFrameReason::Warmup);

        if (!std::isfinite(context.elapsedSeconds) || context.elapsedSeconds <= 0.0
            || !std::isfinite(context.refreshHz) || context.refreshHz < 30.0
            || context.refreshHz > 1000.0
            || !std::isfinite(context.targetHz) || context.targetHz < 0.0
            || context.targetHz > 1000.0
            || (context.targetHz > 0.0 && context.targetHz < 20.0)) {
            return native(DrawDivideFrameReason::InvalidPacing);
        }

        double const effectiveTargetHz = context.targetHz > 0.0
            ? std::min(context.refreshHz, context.targetHz) : context.refreshHz;
        bool const targetChanged = m_lastTargetHz <= 0.0
            || std::abs(effectiveTargetHz - m_lastTargetHz) >= 0.1;
        if (targetChanged) {
            (void)m_pacer.shouldRender(context.elapsedSeconds, context.refreshHz, context.targetHz);
            m_lastTargetHz = effectiveTargetHz;
            return {DrawDivideFrameAction::NativeDraw, DrawDivideFrameReason::TargetChanged};
        }

        if (context.elapsedSeconds > (1.0 / effectiveTargetHz) * 4.0) {
            (void)m_pacer.shouldRender(context.elapsedSeconds, context.refreshHz, context.targetHz);
            return {DrawDivideFrameAction::NativeDraw, DrawDivideFrameReason::LongFrameHitch};
        }

        if (m_pacer.shouldRender(context.elapsedSeconds, context.refreshHz, context.targetHz)) {
            return {DrawDivideFrameAction::NativeDraw, DrawDivideFrameReason::NativeFrameDue};
        }
        return {DrawDivideFrameAction::ReplaySnapshot, DrawDivideFrameReason::ReplayInterval};
    }

    bool shouldReplayCachedScene(DrawDivideFrameContext const& context) noexcept {
        return decide(context).shouldReplay();
    }

    void reset() noexcept {
        m_pacer.reset();
        m_lastTargetHz = 0.0;
    }

    static constexpr unsigned int kWarmupFrames = 150;

private:
    DrawDivideFrameDecision native(DrawDivideFrameReason reason) noexcept {
        reset();
        return {DrawDivideFrameAction::NativeDraw, reason};
    }

    DrawDividePacer m_pacer{};
    double m_lastTargetHz = 0.0;
};

} // namespace rendercore
