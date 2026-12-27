#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/cocos/draw_nodes/CCDrawNode.h>
#include <Geode/cocos/sprite_nodes/CCSprite.h>
#include <Geode/cocos/sprite_nodes/CCSpriteBatchNode.h>
#include <Geode/cocos/textures/CCTexture2D.h>
#include <Geode/cocos/platform/CCImage.h>
#include <Geode/cocos/include/ccMacros.h>
#include <Geode/cocos/shaders/ccGLStateCache.h>
#include <Geode/cocos/shaders/CCShaderCache.h>
#include <Geode/cocos/shaders/CCGLProgram.h>
#include <Geode/cocos/support/CCProfiling.h>
#include <Geode/cocos/layers_scenes_transitions_nodes/CCTransition.h>
#include <Geode/cocos/CCCamera.h>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/SpawnTriggerGameObject.hpp>
#include <Geode/binding/TextGameObject.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/CCLabelBMFont.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/CCSpriteBatchNode.hpp>
#include <Geode/modify/CCTexture2D.hpp>
#if !defined(__APPLE__)
#include <Geode/cocos/textures/CCTextureAtlas.h>
#endif
#include <Geode/modify/ShaderLayer.hpp>
#include <Geode/cocos/misc_nodes/CCRenderTexture.h>
#include <Geode/cocos/kazmath/include/kazmath/GL/matrix.h>
#include <Geode/cocos/kazmath/include/kazmath/mat4.h>

#if defined(__ANDROID__)
#include <GLES2/gl2.h>
#include <EGL/egl.h>
#include <Geode/cocos/platform/android/jni/JniHelper.h>
#include <GLES2/gl2ext.h>
#include <jni.h>
#include <unistd.h>
#elif defined(_WIN32)
#include <windows.h>
#include <gl/GL.h>
#elif defined(__APPLE__)
#include <TargetConditionals.h>
#include <OpenGLES/ES2/gl.h>
#include <OpenGLES/ES2/glext.h>
#endif

#include <algorithm>
#include <atomic>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <limits>
#include <initializer_list>
#include <string>
#include <thread>
#include <utility>
#include <unordered_map>
#include "renderer/RenderCore.hpp"
#include "renderer/Phase3RuntimePolicy.hpp"
#include "renderer/ExactOverlapDiagnostics.hpp"
#include "renderer/ExactOverlapBatchState.hpp"
#include "renderer/TextureOpacityRegistry.hpp"
#include "renderer/TextureOpacitySampling.hpp"
#include "renderer/PerformanceExtremes.hpp"
#include "renderer/MobileRenderOptimizations.hpp"
#include "renderer/DisplaySyncPlanner.hpp"
#include "renderer/SceneResolutionController.hpp"
#include "renderer/DrawDivideEngine.hpp"
#include "renderer/DrawDivideSnapshotGeometry.hpp"
#include "renderer/RenderCapabilities.hpp"
#include "renderer/GpuTimeWindow.hpp"
#include "renderer/GpuBatchProfile.hpp"
#include "renderer/GpuBatchMetadata.hpp"
#include "renderer/CpuPhaseWindow.hpp"
#include "renderer/VisibilityBreakdown.hpp"
#include "renderer/ParticleCull.hpp"
#include "renderer/ParticleCullDiagnostics.hpp"
#include "renderer/ParticleUpdateCull.hpp"
#include "renderer/LargeLevelWorkloadPolicy.hpp"
#include "renderer/ActionListGate.hpp"
#include "renderer/ParticleUpdateSchedule.hpp"
#include "renderer/DirtySubtreeGate.hpp"
#include "renderer/CleanBatchSpriteFastPath.hpp"
#include "renderer/BatchQuadRunFilter.hpp"
#include "renderer/QuadClipCull.hpp"
#include "renderer/GpuQuadCull.hpp"
#include <vector>

using namespace geode::prelude;

namespace {

geode::Label* g_fpsLabel = nullptr;
bool g_fpsSampleReady = false;
std::uint64_t g_lastDirectorFrame = 0;
std::chrono::steady_clock::time_point g_lastFpsSample{};

double g_displayRefreshHz = 0.0;
std::chrono::steady_clock::time_point g_lastRefreshProbe{};
unsigned int g_autoParticleInterval = 1;
std::uint8_t g_lowFpsSamples = 0;
std::uint8_t g_stableFpsSamples = 0;

// Shader render-target fail-safe. This latch remains set for the current process
// after any failed validation, so another ShaderLayer cannot re-enable the risky path.
bool g_shaderRtFaulted = false;

struct RenderDeviceInfo {
    std::string manufacturer;
    std::string model;
    std::string brand;
    std::string hardware;
    std::uint64_t ramBytes = 0;
    long cpuCores = 0;
};

RenderDeviceInfo g_deviceInfo;
bool g_deviceInfoReady = false;
geode::Label* g_deviceLabel = nullptr;

// Runtime-cached switches keep settings lookups out of particle hot paths.
bool g_ultraLowDetailActive = false;
bool g_ultraLowDetailRequested = false;
bool g_ultraLowDetailSkippedPlatformer = false;
bool g_cachedParticlesDisabled = false;
bool g_cachedLimitParticles = true;
bool g_cachedReduceObjectGlow = false;
bool g_cachedPhase3DenseGlow = false;
bool g_cachedPhase3AreaThrottle = false;
bool g_cachedPhase3TextCascade = false;
bool g_cachedPhase3SpawnThrottle = false;
unsigned int g_cachedParticleCap = 64;
std::uint8_t g_cachedParticleInterval = 1;
std::uint32_t g_loadedLevelObjectCount = 0;
bool g_cachedShaderRtEnabled = false;
#if !defined(__APPLE__)
bool g_cachedSceneResolutionEnabled = false;
bool g_cachedSceneResolutionAdaptive = true;
int g_cachedSceneResolutionScale = 80;
bool g_sceneResolutionFaulted = false;
bool g_sceneResolutionVisitEnabled = false;
int g_sceneResolutionPercent = 100;
rendercore::SceneResolutionController g_sceneResolutionController{};
#endif
bool g_cachedSkipCleanSpriteSubtrees = false;
bool g_spriteSubtreePrimePending = false;
bool g_spriteSubtreeFaulted = false;
thread_local std::uint32_t g_spriteForceTraversalDepth = 0;
bool g_cachedDrawDivideEnabled = false;
bool g_confirmedDrawDivideEnabled = false;
#if !defined(__APPLE__)
bool g_cachedBatchQuadFilter = false;
bool g_cachedCompactAtlasDraw = false;
bool g_cachedScreenQuadCull = false;
bool g_cachedGpuQuadCull = false;
constexpr std::size_t kBatchQuadFilterCacheCapacity = 256;
constexpr std::size_t kCompactAtlasIndexCacheCapacity = 8;
struct BatchQuadFilterCacheEntry {
    CCSpriteBatchNode* batch = nullptr;
    CCTextureAtlas* atlas = nullptr;
    CCTexture2D* texture = nullptr;
    CCGLProgram* shader = nullptr;
    std::uint32_t totalQuads = 0;
    std::uint32_t atlasCapacity = 0;
    std::uintptr_t contextIdentity = 0;
    std::uintptr_t quadDataIdentity = 0;
    GLuint vertexVbo = 0;
    GLuint indexVbo = 0;
    std::uint32_t visibleQuads = 0;
    std::uint32_t hiddenQuads = 0;
    std::size_t runCount = 0;
    std::array<rendercore::BatchQuadRun, rendercore::kBatchQuadFilterMaxRuns> runs{};
    std::uintptr_t indexDataIdentity = 0;
    std::vector<GLushort> compactIndices;
    bool compactAttempted = false;
    bool compactIndicesBuilt = false;
    bool screenCullApplied = false;
    std::array<float, 16> screenCullMvp{};
    bool valid = false;
    bool enabled = false;
};
std::array<BatchQuadFilterCacheEntry, kBatchQuadFilterCacheCapacity> g_batchQuadFilterCache{};
std::uintptr_t g_batchQuadFilterContextIdentity = 0;
CCGLProgram* g_batchQuadFilterStockProgram = nullptr;
bool g_batchQuadFilterContextFaulted = false;

std::uintptr_t currentDrawDivideContextIdentity() noexcept;
bool currentBatchClipMvp(std::array<float, 16>& out) noexcept {
    kmMat4 projection{};
    kmMat4 modelView{};
    kmMat4 combined{};
    kmGLGetMatrix(KM_GL_PROJECTION, &projection);
    kmGLGetMatrix(KM_GL_MODELVIEW, &modelView);
    kmMat4Multiply(&combined, &projection, &modelView);
    for (std::size_t i = 0; i < out.size(); ++i) {
        auto const value = static_cast<float>(combined.mat[i]);
        if (!std::isfinite(value)) return false;
        out[i] = value;
    }
    return true;
}

bool batchQuadIsDiscardable(
    CCTextureAtlas* atlas,
    std::uint32_t index,
    bool screenCull,
    std::array<float, 16> const& mvp
) noexcept {
    if (!atlas || !atlas->m_pQuads || index >= atlas->getTotalQuads()) return false;
    auto const& quad = atlas->m_pQuads[index];
    auto const& tl = quad.tl.vertices;
    auto const& bl = quad.bl.vertices;
    auto const& tr = quad.tr.vertices;
    auto const& br = quad.br.vertices;
    auto const toPosition = [](auto const& vertex) {
        return rendercore::BatchQuadPosition{
            static_cast<double>(vertex.x),
            static_cast<double>(vertex.y),
            static_cast<double>(vertex.z)
        };
    };
    if (rendercore::isDegenerateBatchQuad(
        toPosition(tl), toPosition(bl), toPosition(tr), toPosition(br))) {
        return true;
    }
    if (!screenCull) return false;

    std::array<rendercore::QuadClipPosition, 4> clip{};
    auto project = [&mvp](auto const& vertex) {
        auto const x = static_cast<double>(vertex.x);
        auto const y = static_cast<double>(vertex.y);
        auto const z = static_cast<double>(vertex.z);
        return rendercore::QuadClipPosition{
            mvp[0] * x + mvp[4] * y + mvp[8] * z + mvp[12],
            mvp[1] * x + mvp[5] * y + mvp[9] * z + mvp[13],
            mvp[3] * x + mvp[7] * y + mvp[11] * z + mvp[15]
        };
    };
    clip[0] = project(tl);
    clip[1] = project(bl);
    clip[2] = project(tr);
    clip[3] = project(br);
    return rendercore::isQuadFullyOutsideClip(clip, 0.02);
}

#endif
#if !defined(__APPLE__)
std::string g_drawDivideConfirmedVersion;
#endif
rendercore::DrawDivideEngine g_drawDivideEngine{};
rendercore::DisplaySyncPlanner g_displaySyncPlanner{};
bool g_replayDrawDivideSnapshot = false;
bool g_captureDrawDivideSnapshot = false;
bool g_drawDivideSnapshotReady = false;
CCTexture2D* g_drawDivideSnapshotTexture = nullptr;
CCSprite* g_drawDivideSnapshotSprite = nullptr;
CCNode* g_drawDivideSnapshotOwner = nullptr;
CCNode* g_drawDivideVisitRoot = nullptr;
std::uintptr_t g_drawDivideSnapshotContext = 0;
rendercore::DrawDivideSnapshotGeometry g_drawDivideSnapshotGeometry{};
std::uint64_t g_sceneDrawFrames = 0;
std::chrono::steady_clock::time_point g_lastSceneDrawStart{};
double g_drawDivideTargetHz = 0.0;
bool g_drawDivideTargetAligned = false;
std::string g_confirmedDrawDivideProfile = "Auto agresivo (60/45/30)";
std::int64_t g_confirmedDrawDivideCustomHz = 60;
bool g_emergencyParticleReliefEnabled = true;
bool g_governorParticleRelief = false;
bool g_governorGlowRelief = false;
std::uint8_t g_severeFpsSamples = 0;

bool g_autoPauseOnCriticalLag = true;
bool g_showPauseDiagnostics = true;
int g_criticalLagThresholdMs = 750;
bool g_autoPauseTriggered = false;
double g_autoPauseFrameMs = 0.0;
std::chrono::steady_clock::time_point g_levelStartedAt{};
std::chrono::steady_clock::time_point g_lastDrawStart{};
std::chrono::steady_clock::time_point g_lastGameplayPostUpdate{};
std::chrono::steady_clock::time_point g_autoPauseCooldownUntil{};

double g_measuredFps = 0.0;
double g_measuredTps = 0.0;
std::uint64_t g_gameplayLoopCalls = 0;
std::uint64_t g_lastGameplayLoopCalls = 0;
double g_averageFrameMs = 0.0;
double g_lastFrameMs = 0.0;
double g_worstFrameMs = 0.0;
std::uint32_t g_particleUpdateCalls = 0;
std::atomic<std::uint32_t> g_particleUpdateScheduleSequence{0};
std::uint32_t g_particleDrawCalls = 0;
std::uint32_t g_particleUpdatesPerSecond = 0;
std::uint32_t g_particleDrawsPerSecond = 0;
bool g_cachedAggressiveFrustumCull = false;
bool g_cachedCullOffscreenParticles = false;
constexpr std::uint32_t kParticleCullScanBudgetPerFrame = 8192;
constexpr std::uint32_t kParticleCullSystemBudgetPerFrame = 256;
constexpr double kParticleCullViewportMargin = 160.0;
constexpr std::uint32_t kParticleCullVerdictRefreshFrames = 4;
std::uint32_t g_particleCullScanBudgetRemaining = kParticleCullScanBudgetPerFrame;
std::uint32_t g_particleCullSystemBudgetRemaining = kParticleCullSystemBudgetPerFrame;
std::uint32_t g_particleCullChecks = 0;
std::uint32_t g_particleCullSkipped = 0;
std::uint32_t g_particleCullScannedParticles = 0;
std::uint32_t g_particleCullBudgetExhausted = 0;
rendercore::CpuPhaseWindow g_particleCullCpuWindow{};
rendercore::ParticleCullDiagnostics g_particleCullDiagnostics{};
std::uint32_t g_captureFramesSinceSample = 0;
std::uint32_t g_captureTotalGameplayFrames = 0;
double g_visibilityMs = 0.0;
rendercore::CpuPhaseWindow g_moveActionsWindow{};
rendercore::CpuPhaseWindow g_rotationActionsWindow{};
double g_sessionPeakFrameMs = 0.0;
std::uint32_t g_nativeBatchCount = 0;
std::uint32_t g_nativeQuadCount = 0;
std::uint32_t g_nativeTextureCount = 0;
std::uint32_t g_renderCoreCandidateDraws = 0;
std::uint32_t g_renderCoreMergeSavings = 0;
std::array<std::uint32_t, rendercore::kMergeBlockerCount> g_renderCoreBlockers{};
rendercore::BatchOrderDiagnostics g_batchOrderDiagnostics{};
rendercore::ExactOverlapReport g_exactOverlapReport{};
rendercore::TextureOpacityRegistry g_textureOpacityRegistry{};
rendercore::ExactOverlapBatchStateRegistry g_exactOverlapBatchStateRegistry{};
std::uint64_t g_exactOverlapProofFrameSerial = 0;
std::uint64_t g_exactOverlapScanCursor = 0;
constexpr std::uint32_t kExactOverlapScanBudget = 8192;
rendercore::GlesCapabilities g_glesCapabilities{};
std::chrono::steady_clock::time_point g_nextGlesProbe{};
rendercore::GpuTimeWindow g_gpuTimeWindow{};
std::array<rendercore::GpuTimeWindow, rendercore::kGpuBatchProfileCapacity> g_gpuBatchTimeWindows{};
std::array<rendercore::CpuPhaseWindow, rendercore::kGpuBatchProfileCapacity> g_cpuBatchTimeWindows{};
std::array<CCSpriteBatchNode*, rendercore::kGpuBatchProfileCapacity> g_gpuBatchProfileNodes{};
CCSpriteBatchNode* g_gpuBatchProbeNode = nullptr;
std::array<CCTextureAtlas*, rendercore::kGpuBatchProfileCapacity> g_gpuBatchProfileAtlases{};
std::array<rendercore::CpuPhaseWindow, rendercore::kGpuBatchProfileCapacity> g_cpuBatchPreAtlasTimeWindows{};
std::array<rendercore::CpuPhaseWindow, rendercore::kGpuBatchProfileCapacity> g_cpuAtlasDrawTimeWindows{};
std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> g_cpuAtlasDirtySamples{};
std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> g_cpuAtlasProbeSamples{};
#if !defined(__APPLE__)
CCTextureAtlas* g_gpuBatchProbeAtlas = nullptr;
CCTextureAtlas* g_activeBatchAtlasProbe = nullptr;
std::chrono::steady_clock::time_point g_batchProbeStart{};
bool g_batchAtlasProbeAttemptedThisFrame = false;
#endif
std::array<rendercore::GpuBatchMetadata, rendercore::kGpuBatchProfileCapacity> g_gpuBatchMetadata{};
std::size_t g_gpuBatchProfileNodeCount = 0;
rendercore::GpuTimeWindow g_gpuParticleTimeWindow{};
rendercore::GpuTimeWindow g_gpuShaderTimeWindow{};
rendercore::CpuPhaseWindow g_visibilityTimeWindow{};
rendercore::CpuPhaseWindow g_visibilityPreWindow{};
rendercore::CpuPhaseWindow g_visibilityEnterWindow{};
rendercore::CpuPhaseWindow g_visibilityAreaWindow{};
rendercore::CpuPhaseWindow g_visibilityParticleWindow{};
rendercore::CpuPhaseWindow g_visibilityOtherWindow{};
std::uint32_t g_visibilityBreakdownDepth = 0;
double g_visibilityPreCallMs = 0.0;
double g_visibilityEnterCallMs = 0.0;
double g_visibilityAreaCallMs = 0.0;
double g_visibilityParticleCallMs = 0.0;
bool g_gpuTimerResetPending = true;
bool g_performanceCaptureEnabled = false;
bool g_gpuCaptureThisFrame = false;
bool g_exactOverlapCaptureThisFrame = false;
bool g_gpuMeasureWholeSceneThisFrame = false;
std::uint32_t g_gpuCaptureFrameCounter = 0;
std::uint64_t g_gpuBatchProbeSequence = 0;
void discardGpuTimingWindows() noexcept {
    g_gpuTimeWindow.discard();
    for (auto& window : g_gpuBatchTimeWindows) window.discard();
    g_gpuParticleTimeWindow.discard();
    g_gpuShaderTimeWindow.discard();
}
std::uint32_t g_gpuBatchProbeTarget = 0;
bool g_gpuBatchProbeAttemptedThisFrame = false;
bool g_gpuParticleTimerAttemptedThisFrame = false;
bool g_gpuShaderTimerAttemptedThisFrame = false;

struct PerformanceSample {
    double fps = 0.0;
    double frameMs = 0.0;
    std::uint32_t objectCount = 0;
    double levelPercent = -1.0;
    double visibilityMs = 0.0;
    double visibilityPeakMs = 0.0;
    std::uint32_t visibilityCalls = 0;
    double visibilityPreMs = 0.0;
    std::uint32_t visibilityPreCalls = 0;
    double visibilityEnterMs = 0.0;
    std::uint32_t visibilityEnterCalls = 0;
    double visibilityAreaMs = 0.0;
    std::uint32_t visibilityAreaCalls = 0;
    double visibilityParticleMs = 0.0;
    std::uint32_t visibilityParticleCalls = 0;
    double visibilityOtherMs = 0.0;
    std::uint32_t visibilityOtherCalls = 0;
    double moveActionsMs = 0.0;
    double moveActionsPeakMs = 0.0;
    std::uint32_t moveActionsCalls = 0;
    double rotationActionsMs = 0.0;
    double rotationActionsPeakMs = 0.0;
    std::uint32_t rotationActionsCalls = 0;
    std::uint32_t particleUpdates = 0;
    std::uint32_t particleDraws = 0;
    std::uint32_t particleCullChecks = 0;
    std::uint32_t particleCullSkipped = 0;
    std::uint32_t particleCullScannedParticles = 0;
    std::uint32_t particleCullBudgetExhausted = 0;
    double particleCullCpuMs = 0.0;
    double particleCullCpuPeakMs = 0.0;
    std::uint32_t particleCullCpuCalls = 0;
    std::array<std::uint32_t, rendercore::kParticleCullReasonCount> particleCullReasons{};
    std::uint64_t particleCullReasonTotal = 0;
    rendercore::ParticleCullReason particleCullTopReason = rendercore::ParticleCullReason::Count;
    std::uint32_t particleCullTopReasonCount = 0;
    std::uint32_t captureFramesInInterval = 0;
    std::uint32_t captureGameplayFrames = 0;
    bool cullEnabled = false;
    std::uint32_t objectGlowsHidden = 0;
    std::uint32_t nativeBatchCount = 0;
    std::uint32_t nativeQuadCount = 0;
    std::uint32_t nativeTextureCount = 0;
    std::uint32_t renderCoreCandidateDraws = 0;
    std::uint32_t renderCoreMergeSavings = 0;
    std::array<std::uint32_t, rendercore::kMergeBlockerCount> renderCoreBlockers{};
    rendercore::BatchOrderDiagnostics batchOrder{};
    double gpuFrameMs = 0.0;
    std::uint32_t gpuSampleCount = 0;
    std::array<double, rendercore::kGpuBatchProfileCapacity> gpuBatchMs{};
    std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> gpuBatchSampleCounts{};
    std::array<double, rendercore::kGpuBatchProfileCapacity> cpuBatchMs{};
    std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> cpuBatchSampleCounts{};
    std::array<double, rendercore::kGpuBatchProfileCapacity> cpuBatchPreAtlasMs{};
    std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> cpuBatchPreAtlasSampleCounts{};
    std::array<double, rendercore::kGpuBatchProfileCapacity> cpuAtlasDrawMs{};
    std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> cpuAtlasDrawSampleCounts{};
    std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> cpuAtlasDirtySamples{};
    std::array<std::uint32_t, rendercore::kGpuBatchProfileCapacity> cpuAtlasProbeSamples{};
    std::uint32_t gpuBatchProfileNodeCount = 0;
    std::array<rendercore::GpuBatchMetadata, rendercore::kGpuBatchProfileCapacity> gpuBatchMetadata{};
    double gpuParticleMs = 0.0;
    std::uint32_t gpuParticleSampleCount = 0;
    double gpuShaderMs = 0.0;
    std::uint32_t gpuShaderSampleCount = 0;
    bool paused = false;
};

constexpr std::size_t kPerformanceSampleCapacity = 48;
std::array<PerformanceSample, kPerformanceSampleCapacity> g_performanceSamples{};
std::size_t g_performanceSampleWrite = 0;
std::size_t g_performanceSampleCount = 0;
bool g_gameplayPaused = false;
bool g_pauseMenuActive = false;
bool g_forceFullDrawNext = false;
std::chrono::steady_clock::time_point g_drawDivideInteractionCooldownUntil{};

bool g_performanceGraphVisible = false;
CCDrawNode* g_performanceGraphPanel = nullptr;
CCDrawNode* g_fpsExtremesOverlay = nullptr;
CCDrawNode* g_fpsGraphNode = nullptr;
CCDrawNode* g_frameTimeGraphNode = nullptr;
CCLabelBMFont* g_performanceGraphPrimary = nullptr;
CCLabelBMFont* g_performanceGraphSecondary = nullptr;
CCLabelBMFont* g_performanceGraphMetrics = nullptr;
CCLabelBMFont* g_performanceGraphParticleCull = nullptr;
CCLabelBMFont* g_performanceGraphDiagnostics = nullptr;
CCLabelBMFont* g_performanceGraphVisibility = nullptr;
CCLabelBMFont* g_performanceGraphBlockers = nullptr;
CCLabelBMFont* g_performanceGraphOrderSummary = nullptr;
CCLabelBMFont* g_performanceGraphOrderFirst = nullptr;
CCLabelBMFont* g_performanceGraphOrderSecond = nullptr;
CCLabelBMFont* g_performanceGraphGles = nullptr;
CCLabelBMFont* g_performanceGraphCaptureLabel = nullptr;
CCNode* g_performanceGraphOwner = nullptr;
std::vector<std::pair<GameObject*, bool>> g_originalObjectGlowVisibility;
std::uint32_t g_optimizedObjectGlowCount = 0;
std::vector<std::pair<GameObject*, bool>> g_phase3OriginalTextVisibility;
rendercore::Phase3AreaThrottle g_phase3AreaThrottle{};
std::unordered_map<SpawnTriggerGameObject*, std::chrono::steady_clock::time_point> g_phase3SpawnLastActivation;
std::uint32_t g_phase3DenseGlowsHidden = 0;
std::uint32_t g_phase3TextObjectsHidden = 0;
std::uint32_t g_phase3AreaCallsDeferred = 0;
std::uint32_t g_phase3SpawnCallsSuppressed = 0;
std::uint32_t g_phase3SpawnDelaysAdjusted = 0;
void updatePerformanceGraph();
void dismissFpsExtremesOverlay();
void updateEmergencyDecorationRelief(bool enabled);

std::uintptr_t currentDrawDivideContextIdentity() noexcept {
#if defined(__ANDROID__)
    return reinterpret_cast<std::uintptr_t>(eglGetCurrentContext());
#elif defined(_WIN32)
    return reinterpret_cast<std::uintptr_t>(wglGetCurrentContext());
#else
    return 0;
#endif
}


#if defined(__ANDROID__)
class AndroidGpuTimerQueries {
public:
    bool beginFrame(bool enabled, bool capabilitiesReady, bool extensionAdvertised,
                    rendercore::GpuTimeWindow& window) noexcept {
        return beginQuery(enabled, capabilitiesReady, extensionAdvertised, window);
    }

    bool beginRegion(bool enabled, bool capabilitiesReady, bool extensionAdvertised,
                     rendercore::GpuTimeWindow& window) noexcept {
        return beginQuery(enabled, capabilitiesReady, extensionAdvertised, window);
    }

    void endFrame(bool started) noexcept {
        if (!started || m_activeSlot < 0) return;
        auto const context = reinterpret_cast<std::uintptr_t>(eglGetCurrentContext());
        if (context == 0 || context != m_context) {
            abandon();
            discardGpuTimingWindows();
            return;
        }
        m_endQuery(GL_TIME_ELAPSED_EXT);
        m_activeSlot = -1;
    }

    void reset() noexcept {
        releaseForCurrentContext(
            reinterpret_cast<std::uintptr_t>(eglGetCurrentContext()));
    }

    // Detach a changed batch from outstanding results without reusing its query
    // slot until the driver reports completion.
    void discardWindow(rendercore::GpuTimeWindow& window) noexcept {
        for (std::size_t i = 0; i < kQueryCount; ++i) {
            if (m_pendingWindows[i] != &window) continue;
            m_pendingWindows[i] = nullptr;
            m_discardPending[i] = true;
        }
    }

    char const* statusText() const noexcept {
        if (!m_attempted) return "WAIT";
        if (!m_extensionAvailable) return "NO EXT";
        if (!m_functionsAvailable) return "API NO";
        if (!m_counterSupported) return "BITS 0";
        return m_ready ? "ON" : "N/D";
    }

private:
    static constexpr std::size_t kQueryCount = 16;

    bool beginQuery(bool enabled, bool capabilitiesReady, bool extensionAdvertised,
                    rendercore::GpuTimeWindow& window) noexcept {
        if (!enabled || m_activeSlot >= 0) return false;
        auto const context = reinterpret_cast<std::uintptr_t>(eglGetCurrentContext());
        if (context == 0) {
            abandon();
            discardGpuTimingWindows();
            return false;
        }
        if (context != m_context) {
            // Query names belong to their context; never delete through a different one.
            abandon();
            discardGpuTimingWindows();
            m_context = context;
        }
        if (!capabilitiesReady) return false;
        if (!m_attempted) initialize(extensionAdvertised);
        if (!m_ready) return false;
        pollCompletedQueries();
        GLint activeQuery = 0;
        m_getQueryiv(GL_TIME_ELAPSED_EXT, GL_CURRENT_QUERY_EXT, &activeQuery);
        if (activeQuery != 0) return false;
        for (std::size_t offset = 0; offset < kQueryCount; ++offset) {
            auto const index = (m_nextSlot + offset) % kQueryCount;
            if (m_pendingWindows[index] || m_discardPending[index]) continue;
            m_pendingWindows[index] = &window;
            m_beginQuery(GL_TIME_ELAPSED_EXT, m_queryIds[index]);
            m_activeSlot = static_cast<int>(index);
            m_nextSlot = (index + 1) % kQueryCount;
            return true;
        }
        return false;
    }

    void initialize(bool extensionAdvertised) noexcept {
        m_attempted = true;
        m_extensionAvailable = extensionAdvertised;
        if (!extensionAdvertised) return;
        m_generateQueries = reinterpret_cast<PFNGLGENQUERIESEXTPROC>(
            eglGetProcAddress("glGenQueriesEXT"));
        m_deleteQueries = reinterpret_cast<PFNGLDELETEQUERIESEXTPROC>(
            eglGetProcAddress("glDeleteQueriesEXT"));
        m_beginQuery = reinterpret_cast<PFNGLBEGINQUERYEXTPROC>(
            eglGetProcAddress("glBeginQueryEXT"));
        m_endQuery = reinterpret_cast<PFNGLENDQUERYEXTPROC>(
            eglGetProcAddress("glEndQueryEXT"));
        m_getQueryiv = reinterpret_cast<PFNGLGETQUERYIVEXTPROC>(
            eglGetProcAddress("glGetQueryivEXT"));
        m_getQueryObjectuiv = reinterpret_cast<PFNGLGETQUERYOBJECTUIVEXTPROC>(
            eglGetProcAddress("glGetQueryObjectuivEXT"));
        m_getQueryObjectui64v = reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(
            eglGetProcAddress("glGetQueryObjectui64vEXT"));
        m_functionsAvailable = m_generateQueries && m_deleteQueries
            && m_beginQuery && m_endQuery && m_getQueryiv
            && m_getQueryObjectuiv && m_getQueryObjectui64v;
        if (!m_functionsAvailable) return;
        GLint counterBits = 0;
        m_getQueryiv(GL_TIME_ELAPSED_EXT, GL_QUERY_COUNTER_BITS_EXT, &counterBits);
        m_counterSupported = counterBits > 0;
        if (!m_counterSupported) return;
        m_generateQueries(static_cast<GLsizei>(kQueryCount), m_queryIds.data());
        bool allCreated = true;
        for (auto const id : m_queryIds) if (id == 0) allCreated = false;
        if (!allCreated) {
            m_deleteQueries(static_cast<GLsizei>(kQueryCount), m_queryIds.data());
            m_queryIds.fill(0);
            return;
        }
        m_pendingWindows.fill(nullptr);
        m_discardPending.fill(false);
        m_activeSlot = -1;
        m_nextSlot = 0;
        m_ready = true;
    }

    void pollCompletedQueries() noexcept {
        GLint disjoint = GL_FALSE;
        glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint);
        if (disjoint == GL_TRUE) {
            m_pendingWindows.fill(nullptr);
            m_discardPending.fill(false);
            discardGpuTimingWindows();
            return;
        }
        for (std::size_t i = 0; i < kQueryCount; ++i) {
            auto* window = m_pendingWindows[i];
            if (!window && !m_discardPending[i]) continue;
            GLuint available = GL_FALSE;
            m_getQueryObjectuiv(
                m_queryIds[i], GL_QUERY_RESULT_AVAILABLE_EXT, &available);
            if (available != GL_TRUE) continue;
            GLuint64 elapsedNanoseconds = 0;
            m_getQueryObjectui64v(
                m_queryIds[i], GL_QUERY_RESULT_EXT, &elapsedNanoseconds);
            if (window) {
                window->addNanoseconds(static_cast<std::uint64_t>(elapsedNanoseconds));
            }
            m_pendingWindows[i] = nullptr;
            m_discardPending[i] = false;
        }
    }

    void releaseForCurrentContext(std::uintptr_t currentContext) noexcept {
        if (m_context != 0 && currentContext == m_context) {
            if (m_activeSlot >= 0 && m_endQuery) {
                m_endQuery(GL_TIME_ELAPSED_EXT);
                m_activeSlot = -1;
            }
            if (m_ready && m_deleteQueries)
                m_deleteQueries(static_cast<GLsizei>(kQueryCount), m_queryIds.data());
        }
        abandon();
    }

    void abandon() noexcept {
        m_queryIds.fill(0);
        m_pendingWindows.fill(nullptr);
        m_discardPending.fill(false);
        m_context = 0;
        m_attempted = false;
        m_extensionAvailable = false;
        m_functionsAvailable = false;
        m_counterSupported = false;
        m_ready = false;
        m_activeSlot = -1;
        m_nextSlot = 0;
        m_generateQueries = nullptr;
        m_deleteQueries = nullptr;
        m_beginQuery = nullptr;
        m_endQuery = nullptr;
        m_getQueryiv = nullptr;
        m_getQueryObjectuiv = nullptr;
        m_getQueryObjectui64v = nullptr;
    }

    std::uintptr_t m_context = 0;
    bool m_attempted = false;
    bool m_extensionAvailable = false;
    bool m_functionsAvailable = false;
    bool m_counterSupported = false;
    bool m_ready = false;
    int m_activeSlot = -1;
    std::size_t m_nextSlot = 0;
    std::array<GLuint, kQueryCount> m_queryIds{};
    std::array<rendercore::GpuTimeWindow*, kQueryCount> m_pendingWindows{};
    std::array<bool, kQueryCount> m_discardPending{};
    PFNGLGENQUERIESEXTPROC m_generateQueries = nullptr;
    PFNGLDELETEQUERIESEXTPROC m_deleteQueries = nullptr;
    PFNGLBEGINQUERYEXTPROC m_beginQuery = nullptr;
    PFNGLENDQUERYEXTPROC m_endQuery = nullptr;
    PFNGLGETQUERYIVEXTPROC m_getQueryiv = nullptr;
    PFNGLGETQUERYOBJECTUIVEXTPROC m_getQueryObjectuiv = nullptr;
    PFNGLGETQUERYOBJECTUI64VEXTPROC m_getQueryObjectui64v = nullptr;
};
AndroidGpuTimerQueries g_gpuTimerQueries{};

void discardGpuRegionTimingWindow(rendercore::GpuTimeWindow& window) noexcept {
    g_gpuTimerQueries.discardWindow(window);
}

void prepareGpuTimerForCapture() noexcept {
    if (!g_gpuTimerResetPending) return;
    g_gpuTimerQueries.reset();
    discardGpuTimingWindows();
    g_gpuTimerResetPending = false;
}

bool beginGpuFrameTimer() noexcept {
    prepareGpuTimerForCapture();
    return g_gpuCaptureThisFrame && g_gpuMeasureWholeSceneThisFrame
        && g_gpuTimerQueries.beginFrame(
            true, g_glesCapabilities.ready,
            g_glesCapabilities.hasDisjointTimerQuery, g_gpuTimeWindow);
}

bool beginGpuRegionTimer(rendercore::GpuTimeWindow& window) noexcept {
    prepareGpuTimerForCapture();
    return g_gpuCaptureThisFrame && !g_gpuMeasureWholeSceneThisFrame
        && g_gpuTimerQueries.beginRegion(
            true, g_glesCapabilities.ready,
            g_glesCapabilities.hasDisjointTimerQuery, window);
}

void finishGpuFrameTimer(bool started) noexcept {
    g_gpuTimerQueries.endFrame(started);
}
void finishGpuRegionTimer(bool started) noexcept {
    g_gpuTimerQueries.endFrame(started);
}
char const* gpuTimerStatusText() noexcept { return g_gpuTimerQueries.statusText(); }
#else
void prepareGpuTimerForCapture() noexcept {
    if (!g_gpuTimerResetPending) return;
    discardGpuTimingWindows();
    g_gpuTimerResetPending = false;
}
bool beginGpuFrameTimer() noexcept {
    prepareGpuTimerForCapture();
    return false;
}
bool beginGpuRegionTimer(rendercore::GpuTimeWindow&) noexcept {
    prepareGpuTimerForCapture();
    return false;
}
void discardGpuRegionTimingWindow(rendercore::GpuTimeWindow&) noexcept {}
void finishGpuFrameTimer(bool) noexcept {}
void finishGpuRegionTimer(bool) noexcept {}
char const* gpuTimerStatusText() noexcept { return "N/A"; }
#endif

void releaseDrawDivideSnapshot(bool contextLost = false) {
    if (g_drawDivideSnapshotSprite) {
        g_drawDivideSnapshotSprite->release();
        g_drawDivideSnapshotSprite = nullptr;
    }
    if (g_drawDivideSnapshotTexture) {
        // Never let a wrapper delete a GL name from a different or absent context.
        bool const ownsCurrentContext =
            g_drawDivideSnapshotContext != 0
            && currentDrawDivideContextIdentity() == g_drawDivideSnapshotContext;
        if (contextLost || !ownsCurrentContext) {
            g_drawDivideSnapshotTexture->m_uName = 0;
        }
        g_drawDivideSnapshotTexture->release();
        g_drawDivideSnapshotTexture = nullptr;
    }
    g_drawDivideSnapshotOwner = nullptr;
    g_drawDivideSnapshotContext = 0;
    g_drawDivideSnapshotGeometry = {};
    g_drawDivideSnapshotReady = false;
}

bool createDrawDivideSnapshotTexture(
    int width,
    int height,
    CCSize const& windowSize
) {
    if (width <= 0 || height <= 0
        || static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height)
            > 16777216ull) {
        return false;
    }

    auto* texture = new CCTexture2D();
    if (!texture->initWithData(
        nullptr,
        kCCTexture2DPixelFormat_RGBA8888,
        static_cast<unsigned int>(width),
        static_cast<unsigned int>(height),
        CCSizeMake(static_cast<float>(width), static_cast<float>(height))
    )) {
        texture->release();
        return false;
    }

    auto* sprite = CCSprite::createWithTexture(texture);
    if (!sprite) {
        texture->release();
        return false;
    }
    sprite->retain();
    sprite->setAnchorPoint({0.f, 0.f});
    sprite->setPosition({0.f, 0.f});
    auto const textureSize = sprite->getContentSize();
    if (textureSize.width <= 0.f || textureSize.height <= 0.f) {
        sprite->release();
        texture->release();
        return false;
    }
    sprite->setScaleX(windowSize.width / textureSize.width);
    sprite->setScaleY(windowSize.height / textureSize.height);
    // glCopyTexSubImage2D stores the framebuffer's bottom row at v=0.
    sprite->setFlipY(true);
    sprite->setBlendFunc({GL_ONE, GL_ZERO});
    texture->setAntiAliasTexParameters();

    g_drawDivideSnapshotTexture = texture;
    g_drawDivideSnapshotSprite = sprite;
    return true;
}

bool isDefaultDrawDivideFramebufferBound() {
#if defined(__ANDROID__)
    GLint framebufferBinding = -1;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebufferBinding);
    return framebufferBinding == 0;
#elif defined(_WIN32)
    auto const* extensions = reinterpret_cast<char const*>(glGetString(GL_EXTENSIONS));
    if (!extensions) return false;
    bool const supportsFramebufferObjects =
        std::strstr(extensions, "GL_ARB_framebuffer_object") != nullptr
        || std::strstr(extensions, "GL_EXT_framebuffer_object") != nullptr;
    if (!supportsFramebufferObjects) return true;
    GLint framebufferBinding = -1;
    // GL_FRAMEBUFFER_BINDING_EXT / GL_FRAMEBUFFER_BINDING = 0x8CA6.
    glGetIntegerv(0x8CA6, &framebufferBinding);
    return framebufferBinding == 0;
#else
    return false;
#endif
}


#if !defined(__APPLE__)
bool isDefaultDrawDivideFramebufferBound();

constexpr GLenum kSceneResolutionFramebuffer = static_cast<GLenum>(0x8D40u);
constexpr GLenum kSceneResolutionFramebufferBinding = static_cast<GLenum>(0x8CA6u);
constexpr GLenum kSceneResolutionFramebufferComplete = static_cast<GLenum>(0x8CD5u);
constexpr GLint kSceneResolutionDepthStencilFormat = static_cast<GLint>(0x88F0u);

CCRenderTexture* g_sceneResolutionTarget = nullptr;
CCRenderTexture* g_sceneResolutionSpareTarget = nullptr;
int g_sceneResolutionTargetWidth = 0;
int g_sceneResolutionTargetHeight = 0;
int g_sceneResolutionSpareWidth = 0;
int g_sceneResolutionSpareHeight = 0;
std::uintptr_t g_sceneResolutionContext = 0;
std::array<CCRenderTexture*, 8> g_abandonedSceneResolutionTargets{};
std::size_t g_abandonedSceneResolutionTargetCount = 0;
int g_sceneResolutionLastLoggedPercent = 100;

void abandonSceneResolutionTarget(CCRenderTexture* target) noexcept {
    if (!target) return;
    if (g_abandonedSceneResolutionTargetCount < g_abandonedSceneResolutionTargets.size()) {
        g_abandonedSceneResolutionTargets[g_abandonedSceneResolutionTargetCount++] = target;
    }
    // Never destroy GL names through a different context; they may have been reused.
}

void releaseSceneResolutionTargets() {
    auto const context = currentDrawDivideContextIdentity();
    if (g_sceneResolutionContext != 0 && context == g_sceneResolutionContext) {
        if (g_sceneResolutionTarget) g_sceneResolutionTarget->release();
        if (g_sceneResolutionSpareTarget) g_sceneResolutionSpareTarget->release();
    }
    else {
        abandonSceneResolutionTarget(g_sceneResolutionTarget);
        abandonSceneResolutionTarget(g_sceneResolutionSpareTarget);
        if (g_sceneResolutionTarget || g_sceneResolutionSpareTarget) {
            log::warn("Render full-scene targets abandoned after GL context replacement");
        }
    }
    g_sceneResolutionTarget = nullptr;
    g_sceneResolutionSpareTarget = nullptr;
    g_sceneResolutionTargetWidth = 0;
    g_sceneResolutionTargetHeight = 0;
    g_sceneResolutionSpareWidth = 0;
    g_sceneResolutionSpareHeight = 0;
    g_sceneResolutionContext = 0;
    g_sceneResolutionLastLoggedPercent = 100;
}

// Keep one validated render target alive across PlayLayer teardown/re-init.
// A level restart with the same viewport and scale can reuse its framebuffer
// instead of allocating and validating a new color/depth target.
void retainSceneResolutionTargetForRestart() {
    auto const context = currentDrawDivideContextIdentity();
    if (g_sceneResolutionFaulted || !g_sceneResolutionTarget
        || g_sceneResolutionContext == 0 || context == 0
        || context != g_sceneResolutionContext) {
        releaseSceneResolutionTargets();
        return;
    }

    // Keep the cache bounded to one target between levels. The spare remains
    // useful only while a level is running and is discarded on teardown.
    if (g_sceneResolutionSpareTarget) {
        g_sceneResolutionSpareTarget->release();
        g_sceneResolutionSpareTarget = nullptr;
        g_sceneResolutionSpareWidth = 0;
        g_sceneResolutionSpareHeight = 0;
    }
}

void disableSceneResolutionAfterFault(char const* reason) {
    g_sceneResolutionFaulted = true;
    g_cachedSceneResolutionEnabled = false;
    g_sceneResolutionVisitEnabled = false;
    log::error(
        "Render full-scene resolution fail-safe: native traversal restored: {}",
        reason ? reason : "unknown render-target error"
    );
}

bool validateSceneResolutionTarget(CCRenderTexture* target) {
    if (!target || !target->getSprite() || !target->getSprite()->getTexture()) {
        return false;
    }
    target->beginWithClear(0.f, 0.f, 0.f, 1.f);
    GLint framebuffer = 0;
    glGetIntegerv(kSceneResolutionFramebufferBinding, &framebuffer);
    bool const complete = framebuffer != 0
        && glCheckFramebufferStatus(kSceneResolutionFramebuffer)
            == kSceneResolutionFramebufferComplete;
    target->end();
    auto* texture = target->getSprite()->getTexture();
    return complete && texture->getName() != 0
        && glIsTexture(texture->getName()) == GL_TRUE
        && texture->getPixelsWide() > 0 && texture->getPixelsHigh() > 0;
}

bool ensureSceneResolutionTarget(CCDirector* director, int percent) {
    if (!director || percent < 20 || percent >= 100
        || !isDefaultDrawDivideFramebufferBound()) {
        return false;
    }
    auto const context = currentDrawDivideContextIdentity();
    if (context == 0) return false;
    if (g_sceneResolutionContext != 0 && g_sceneResolutionContext != context) {
        abandonSceneResolutionTarget(g_sceneResolutionTarget);
        abandonSceneResolutionTarget(g_sceneResolutionSpareTarget);
        g_sceneResolutionTarget = nullptr;
        g_sceneResolutionSpareTarget = nullptr;
        g_sceneResolutionTargetWidth = 0;
        g_sceneResolutionTargetHeight = 0;
        g_sceneResolutionSpareWidth = 0;
        g_sceneResolutionSpareHeight = 0;
        g_sceneResolutionContext = 0;
        disableSceneResolutionAfterFault("OpenGL context identity changed");
        return false;
    }

    auto const window = director->getWinSize();
    if (!std::isfinite(window.width) || !std::isfinite(window.height)
        || window.width < 1.f || window.height < 1.f) {
        disableSceneResolutionAfterFault("invalid logical viewport dimensions");
        return false;
    }
    int const width = std::max(1, static_cast<int>(
        std::lround(window.width * static_cast<double>(percent) / 100.0)
    ));
    int const height = std::max(1, static_cast<int>(
        std::lround(window.height * static_cast<double>(percent) / 100.0)
    ));

    if (g_sceneResolutionTarget && g_sceneResolutionContext == context
        && g_sceneResolutionTargetWidth == width
        && g_sceneResolutionTargetHeight == height) {
        return true;
    }

    if (g_sceneResolutionSpareTarget && g_sceneResolutionContext == context
        && g_sceneResolutionSpareWidth == width
        && g_sceneResolutionSpareHeight == height) {
        std::swap(g_sceneResolutionTarget, g_sceneResolutionSpareTarget);
        std::swap(g_sceneResolutionTargetWidth, g_sceneResolutionSpareWidth);
        std::swap(g_sceneResolutionTargetHeight, g_sceneResolutionSpareHeight);
        return true;
    }

    auto* candidate = CCRenderTexture::create(
        width, height, kCCTexture2DPixelFormat_RGBA8888,
        kSceneResolutionDepthStencilFormat
    );
    if (!candidate) {
        disableSceneResolutionAfterFault("render-target allocation failed");
        return false;
    }
    candidate->retain();
    if (!validateSceneResolutionTarget(candidate)) {
        candidate->release();
        disableSceneResolutionAfterFault("framebuffer or texture validation failed");
        return false;
    }

    if (g_sceneResolutionSpareTarget) {
        g_sceneResolutionSpareTarget->release();
        g_sceneResolutionSpareTarget = nullptr;
        g_sceneResolutionSpareWidth = 0;
        g_sceneResolutionSpareHeight = 0;
    }
    g_sceneResolutionSpareTarget = g_sceneResolutionTarget;
    g_sceneResolutionSpareWidth = g_sceneResolutionTargetWidth;
    g_sceneResolutionSpareHeight = g_sceneResolutionTargetHeight;
    g_sceneResolutionTarget = candidate;
    g_sceneResolutionTargetWidth = width;
    g_sceneResolutionTargetHeight = height;
    g_sceneResolutionContext = context;

    candidate->getSprite()->getTexture()->setAntiAliasTexParameters();
    if (g_sceneResolutionLastLoggedPercent != percent) {
        log::info(
            "Render full-scene resolution target: {}x{} points at {}%",
            width, height, percent
        );
        g_sceneResolutionLastLoggedPercent = percent;
    }
    return true;
}

bool beginSceneResolutionPass(CCDirector* director, CCNode* scene) {
    // PauseLayer is part of PlayLayer's scene tree. Rendering the whole root
    // into the reduced-resolution target also scales the pause UI and can make
    // its controls appear oversized. Keep the complete scene native while paused.
    if (g_pauseMenuActive || g_gameplayPaused
        || !g_sceneResolutionVisitEnabled || !scene || !scene->isVisible()
        || scene->getGrid() != nullptr
        || typeinfo_cast<CCTransitionScene*>(scene)
        || !ensureSceneResolutionTarget(director, g_sceneResolutionPercent)) {
        return false;
    }

    auto* target = g_sceneResolutionTarget;
    if (!target) return false;
    // Preserve the Director's clear color so transparent/partially filled
    // scenes composite exactly over the native background rather than black.
    GLfloat clearColor[4] = {0.f, 0.f, 0.f, 1.f};
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
    for (GLfloat component : clearColor) {
        if (!std::isfinite(component)) return false;
    }
    target->beginWithClear(
        clearColor[0], clearColor[1], clearColor[2], clearColor[3]
    );
    GLint framebuffer = 0;
    glGetIntegerv(kSceneResolutionFramebufferBinding, &framebuffer);
    if (framebuffer == 0
        || glCheckFramebufferStatus(kSceneResolutionFramebuffer)
            != kSceneResolutionFramebufferComplete) {
        target->end();
        disableSceneResolutionAfterFault("active render-target framebuffer became incomplete");
        return false;
    }

    director->setProjection(director->getProjection());
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    return true;
}

void finishSceneResolutionPass(CCDirector* director) {
    auto* target = g_sceneResolutionTarget;
    if (!target || !director) return;
    target->end();

    auto* sprite = target->getSprite();
    if (!sprite) {
        disableSceneResolutionAfterFault("render-target sprite disappeared");
        return;
    }
    auto const window = director->getWinSize();
    auto const content = sprite->getContentSize();
    if (!std::isfinite(content.width) || !std::isfinite(content.height)
        || content.width < 1.f || content.height < 1.f) {
        disableSceneResolutionAfterFault("invalid render-target sprite dimensions");
        return;
    }
    sprite->setAnchorPoint(CCPointZero);
    sprite->setPosition(CCPointZero);
    sprite->setScaleX(window.width / content.width);
    sprite->setScaleY(window.height / content.height);
    sprite->visit();
}
#endif

bool captureDrawDivideSnapshot(CCNode* sceneRoot) {
#if defined(__ANDROID__) || defined(_WIN32)
    auto const contextIdentity = currentDrawDivideContextIdentity();
    if (contextIdentity == 0) {
        g_drawDivideSnapshotReady = false;
        return false;
    }
    if (g_drawDivideSnapshotTexture
        && g_drawDivideSnapshotContext != 0
        && g_drawDivideSnapshotContext != contextIdentity) {
        releaseDrawDivideSnapshot(true);
    }
    auto* director = CCDirector::sharedDirector();
    if (!director || !sceneRoot || sceneRoot != director->getRunningScene()) {
        return false;
    }

    GLint viewport[4] = {0, 0, 0, 0};
    GLint maximumTextureSize = 0;
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximumTextureSize);
    if (viewport[2] <= 0 || viewport[3] <= 0 || maximumTextureSize <= 0
        || viewport[2] > maximumTextureSize || viewport[3] > maximumTextureSize) {
        g_drawDivideSnapshotReady = false;
        return false;
    }

    // Do not copy from an off-screen render target. The cached image must be
    // the complete, final scene on the default framebuffer on both platforms.
    if (!isDefaultDrawDivideFramebufferBound()) {
        g_drawDivideSnapshotReady = false;
        return false;
    }

    auto const winSize = director->getWinSize();
    rendercore::DrawDivideSnapshotGeometry const geometry{
        viewport[0], viewport[1], viewport[2], viewport[3],
        winSize.width, winSize.height
    };
    if (!rendercore::isValidDrawDivideSnapshotGeometry(geometry)) {
        g_drawDivideSnapshotReady = false;
        return false;
    }
    bool const geometryChanged = !g_drawDivideSnapshotTexture
        || !rendercore::sameDrawDivideSnapshotGeometry(g_drawDivideSnapshotGeometry, geometry);
    if (geometryChanged) {
        releaseDrawDivideSnapshot();
        if (!createDrawDivideSnapshotTexture(geometry.viewportWidth, geometry.viewportHeight, winSize))
            return false;
        g_drawDivideSnapshotGeometry = geometry;
    }

    if (!g_drawDivideSnapshotTexture
        || !glIsTexture(g_drawDivideSnapshotTexture->getName())
        || g_drawDivideSnapshotTexture->getPixelsWide()
            < static_cast<unsigned int>(geometry.viewportWidth)
        || g_drawDivideSnapshotTexture->getPixelsHigh()
            < static_cast<unsigned int>(geometry.viewportHeight)) {
        releaseDrawDivideSnapshot(true);
        return false;
    }

    // Record ownership before copying, including when the driver rejects the copy.
    g_drawDivideSnapshotContext = contextIdentity;
    // Use Cocos' GL state cache rather than raw glBindTexture calls. Reset
    // unit 0 to a known state after the copy so later sprite draws cannot be
    // skipped by a stale cached binding.
    ccGLBindTexture2D(g_drawDivideSnapshotTexture->getName());
    glCopyTexSubImage2D(
        GL_TEXTURE_2D,
        0,
        0,
        0,
        viewport[0],
        viewport[1],
        viewport[2],
        viewport[3]
    );
    auto const copyError = glGetError();
    ccGLBindTexture2D(0);
    if (copyError != GL_NO_ERROR) {
        g_drawDivideSnapshotReady = false;
        return false;
    }

    g_drawDivideSnapshotContext = contextIdentity;
    g_drawDivideSnapshotOwner = sceneRoot;
    g_drawDivideSnapshotReady = true;
    return true;
#else
    (void)sceneRoot;
    return false;
#endif
}

void noteDrawDivideInteraction(
    std::chrono::milliseconds cooldown = std::chrono::milliseconds(250)
) {
    auto const until = std::chrono::steady_clock::now() + cooldown;
    if (until > g_drawDivideInteractionCooldownUntil) {
        g_drawDivideInteractionCooldownUntil = until;
    }
    // The next Director call must render a complete scene, then refresh the cache.
    g_forceFullDrawNext = true;
    g_drawDivideEngine.reset();
    if (g_replayDrawDivideSnapshot) {
        g_replayDrawDivideSnapshot = false;
        g_captureDrawDivideSnapshot =
            g_cachedDrawDivideEnabled && PlayLayer::get()
            && !g_pauseMenuActive && !g_gameplayPaused;
    }
}

#if defined(__ANDROID__)
std::string readAndroidBuildString(JNIEnv* env, jclass buildClass, char const* fieldName) {
    auto const field = env->GetStaticFieldID(
        buildClass, fieldName, "Ljava/lang/String;"
    );
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    if (!field) {
        return {};
    }

    auto const value = reinterpret_cast<jstring>(
        env->GetStaticObjectField(buildClass, field)
    );
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    if (!value) {
        return {};
    }

    auto const chars = env->GetStringUTFChars(value, nullptr);
    std::string result = chars ? chars : "";
    if (chars) {
        env->ReleaseStringUTFChars(value, chars);
    }
    env->DeleteLocalRef(value);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return {};
    }
    return result;
}

void detectRenderDevice() {
    if (g_deviceInfoReady) {
        return;
    }

    g_deviceInfo.cpuCores = sysconf(_SC_NPROCESSORS_ONLN);
    auto const pages = sysconf(_SC_PHYS_PAGES);
    auto const pageSize = sysconf(_SC_PAGESIZE);
    if (pages > 0 && pageSize > 0) {
        g_deviceInfo.ramBytes =
            static_cast<std::uint64_t>(pages)
            * static_cast<std::uint64_t>(pageSize);
    }

    auto* vm = cocos2d::JniHelper::getJavaVM();
    if (vm) {
        JNIEnv* env = nullptr;
        bool attached = false;
        auto const envStatus = vm->GetEnv(
            reinterpret_cast<void**>(&env), JNI_VERSION_1_6
        );

        if (envStatus == JNI_EDETACHED) {
            if (vm->AttachCurrentThread(&env, nullptr) == JNI_OK && env) {
                attached = true;
            }
        }
        else if (envStatus != JNI_OK) {
            env = nullptr;
        }

        if (env) {
            auto buildClass = env->FindClass("android/os/Build");
            if (env->ExceptionCheck()) {
                env->ExceptionClear();
                buildClass = nullptr;
            }

            if (buildClass) {
                g_deviceInfo.manufacturer =
                    readAndroidBuildString(env, buildClass, "MANUFACTURER");
                g_deviceInfo.model =
                    readAndroidBuildString(env, buildClass, "MODEL");
                g_deviceInfo.brand =
                    readAndroidBuildString(env, buildClass, "BRAND");
                g_deviceInfo.hardware =
                    readAndroidBuildString(env, buildClass, "HARDWARE");
                env->DeleteLocalRef(buildClass);
            }

            if (env->ExceptionCheck()) {
                env->ExceptionClear();
            }
        }

        if (attached) {
            vm->DetachCurrentThread();
        }
    }

    g_deviceInfoReady = true;
    log::info(
        "Render device: {} {} | {} cores | {:.1f} GiB RAM",
        g_deviceInfo.manufacturer.empty() ? "Unknown" : g_deviceInfo.manufacturer,
        g_deviceInfo.model.empty() ? "Android device" : g_deviceInfo.model,
        std::max(0L, g_deviceInfo.cpuCores),
        static_cast<double>(g_deviceInfo.ramBytes) / (1024.0 * 1024.0 * 1024.0)
    );
}


#elif defined(_WIN32)
void detectRenderDevice() {
    if (g_deviceInfoReady) {
        return;
    }

    SYSTEM_INFO systemInfo{};
    GetSystemInfo(&systemInfo);
    g_deviceInfo.cpuCores = static_cast<long>(systemInfo.dwNumberOfProcessors);

    MEMORYSTATUSEX memoryStatus{};
    memoryStatus.dwLength = sizeof(memoryStatus);
    if (GlobalMemoryStatusEx(&memoryStatus)) {
        g_deviceInfo.ramBytes = static_cast<std::uint64_t>(memoryStatus.ullTotalPhys);
    }

    g_deviceInfo.manufacturer = "Windows";
    g_deviceInfo.brand = "Windows";
    g_deviceInfo.model = "PC x64";
    g_deviceInfo.hardware = "Desktop";

    g_deviceInfoReady = true;
    log::info(
        "Render device: Windows PC x64 | {} cores | {:.1f} GiB RAM",
        std::max(0L, g_deviceInfo.cpuCores),
        static_cast<double>(g_deviceInfo.ramBytes) / (1024.0 * 1024.0 * 1024.0)
    );
}
#else
void detectRenderDevice() {
    if (g_deviceInfoReady) {
        return;
    }
    g_deviceInfo.cpuCores = static_cast<long>(std::thread::hardware_concurrency());
    g_deviceInfo.manufacturer = "Desktop";
    g_deviceInfo.model = "PC";
    g_deviceInfoReady = true;
}
#endif

std::string detectedDeviceTier() {
    if (!g_deviceInfoReady) {
        detectRenderDevice();
    }

    auto const ramGiB =
        static_cast<double>(g_deviceInfo.ramBytes) / (1024.0 * 1024.0 * 1024.0);
    auto const cores = g_deviceInfo.cpuCores;

    if (g_deviceInfo.ramBytes == 0 && cores <= 0) {
        return "Gama media";
    }
    if ((ramGiB > 0.0 && ramGiB < 4.0) || (cores > 0 && cores <= 4)) {
        return "Gama baja";
    }
    if ((ramGiB > 0.0 && ramGiB < 7.0) || (cores > 0 && cores <= 6)) {
        return "Gama media";
    }
    return "Gama alta";
}

std::string selectedDeviceTier() {
    auto const mod = Mod::get();
    if (!mod) {
        return "Gama media";
    }

    auto const selected = mod->getSettingValue<std::string>("device-profile");
    if (selected == "Gama baja"
        || selected == "Gama media"
        || selected == "Gama alta") {
        return selected;
    }
    return detectedDeviceTier();
}

bool usesAutomaticPreset() {
    auto const mod = Mod::get();
    return mod
        && mod->getSettingValue<std::string>("device-profile") != "Manual";
}

bool isStabilityMode() {
    auto const mod = Mod::get();
    return mod
        && mod->getSettingValue<std::string>("performance-mode")
            == "Estabilidad sin caídas";
}

struct PerformancePreset {
    double renderScale = 0.60;
    unsigned int particleCap = 64;
    std::uint8_t particleInterval = 1;
};

PerformancePreset activePerformancePreset() {
    auto const tier = selectedDeviceTier();
    auto const maximumPerformance = Mod::get()
        && Mod::get()->getSettingValue<std::string>("performance-mode")
            == "Máxima potencia";

    if (maximumPerformance) {
        auto const performanceTier = tier == "Gama baja"
            ? rendercore::DevicePerformanceTier::Low
            : (tier == "Gama alta"
                ? rendercore::DevicePerformanceTier::High
                : rendercore::DevicePerformanceTier::Medium);
        auto const preset = rendercore::maximumPowerPreset(performanceTier);
        return PerformancePreset{
            preset.shaderLayerScale,
            preset.particleCap,
            preset.particleUpdateInterval
        };
    }

    if (tier == "Gama baja") return PerformancePreset{0.45, 32, 1};
    if (tier == "Gama alta") return PerformancePreset{0.70, 112, 1};
    return PerformancePreset{0.60, 64, 1};
}

double effectiveRenderScale() {
    auto const mod = Mod::get();
    if (!mod) {
        return 0.50;
    }
    if (usesAutomaticPreset()) {
        return activePerformancePreset().renderScale;
    }
    return mod->getSettingValue<double>("shader-rt-scale");
}

unsigned int effectiveParticleCap() {
    auto const mod = Mod::get();
    if (!mod) {
        return 64;
    }
    if (usesAutomaticPreset()) {
        return activePerformancePreset().particleCap;
    }
    auto const configured = mod->getSettingValue<int64_t>("particle-cap");
    return static_cast<unsigned int>(
        std::clamp<int64_t>(configured, 8, 512)
    );
}

std::uint8_t baseParticleUpdateInterval() {
    auto const mod = Mod::get();
    if (!mod) {
        return 1;
    }
    if (usesAutomaticPreset()) {
        return static_cast<std::uint8_t>(
            activePerformancePreset().particleInterval
        );
    }
    auto const configured =
        mod->getSettingValue<int64_t>("particle-update-interval");
    return static_cast<std::uint8_t>(
        std::clamp<int64_t>(configured, 1, 4)
    );
}

void refreshRuntimeSettings() {
    auto const mod = Mod::get();
    if (!mod) {
        g_cachedParticlesDisabled = g_ultraLowDetailActive;
        g_cachedAggressiveFrustumCull = false;
        g_cachedCullOffscreenParticles = false;
        g_emergencyParticleReliefEnabled = false;
        g_cachedLimitParticles = g_ultraLowDetailActive;
        g_cachedReduceObjectGlow = false;
        g_cachedPhase3DenseGlow = false;
        g_cachedPhase3AreaThrottle = false;
        g_cachedPhase3TextCascade = false;
        g_cachedPhase3SpawnThrottle = false;
        g_cachedParticleCap = g_ultraLowDetailActive ? 8u : 64u;
        g_cachedParticleInterval = g_ultraLowDetailActive ? 4u : 1u;
        g_cachedShaderRtEnabled = false;
#if !defined(__APPLE__)
        g_cachedSceneResolutionEnabled = false;
        g_cachedSceneResolutionAdaptive = true;
        g_cachedSceneResolutionScale = 80;
        g_sceneResolutionVisitEnabled = false;
#endif
        g_cachedDrawDivideEnabled = false;
#if !defined(__APPLE__)
        g_cachedBatchQuadFilter = false;
        g_cachedCompactAtlasDraw = false;
        g_cachedScreenQuadCull = false;
        g_cachedGpuQuadCull = false;
        g_batchQuadFilterCache.fill({});
#endif
        g_cachedSkipCleanSpriteSubtrees = false;
        g_spriteSubtreePrimePending = false;
        return;
    }

    g_cachedParticlesDisabled =
        g_ultraLowDetailActive || mod->getSettingValue<bool>("disable-particles");
    auto const maximumPowerMode =
        mod->getSettingValue<std::string>("performance-mode") == "Máxima potencia";
    g_cachedAggressiveFrustumCull =
        mod->getSettingValue<bool>("aggressive-frustum-culling");
    (void)mod->getSettingValue<bool>("experimental-custom-move-rotate");
    g_cachedCullOffscreenParticles =
        !g_ultraLowDetailActive
        && (mod->getSettingValue<bool>("cull-offscreen-particles")
            || g_cachedAggressiveFrustumCull || maximumPowerMode);
    g_emergencyParticleReliefEnabled =
        mod->getSettingValue<bool>("automatic-emergency-relief");
    g_cachedReduceObjectGlow =
        mod->getSettingValue<bool>("reduce-object-glow")
        && mod->getSettingValue<int64_t>("glow-object-limit") > 0;
    g_cachedPhase3DenseGlow = mod->getSettingValue<bool>("phase3-dense-glow");
    g_cachedPhase3AreaThrottle = mod->getSettingValue<bool>("phase3-area-throttle");
    g_cachedPhase3TextCascade = g_ultraLowDetailActive
        && mod->getSettingValue<bool>("phase3-text-cascade");
    g_cachedPhase3SpawnThrottle = mod->getSettingValue<bool>("phase3-spawn-throttle");
    g_cachedLimitParticles =
        g_ultraLowDetailActive || mod->getSettingValue<bool>("limit-particles");
    g_cachedParticleCap = g_ultraLowDetailActive ? 8u : effectiveParticleCap();
    auto const configuredParticleInterval = g_ultraLowDetailActive
        ? 4u : baseParticleUpdateInterval();
    auto const largeLevelParticleInterval = rendercore::largeLevelParticleInterval(
        g_loadedLevelObjectCount,
        mod->getSettingValue<bool>("large-level-auto-optimization")
    );
    g_cachedParticleInterval = static_cast<std::uint8_t>(
        std::max<unsigned int>(configuredParticleInterval, largeLevelParticleInterval)
    );
    auto const automaticDeviceProfile =
        mod->getSettingValue<std::string>("device-profile") != "Manual";
#if !defined(__APPLE__)
    // Crash-containment build: retain native atlas upload/draw paths.
    // Read persisted values for manifest-key validation, but do not activate custom atlas work.
    (void)mod->getSettingValue<bool>("experimental-compact-atlas-draw");
    (void)mod->getSettingValue<bool>("experimental-partial-atlas-upload");
    (void)mod->getSettingValue<bool>("experimental-gpu-quad-culling");
    (void)mod->getSettingValue<bool>("experimental-screen-quad-culling");
    g_cachedCompactAtlasDraw = false;
    g_cachedGpuQuadCull = false;
    g_cachedScreenQuadCull = false;
    g_cachedBatchQuadFilter = false;
    g_batchQuadFilterCache.fill({});
#endif
    g_cachedShaderRtEnabled =
        !g_ultraLowDetailActive
        && rendercore::shouldEnableShaderRenderTargetCap(
            mod->getSettingValue<bool>("shader-rt-cap"),
            maximumPowerMode,
            automaticDeviceProfile,
            g_shaderRtFaulted
        );
#if !defined(__APPLE__)
    g_cachedSceneResolutionAdaptive = mod->getSettingValue<bool>("scene-resolution-adaptive");
    g_cachedSceneResolutionScale = static_cast<int>(std::clamp<std::int64_t>(
        mod->getSettingValue<std::int64_t>("scene-resolution-scale"), 20, 100
    ));
    g_cachedSceneResolutionEnabled = !g_ultraLowDetailActive && !g_sceneResolutionFaulted
        && (maximumPowerMode || mod->getSettingValue<bool>("scene-resolution-enabled"));
#else
    (void)maximumPowerMode;
#endif
    g_cachedDrawDivideEnabled = mod->getSettingValue<bool>("draw-divide");
    // Temporarily retain stock CCNode transform and CCSpriteBatchNode draw traversal.
    (void)mod->getSettingValue<bool>("skip-clean-sprite-subtrees");
    g_cachedSkipCleanSpriteSubtrees = false;
    g_spriteSubtreePrimePending = false;

    g_autoPauseOnCriticalLag =
        mod->getSettingValue<bool>("auto-pause-critical-lag");
    auto const threshold = mod->getSettingValue<int64_t>("critical-lag-threshold-ms");
    g_criticalLagThresholdMs = static_cast<int>(
        std::clamp<int64_t>(threshold, 400, 1500)
    );
    g_showPauseDiagnostics = mod->getSettingValue<bool>("show-pause-debug");
}

std::string deviceDisplayName() {
    auto const model = g_deviceInfo.model;
    auto const brand = g_deviceInfo.manufacturer.empty()
        ? g_deviceInfo.brand
        : g_deviceInfo.manufacturer;

    if (model.empty() && brand.empty()) {
#if defined(_WIN32)
        return "Windows PC";
#else
        return "Android no identificado";
#endif
    }
    if (model.empty()) {
        return brand;
    }
    if (brand.empty() || model.find(brand) == 0) {
        return model;
    }
    return brand + " " + model;
}

std::string performanceModeDisplayName() {
    auto const mod = Mod::get();
    if (mod && mod->getSettingValue<std::string>("performance-mode")
        == "Máxima potencia") {
        return "Máxima potencia";
    }
    return "Estabilidad";
}

bool particlesDisabled() {
    return g_cachedParticlesDisabled || g_governorParticleRelief;
}

bool particleCullCameraIsDefault(CCCamera* camera) {
    if(!camera)return false;
    float ex=0,ey=0,ez=0,cx=0,cy=0,cz=0,ux=0,uy=0,uz=0;
    camera->getEyeXYZ(&ex,&ey,&ez);camera->getCenterXYZ(&cx,&cy,&cz);camera->getUpXYZ(&ux,&uy,&uz);
    auto isApproximately=[](float a,float b){return std::isfinite(a)&&std::fabs(a-b)<=0.001f;};
    return isApproximately(ex,0)&&isApproximately(ey,0)&&isApproximately(ez,CCCamera::getZEye())
        &&isApproximately(cx,0)&&isApproximately(cy,0)&&isApproximately(cz,0)&&isApproximately(ux,0)&&isApproximately(uy,1)&&isApproximately(uz,0);
}
bool particleCullHierarchyIsSafe(CCParticleSystemQuad* system,rendercore::ParticleCullReason& reason) {
 if(!system){reason=rendercore::ParticleCullReason::InvalidStorage;return false;}
 auto* director=CCDirector::sharedDirector();auto* scene=director?director->getRunningScene():nullptr;
 if(!scene){reason=rendercore::ParticleCullReason::UnsafeHierarchy;return false;}
 CCNode* root=system;while(root->getParent())root=root->getParent();
 if(root!=scene){reason=rendercore::ParticleCullReason::UnsafeHierarchy;return false;}
 for(CCNode* node=system;node;node=node->getParent()){
  if(node->getGrid()){reason=rendercore::ParticleCullReason::GridActive;return false;}
  if(!particleCullCameraIsDefault(node->getCamera())){reason=rendercore::ParticleCullReason::UnsupportedCamera;return false;}
  if(std::fabs(node->getRotationX())>0.001f||std::fabs(node->getRotationY())>0.001f||std::fabs(node->getVertexZ())>0.001f){reason=rendercore::ParticleCullReason::Non2DTransform;return false;}
 }
 return true;
}
bool buildParticleCullContextKey(CCParticleSystemQuad* system,
    rendercore::ParticleCullContextKey& context,
    rendercore::ParticleCullReason& reason) {
    context = {};
    reason = rendercore::ParticleCullReason::InvalidStorage;
    if (!system) return false;
    if (system->getBatchNode()) { reason=rendercore::ParticleCullReason::Batched; return false; }
    auto const count=system->m_uParticleCount;
    if (count==0) { reason=rendercore::ParticleCullReason::Empty; return false; }
    if (!system->m_pParticles || count>system->m_uAllocatedParticles
        || count>system->getTotalParticles()) return false;
    if (!particleCullHierarchyIsSafe(system,reason)) return false;
    auto const positionType=system->getPositionType();
    rendercore::ParticleCullPositionMode mode{};
    double currentX=0.0,currentY=0.0;
    if(positionType==kCCPositionTypeGrouped) mode=rendercore::ParticleCullPositionMode::Grouped;
    else if(positionType==kCCPositionTypeRelative) {
        mode=rendercore::ParticleCullPositionMode::Relative;
        currentX=system->getPositionX(); currentY=system->getPositionY();
    }
    else if(positionType==kCCPositionTypeFree) {
        if(system->m_bWorldPosUninitialized) {
            reason=rendercore::ParticleCullReason::UninitializedFreePosition; return false;
        }
        mode=rendercore::ParticleCullPositionMode::Free;
        currentX=system->m_tWorldPos.x; currentY=system->m_tWorldPos.y;
    }
    else { reason=rendercore::ParticleCullReason::UnsupportedPosition; return false; }
    auto* director=CCDirector::sharedDirector();
    if(!director) { reason=rendercore::ParticleCullReason::MissingDirector; return false; }
    auto const origin=director->getVisibleOrigin();
    auto const size=director->getVisibleSize();
    if(!std::isfinite(origin.x)||!std::isfinite(origin.y)
        ||!std::isfinite(size.width)||!std::isfinite(size.height)
        ||size.width<=0||size.height<=0) {
        reason=rendercore::ParticleCullReason::InvalidViewport; return false;
    }
    auto const w0=system->convertToWorldSpace(ccp(0,0));
    auto const wx=system->convertToWorldSpace(ccp(1,0));
    auto const wy=system->convertToWorldSpace(ccp(0,1));
    rendercore::ParticleCullBasis const basis{w0.x,w0.y,
        static_cast<double>(wx.x)-w0.x,static_cast<double>(wx.y)-w0.y,
        static_cast<double>(wy.x)-w0.x,static_cast<double>(wy.y)-w0.y};
    std::array<double,12> const values{
        basis.originX,basis.originY,basis.xAxisX,basis.xAxisY,basis.yAxisX,basis.yAxisY,
        origin.x,origin.y,static_cast<double>(origin.x)+size.width,
        static_cast<double>(origin.y)+size.height,currentX,currentY
    };
    for(double value:values) if(!std::isfinite(value)) {
        reason=rendercore::ParticleCullReason::InvalidBounds; return false;
    }
    context.values=values;
    context.particleCount=count;
    context.positionMode=static_cast<std::uint8_t>(mode);
    context.valid=true;
    return true;
}

bool particleSystemCompletelyOffscreen(CCParticleSystemQuad* system,std::uint32_t& scanned,rendercore::ParticleCullReason& reason) {
 scanned=0;reason=rendercore::ParticleCullReason::InvalidStorage;
 if(!system)return false;if(system->getBatchNode()){reason=rendercore::ParticleCullReason::Batched;return false;}
 unsigned int const count=system->m_uParticleCount;
 if(count==0){reason=rendercore::ParticleCullReason::Empty;return false;}
 if(!system->m_pParticles||count>system->m_uAllocatedParticles||count>system->getTotalParticles()){reason=rendercore::ParticleCullReason::InvalidStorage;return false;}
 if(g_particleCullSystemBudgetRemaining==0||count>g_particleCullScanBudgetRemaining){reason=rendercore::ParticleCullReason::BudgetExhausted;return false;}
 --g_particleCullSystemBudgetRemaining;
 if(!particleCullHierarchyIsSafe(system,reason))return false;
 auto const positionType=system->getPositionType();rendercore::ParticleCullPositionMode mode{};double currentX=0,currentY=0;
 if(positionType==kCCPositionTypeGrouped)mode=rendercore::ParticleCullPositionMode::Grouped;
 else if(positionType==kCCPositionTypeRelative){mode=rendercore::ParticleCullPositionMode::Relative;currentX=system->getPositionX();currentY=system->getPositionY();}
 else if(positionType==kCCPositionTypeFree){if(system->m_bWorldPosUninitialized){reason=rendercore::ParticleCullReason::UninitializedFreePosition;return false;}mode=rendercore::ParticleCullPositionMode::Free;currentX=system->m_tWorldPos.x;currentY=system->m_tWorldPos.y;}
 else {reason=rendercore::ParticleCullReason::UnsupportedPosition;return false;}
 auto* director=CCDirector::sharedDirector();if(!director){reason=rendercore::ParticleCullReason::MissingDirector;return false;}
 auto const origin=director->getVisibleOrigin();auto const size=director->getVisibleSize();
 if(!std::isfinite(origin.x)||!std::isfinite(origin.y)||!std::isfinite(size.width)||!std::isfinite(size.height)||size.width<=0||size.height<=0){reason=rendercore::ParticleCullReason::InvalidViewport;return false;}
 auto const w0=system->convertToWorldSpace(ccp(0,0));auto const wx=system->convertToWorldSpace(ccp(1,0));auto const wy=system->convertToWorldSpace(ccp(0,1));
 rendercore::ParticleCullBasis const basis{w0.x,w0.y,static_cast<double>(wx.x)-w0.x,static_cast<double>(wx.y)-w0.y,static_cast<double>(wy.x)-w0.x,static_cast<double>(wy.y)-w0.y};
 rendercore::ParticleCullViewport const view{origin.x,origin.y,static_cast<double>(origin.x)+size.width,static_cast<double>(origin.y)+size.height,true};
 if(!std::isfinite(basis.originX)||!std::isfinite(basis.originY)||!std::isfinite(basis.xAxisX)||!std::isfinite(basis.xAxisY)||!std::isfinite(basis.yAxisX)||!std::isfinite(basis.yAxisY)){reason=rendercore::ParticleCullReason::InvalidBounds;return false;}
 auto const* particles=system->m_pParticles;rendercore::ParticleCullBounds bounds;
 for(unsigned int i=0;i<count;++i){auto const& p=particles[i];scanned=i+1;--g_particleCullScanBudgetRemaining;
  if(!bounds.include(p.pos.x,p.pos.y,p.startPos.x,p.startPos.y,p.size,mode,currentX,currentY)){reason=rendercore::ParticleCullReason::InvalidBounds;return false;}
  if(rendercore::shouldProbeParticleCullViewport(scanned)
      &&bounds.intersectsViewport(basis,view,kParticleCullViewportMargin)){
   reason=rendercore::ParticleCullReason::VisibleEarlyExit;return false;
  }
 }
 if(bounds.completelyOutside(basis,view,kParticleCullViewportMargin)){reason=rendercore::ParticleCullReason::Culled;return true;}
 reason=rendercore::ParticleCullReason::VisibleConservativeBounds;return false;
}

bool shaderRtEnabled() {
    return g_cachedShaderRtEnabled && !g_shaderRtFaulted;
}

bool shaderRtDebugEnabled() {
    auto const mod = Mod::get();
    return mod && mod->getSettingValue<bool>("shader-rt-debug");
}

void disableShaderRtAfterFault(char const* reason) {
    if (g_shaderRtFaulted) {
        return;
    }

    g_shaderRtFaulted = true;
    if (auto mod = Mod::get()) {
        // This also changes the visible Geode toggle; the process-wide latch above
        // independently prevents the feature from running again this session.
        mod->setSettingValue<bool>("shader-rt-cap", false);
    }

    log::error(
        "Render shader RT FAIL-SAFE: disabled downscaled render target: {}",
        reason ? reason : "unknown validation failure"
    );
}

// Clamp particle pools before Cocos allocates their backing arrays.
unsigned int limitParticlePool(unsigned int requested) {
    if (!g_cachedLimitParticles) {
        return requested;
    }
    return std::min(requested, g_cachedParticleCap);
}

float readPlatformDisplayRefreshRate() {
#if defined(__ANDROID__)
auto* vm = cocos2d::JniHelper::getJavaVM();
    if (!vm) {
        return 0.f;
    }

    JNIEnv* env = nullptr;
    bool attached = false;
    auto const envStatus = vm->GetEnv(
        reinterpret_cast<void**>(&env), JNI_VERSION_1_6
    );

    if (envStatus == JNI_EDETACHED) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK || !env) {
            return 0.f;
        }
        attached = true;
    }
    else if (envStatus != JNI_OK || !env) {
        return 0.f;
    }

    auto clearException = [&]() {
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            return true;
        }
        return false;
    };

    jclass viewClass = nullptr;
    jobject companion = nullptr;
    jclass companionClass = nullptr;
    jobject view = nullptr;
    jobject display = nullptr;
    jclass displayClass = nullptr;
    float refreshRate = 0.f;

    // Read the active Android Display from the launcher's Cocos surface view.
    // If the launcher's Java class layout changes, fail closed and leave the
    // rendering path untouched.
    do {
        viewClass = env->FindClass(
            "org/cocos2dx/lib/Cocos2dxGLSurfaceView"
        );
        if (!viewClass || clearException()) {
            break;
        }

        auto const companionField = env->GetStaticFieldID(
            viewClass,
            "Companion",
            "Lorg/cocos2dx/lib/Cocos2dxGLSurfaceView$Companion;"
        );
        if (!companionField || clearException()) {
            break;
        }

        companion = env->GetStaticObjectField(viewClass, companionField);
        if (!companion || clearException()) {
            break;
        }

        companionClass = env->GetObjectClass(companion);
        if (!companionClass || clearException()) {
            break;
        }

        auto const getSurfaceView = env->GetMethodID(
            companionClass,
            "getCocos2dxGLSurfaceView",
            "()Lorg/cocos2dx/lib/Cocos2dxGLSurfaceView;"
        );
        if (!getSurfaceView || clearException()) {
            break;
        }

        view = env->CallObjectMethod(companion, getSurfaceView);
        if (!view || clearException()) {
            break;
        }

        auto const getDisplay = env->GetMethodID(
            viewClass, "getDisplay", "()Landroid/view/Display;"
        );
        if (!getDisplay || clearException()) {
            break;
        }

        display = env->CallObjectMethod(view, getDisplay);
        if (!display || clearException()) {
            break;
        }

        displayClass = env->GetObjectClass(display);
        if (!displayClass || clearException()) {
            break;
        }

        auto const getRefreshRate = env->GetMethodID(
            displayClass, "getRefreshRate", "()F"
        );
        if (!getRefreshRate || clearException()) {
            break;
        }

        refreshRate = env->CallFloatMethod(display, getRefreshRate);
        if (clearException()) {
            refreshRate = 0.f;
        }
    } while (false);

    clearException();
    if (displayClass) env->DeleteLocalRef(displayClass);
    if (display) env->DeleteLocalRef(display);
    if (view) env->DeleteLocalRef(view);
    if (companionClass) env->DeleteLocalRef(companionClass);
    if (companion) env->DeleteLocalRef(companion);
    if (viewClass) env->DeleteLocalRef(viewClass);

    if (attached) {
        vm->DetachCurrentThread();
    }

    if (!std::isfinite(refreshRate) || refreshRate < 30.f || refreshRate > 1000.f) {
        return 0.f;
    }
    return refreshRate;
#elif defined(_WIN32)
    DEVMODEW displayMode{};
    displayMode.dmSize = sizeof(displayMode);

    wchar_t const* deviceName = nullptr;
    auto const activeWindow = GetActiveWindow();
    auto const monitor = activeWindow
        ? MonitorFromWindow(activeWindow, MONITOR_DEFAULTTONEAREST)
        : nullptr;
    MONITORINFOEXW monitorInfo{};
    monitorInfo.cbSize = sizeof(monitorInfo);
    if (monitor && GetMonitorInfoW(
        monitor, reinterpret_cast<LPMONITORINFO>(&monitorInfo)
    )) {
        deviceName = monitorInfo.szDevice;
    }

    if (!EnumDisplaySettingsW(deviceName, ENUM_CURRENT_SETTINGS, &displayMode)) {
        return 0.f;
    }

    auto const refreshRate = static_cast<float>(displayMode.dmDisplayFrequency);
    if (!std::isfinite(refreshRate) || refreshRate < 30.f || refreshRate > 1000.f) {
        return 0.f;
    }
    return refreshRate;
#else
    return 0.f;
#endif
}

rendercore::DrawDivideProfile selectedDrawDivideProfile() {
    auto const mod=Mod::get(); if(!mod)return rendercore::DrawDivideProfile::Adaptive;
    auto const selected=mod->getSettingValue<std::string>("draw-divide-profile");
    if(selected=="Hz nativo")return rendercore::DrawDivideProfile::NativeRefresh;
    if(selected=="Fijo 60 FPS")return rendercore::DrawDivideProfile::Fixed60;
    if(selected=="Fijo 45 FPS")return rendercore::DrawDivideProfile::Fixed45;
    if(selected=="Fijo 30 FPS")return rendercore::DrawDivideProfile::Fixed30;
    if(selected=="Fijo 90 FPS")return rendercore::DrawDivideProfile::Fixed90;
    if(selected=="Fijo 120 FPS")return rendercore::DrawDivideProfile::Fixed120;
    if(selected=="Fijo 144 FPS")return rendercore::DrawDivideProfile::Fixed144;
    if(selected=="Fijo 240 FPS")return rendercore::DrawDivideProfile::Fixed240;
    if(selected=="Fijo 360 FPS")return rendercore::DrawDivideProfile::Fixed360;
    if(selected=="Fijo 480 FPS")return rendercore::DrawDivideProfile::Fixed480;
    if(selected=="Personalizado")return rendercore::DrawDivideProfile::Custom;
    return rendercore::DrawDivideProfile::Adaptive;
}
double selectedDrawDivideCustomHz(){
    auto const mod=Mod::get();if(!mod)return 60.0;
    return static_cast<double>(std::clamp<std::int64_t>(mod->getSettingValue<std::int64_t>("draw-divide-custom-hz"),20,1000));
}
void updateDrawDivideTarget(double measuredFps) {
    auto const plan = g_displaySyncPlanner.update(
        measuredFps,
        g_displayRefreshHz,
        selectedDrawDivideProfile(),
        selectedDrawDivideCustomHz()
    );
    if (!plan.valid) {
        g_drawDivideTargetHz = 0.0;
        g_drawDivideTargetAligned = false;
        g_drawDivideEngine.reset();
        return;
    }

    bool const targetChanged =
        std::abs(plan.targetHz - g_drawDivideTargetHz) >= 0.5
        || plan.refreshAligned != g_drawDivideTargetAligned;
    if (targetChanged) {
        g_drawDivideEngine.reset();
        log::info(
            "Render Draw Divide target: {:.2f} scene FPS on {:.2f} Hz display, {} cadence (divisor {})",
            plan.targetHz,
            plan.displayRefreshHz,
            plan.refreshAligned ? "integer-divisor" : "fractional",
            plan.refreshDivisor
        );
    }
    g_drawDivideTargetHz = plan.targetHz;
    g_drawDivideTargetAligned = plan.refreshAligned;
}

void updateDisplayRefreshRate(std::chrono::steady_clock::time_point now) {
    if (g_lastRefreshProbe.time_since_epoch().count() != 0
        && now - g_lastRefreshProbe < std::chrono::seconds(3)) {
        return;
    }

    g_lastRefreshProbe = now;
    auto const detected = static_cast<double>(readPlatformDisplayRefreshRate());

    if (!std::isfinite(detected) || detected < 30.0 || detected > 1000.0) {
        g_displayRefreshHz = 0.0;
        g_displaySyncPlanner.reset();
        g_drawDivideEngine.reset();
        g_drawDivideTargetHz = 0.0;
        g_drawDivideTargetAligned = false;
        return;
    }

    if (std::abs(detected - g_displayRefreshHz) >= 0.1) {
        log::info("Render detected display refresh rate: {:.1f} Hz", detected);
        g_drawDivideEngine.reset();
    }
    g_displayRefreshHz = detected;
}

void updateAdaptiveParticleInterval(unsigned int fps) {
    auto const mod = Mod::get();
    bool const presetStability = mod
        && usesAutomaticPreset()
        && isStabilityMode();
    bool const manualAdaptive = mod
        && !usesAutomaticPreset()
        && mod->getSettingValue<bool>("adaptive-particles");
    bool const enabled = presetStability || manualAdaptive;

    auto const baseline = static_cast<unsigned int>(baseParticleUpdateInterval());
    auto const maximumInterval = 4u;

    if (g_ultraLowDetailActive) {
        g_autoParticleInterval = 4;
        g_governorParticleRelief = false;
        updateEmergencyDecorationRelief(false);
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        g_severeFpsSamples = 0;
        return;
    }

    if (!enabled || g_displayRefreshHz < 30.0 || !PlayLayer::get()) {
        g_autoParticleInterval = baseline;
        g_governorParticleRelief = false;
        updateEmergencyDecorationRelief(false);
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        g_severeFpsSamples = 0;
        return;
    }

    auto const target = g_cachedDrawDivideEnabled && g_drawDivideTargetHz >= 20.0
        ? g_drawDivideTargetHz : g_displayRefreshHz;
    auto const oldInterval = g_autoParticleInterval;
    bool const severeFrame = g_lastFrameMs >= 250.0
        || static_cast<double>(fps) < target * 0.60;

    // React quickly to long stalls, but recover only after sustained stability.
    if (severeFrame) {
        if (g_severeFpsSamples < 255) ++g_severeFpsSamples;
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        g_autoParticleInterval = maximumInterval;

        if (g_emergencyParticleReliefEnabled) {
            if (!g_governorParticleRelief) {
                g_governorParticleRelief = true;
                log::warn(
                    "Render emergency particle relief enabled ({:.1f} ms, {} FPS)",
                    g_lastFrameMs, fps
                );
            }
            // Preserve the main object and its hitbox; only expand the glow-sprite reduction.
            updateEmergencyDecorationRelief(true);
        }
        else {
            g_governorParticleRelief = false;
            updateEmergencyDecorationRelief(false);
        }
    }
    else if (static_cast<double>(fps) < target * 0.90) {
        g_severeFpsSamples = 0;
        if (g_lowFpsSamples < 255) ++g_lowFpsSamples;
        g_stableFpsSamples = 0;
        if (g_lowFpsSamples >= 3) {
            g_autoParticleInterval = std::min(
                maximumInterval,
                std::max(baseline, g_autoParticleInterval) + 1u
            );
            g_lowFpsSamples = 0;
        }
    }
    else if (static_cast<double>(fps) >= target * 0.97) {
        g_lowFpsSamples = 0;
        g_severeFpsSamples = 0;
        if (g_stableFpsSamples < 255) ++g_stableFpsSamples;

        if (g_stableFpsSamples >= 8) {
            if (g_governorParticleRelief) {
                g_governorParticleRelief = false;
                log::info("Render emergency particle relief disabled after recovery");
            }
            if (g_governorGlowRelief) {
                updateEmergencyDecorationRelief(false);
            }
            if (g_autoParticleInterval > baseline) {
                --g_autoParticleInterval;
            }
            g_stableFpsSamples = 0;
        }
    }
    else {
        g_lowFpsSamples = 0;
        g_severeFpsSamples = 0;
        g_stableFpsSamples = 0;
    }

    if (g_governorGlowRelief
        && (!g_emergencyParticleReliefEnabled || !g_cachedReduceObjectGlow)) {
        updateEmergencyDecorationRelief(false);
    }
    if (!g_emergencyParticleReliefEnabled && g_governorParticleRelief) {
        g_governorParticleRelief = false;
    }

    if (oldInterval != g_autoParticleInterval) {
        log::info(
            "Render stability governor: particle interval {} -> {} ({} FPS / {:.0f} Hz)",
            oldInterval, g_autoParticleInterval, fps, target
        );
    }
}

void discardCpuAtlasProbeWindows(std::size_t index) noexcept {
    if (index >= rendercore::kGpuBatchProfileCapacity) return;
    g_cpuBatchPreAtlasTimeWindows[index].discard();
    g_cpuAtlasDrawTimeWindows[index].discard();
    g_cpuAtlasDirtySamples[index] = 0;
    g_cpuAtlasProbeSamples[index] = 0;
}
void captureGpuBatchNodes(PlayLayer* layer) {
    auto const sourceCount = layer && layer->m_batchNodes
        ? static_cast<std::size_t>(layer->m_batchNodes->count())
        : 0u;
    auto const trackedCount = std::min<std::size_t>(
        sourceCount, rendercore::kGpuBatchProfileCapacity
    );

    auto toPixelDimension = [](float value) noexcept -> std::uint32_t {
        if (!std::isfinite(value) || value <= 0.f) return 0;
        auto const bounded = std::min<double>(
            static_cast<double>(value),
            static_cast<double>(std::numeric_limits<std::uint32_t>::max())
        );
        return static_cast<std::uint32_t>(bounded);
    };

    // Preserve original m_batchNodes indices. Inspection is read-only and does
    // not enumerate individual sprites or enter the native draw path.
    for (std::size_t i = 0; i < rendercore::kGpuBatchProfileCapacity; ++i) {
        if (i >= trackedCount) {
            g_gpuBatchProfileNodes[i] = nullptr;
            g_gpuBatchProfileAtlases[i] = nullptr;
            g_gpuBatchMetadata[i] = {};
            discardGpuRegionTimingWindow(g_gpuBatchTimeWindows[i]);
            g_gpuBatchTimeWindows[i].discard();
            g_cpuBatchTimeWindows[i].discard();
            discardCpuAtlasProbeWindows(i);
            continue;
        }

        auto* batch = static_cast<CCSpriteBatchNode*>(
            layer->m_batchNodes->objectAtIndex(static_cast<unsigned int>(i))
        );
        auto* const currentAtlas = batch ? batch->getTextureAtlas() : nullptr;
        if (g_gpuBatchProfileNodes[i] != batch
            || g_gpuBatchProfileAtlases[i] != currentAtlas) {
            // Never combine timings from different batch or atlas instances.
            g_gpuBatchTimeWindows[i].discard();
            g_cpuBatchTimeWindows[i].discard();
            discardCpuAtlasProbeWindows(i);
        }
        g_gpuBatchProfileNodes[i] = batch;
        g_gpuBatchProfileAtlases[i] = currentAtlas;

        rendercore::GpuBatchMetadata metadata{};
        if (batch) {
            metadata.nodeIdentity = reinterpret_cast<std::uintptr_t>(batch);
            metadata.visible = batch->isVisible();
            metadata.childCount = batch->getChildrenCount();

            if (auto* descendants = batch->getDescendants()) {
                metadata.descendantCount = descendants->count();
            }

            if (auto* atlas = batch->m_pobTextureAtlas) {
                metadata.hasAtlas = true;
                metadata.quadCount = atlas->getTotalQuads();
                metadata.atlasCapacity = atlas->getCapacity();
            }

            if (auto* texture = batch->getTexture()) {
                metadata.hasTexture = true;
                metadata.textureName = texture->getName();
                auto const pixelSize = texture->getContentSizeInPixels();
                metadata.textureWidthPixels = toPixelDimension(pixelSize.width);
                metadata.textureHeightPixels = toPixelDimension(pixelSize.height);
            }
        }

        if (!rendercore::sameGpuBatchWorkload(g_gpuBatchMetadata[i], metadata)) {
            // Drop old asynchronous query results as well as the accumulated window:
            // a delayed result must never be attributed to the new batch contents.
            discardGpuRegionTimingWindow(g_gpuBatchTimeWindows[i]);
            g_gpuBatchTimeWindows[i].discard();
            g_cpuBatchTimeWindows[i].discard();
            discardCpuAtlasProbeWindows(i);
        }
        g_gpuBatchMetadata[i] = metadata;
    }

    g_gpuBatchProfileNodeCount = sourceCount;
}

void captureNativeRenderStats(PlayLayer* layer) {
    g_nativeBatchCount = 0;
    g_nativeQuadCount = 0;
    g_nativeTextureCount = 0;
    g_renderCoreCandidateDraws = 0;
    g_renderCoreMergeSavings = 0;
    g_renderCoreBlockers = {};
    g_batchOrderDiagnostics = {};
    if (!layer || !layer->m_batchNodes) return;

    rendercore::BatchPlanner planner;
    rendercore::BatchOrderTrace orderTrace;
    std::array<std::uint32_t, 32> seenTextures{};
    std::size_t seenTextureCount = 0;

    auto const count = layer->m_batchNodes->count();
    for (unsigned int i = 0; i < count; ++i) {
        auto* batch = static_cast<cocos2d::CCSpriteBatchNode*>(
            layer->m_batchNodes->objectAtIndex(i)
        );
        if (!batch || !batch->isVisible() || !batch->m_pobTextureAtlas) continue;

        auto* texture = batch->getTexture();
        auto const textureName = texture ? texture->getName() : 0u;
        auto const quads = batch->m_pobTextureAtlas->getTotalQuads();
        if (quads == 0 || textureName == 0u) continue;

        // Capture Cocos node-level state before two batches may even be
        // considered adjacent merge candidates. Unknown state fails closed.
        auto const transform = batch->nodeToParentTransform();
        auto const vertexZ = batch->getVertexZ();
        auto* parent = batch->getParent();
        auto* shader = batch->getShaderProgram();
        auto* camera = batch->getCamera();
        auto* grid = batch->getGrid();

        // Each CCNode owns a camera object. Compare camera parameters, not
        // object addresses, so equivalent default cameras are not false barriers.
        std::array<float, 9> cameraState{};
        bool cameraStateKnown = false;
        if (camera) {
            float eyeX = 0.f, eyeY = 0.f, eyeZ = 0.f;
            float centerX = 0.f, centerY = 0.f, centerZ = 0.f;
            float upX = 0.f, upY = 0.f, upZ = 0.f;
            camera->getEyeXYZ(&eyeX, &eyeY, &eyeZ);
            camera->getCenterXYZ(&centerX, &centerY, &centerZ);
            camera->getUpXYZ(&upX, &upY, &upZ);
            cameraState = {
                eyeX, eyeY, eyeZ,
                centerX, centerY, centerZ,
                upX, upY, upZ
            };
            cameraStateKnown = std::all_of(
                cameraState.begin(), cameraState.end(),
                [](float value) { return std::isfinite(value); }
            );
        }

        rendercore::RenderStateKey state{};
        state.parentIdentity = reinterpret_cast<std::uintptr_t>(parent);
        state.shaderProgramIdentity = reinterpret_cast<std::uintptr_t>(shader);
        state.cameraState = cameraState;
        state.cameraStateKnown = cameraStateKnown;
        state.gridIdentity = reinterpret_cast<std::uintptr_t>(grid);
        state.transform = {
            transform.a, transform.b, transform.c,
            transform.d, transform.tx, transform.ty
        };
        state.vertexZ = vertexZ;
        state.mergeable = parent != nullptr
            && shader != nullptr
            && grid == nullptr
            && cameraStateKnown
            && std::isfinite(transform.a)
            && std::isfinite(transform.b)
            && std::isfinite(transform.c)
            && std::isfinite(transform.d)
            && std::isfinite(transform.tx)
            && std::isfinite(transform.ty)
            && std::isfinite(vertexZ);

        auto const blend = batch->getBlendFunc();
        rendercore::NativeBatchInput input{
            static_cast<std::int32_t>(batch->getZOrder()),
            textureName,
            static_cast<std::uint16_t>(blend.src),
            static_cast<std::uint16_t>(blend.dst),
            quads,
            state
        };
        if (!planner.append(input)) continue;
        orderTrace.append(
            static_cast<std::uint32_t>(i), input.zOrder,
            state.parentIdentity, state.vertexZ
        );

        ++g_nativeBatchCount;
        g_nativeQuadCount += quads;

        bool alreadySeen = false;
        for (std::size_t j = 0; j < seenTextureCount; ++j) {
            if (seenTextures[j] == textureName) {
                alreadySeen = true;
                break;
            }
        }
        if (!alreadySeen && seenTextureCount < seenTextures.size()) {
            seenTextures[seenTextureCount++] = textureName;
        }
    }

    g_nativeTextureCount = static_cast<std::uint32_t>(seenTextureCount);
    g_renderCoreCandidateDraws =
        static_cast<std::uint32_t>(planner.ranges().size());
    g_renderCoreMergeSavings = planner.mergeSavings();
    g_renderCoreBlockers = planner.blockerCounts();
    g_batchOrderDiagnostics = orderTrace.diagnostics();
}

#if !defined(__APPLE__)
rendercore::TextureOpacityIdentity textureOpacityIdentity(CCTexture2D* texture) noexcept {
    if (!texture) return {};
    return {reinterpret_cast<std::uintptr_t>(texture),texture->m_uID,
        static_cast<std::uint32_t>(texture->getName()),texture->getPixelsWide(),
        texture->getPixelsHigh(),static_cast<std::uint32_t>(texture->getPixelFormat())};
}
bool hasGlExtensionToken(char const* extensions,char const* wanted) noexcept {
    if(!extensions||!wanted||!*wanted) return false;
    auto const length=std::strlen(wanted); auto const* match=extensions;
    while((match=std::strstr(match,wanted))!=nullptr) {
        bool const start=match==extensions||match[-1]==' ';
        char const next=match[length];
        if(start&&(next=='\0'||next==' ')) return true;
        match+=length;
    }
    return false;
}
rendercore::TextureOpacitySamplingState queryTextureOpacitySamplingState(CCTexture2D* texture) noexcept {
    if(!texture||!texture->getName()||texture->hasMipmaps()) return {};
    GLint previous=0; glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    if(previous<0) return {};
    glBindTexture(GL_TEXTURE_2D,texture->getName());
    if(glIsTexture(texture->getName())!=GL_TRUE) {
        glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previous)); return {};
    }
    GLint minFilter=0,magFilter=0,wrapS=0,wrapT=0;
    glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,&minFilter);
    glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&magFilter);
    glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,&wrapS);
    glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,&wrapT);
    auto const* extBytes=glGetString(GL_EXTENSIONS);
    auto const* exts=reinterpret_cast<char const*>(extBytes);
    bool const extKnown=exts!=nullptr;
    auto const* verBytes=glGetString(GL_VERSION);
    auto const* ver=reinterpret_cast<char const*>(verBytes);
    bool const es3=ver&&std::strstr(ver,"OpenGL ES 3")!=nullptr;
    int glMajor=0,glMinor=0;
    if(ver&&!es3) std::sscanf(ver,"%d.%d",&glMajor,&glMinor);
    bool const coreSamplers=es3||glMajor>3||(glMajor==3&&glMinor>=3);
    bool const samplerSupported=!extKnown
        ||hasGlExtensionToken(exts,"GL_ARB_sampler_objects")
        ||hasGlExtensionToken(exts,"GL_OES_sampler_objects")
        ||hasGlExtensionToken(exts,"GL_EXT_sampler_objects")||coreSamplers;
    GLint samplerBinding=1;
    if(extKnown&&samplerSupported) glGetIntegerv(static_cast<GLenum>(0x8919),&samplerBinding);
    bool const anisoSupported=extKnown&&(
        hasGlExtensionToken(exts,"GL_EXT_texture_filter_anisotropic")
        ||hasGlExtensionToken(exts,"GL_ARB_texture_filter_anisotropic"));
    bool anisoKnown=false; GLfloat anisotropy=0.f;
    if(anisoSupported) {
        glGetTexParameterfv(GL_TEXTURE_2D,static_cast<GLenum>(0x84FE),&anisotropy);
        anisoKnown=std::isfinite(anisotropy)&&anisotropy>=1.f;
    }
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previous));
    rendercore::TextureOpacitySamplerParameters p{};
    p.hasMipmaps=texture->hasMipmaps();
    p.minFilter=static_cast<std::uint32_t>(minFilter);
    p.magFilter=static_cast<std::uint32_t>(magFilter);
    p.wrapS=static_cast<std::uint32_t>(wrapS);
    p.wrapT=static_cast<std::uint32_t>(wrapT);
    p.samplerObjectsSupported=samplerSupported;
    p.samplerObjectBound=samplerBinding!=0;
    p.anisotropySupported=anisoSupported;
    p.anisotropyValueKnown=anisoKnown;
    p.anisotropy=anisotropy;
    return rendercore::classifyTextureOpacitySampler(p);
}
void invalidateTextureOpacity(CCTexture2D* texture) noexcept {
    if(texture) g_textureOpacityRegistry.invalidate(
        reinterpret_cast<std::uintptr_t>(texture),texture->m_uID
    );
}
bool exactOverlapAncestorGridKnownAbsent(CCNode* node) noexcept {
    if(!node)return false;
    std::size_t visited=0;
    for(auto* current=node;current;current=current->getParent())
        if(++visited>64||current->getGrid()!=nullptr)return false;
    return visited!=0;
}
rendercore::ExactOverlapBatchIdentity exactOverlapBatchIdentity(CCSpriteBatchNode* batch) noexcept {
    rendercore::ExactOverlapBatchIdentity id{};
    if(!batch)return id;
    auto* atlas=batch->getTextureAtlas();auto* texture=batch->getTexture();
    if(!atlas||atlas->isDirty()||!atlas->m_pQuads||!atlas->m_pIndices
        ||!texture||!texture->getName()||atlas->getTotalQuads()==0)return id;
    id.contextIdentity=currentDrawDivideContextIdentity();
    id.batchAddress=reinterpret_cast<std::uintptr_t>(batch);id.batchObjectId=batch->m_uID;
    id.atlasAddress=reinterpret_cast<std::uintptr_t>(atlas);id.atlasObjectId=atlas->m_uID;
    id.textureAddress=reinterpret_cast<std::uintptr_t>(texture);id.textureObjectId=texture->m_uID;
    id.textureName=static_cast<std::uint32_t>(texture->getName());
    id.quadDataAddress=reinterpret_cast<std::uintptr_t>(atlas->m_pQuads);
    id.indexDataAddress=reinterpret_cast<std::uintptr_t>(atlas->m_pIndices);
    id.totalQuads=static_cast<std::uint32_t>(atlas->getTotalQuads());
    id.atlasCapacity=static_cast<std::uint32_t>(atlas->getCapacity());
    id.vertexVbo=static_cast<std::uint32_t>(atlas->m_pBuffersVBO[0]);
    id.indexVbo=static_cast<std::uint32_t>(atlas->m_pBuffersVBO[1]);
    return id;
}
// Read-only GL snapshot immediately after the original batch draw; only during CAPTURA.
void captureExactOverlapBatchState(CCSpriteBatchNode* batch) noexcept {
    if(!batch||!g_exactOverlapCaptureThisFrame||!g_performanceCaptureEnabled||g_performanceGraphVisible
        ||!g_exactOverlapProofFrameSerial||!Mod::get()
        ||!Mod::get()->getSettingValue<bool>("renderer-shadow-analysis"))return;
    auto const id=exactOverlapBatchIdentity(batch);
    if(!id.valid())return;
    GLint currentProgram=-1,srcRgb=-1,dstRgb=-1,srcAlpha=-1,dstAlpha=-1,eqRgb=-1,eqAlpha=-1;
    std::array<GLboolean,4> mask{GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE};
    glGetIntegerv(static_cast<GLenum>(0x8B8D),&currentProgram);
    glGetIntegerv(static_cast<GLenum>(0x80C9),&srcRgb);
    glGetIntegerv(static_cast<GLenum>(0x80C8),&dstRgb);
    glGetIntegerv(static_cast<GLenum>(0x80CB),&srcAlpha);
    glGetIntegerv(static_cast<GLenum>(0x80CA),&dstAlpha);
    glGetIntegerv(static_cast<GLenum>(0x8009),&eqRgb);
    glGetIntegerv(static_cast<GLenum>(0x883D),&eqAlpha);
    glGetBooleanv(static_cast<GLenum>(0x0C23),mask.data());
    bool known=currentProgram>=0;
    for(GLint v:{srcRgb,dstRgb,srcAlpha,dstAlpha,eqRgb,eqAlpha})known=known&&v>=0;
    auto* nodeProgram=batch->getShaderProgram();
    auto* cache=CCShaderCache::sharedShaderCache();
    auto* stockProgram=cache?cache->programForKey(kCCShader_PositionTextureColor):nullptr;
    rendercore::ExactOverlapShaderBlendParameters blend{};
    blend.queryComplete=known;
    blend.blendingEnabled=glIsEnabled(static_cast<GLenum>(0x0BE2))==GL_TRUE;
    blend.currentProgram=currentProgram>=0?static_cast<std::uint32_t>(currentProgram):0;
    blend.nodeProgram=nodeProgram?static_cast<std::uint32_t>(nodeProgram->getProgram()):0;
    blend.stockProgram=stockProgram?static_cast<std::uint32_t>(stockProgram->getProgram()):0;
    for(std::size_t i=0;i<4;++i)blend.colorWriteMask[i]=mask[i]==GL_TRUE;
    blend.sourceRgb=srcRgb>=0?static_cast<std::uint32_t>(srcRgb):0;
    blend.destinationRgb=dstRgb>=0?static_cast<std::uint32_t>(dstRgb):0;
    blend.sourceAlpha=srcAlpha>=0?static_cast<std::uint32_t>(srcAlpha):0;
    blend.destinationAlpha=dstAlpha>=0?static_cast<std::uint32_t>(dstAlpha):0;
    blend.equationRgb=eqRgb>=0?static_cast<std::uint32_t>(eqRgb):0;
    blend.equationAlpha=eqAlpha>=0?static_cast<std::uint32_t>(eqAlpha):0;
    rendercore::ExactOverlapClipParameters clip{};
    clip.queryComplete=id.contextIdentity!=0;
    clip.ancestorGridKnownAbsent=exactOverlapAncestorGridKnownAbsent(batch);
    clip.stencilEnabled=glIsEnabled(static_cast<GLenum>(0x0B90))==GL_TRUE;
    clip.scissorEnabled=glIsEnabled(static_cast<GLenum>(0x0C11))==GL_TRUE;
    clip.depthEnabled=glIsEnabled(static_cast<GLenum>(0x0B71))==GL_TRUE;
    clip.sampleAlphaToCoverageEnabled=glIsEnabled(static_cast<GLenum>(0x809E))==GL_TRUE;
    clip.sampleCoverageEnabled=glIsEnabled(static_cast<GLenum>(0x80A0))==GL_TRUE;
#if defined(_WIN32)
    clip.alphaTestEnabled=glIsEnabled(static_cast<GLenum>(0x0BC0))==GL_TRUE;
    clip.colorLogicOpEnabled=glIsEnabled(static_cast<GLenum>(0x0BF2))==GL_TRUE;
#else
    clip.alphaTestEnabled=false;clip.colorLogicOpEnabled=false;
#endif
    rendercore::ExactOverlapBatchStateSnapshot snapshot{};
    snapshot.identity=id;snapshot.frameSerial=g_exactOverlapProofFrameSerial;
    snapshot.shaderBlendKnownOpaque=rendercore::provesExactOverlapOpaqueOutput(blend);
    snapshot.clipStateKnownEquivalent=rendercore::provesExactOverlapClipEquivalent(clip);
    snapshot.stableForFrame=true; // Same native draw and Director frame only.
    g_exactOverlapBatchStateRegistry.record(snapshot);
}
void captureExactOverlapDiagnostics(PlayLayer* layer) {
    struct AtlasSpan {
        CCSpriteBatchNode* batch = nullptr;
        CCTextureAtlas* atlas = nullptr;
        rendercore::TextureOpacityProof const* opacityProof = nullptr;
        rendercore::TextureOpacitySamplingState opacitySampling{};
        rendercore::ExactOverlapBatchStateProof batchState{};
        std::uint64_t first = 0;
        std::uint32_t count = 0;
    };

    std::vector<AtlasSpan> spans;
    if (!layer || !layer->m_batchNodes) {
        g_exactOverlapReport = {};
        return;
    }

    auto const batchCount = layer->m_batchNodes->count();
    spans.reserve(batchCount);
    std::uint64_t totalQuads = 0;
    std::uint32_t dirtyAtlases = 0;
    for (unsigned int i = 0; i < batchCount; ++i) {
        auto* batch = static_cast<CCSpriteBatchNode*>(
            layer->m_batchNodes->objectAtIndex(i)
        );
        if (!batch || !batch->isVisible()) continue;
        auto* atlas = batch->getTextureAtlas();
        auto* texture = batch->getTexture();
        if (!atlas || !atlas->m_pQuads || !texture) continue;
        if (atlas->isDirty()) {
            if (dirtyAtlases < std::numeric_limits<std::uint32_t>::max()) ++dirtyAtlases;
            continue;
        }
        auto const count = static_cast<std::uint32_t>(atlas->getTotalQuads());
        if (count == 0) continue;
        auto const identity = textureOpacityIdentity(texture);
        auto const* opacityProof = g_textureOpacityRegistry.find(identity);
        auto const opacitySampling = opacityProof
            ? queryTextureOpacitySamplingState(texture)
            : rendercore::TextureOpacitySamplingState{};
        auto const batchIdentity = exactOverlapBatchIdentity(batch);
        auto const batchState = g_exactOverlapBatchStateRegistry.find(batchIdentity,g_exactOverlapProofFrameSerial);
        spans.push_back({batch,atlas,opacityProof,opacitySampling,batchState,totalQuads,count});
        totalQuads += count;
    }

    if (totalQuads == 0) {
        g_exactOverlapReport = {};
        g_exactOverlapReport.skippedDirtyAtlases = dirtyAtlases;
        return;
    }

    auto const scanCount = std::min<std::uint64_t>(
        totalQuads, kExactOverlapScanBudget
    );
    auto const start = g_exactOverlapScanCursor % totalQuads;
    std::vector<rendercore::ExactOverlapQuadSample> samples;
    samples.reserve(static_cast<std::size_t>(scanCount));

    auto appendRange = [&](std::uint64_t rangeStart, std::uint64_t rangeEnd) {
        for (auto const& span : spans) {
            auto const spanEnd = span.first + span.count;
            auto const first = std::max(rangeStart, span.first);
            auto const last = std::min(rangeEnd, spanEnd);
            if (first >= last) continue;

            for (auto flat = first; flat < last; ++flat) {
                auto const index = static_cast<std::uint32_t>(flat - span.first);
                auto const& quad = span.atlas->m_pQuads[index];
                rendercore::ExactOverlapQuadSample sample{};
                sample.batchIdentity = reinterpret_cast<std::uintptr_t>(span.batch);
                sample.atlasIdentity = reinterpret_cast<std::uintptr_t>(span.atlas);
                sample.drawOrder = index;
                sample.perimeter = {{
                    {quad.tl.vertices.x, quad.tl.vertices.y, quad.tl.vertices.z},
                    {quad.bl.vertices.x, quad.bl.vertices.y, quad.bl.vertices.z},
                    {quad.br.vertices.x, quad.br.vertices.y, quad.br.vertices.z},
                    {quad.tr.vertices.x, quad.tr.vertices.y, quad.tr.vertices.z}
                }};
                sample.vertexAlphaOpaque =
                    quad.tl.colors.a == 255
                    && quad.bl.colors.a == 255
                    && quad.br.colors.a == 255
                    && quad.tr.colors.a == 255;

                // Phase 3 proves only texture-source alpha. The UV bounding box
                // is a conservative superset of the four-corner sampling footprint.
                sample.textureAlphaKnownOpaque = false;
                if (span.opacityProof && sample.vertexAlphaOpaque) {
                    auto const minU = std::min({quad.tl.texCoords.u, quad.bl.texCoords.u,
                        quad.br.texCoords.u, quad.tr.texCoords.u});
                    auto const maxU = std::max({quad.tl.texCoords.u, quad.bl.texCoords.u,
                        quad.br.texCoords.u, quad.tr.texCoords.u});
                    auto const minV = std::min({quad.tl.texCoords.v, quad.bl.texCoords.v,
                        quad.br.texCoords.v, quad.tr.texCoords.v});
                    auto const maxV = std::max({quad.tl.texCoords.v, quad.bl.texCoords.v,
                        quad.br.texCoords.v, quad.tr.texCoords.v});
                    sample.textureAlphaKnownOpaque = span.opacityProof->regionOpaque(
                        {minU,maxU,minV,maxV}, span.opacitySampling
                    );
                }
                sample.shaderBlendKnownOpaque = span.batchState.shaderBlendKnownOpaque;
                sample.clipStateKnownEquivalent = span.batchState.clipStateKnownEquivalent;
                sample.stableForFrame = span.batchState.stableForFrame;
                samples.push_back(sample);
            }
        }
    };

    auto const firstSegment = std::min(scanCount, totalQuads - start);
    appendRange(start, start + firstSegment);
    if (firstSegment < scanCount) {
        appendRange(0, scanCount - firstSegment);
    }

    g_exactOverlapReport = rendercore::analyzeExactOverlapQuads(
        samples, totalQuads, dirtyAtlases, totalQuads > scanCount
    );
    g_exactOverlapScanCursor = totalQuads > scanCount
        ? (start + scanCount) % totalQuads : 0;
}
#endif
void recordPerformanceSample() {
    auto const gpuScene = g_gpuTimeWindow.consume();
    auto const moveActions = g_moveActionsWindow.consume();
    auto const rotationActions = g_rotationActionsWindow.consume();
    std::array<rendercore::GpuTimeWindowResult, rendercore::kGpuBatchProfileCapacity> gpuBatches{};
    std::array<rendercore::CpuPhaseWindowResult, rendercore::kGpuBatchProfileCapacity> cpuBatches{};
    std::array<rendercore::CpuPhaseWindowResult, rendercore::kGpuBatchProfileCapacity> preAtlasBatches{};
    std::array<rendercore::CpuPhaseWindowResult, rendercore::kGpuBatchProfileCapacity> atlasDrawBatches{};
    for (std::size_t i = 0; i < gpuBatches.size(); ++i) {
        gpuBatches[i] = g_gpuBatchTimeWindows[i].consume();
        cpuBatches[i] = g_cpuBatchTimeWindows[i].consume();
        preAtlasBatches[i] = g_cpuBatchPreAtlasTimeWindows[i].consume();
        atlasDrawBatches[i] = g_cpuAtlasDrawTimeWindows[i].consume();
    }
    auto const gpuParticle = g_gpuParticleTimeWindow.consume();
    auto const gpuShader = g_gpuShaderTimeWindow.consume();
    auto const visibility = g_visibilityTimeWindow.consume();
    auto const visibilityPre = g_visibilityPreWindow.consume();
    auto const visibilityEnter = g_visibilityEnterWindow.consume();
    auto const visibilityArea = g_visibilityAreaWindow.consume();
    auto const visibilityParticle = g_visibilityParticleWindow.consume();
    auto const visibilityOther = g_visibilityOtherWindow.consume();
    g_visibilityMs = visibility.averageMilliseconds; 
    auto const particleCullCpu = g_particleCullCpuWindow.consume();

    auto* layer = PlayLayer::get();
    std::uint32_t objectCount = 0;
    double levelPercent = -1.0;
    if (layer && layer->m_objects) {
        objectCount = static_cast<std::uint32_t>(layer->m_objects->count());
    }
    if (layer && layer->m_level) {
        auto const currentPercent = layer->getCurrentPercent();
        if (std::isfinite(currentPercent)) {
            levelPercent = std::clamp(
                static_cast<double>(currentPercent), 0.0, 100.0
            );
        }
    }

    PerformanceSample sample{};
    sample.fps = g_measuredFps;
    sample.frameMs = g_lastFrameMs;
    sample.objectCount = objectCount;
    sample.levelPercent = levelPercent;
    sample.visibilityMs = visibility.averageMilliseconds;
    sample.visibilityPeakMs = visibility.peakMilliseconds;
    sample.visibilityCalls = visibility.sampleCount;
    sample.visibilityPreMs = visibilityPre.averageMilliseconds;
    sample.visibilityPreCalls = visibilityPre.sampleCount;
    sample.visibilityEnterMs = visibilityEnter.averageMilliseconds;
    sample.visibilityEnterCalls = visibilityEnter.sampleCount;
    sample.visibilityAreaMs = visibilityArea.averageMilliseconds;
    sample.visibilityAreaCalls = visibilityArea.sampleCount;
    sample.visibilityParticleMs = visibilityParticle.averageMilliseconds;
    sample.visibilityParticleCalls = visibilityParticle.sampleCount;
    sample.visibilityOtherMs = visibilityOther.averageMilliseconds;
    sample.visibilityOtherCalls = visibilityOther.sampleCount;
    sample.moveActionsMs = moveActions.averageMilliseconds;
    sample.moveActionsPeakMs = moveActions.peakMilliseconds;
    sample.moveActionsCalls = moveActions.sampleCount;
    sample.rotationActionsMs = rotationActions.averageMilliseconds;
    sample.rotationActionsPeakMs = rotationActions.peakMilliseconds;
    sample.rotationActionsCalls = rotationActions.sampleCount;
    sample.particleUpdates = g_particleUpdatesPerSecond;
    sample.particleDraws = g_particleDrawsPerSecond;
    sample.particleCullChecks = g_particleCullChecks;
    sample.particleCullSkipped = g_particleCullSkipped;
    sample.particleCullScannedParticles = g_particleCullScannedParticles;
    sample.particleCullBudgetExhausted = g_particleCullBudgetExhausted;
    sample.particleCullCpuMs = particleCullCpu.averageMilliseconds;
    sample.particleCullCpuPeakMs = particleCullCpu.peakMilliseconds;
    sample.particleCullCpuCalls = particleCullCpu.sampleCount;
    sample.particleCullReasons = g_particleCullDiagnostics.counts();
    sample.particleCullReasonTotal = g_particleCullDiagnostics.total();
    sample.particleCullTopReason = g_particleCullDiagnostics.dominantReason();
    sample.particleCullTopReasonCount = g_particleCullDiagnostics.dominantCount();
    sample.captureFramesInInterval = g_captureFramesSinceSample;
    sample.captureGameplayFrames = g_captureTotalGameplayFrames;
    sample.cullEnabled = g_cachedCullOffscreenParticles;
    g_captureFramesSinceSample = 0;
    g_particleCullChecks = 0;
    g_particleCullSkipped = 0;
    g_particleCullScannedParticles = 0;
    g_particleCullBudgetExhausted = 0;
    sample.objectGlowsHidden = g_optimizedObjectGlowCount;
    sample.nativeBatchCount = g_nativeBatchCount;
    sample.nativeQuadCount = g_nativeQuadCount;
    sample.nativeTextureCount = g_nativeTextureCount;
    sample.renderCoreCandidateDraws = g_renderCoreCandidateDraws;
    sample.renderCoreMergeSavings = g_renderCoreMergeSavings;
    sample.renderCoreBlockers = g_renderCoreBlockers;
    sample.batchOrder = g_batchOrderDiagnostics;
    sample.gpuFrameMs = gpuScene.averageMilliseconds;
    sample.gpuSampleCount = gpuScene.sampleCount;
    sample.gpuBatchProfileNodeCount = static_cast<std::uint32_t>(
        g_gpuBatchProfileNodeCount
    );
    sample.gpuBatchMetadata = g_gpuBatchMetadata;
    for (std::size_t i = 0; i < gpuBatches.size(); ++i) {
        sample.gpuBatchMs[i] = gpuBatches[i].averageMilliseconds;
        sample.gpuBatchSampleCounts[i] = gpuBatches[i].sampleCount;
        sample.cpuBatchMs[i] = cpuBatches[i].averageMilliseconds;
        sample.cpuBatchSampleCounts[i] = cpuBatches[i].sampleCount;
        sample.cpuBatchPreAtlasMs[i] = preAtlasBatches[i].averageMilliseconds;
        sample.cpuBatchPreAtlasSampleCounts[i] = preAtlasBatches[i].sampleCount;
        sample.cpuAtlasDrawMs[i] = atlasDrawBatches[i].averageMilliseconds;
        sample.cpuAtlasDrawSampleCounts[i] = atlasDrawBatches[i].sampleCount;
        sample.cpuAtlasDirtySamples[i] = g_cpuAtlasDirtySamples[i];
        sample.cpuAtlasProbeSamples[i] = g_cpuAtlasProbeSamples[i];
        g_cpuAtlasDirtySamples[i] = 0;
        g_cpuAtlasProbeSamples[i] = 0;
    }
    sample.gpuParticleMs = gpuParticle.averageMilliseconds;
    sample.gpuParticleSampleCount = gpuParticle.sampleCount;
    sample.gpuShaderMs = gpuShader.averageMilliseconds;
    sample.gpuShaderSampleCount = gpuShader.sampleCount;
    sample.paused = g_gameplayPaused;

    g_performanceSamples[g_performanceSampleWrite] = sample;
    g_performanceSampleWrite =
        (g_performanceSampleWrite + 1) % kPerformanceSampleCapacity;
    g_performanceSampleCount = std::min(
        g_performanceSampleCount + 1, kPerformanceSampleCapacity
    );
}
void updateFpsCounter(
    CCDirector* director,
    std::chrono::steady_clock::time_point now,
    double frameMs
) {
    if (!director) return;

    updateDisplayRefreshRate(now);
    if (g_displayRefreshHz >= 30.0 && g_drawDivideTargetHz <= 0.0) {
        updateDrawDivideTarget(0.0);
    }
    if (std::isfinite(frameMs) && frameMs > 0.0) {
        g_lastFrameMs = frameMs;
        g_worstFrameMs = std::max(g_worstFrameMs, frameMs);
        g_sessionPeakFrameMs = std::max(g_sessionPeakFrameMs, frameMs);
    }

    // FPS reports full scene presentations; TPS below reports native gameplay loop calls.
    auto const currentFrame = g_sceneDrawFrames;
    if (!g_fpsSampleReady) {
        g_lastDirectorFrame = currentFrame;
        g_lastGameplayLoopCalls = g_gameplayLoopCalls;
        g_lastFpsSample = now;
        g_fpsSampleReady = true;
        return;
    }

    auto const elapsed =
        std::chrono::duration<double>(now - g_lastFpsSample).count();
    if (elapsed >= 0.5) {
        auto const frameDelta = currentFrame - g_lastDirectorFrame;
        g_measuredFps = elapsed > 0.0
            ? static_cast<double>(frameDelta) / elapsed : 0.0;
        updateDrawDivideTarget(g_measuredFps);
        auto const logicDelta = g_gameplayLoopCalls - g_lastGameplayLoopCalls;
        g_measuredTps = elapsed > 0.0
            ? static_cast<double>(logicDelta) / elapsed : 0.0;
        g_averageFrameMs = frameDelta > 0
            ? elapsed * 1000.0 / static_cast<double>(frameDelta)
            : g_lastFrameMs;

        g_particleUpdatesPerSecond = static_cast<std::uint32_t>(
            std::lround(static_cast<double>(g_particleUpdateCalls) / elapsed)
        );
        g_particleDrawsPerSecond = static_cast<std::uint32_t>(
            std::lround(static_cast<double>(g_particleDrawCalls) / elapsed)
        );
        g_particleUpdateCalls = 0;
        g_particleDrawCalls = 0;

        refreshRuntimeSettings();
        updateAdaptiveParticleInterval(static_cast<unsigned int>(
            std::clamp(std::lround(g_measuredFps), 0L, 1000L)
        ));
        if (g_performanceCaptureEnabled && !g_performanceGraphVisible
            && PlayLayer::get() && !LevelEditorLayer::get()
            && !g_gameplayPaused && !g_pauseMenuActive) {
            captureGpuBatchNodes(PlayLayer::get());
            if (Mod::get()
                && Mod::get()->getSettingValue<bool>("renderer-shadow-analysis")) {
                captureNativeRenderStats(PlayLayer::get());
#if !defined(__APPLE__)
                captureExactOverlapDiagnostics(PlayLayer::get());
#endif
            }
            recordPerformanceSample();
        }
        updatePerformanceGraph();

        if (g_fpsLabel) {
            char text[160] = {};
            if (g_displayRefreshHz >= 30.0) {
                std::snprintf(
                    text, sizeof(text),
                    "FPS %.1f | TPS %.1f | DISPLAY %.1fHz | %.1fms",
                    g_measuredFps, g_measuredTps, g_displayRefreshHz, g_lastFrameMs
                );
            }
            else {
                std::snprintf(
                    text, sizeof(text),
                    "FPS %.1f | TPS %.1f | DISPLAY -- | %.1fms",
                    g_measuredFps, g_measuredTps, g_lastFrameMs
                );
            }
            g_fpsLabel->setString(text);
        }

        if (g_deviceLabel) {
            auto const deviceName = deviceDisplayName();
            auto const tierName = selectedDeviceTier();
            auto const modeName = performanceModeDisplayName();
            auto const modVersion = Mod::get()->getVersion().toVString();
            char deviceText[224] = {};
            std::snprintf(
                deviceText, sizeof(deviceText),
                "TESTER %s | %s | %s | %s | ULDM %s",
                modVersion.c_str(), deviceName.c_str(), tierName.c_str(),
                modeName.c_str(), g_ultraLowDetailActive ? "ON" : "OFF"
            );
            g_deviceLabel->setString(deviceText);
        }

        g_lastDirectorFrame = currentFrame;
        g_lastGameplayLoopCalls = g_gameplayLoopCalls;
        g_lastFpsSample = now;
        g_worstFrameMs = 0.0;
    }

}

bool finiteSize(CCSize const& size) {
    return std::isfinite(size.width)
        && std::isfinite(size.height)
        && size.width > 0.f
        && size.height > 0.f;
}

// CCMenuItemLabel's target/selector factory is not linked on iOS 2.2091.
// A plain CCMenuItem factory is exported inline on iOS; attach the label as
// a child and provide its hitbox explicitly to keep these controls functional.
CCMenuItem* createRenderLabelMenuItem(
    CCNode* label,
    CCObject* target,
    SEL_MenuHandler selector
) {
    if (!label) return nullptr;
    auto const labelSize = label->getContentSize();
    auto const width = labelSize.width * std::abs(label->getScaleX());
    auto const height = labelSize.height * std::abs(label->getScaleY());
    if (!finiteSize(labelSize) || !std::isfinite(width) || !std::isfinite(height)
        || width <= 0.f || height <= 0.f) {
        return nullptr;
    }

    auto* item = CCMenuItem::create(target, selector);
    if (!item) return nullptr;
    auto const hitbox = CCSizeMake(width + 14.f, height + 10.f);
    item->setContentSize(hitbox);
    item->setAnchorPoint({0.5f, 0.5f});
    label->setAnchorPoint({0.5f, 0.5f});
    label->setPosition({hitbox.width * 0.5f, hitbox.height * 0.5f});
    item->addChild(label);
    return item;
}


void addPauseDiagnostics(PauseLayer* layer) {
    if (!layer || !g_showPauseDiagnostics) return;
    auto* director = CCDirector::sharedDirector();
    if (!director) return;

    // Avoid duplicate panels if the pause layer receives another enter event.
    if (layer->getChildByID("render-pause-diagnostics")) return;

    auto const size = director->getWinSize();
    char text[640] = {};
    auto const pauseState = g_autoPauseTriggered
        ? "LAG CRITICAL - AUTO PAUSED"
        : (g_autoPauseOnCriticalLag ? "ARMED" : "OFF");
    auto const uldmState = g_ultraLowDetailActive
        ? "ON (native High Detail)"
        : (g_ultraLowDetailSkippedPlatformer ? "SKIPPED (platformer)" : "OFF");
    auto const shaderState = g_cachedShaderRtEnabled ? "ON" : "OFF";

    if (g_displayRefreshHz >= 30.0) {
        std::snprintf(
            text, sizeof(text),
            "RENDER DEBUG | %s\n"
            "FPS %.1f | DISPLAY %.1f Hz | LAST %.1f ms\n"
            "AVG %.1f ms | PEAK %.1f ms | DROP %.0f ms (LIMIT %d ms)\n"
            "ULDM %s | PARTICLES U:%u/s D:%u/s | SHADER RT %s",
            pauseState, g_measuredFps, g_displayRefreshHz, g_lastFrameMs,
            g_averageFrameMs, g_worstFrameMs, g_autoPauseFrameMs,
            g_criticalLagThresholdMs,
            uldmState, g_particleUpdatesPerSecond,
            g_particleDrawsPerSecond, shaderState
        );
    }
    else {
        std::snprintf(
            text, sizeof(text),
            "RENDER DEBUG | %s\n"
            "FPS %.1f | DISPLAY -- | LAST %.1f ms\n"
            "AVG %.1f ms | PEAK %.1f ms | DROP %.0f ms (LIMIT %d ms)\n"
            "ULDM %s | PARTICLES U:%u/s D:%u/s | SHADER RT %s",
            pauseState, g_measuredFps, g_lastFrameMs,
            g_averageFrameMs, g_worstFrameMs, g_autoPauseFrameMs,
            g_criticalLagThresholdMs,
            uldmState, g_particleUpdatesPerSecond,
            g_particleDrawsPerSecond, shaderState
        );
    }

    auto label = CCLabelBMFont::create(text, "chatFont.fnt");
    if (!label) return;
    label->setAnchorPoint({0.5f, 0.f});
    label->setPosition({size.width * 0.5f, size.height * 0.06f});
    label->setScale(0.22f);
    label->setOpacity(245);
    label->setColor({175, 215, 255});
    label->setID("render-pause-diagnostics");
    layer->addChild(label, 100000);
}



void resetPerformanceCaptureData() {
    g_performanceSamples.fill(PerformanceSample{});
    g_performanceSampleWrite = 0;
    g_performanceSampleCount = 0;
    g_visibilityTimeWindow.discard();
    g_visibilityPreWindow.discard();
    g_visibilityEnterWindow.discard();
    g_visibilityAreaWindow.discard();
    g_visibilityParticleWindow.discard();
    g_visibilityOtherWindow.discard();
    g_visibilityBreakdownDepth = 0;
    g_visibilityPreCallMs = 0.0;
    g_visibilityEnterCallMs = 0.0;
    g_visibilityAreaCallMs = 0.0;
    g_visibilityParticleCallMs = 0.0;
    g_visibilityMs = 0.0;
    g_moveActionsWindow.discard();
    g_rotationActionsWindow.discard();
    g_particleCullCpuWindow.discard();
    g_particleCullDiagnostics.reset();
    g_captureFramesSinceSample = 0;
    g_captureTotalGameplayFrames = 0;
    g_particleCullChecks = 0;
    g_particleCullSkipped = 0;
    g_particleCullScannedParticles = 0;
    g_particleCullBudgetExhausted = 0;
    g_particleUpdateCalls = 0;
    g_particleDrawCalls = 0;
    g_particleUpdatesPerSecond = 0;
    g_particleDrawsPerSecond = 0;
    g_nativeBatchCount = 0;
    g_nativeQuadCount = 0;
    g_nativeTextureCount = 0;
    g_renderCoreCandidateDraws = 0;
    g_renderCoreMergeSavings = 0;
    g_renderCoreBlockers = {};
    g_batchOrderDiagnostics = {};
    discardGpuTimingWindows();
    for (std::size_t i = 0; i < rendercore::kGpuBatchProfileCapacity; ++i) {
        g_cpuBatchTimeWindows[i].discard();
        discardCpuAtlasProbeWindows(i);
    }
    g_gpuBatchProfileNodes.fill(nullptr);
    g_gpuBatchProfileAtlases.fill(nullptr);
    g_gpuBatchProbeNode = nullptr;
#if !defined(__APPLE__)
    g_gpuBatchProbeAtlas = nullptr;
    g_activeBatchAtlasProbe = nullptr;
    g_batchProbeStart = {};
    g_batchAtlasProbeAttemptedThisFrame = false;
#endif
    g_gpuBatchMetadata.fill({});
    g_gpuBatchProfileNodeCount = 0;
    g_gpuCaptureFrameCounter = 0;
    g_gpuBatchProbeSequence = 0;
    g_gpuCaptureThisFrame = false;
    g_exactOverlapCaptureThisFrame = false;
    g_gpuMeasureWholeSceneThisFrame = false;
    g_gpuBatchProbeTarget = 0;
    g_gpuBatchProbeAttemptedThisFrame = false;
    g_gpuParticleTimerAttemptedThisFrame = false;
    g_gpuShaderTimerAttemptedThisFrame = false;
    g_gpuTimerResetPending = true;
}

void togglePerformanceCapture() {
    if (g_performanceCaptureEnabled) {
        if (g_captureFramesSinceSample > 0) recordPerformanceSample();
        g_performanceCaptureEnabled = false;
#if !defined(__APPLE__)
        log::info(
            "Render exact-overlap diagnostics: scanned {}/{} clean quads; {} exact geometry groups; {} earlier quads have a later identical quad; {} proven safe (no culling active); blockers vertex-alpha {}, texture-alpha {}, shader/blend {}, clip {}, dynamic {}; truncated={}, unscanned={}, dirty atlases {}",
            g_exactOverlapReport.scannedQuads,
            g_exactOverlapReport.availableQuads,
            g_exactOverlapReport.duplicateGroups,
            g_exactOverlapReport.geometryHiddenQuads,
            g_exactOverlapReport.safeHiddenQuads,
            g_exactOverlapReport.blockedVertexAlpha,
            g_exactOverlapReport.blockedTextureAlpha,
            g_exactOverlapReport.blockedShaderBlend,
            g_exactOverlapReport.blockedClipState,
            g_exactOverlapReport.blockedDynamicState,
            g_exactOverlapReport.scanTruncated,
            g_exactOverlapReport.unscannedQuads,
            g_exactOverlapReport.skippedDirtyAtlases
        );
#endif
        g_gpuTimerResetPending = true;
    }
    else {
        resetPerformanceCaptureData();
#if !defined(__APPLE__)
        g_exactOverlapReport = {};
        g_exactOverlapScanCursor = 0;
#endif
        g_performanceCaptureEnabled = true;
    }
    updatePerformanceGraph();
}

void closePerformanceGraph() {
    dismissFpsExtremesOverlay();
    if (g_performanceGraphPanel) {
        g_performanceGraphPanel->removeFromParentAndCleanup(true);
    }
    g_performanceGraphPanel = nullptr;
    g_fpsGraphNode = nullptr;
    g_frameTimeGraphNode = nullptr;
    g_performanceGraphPrimary = nullptr;
    g_performanceGraphSecondary = nullptr;
    g_performanceGraphMetrics = nullptr;
    g_performanceGraphVisibility = nullptr;
    g_performanceGraphParticleCull = nullptr;
    g_performanceGraphDiagnostics = nullptr;
    g_performanceGraphBlockers = nullptr;
    g_performanceGraphOrderSummary = nullptr;
    g_performanceGraphOrderFirst = nullptr;
    g_performanceGraphOrderSecond = nullptr;
    g_performanceGraphGles = nullptr;
    g_performanceGraphCaptureLabel = nullptr;
    g_performanceGraphVisible = false;
    g_performanceGraphOwner = nullptr;
}

void setPerformanceGraphLabel(
    CCLabelBMFont* label,
    char const* value,
    float preferredScale
) {
    if (!label || !value) {
        return;
    }

    // BMFont content width is unscaled. Refit after each text update so
    // dynamic FPS / GLES / batch strings remain readable without clipping.
    label->setString(value);
    auto* parent = label->getParent();
    auto const parentWidth = parent ? parent->getContentSize().width : 0.f;
    auto const contentWidth = label->getContentSize().width;
    auto const availableWidth = std::max(1.f, parentWidth - 28.f);

    float fittedScale = preferredScale;
    if (std::isfinite(contentWidth) && contentWidth > 0.f
        && std::isfinite(availableWidth)) {
        fittedScale = std::min(preferredScale, availableWidth / contentWidth);
    }

    if (!std::isfinite(fittedScale) || fittedScale <= 0.f) {
        fittedScale = preferredScale;
    }
    label->setScale(fittedScale);
}

void updatePerformanceGraph() {
    if (!g_performanceGraphVisible || !g_performanceGraphPanel
        || !g_fpsGraphNode || !g_frameTimeGraphNode) return;

    auto const targetHz = g_displayRefreshHz >= 30.0
        ? g_displayRefreshHz : 60.0;
    auto const count = std::min(
        g_performanceSampleCount, kPerformanceSampleCapacity
    );
    auto const first = (
        g_performanceSampleWrite + kPerformanceSampleCapacity - count
    ) % kPerformanceSampleCapacity;

    char primary[192] = {};
    char secondary[128] = {};
    char metrics[512] = {};
    PerformanceSample latest{};
    if (count > 0) {
        latest = g_performanceSamples[
            (g_performanceSampleWrite + kPerformanceSampleCapacity - 1)
                % kPerformanceSampleCapacity
        ];
    }

    std::snprintf(
        primary, sizeof(primary),
        "FPS %.1f | TPS %.1f | Hz %.0f | FRAME %.1f ms | OBJ %u | PEAK %.1f ms",
        latest.fps, g_measuredTps, targetHz, latest.frameMs, latest.objectCount,
        g_sessionPeakFrameMs
    );
    std::snprintf(
        secondary, sizeof(secondary),
        "B:%u CORE:%u SAVE:%u | Q:%u | TEX:%u | GLOW:%u",
        latest.nativeBatchCount, latest.renderCoreCandidateDraws,
        latest.renderCoreMergeSavings, latest.nativeQuadCount,
        latest.nativeTextureCount, latest.objectGlowsHidden
    );
    char sceneGpu[32] = "--";
    char batchGpu[512] = {};
    char particleGpu[32] = "--";
    char shaderGpu[32] = "--";
    if (latest.gpuSampleCount > 0) {
        std::snprintf(sceneGpu, sizeof(sceneGpu), "%.1f/%u",
            latest.gpuFrameMs, latest.gpuSampleCount);
    }
    auto const trackedBatchCount = std::min<std::size_t>(
        latest.gpuBatchProfileNodeCount, rendercore::kGpuBatchProfileCapacity
    );
    std::array<double, rendercore::kGpuBatchProfileCapacity> batchWeightedMs{};
    std::array<std::uint64_t, rendercore::kGpuBatchProfileCapacity> batchSamples{};
    std::array<double, rendercore::kGpuBatchProfileCapacity> batchCpuWeightedMs{};
    std::array<std::uint64_t, rendercore::kGpuBatchProfileCapacity> batchCpuSamples{};
    std::array<double, rendercore::kGpuBatchProfileCapacity> batchPreAtlasWeightedMs{};
    std::array<std::uint64_t, rendercore::kGpuBatchProfileCapacity> batchPreAtlasSamples{};
    std::array<double, rendercore::kGpuBatchProfileCapacity> batchAtlasDrawWeightedMs{};
    std::array<std::uint64_t, rendercore::kGpuBatchProfileCapacity> batchAtlasDrawSamples{};
    std::array<std::uint64_t, rendercore::kGpuBatchProfileCapacity> batchAtlasDirtySamples{};
    std::array<std::uint64_t, rendercore::kGpuBatchProfileCapacity> batchAtlasProbeSamples{};
    // Aggregate retained gameplay history; a 0.5 s interval is too short
    // to produce a sample for every batch when the list contains 112 entries.
    for (std::size_t sampleOffset = 0; sampleOffset < count; ++sampleOffset) {
        auto const sampleIndex = (first + sampleOffset) % kPerformanceSampleCapacity;
        auto const& historical = g_performanceSamples[sampleIndex];
        auto const historicalBatchCount = std::min<std::size_t>(
            historical.gpuBatchProfileNodeCount,
            rendercore::kGpuBatchProfileCapacity
        );
        for (std::size_t i = 0; i < historicalBatchCount; ++i) {
            if (!rendercore::sameGpuBatchWorkload(
                    historical.gpuBatchMetadata[i], latest.gpuBatchMetadata[i]
                )) {
                continue;
            }
            auto const cpuSamples = historical.cpuBatchSampleCounts[i];
            auto const cpuMilliseconds = historical.cpuBatchMs[i];
            if (cpuSamples > 0 && std::isfinite(cpuMilliseconds)
                && cpuMilliseconds > 0.0) {
                batchCpuWeightedMs[i] += cpuMilliseconds * static_cast<double>(cpuSamples);
                batchCpuSamples[i] += cpuSamples;
            }
            auto const preSamples = historical.cpuBatchPreAtlasSampleCounts[i];
            auto const preMilliseconds = historical.cpuBatchPreAtlasMs[i];
            if (preSamples > 0 && std::isfinite(preMilliseconds) && preMilliseconds > 0.0) {
                batchPreAtlasWeightedMs[i] += preMilliseconds * static_cast<double>(preSamples);
                batchPreAtlasSamples[i] += preSamples;
            }
            auto const atlasSamples = historical.cpuAtlasDrawSampleCounts[i];
            auto const atlasMilliseconds = historical.cpuAtlasDrawMs[i];
            if (atlasSamples > 0 && std::isfinite(atlasMilliseconds) && atlasMilliseconds > 0.0) {
                batchAtlasDrawWeightedMs[i] += atlasMilliseconds * static_cast<double>(atlasSamples);
                batchAtlasDrawSamples[i] += atlasSamples;
            }
            batchAtlasDirtySamples[i] += historical.cpuAtlasDirtySamples[i];
            batchAtlasProbeSamples[i] += historical.cpuAtlasProbeSamples[i];
            auto const samples = historical.gpuBatchSampleCounts[i];
            auto const milliseconds = historical.gpuBatchMs[i];
            if (samples == 0 || !std::isfinite(milliseconds) || milliseconds <= 0.0)
                continue;
            batchWeightedMs[i] += milliseconds * static_cast<double>(samples);
            batchSamples[i] += samples;
        }
    }

    rendercore::TopScoreSelector<std::size_t, 4> hottestBatches;
    for (std::size_t i = 0; i < trackedBatchCount; ++i) {
        if (batchSamples[i] == 0) continue;
        hottestBatches.insert(
            i, batchWeightedMs[i] / static_cast<double>(batchSamples[i])
        );
    }
    hottestBatches.sortDescending();

    std::size_t batchGpuOffset = 0;
    for (std::size_t rank = 0; rank < hottestBatches.size(); ++rank) {
        if (batchGpuOffset >= sizeof(batchGpu) - 1) break;
        auto const& entry = hottestBatches.at(rank);
        auto const index = entry.value;
        auto const averageMs = batchWeightedMs[index]
            / static_cast<double>(batchSamples[index]);
        int written = std::snprintf(
            batchGpu + batchGpuOffset, sizeof(batchGpu) - batchGpuOffset,
            "%sB%zu:%.2f/%llu",
            rank == 0 ? "HOT " : " ",
            index, averageMs,
            static_cast<unsigned long long>(batchSamples[index])
        );
        if (written <= 0) break;
        batchGpuOffset = std::min(
            sizeof(batchGpu) - 1,
            batchGpuOffset + static_cast<std::size_t>(written)
        );
    }
    if (hottestBatches.size() == 0) {
        std::snprintf(batchGpu, sizeof(batchGpu), "BATCH N/D");
    }
    else if (latest.gpuBatchProfileNodeCount > trackedBatchCount
        && batchGpuOffset < sizeof(batchGpu) - 1) {
        std::snprintf(
            batchGpu + batchGpuOffset, sizeof(batchGpu) - batchGpuOffset,
            " +%u", latest.gpuBatchProfileNodeCount
                - static_cast<std::uint32_t>(trackedBatchCount)
        );
    }
    // Show read-only metadata for the two hottest original batch indices.
    for (std::size_t rank = 0; rank < std::min<std::size_t>(2, hottestBatches.size()); ++rank) {
        auto const index = hottestBatches.at(rank).value;
        auto const& metadata = latest.gpuBatchMetadata[index];
        if (metadata.nodeIdentity == 0 || batchGpuOffset >= sizeof(batchGpu) - 1) {
            continue;
        }
        auto const written = std::snprintf(
            batchGpu + batchGpuOffset, sizeof(batchGpu) - batchGpuOffset,
            " | B%zu Q%u/%u C%u D%u T%ux%u V%c",
            index, metadata.quadCount, metadata.atlasCapacity,
            metadata.childCount, metadata.descendantCount,
            metadata.textureWidthPixels, metadata.textureHeightPixels,
            metadata.visible ? 'Y' : 'N'
        );
        if (written <= 0) break;
        batchGpuOffset = std::min(
            sizeof(batchGpu) - 1,
            batchGpuOffset + static_cast<std::size_t>(written)
        );
    }
    rendercore::TopScoreSelector<std::size_t, 1> longestCpuBatch;
    for (std::size_t i = 0; i < trackedBatchCount; ++i) {
        if (batchCpuSamples[i] == 0) continue;
        longestCpuBatch.insert(i, batchCpuWeightedMs[i] / static_cast<double>(batchCpuSamples[i]));
    }
    longestCpuBatch.sortDescending();
    if (longestCpuBatch.size() > 0 && batchGpuOffset < sizeof(batchGpu) - 1) {
        auto const index = longestCpuBatch.at(0).value;
        auto const averageMs = batchCpuWeightedMs[index] / static_cast<double>(batchCpuSamples[index]);
        auto const written = std::snprintf(batchGpu + batchGpuOffset, sizeof(batchGpu) - batchGpuOffset,
            " | CPUcall B%zu:%.3f/%llu", index, averageMs,
            static_cast<unsigned long long>(batchCpuSamples[index]));
        if (written > 0) batchGpuOffset = std::min(sizeof(batchGpu) - 1,
            batchGpuOffset + static_cast<std::size_t>(written));
        auto const preSamples = batchPreAtlasSamples[index];
        auto const atlasSamples = batchAtlasDrawSamples[index];
        auto const probeSamples = batchAtlasProbeSamples[index];
        if (batchGpuOffset < sizeof(batchGpu) - 1) {
            int phaseWritten = 0;
            if (preSamples > 0 && atlasSamples > 0) {
                auto const preAverage = batchPreAtlasWeightedMs[index] / static_cast<double>(preSamples);
                auto const atlasAverage = batchAtlasDrawWeightedMs[index] / static_cast<double>(atlasSamples);
                phaseWritten = std::snprintf(batchGpu + batchGpuOffset, sizeof(batchGpu) - batchGpuOffset,
                    " PRE:%.3f/%llu AT:%.3f/%llu D:%llu/%llu", preAverage,
                    static_cast<unsigned long long>(preSamples), atlasAverage,
                    static_cast<unsigned long long>(atlasSamples),
                    static_cast<unsigned long long>(batchAtlasDirtySamples[index]),
                    static_cast<unsigned long long>(probeSamples));
            } else {
                phaseWritten = std::snprintf(batchGpu + batchGpuOffset, sizeof(batchGpu) - batchGpuOffset, " PRE/AT:N/D");
            }
            if (phaseWritten > 0) batchGpuOffset = std::min(sizeof(batchGpu) - 1,
                batchGpuOffset + static_cast<std::size_t>(phaseWritten));
        }
    }
    if (latest.gpuParticleSampleCount > 0) {
        std::snprintf(particleGpu, sizeof(particleGpu), "%.2f/%u",
            latest.gpuParticleMs, latest.gpuParticleSampleCount);
    }
    if (latest.gpuShaderSampleCount > 0) {
        std::snprintf(shaderGpu, sizeof(shaderGpu), "%.2f/%u",
            latest.gpuShaderMs, latest.gpuShaderSampleCount);
    }
    if (latest.gpuSampleCount > 0 || trackedBatchCount > 0
        || latest.gpuParticleSampleCount > 0 || latest.gpuShaderSampleCount > 0) {
        std::snprintf(
            metrics, sizeof(metrics),
            "GPU S:%s %s P:%s SH:%s | CPU V:%.2f/%.2f x%u M:%.2f/%.2f x%u R:%.2f/%.2f x%u | P:%u/%u",
            sceneGpu, batchGpu, particleGpu, shaderGpu,
            latest.visibilityMs, latest.visibilityPeakMs, latest.visibilityCalls,
            latest.moveActionsMs, latest.moveActionsPeakMs, latest.moveActionsCalls,
            latest.rotationActionsMs, latest.rotationActionsPeakMs, latest.rotationActionsCalls,
            latest.particleUpdates, latest.particleDraws
        );
    }
    else {
        std::snprintf(
            metrics, sizeof(metrics),
            "GPU N/D | CPU V:%.2f/%.2f x%u M:%.2f/%.2f x%u R:%.2f/%.2f x%u | P:%u/%u",
            latest.visibilityMs, latest.visibilityPeakMs, latest.visibilityCalls,
            latest.moveActionsMs, latest.moveActionsPeakMs, latest.moveActionsCalls,
            latest.rotationActionsMs, latest.rotationActionsPeakMs, latest.rotationActionsCalls,
            latest.particleUpdates, latest.particleDraws
        );
    }
    if (g_performanceGraphCaptureLabel) {
        auto const captureText = g_performanceCaptureEnabled
            ? "CAPTURA ACTIVA — DETENER" : "INICIAR CAPTURA";
        setPerformanceGraphLabel(g_performanceGraphCaptureLabel, captureText, 0.44f);
        g_performanceGraphCaptureLabel->setColor(
            g_performanceCaptureEnabled
                ? ccColor3B{135, 245, 170}
                : ccColor3B{145, 205, 255}
        );
    }

    if (g_performanceGraphPrimary) {
        setPerformanceGraphLabel(g_performanceGraphPrimary, primary, 0.54f);
    }
    if (g_performanceGraphSecondary) {
        setPerformanceGraphLabel(g_performanceGraphSecondary, secondary, 0.52f);
    }
    if (g_performanceGraphMetrics) {
        setPerformanceGraphLabel(g_performanceGraphMetrics, metrics, 0.50f);
    }
    if (g_performanceGraphParticleCull) {
        char cullText[192] = {};
        std::snprintf(cullText, sizeof(cullText),
            "PARTICLE CULL %s T:%u S:%u SC:%u CPU:%.3f/%.3f x%u B:%u",
            latest.cullEnabled ? "ON" : "OFF", latest.particleCullChecks,
            latest.particleCullSkipped, latest.particleCullScannedParticles,
            latest.particleCullCpuMs, latest.particleCullCpuPeakMs,
            latest.particleCullCpuCalls, latest.particleCullBudgetExhausted);
        setPerformanceGraphLabel(g_performanceGraphParticleCull, cullText, 0.42f);
    }
    if (g_performanceGraphDiagnostics) {
        char diagnostic[256] = {};
        if (!latest.cullEnabled) {
            std::snprintf(diagnostic, sizeof(diagnostic), "DEBUG: CULL DISABLED | GAME FR:%u | GPU QUERY:%s",
                latest.captureGameplayFrames, gpuTimerStatusText());
        } else if (latest.particleCullReasonTotal == 0) {
            std::snprintf(diagnostic, sizeof(diagnostic), "DEBUG: NO CULL ATTEMPTS | GAME FR:%u (+%u) | GPU:%s",
                latest.captureGameplayFrames, latest.captureFramesInInterval, gpuTimerStatusText());
        } else {
            std::snprintf(diagnostic, sizeof(diagnostic), "DEBUG: TOP %s x%u / %llu | GAME FR:%u (+%u) | GPU:%s",
                rendercore::particleCullReasonName(latest.particleCullTopReason), latest.particleCullTopReasonCount,
                static_cast<unsigned long long>(latest.particleCullReasonTotal),
                latest.captureGameplayFrames, latest.captureFramesInInterval, gpuTimerStatusText());
        }
        setPerformanceGraphLabel(g_performanceGraphDiagnostics, diagnostic, 0.42f);
    }
    if (g_performanceGraphVisibility) {
        char visibility[256] = {};
        if (latest.visibilityCalls > 0) {
            std::snprintf(
                visibility, sizeof(visibility),
                "VIS PRE %.2f/%u AREA %.2f/%u ENTER %.2f/%u PART %.2f/%u REST %.2f/%u",
                latest.visibilityPreMs, latest.visibilityPreCalls,
                latest.visibilityAreaMs, latest.visibilityAreaCalls,
                latest.visibilityEnterMs, latest.visibilityEnterCalls,
                latest.visibilityParticleMs, latest.visibilityParticleCalls,
                latest.visibilityOtherMs, latest.visibilityOtherCalls
            );
        }
        else {
            std::snprintf(visibility, sizeof(visibility), "VIS N/D");
        }
        setPerformanceGraphLabel(g_performanceGraphVisibility, visibility, 0.42f);
    }
    if (g_performanceGraphBlockers) {
        auto const& b = latest.renderCoreBlockers;
        char blockers[192] = {};
        std::snprintf(
            blockers, sizeof(blockers),
            "BLK U/P/SH/CA/G %u/%u/%u/%u/%u | T/VZ/Z/BL/X6 %u/%u/%u/%u/%u",
            b[static_cast<std::size_t>(rendercore::MergeBlocker::UnknownState)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::Parent)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::Shader)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::Camera)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::Grid)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::Transform)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::VertexZ)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::ZOrder)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::Blend)],
            b[static_cast<std::size_t>(rendercore::MergeBlocker::TextureLimit)]
        );
        setPerformanceGraphLabel(g_performanceGraphBlockers, blockers, 0.46f);
    }

    if (g_performanceGraphOrderSummary) {
        char summary[224] = {};
        auto const& d = latest.batchOrder;
        std::snprintf(
            summary, sizeof(summary),
            "Z %u/%u | UZ %u ZT %u PT %u PU %u | VZ+ %u VZ! %u | ORD %c TR %c UC %c",
            d.sequenceCount, d.batchCount, d.distinctZOrderCount,
            d.zOrderTransitions, d.parentTransitions, d.distinctParentCount,
            d.nonZeroVertexZCount, d.invalidVertexZCount,
            d.zOrderNondecreasing ? 'Y' : 'N',
            d.sequenceTruncated ? 'Y' : 'N',
            d.uniqueCountsTruncated ? 'Y' : 'N'
        );
        setPerformanceGraphLabel(g_performanceGraphOrderSummary, summary, 0.46f);
    }

    auto formatOrderSequence = [&](char* output, std::size_t outputSize,
                                   std::size_t first, char const* prefix) {
        int const initial = std::snprintf(output, outputSize, "%s", prefix);
        if (initial < 0 || static_cast<std::size_t>(initial) >= outputSize) return;
        std::size_t used = static_cast<std::size_t>(initial);
        auto const finish = std::min(
            first + rendercore::kOrderTraceSequenceCapacity / 2,
            static_cast<std::size_t>(latest.batchOrder.sequenceCount)
        );
        if (first >= finish) {
            std::snprintf(output + used, outputSize - used, " --");
            return;
        }
        for (std::size_t i = first; i < finish && used < outputSize - 1; ++i) {
            auto const& entry = latest.batchOrder.sequence[i];
            int const added = std::snprintf(
                output + used, outputSize - used,
                " %u:%d/%u",
                entry.sourceIndex, entry.zOrder, entry.parentGroup
            );
            if (added < 0 || static_cast<std::size_t>(added) >= outputSize - used) {
                break;
            }
            used += static_cast<std::size_t>(added);
        }
        if (first == rendercore::kOrderTraceSequenceCapacity / 2
            && latest.batchOrder.sequenceTruncated && used < outputSize - 1) {
            std::snprintf(
                output + used, outputSize - used, " +%u",
                latest.batchOrder.batchCount - latest.batchOrder.sequenceCount
            );
        }
    };

    if (g_performanceGraphOrderFirst) {
        char orderFirst[256] = {};
        formatOrderSequence(orderFirst, sizeof(orderFirst), 0, "A");
        setPerformanceGraphLabel(g_performanceGraphOrderFirst, orderFirst, 0.46f);
    }
    if (g_performanceGraphOrderSecond) {
        char orderSecond[256] = {};
        formatOrderSequence(
            orderSecond, sizeof(orderSecond),
            rendercore::kOrderTraceSequenceCapacity / 2, "B"
        );
        setPerformanceGraphLabel(g_performanceGraphOrderSecond, orderSecond, 0.46f);
    }
    if (g_performanceGraphGles) {
        char gles[256] = {};
        if (g_glesCapabilities.ready) {
            std::snprintf(
                gles, sizeof(gles),
                "GL %.18s | GPU %.28s | F %d/%d | TEX %d | ATTR %d | FP %d | U32 %s | VAO %s | TQ %s",
                g_glesCapabilities.version.c_str(),
                g_glesCapabilities.renderer.c_str(),
                g_glesCapabilities.maxFragmentTextureUnits,
                g_glesCapabilities.maxCombinedTextureUnits,
                g_glesCapabilities.maxTextureSize,
                g_glesCapabilities.maxVertexAttributes,
                g_glesCapabilities.fragmentHighFloatPrecision,
                g_glesCapabilities.hasUintElementIndices ? "YES" : "NO",
                g_glesCapabilities.hasVertexArrayObject ? "YES" : "NO",
                gpuTimerStatusText()
            );
        }
        else {
            std::snprintf(gles, sizeof(gles), "%s", rendercore::kGlesCapabilityStatusText);
        }
        setPerformanceGraphLabel(g_performanceGraphGles, gles, 0.42f);
    }

    g_fpsGraphNode->clear();
    g_frameTimeGraphNode->clear();

    auto const panelSize = g_performanceGraphPanel->getContentSize();
    auto const chartLeft = 62.f;
    auto const chartWidth = std::max(80.f, panelSize.width - chartLeft - 14.f);
    auto const fpsBaseY = panelSize.height - 100.f;
    auto const frameBaseY = panelSize.height - 164.f;
    auto const maxGraphHeight = 30.f;
    auto const gray = ccColor4F{0.35f, 0.42f, 0.52f, 0.8f};

    g_fpsGraphNode->drawSegment(
        {chartLeft, fpsBaseY}, {chartLeft + chartWidth, fpsBaseY}, 0.7f, gray
    );
    g_frameTimeGraphNode->drawSegment(
        {chartLeft, frameBaseY}, {chartLeft + chartWidth, frameBaseY}, 0.7f, gray
    );

    if (count < 2) return;

    for (std::size_t i = 1; i < count; ++i) {
        auto const& previous = g_performanceSamples[
            (first + i - 1) % kPerformanceSampleCapacity
        ];
        auto const& current = g_performanceSamples[
            (first + i) % kPerformanceSampleCapacity
        ];

        auto const x0 = chartLeft + chartWidth
            * static_cast<float>(i - 1) / static_cast<float>(count - 1);
        auto const x1 = chartLeft + chartWidth
            * static_cast<float>(i) / static_cast<float>(count - 1);

        auto const fpsY0 = fpsBaseY + static_cast<float>(std::clamp(
            previous.fps / std::max(30.0, targetHz), 0.0, 1.0
        )) * maxGraphHeight;
        auto const fpsY1 = fpsBaseY + static_cast<float>(std::clamp(
            current.fps / std::max(30.0, targetHz), 0.0, 1.0
        )) * maxGraphHeight;

        auto const frameY0 = frameBaseY + static_cast<float>(std::clamp(
            previous.frameMs / 60.0, 0.0, 1.0
        )) * maxGraphHeight;
        auto const frameY1 = frameBaseY + static_cast<float>(std::clamp(
            current.frameMs / 60.0, 0.0, 1.0
        )) * maxGraphHeight;

        auto const fpsColor = current.fps < targetHz * 0.60
            ? ccColor4F{0.94f, 0.25f, 0.28f, 1.f}
            : (current.fps < targetHz * 0.90
                ? ccColor4F{0.95f, 0.72f, 0.25f, 1.f}
                : ccColor4F{0.28f, 0.82f, 0.48f, 1.f});

        auto const frameColor = current.frameMs >= 50.0
            ? ccColor4F{0.94f, 0.25f, 0.28f, 1.f}
            : (current.frameMs >= 22.0
                ? ccColor4F{0.95f, 0.72f, 0.25f, 1.f}
                : ccColor4F{0.30f, 0.68f, 0.98f, 1.f});

        g_fpsGraphNode->drawSegment(
            {x0, fpsY0}, {x1, fpsY1}, 2.f, fpsColor
        );
        g_frameTimeGraphNode->drawSegment(
            {x0, frameY0}, {x1, frameY1}, 2.f, frameColor
        );
    }
}


void dismissFpsExtremesOverlay() {
    if (g_fpsExtremesOverlay) {
        g_fpsExtremesOverlay->removeFromParentAndCleanup(true);
    }
    g_fpsExtremesOverlay = nullptr;
}

void openFpsExtremesOverlay(
    CCObject* closeTarget, SEL_MenuHandler closeHandler
) {
    if (!g_performanceGraphPanel || !closeTarget || !closeHandler) {
        return;
    }
    dismissFpsExtremesOverlay();

    auto const panelSize = g_performanceGraphPanel->getContentSize();
    auto const overlay = CCDrawNode::create();
    if (!overlay) {
        return;
    }
    overlay->setContentSize(panelSize);
    overlay->setAnchorPoint({0.f, 0.f});
    overlay->setPosition({0.f, 0.f});
    overlay->drawRect(
        {0.f, 0.f}, {panelSize.width, panelSize.height},
        ccColor4F{0.008f, 0.016f, 0.035f, 0.78f},
        0.f, ccColor4F{0.f, 0.f, 0.f, 0.f}
    );
    g_performanceGraphPanel->addChild(overlay, 2000);
    g_fpsExtremesOverlay = overlay;

    auto const cardWidth = std::min(
        panelSize.width - 20.f, std::max(180.f, panelSize.width * 0.82f)
    );
    auto const cardHeight = std::min(panelSize.height - 20.f, 182.f);
    if (cardWidth < 160.f || cardHeight < 130.f) {
        dismissFpsExtremesOverlay();
        return;
    }

    auto* card = CCDrawNode::create();
    if (!card) {
        dismissFpsExtremesOverlay();
        return;
    }
    card->setContentSize({cardWidth, cardHeight});
    card->setAnchorPoint({0.f, 0.f});
    card->setPosition({
        (panelSize.width - cardWidth) * 0.5f,
        (panelSize.height - cardHeight) * 0.5f
    });
    card->drawRect(
        {0.f, 0.f}, {cardWidth, cardHeight},
        ccColor4F{0.025f, 0.045f, 0.085f, 0.99f},
        1.5f, ccColor4F{0.28f, 0.58f, 0.88f, 0.95f}
    );
    overlay->addChild(card, 10);

    auto const count = std::min(
        g_performanceSampleCount, kPerformanceSampleCapacity
    );
    auto const first = (
        g_performanceSampleWrite + kPerformanceSampleCapacity - count
    ) % kPerformanceSampleCapacity;
    auto sampleAt = [&](std::size_t index) -> PerformanceSample const& {
        return g_performanceSamples[
            (first + index) % kPerformanceSampleCapacity
        ];
    };
    auto const extremes = rendercore::findFpsExtremeIndices(
        count, sampleAt,
        [](PerformanceSample const& sample) { return !sample.paused; }
    );
    PerformanceSample const* minimum = nullptr;
    PerformanceSample const* maximum = nullptr;
    if (extremes.found) {
        minimum = &sampleAt(extremes.minimumIndex);
        maximum = &sampleAt(extremes.maximumIndex);
    }

    auto addLabel = [&](CCNode* parent, char const* value, CCPoint position,
                        float preferredScale, ccColor3B color) {
        auto* label = CCLabelBMFont::create(value, "chatFont.fnt");
        if (!label) {
            return static_cast<CCLabelBMFont*>(nullptr);
        }
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition(position);
        label->setColor(color);
        parent->addChild(label, 20);
        setPerformanceGraphLabel(label, value, preferredScale);
        return label;
    };

    char title[96] = {};
    std::snprintf(
        title, sizeof(title), "EXTREMOS FPS | SOLO JUEGO | %zu PUNTOS",
        extremes.eligibleCount
    );
    addLabel(
        card, title, {14.f, cardHeight - 19.f}, 0.46f,
        ccColor3B{225, 237, 252}
    );

    auto* closeLabel = CCLabelBMFont::create("X", "chatFont.fnt");
    if (closeLabel) {
        closeLabel->setScale(0.62f);
        closeLabel->setColor({255, 205, 135});
        auto* closeItem = createRenderLabelMenuItem(
            closeLabel, closeTarget, closeHandler
        );
        if (closeItem) {
            auto* closeMenu = CCMenu::create(closeItem, nullptr);
            if (closeMenu) {
                closeMenu->setPosition({cardWidth - 21.f, cardHeight - 18.f});
                card->addChild(closeMenu, 100);
            }
        }
    }

    auto const columnWidth = (cardWidth - 36.f) * 0.5f;
    auto const columnHeight = cardHeight - 48.f;
    auto createColumn = [&](float x, ccColor4F fill, ccColor4F border) {
        auto* column = CCDrawNode::create();
        if (!column) {
            return static_cast<CCDrawNode*>(nullptr);
        }
        column->setContentSize({columnWidth, columnHeight});
        column->setAnchorPoint({0.f, 0.f});
        column->setPosition({x, 12.f});
        column->drawRect(
            {0.f, 0.f}, {columnWidth, columnHeight},
            fill, 1.f, border
        );
        card->addChild(column, 5);
        return column;
    };

    auto* minimumColumn = createColumn(
        12.f,
        ccColor4F{0.19f, 0.055f, 0.075f, 0.82f},
        ccColor4F{0.88f, 0.25f, 0.32f, 0.90f}
    );
    auto* maximumColumn = createColumn(
        cardWidth * 0.5f + 6.f,
        ccColor4F{0.045f, 0.17f, 0.105f, 0.82f},
        ccColor4F{0.28f, 0.82f, 0.50f, 0.90f}
    );

    auto addExtremeDetails = [&](CCDrawNode* column,
                                 char const* heading,
                                 ccColor3B accent,
                                 PerformanceSample const* sample) {
        if (!column) {
            return;
        }
        auto const height = column->getContentSize().height;
        addLabel(column, heading, {12.f, height - 17.f}, 0.48f, accent);

        char fpsText[48] = "FPS: N/D";
        char objectText[48] = "OBJETOS: N/D";
        char percentText[48] = "NIVEL: N/D";
        char frameText[48] = "FRAME: N/D";
        if (sample) {
            std::snprintf(fpsText, sizeof(fpsText), "FPS: %.1f", sample->fps);
            std::snprintf(
                objectText, sizeof(objectText), "OBJETOS: %u",
                sample->objectCount
            );
            if (std::isfinite(sample->levelPercent)
                && sample->levelPercent >= 0.0) {
                std::snprintf(
                    percentText, sizeof(percentText), "NIVEL: %.1f%%",
                    sample->levelPercent
                );
            }
            if (std::isfinite(sample->frameMs) && sample->frameMs >= 0.0) {
                std::snprintf(
                    frameText, sizeof(frameText), "FRAME: %.1f ms",
                    sample->frameMs
                );
            }
        }
        else {
            std::snprintf(fpsText, sizeof(fpsText), "SIN MUESTRAS");
        }

        addLabel(column, fpsText, {12.f, height - 43.f}, 0.52f, {245, 245, 250});
        addLabel(column, objectText, {12.f, height - 66.f}, 0.40f, {215, 225, 240});
        addLabel(column, percentText, {12.f, height - 88.f}, 0.42f, {215, 225, 240});
        addLabel(column, frameText, {12.f, height - 109.f}, 0.40f, {185, 205, 230});
    };

    addExtremeDetails(
        minimumColumn, "FPS MINIMO", ccColor3B{255, 125, 135}, minimum
    );
    addExtremeDetails(
        maximumColumn, "FPS MAXIMO", ccColor3B{125, 245, 165}, maximum
    );
}


void restoreObjectGlowReduction() {
    for (auto const& entry : g_originalObjectGlowVisibility) {
        auto* object = entry.first;
        if (object && object->m_glowSprite) {
            object->m_glowSprite->setVisible(entry.second);
        }
    }
    g_originalObjectGlowVisibility.clear();
    g_optimizedObjectGlowCount = 0;
}


void restorePhase3TextVisibility() {
    for (auto const& entry : g_phase3OriginalTextVisibility) {
        if (entry.first) entry.first->setVisible(entry.second);
    }
    g_phase3OriginalTextVisibility.clear();
}

bool isPhase3PureDecorativeGroup(GJBaseGameLayer* layer, int groupID) {
    if (!layer || groupID <= 0) return false;
    auto* group = layer->getGroup(groupID);
    if (!group) return false;
    auto const count = group->count();
    if (count == 0 || count > 4096) return false;
    for (unsigned int i = 0; i < count; ++i) {
        auto* object = static_cast<GameObject*>(group->objectAtIndex(i));
        if (!object || !object->m_isNoTouch || object->m_isTrigger
            || object->m_isStartPos) return false;
    }
    return true;
}

void applyPhase3DenseGlowReduction(PlayLayer* layer) {
    if (!g_cachedPhase3DenseGlow || !layer || !layer->m_objects) return;
    std::vector<GameObject*> candidates;
    std::vector<rendercore::Phase3GlowSample> samples;
    auto const count = layer->m_objects->count();
    candidates.reserve(std::min<unsigned int>(count, 4096));
    samples.reserve(std::min<unsigned int>(count, 4096));
    for (unsigned int i = 0; i < count; ++i) {
        auto* object = static_cast<GameObject*>(layer->m_objects->objectAtIndex(i));
        if (!object || !object->m_isNoTouch || object->m_isTrigger
            || object->m_isStartPos || !object->isVisible()
            || !object->m_glowSprite || !object->m_glowSprite->isVisible()) continue;
        auto* glow = object->m_glowSprite;
        auto const size = glow->getContentSize();
        if (!finiteSize(size)) continue;
        auto const origin = glow->convertToWorldSpace({0.f, 0.f});
        double const area = static_cast<double>(size.width) * size.height;
        if (!std::isfinite(origin.x) || !std::isfinite(origin.y)
            || !std::isfinite(area) || area <= 0.0) continue;
        candidates.push_back(object);
        samples.push_back({origin.x, origin.y, area});
    }
    auto const mask = rendercore::phase3DenseGlowSuppressionMask(samples, 15.0, 4);
    constexpr std::size_t kPhase3MaxDenseGlowChanges = 256;
    std::size_t changed = 0;
    for (std::size_t i = 0; i < mask.size(); ++i) {
        if (!mask[i] || changed >= kPhase3MaxDenseGlowChanges) continue;
        auto* object = candidates[i];
        if (!object || !object->m_glowSprite || !object->m_glowSprite->isVisible()) continue;
        g_originalObjectGlowVisibility.emplace_back(object, true);
        object->m_glowSprite->setVisible(false);
        ++changed;
        if (g_phase3DenseGlowsHidden != std::numeric_limits<std::uint32_t>::max())
            ++g_phase3DenseGlowsHidden;
        if (g_optimizedObjectGlowCount != std::numeric_limits<std::uint32_t>::max())
            ++g_optimizedObjectGlowCount;
    }
}

void applyPhase3TextCascadeReduction(PlayLayer* layer) {
    if (!g_cachedPhase3TextCascade || !g_ultraLowDetailActive
        || !layer || !layer->m_objects) return;
    std::unordered_map<std::string, std::vector<CCPoint>> firstPositions;
    auto const count = layer->m_objects->count();
    firstPositions.reserve(std::min<unsigned int>(count, 1024));
    for (unsigned int i = 0; i < count; ++i) {
        auto* object = static_cast<GameObject*>(layer->m_objects->objectAtIndex(i));
        if (!object || object->m_objectID != 914 || !object->m_isNoTouch
            || object->m_isTrigger || object->m_isStartPos
            || object->m_groupCount != 0 || object->m_linkedGroup != 0
            || !object->isVisible()) continue;
        auto* textObject = static_cast<TextGameObject*>(object);
        auto const* rawText = textObject->m_text.c_str();
        if (!rawText) continue;
        std::string text(rawText);
        if (text.size() < 12 || text.size() > 512) continue;
        auto const position = object->getPosition();
        auto& positions = firstPositions[text];
        bool duplicate = false;
        for (auto const& prior : positions) {
            double const dx = static_cast<double>(position.x - prior.x);
            double const dy = static_cast<double>(position.y - prior.y);
            if (dx * dx + dy * dy <= 24.0 * 24.0) { duplicate = true; break; }
        }
        if (duplicate) {
            g_phase3OriginalTextVisibility.emplace_back(object, true);
            object->setVisible(false);
            if (g_phase3TextObjectsHidden != std::numeric_limits<std::uint32_t>::max())
                ++g_phase3TextObjectsHidden;
        }
        else positions.push_back(position);
    }
}

template <typename EffectContainer>
bool phase3AreaEffectsAreDecorative(
    GJBaseGameLayer* layer, EffectContainer const* effects
) {
    if (!layer || !effects || effects->size() < 2) return false;
    for (auto const& effect : *effects) {
        auto* object = effect.m_gameObject;
        if (!object || object->m_objectID < 3006 || object->m_objectID > 3010
            || !isPhase3PureDecorativeGroup(layer, object->m_targetGroupID)) return false;
    }
    return true;
}

template <typename EffectContainer>
std::uint64_t phase3AreaEffectsIdentity(EffectContainer const* effects) noexcept {
    if (!effects || effects->size() < 2) return 0;
    constexpr std::uint64_t kFnvOffset = 14695981039346656037ull;
    constexpr std::uint64_t kFnvPrime = 1099511628211ull;
    std::uint64_t hash = kFnvOffset;
    hash ^= static_cast<std::uint64_t>(effects->size());
    hash *= kFnvPrime;
    for (auto const& effect : *effects) {
        auto* object = effect.m_gameObject;
        hash ^= static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(object));
        hash *= kFnvPrime;
        if (object) {
            hash ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(object->m_objectID));
            hash *= kFnvPrime;
            hash ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(object->m_targetGroupID));
            hash *= kFnvPrime;
        }
    }
    return hash ? hash : 1ull;
}

void applyObjectGlowReduction(PlayLayer* layer, std::size_t budgetOverride = 0) {
    constexpr std::size_t kMaxOptimizedGlowObjects = 64;
    struct GlowCandidate {
        GameObject* object = nullptr;
        bool originalVisible = false;
    };

    restoreObjectGlowReduction();
    auto* mod = Mod::get();
    if (!layer || !layer->m_objects || !mod) return;

    auto const count = layer->m_objects->count();
    auto const configuredLimit = mod->getSettingValue<int64_t>("glow-object-limit");
    auto const adaptiveBudget = mod->getSettingValue<bool>("adaptive-glow-budget");
    auto const maximumPowerMode =
        mod->getSettingValue<std::string>("performance-mode") == "Máxima potencia";
    auto const configuredBudget = rendercore::effectiveGlowBudget(
        static_cast<std::size_t>(
            std::clamp<int64_t>(configuredLimit, 0, 64)
        ),
        count,
        adaptiveBudget,
        maximumPowerMode
    );
    auto const budget = budgetOverride > 0
        ? std::min(budgetOverride, rendercore::kMaxGlowOptimizationCount)
        : configuredBudget;
    if (budget == 0) return;

    rendercore::TopScoreSelector<
        GlowCandidate, kMaxOptimizedGlowObjects
    > candidates;

    for (unsigned int i = 0; i < count; ++i) {
        auto* object = static_cast<GameObject*>(layer->m_objects->objectAtIndex(i));
        if (!object || !object->isVisible() || !object->m_glowSprite) continue;

        auto* glow = object->m_glowSprite;
        if (!glow->isVisible()) continue;

        auto const size = glow->getContentSize();
        if (!finiteSize(size)) continue;

        auto const origin = glow->convertToWorldSpace({0.f, 0.f});
        auto const xPoint = glow->convertToWorldSpace({size.width, 0.f});
        auto const yPoint = glow->convertToWorldSpace({0.f, size.height});
        auto const width = std::hypot(
            static_cast<double>(xPoint.x - origin.x),
            static_cast<double>(xPoint.y - origin.y)
        );
        auto const height = std::hypot(
            static_cast<double>(yPoint.x - origin.x),
            static_cast<double>(yPoint.y - origin.y)
        );
        candidates.insert(
            GlowCandidate{object, glow->isVisible()}, width * height
        );
    }

    candidates.sortDescending();
    auto const selectedCount = std::min(candidates.size(), budget);
    g_originalObjectGlowVisibility.reserve(selectedCount);
    for (std::size_t i = 0; i < selectedCount; ++i) {
        auto const& candidate = candidates.at(i).value;
        if (!candidate.object || !candidate.object->m_glowSprite) continue;

        g_originalObjectGlowVisibility.emplace_back(
            candidate.object, candidate.originalVisible
        );
        candidate.object->m_glowSprite->setVisible(false);
        ++g_optimizedObjectGlowCount;
    }

    log::info(
        "Render object-glow optimization: disabled up to {} largest visible glow sprites "
        "on {} of {} loaded objects (adaptive budget: {})",
        budget, g_optimizedObjectGlowCount, count, adaptiveBudget ? "on" : "off"
    );
}

void updateEmergencyDecorationRelief(bool enabled) {
    bool const shouldEnable = enabled && g_cachedReduceObjectGlow;
    if (shouldEnable == g_governorGlowRelief) return;

    auto* layer = PlayLayer::get();
    if (!layer || !g_cachedReduceObjectGlow) {
        g_governorGlowRelief = false;
        restoreObjectGlowReduction();
        return;
    }

    g_governorGlowRelief = shouldEnable;
    // Rebuild from original visibility so recovery restores the configured budget.
    applyObjectGlowReduction(
        layer,
        shouldEnable ? rendercore::kMaxGlowOptimizationCount : 0
    );
    if (shouldEnable) {
        log::warn(
            "Render emergency decoration relief enabled: up to {} large glow sprites hidden",
            rendercore::kMaxGlowOptimizationCount
        );
    }
    else {
        log::info("Render emergency decoration relief disabled after FPS recovery");
    }
}


bool pauseRectsOverlap(CCRect const& a, CCRect const& b) {
    return a.origin.x < b.origin.x + b.size.width
        && a.origin.x + a.size.width > b.origin.x
        && a.origin.y < b.origin.y + b.size.height
        && a.origin.y + a.size.height > b.origin.y;
}

void collectPauseMenuItemRects(
    CCNode* node,
    CCNode* coordinateSpace,
    std::vector<CCRect>& occupied,
    std::size_t depth = 0
) {
    if (!node || !coordinateSpace || !node->isVisible() || depth > 24) return;

    // Only reserve space occupied by actual interactive menu items. Labels and
    // decorative panels are not blockers unless they are part of a menu item.
    if (dynamic_cast<CCMenuItem*>(node)) {
        auto const size = node->getContentSize();
        if (size.width > 1.f && size.height > 1.f) {
            std::array<CCPoint, 4> corners{
                node->convertToWorldSpace({0.f, 0.f}),
                node->convertToWorldSpace({size.width, 0.f}),
                node->convertToWorldSpace({0.f, size.height}),
                node->convertToWorldSpace({size.width, size.height})
            };
            float minX = 1.0e9f, minY = 1.0e9f;
            float maxX = -1.0e9f, maxY = -1.0e9f;
            for (auto const& world : corners) {
                auto const local = coordinateSpace->convertToNodeSpace(world);
                minX = std::min(minX, local.x);
                minY = std::min(minY, local.y);
                maxX = std::max(maxX, local.x);
                maxY = std::max(maxY, local.y);
            }

            constexpr float kTouchPadding = 7.f;
            occupied.emplace_back(
                minX - kTouchPadding,
                minY - kTouchPadding,
                (maxX - minX) + kTouchPadding * 2.f,
                (maxY - minY) + kTouchPadding * 2.f
            );
        }
    }

    auto* children = node->getChildren();
    if (!children) return;
    auto const childCount = children->count();
    for (unsigned int i = 0; i < childCount; ++i) {
        auto* child = static_cast<CCNode*>(children->objectAtIndex(i));
        collectPauseMenuItemRects(child, coordinateSpace, occupied, depth + 1);
    }
}

bool findFreePauseButtonPosition(
    CCNode* root,
    float buttonWidth,
    float buttonHeight,
    CCPoint& result
) {
    if (!root) return false;

    auto const size = root->getContentSize();
    if (size.width < buttonWidth + 20.f || size.height < buttonHeight + 20.f) {
        return false;
    }

    std::vector<CCRect> occupied;
    occupied.reserve(32);
    collectPauseMenuItemRects(root, root, occupied);

    constexpr float kEdgeMargin = 12.f;
    constexpr float kStep = 8.f;
    auto const halfW = buttonWidth * 0.5f;
    auto const halfH = buttonHeight * 0.5f;

    bool found = false;
    float bestScore = -1.0e9f;
    CCPoint best{size.width * 0.5f, size.height * 0.12f};

    for (float y = kEdgeMargin + halfH;
         y <= size.height - kEdgeMargin - halfH; y += kStep) {
        for (float x = kEdgeMargin + halfW;
             x <= size.width - kEdgeMargin - halfW; x += kStep) {
            CCRect candidate{
                x - halfW, y - halfH, buttonWidth, buttonHeight
            };
            bool overlaps = false;
            float nearest = 1.0e6f;

            for (auto const& block : occupied) {
                if (pauseRectsOverlap(candidate, block)) {
                    overlaps = true;
                    break;
                }
                auto const dx = std::max({
                    block.origin.x - (candidate.origin.x + candidate.size.width),
                    candidate.origin.x - (block.origin.x + block.size.width),
                    0.f
                });
                auto const dy = std::max({
                    block.origin.y - (candidate.origin.y + candidate.size.height),
                    candidate.origin.y - (block.origin.y + block.size.height),
                    0.f
                });
                nearest = std::min(nearest, std::sqrt(dx * dx + dy * dy));
            }
            if (overlaps) continue;

            // Prefer a clear place near the lower edge, then maximize clearance.
            auto const score = nearest - std::abs(y - kEdgeMargin - halfH) * 0.025f
                - std::abs(x - size.width * 0.5f) * 0.002f;
            if (!found || score > bestScore) {
                found = true;
                bestScore = score;
                best.x = x;
                best.y = y;
            }
        }
    }

    if (found) result = best;
    return found;
}

void installPauseGraphButton(
    PauseLayer* layer, CCObject* target, SEL_MenuHandler selector
) {
    if (!layer) return;
#if GEODE_COMP_GD_VERSION >= 22090
    auto* root = static_cast<CCNode*>(layer->m_mainLayer);
    if (!root) root = layer;
#else
    // GD 2.2081 exposes no PauseLayer::m_mainLayer field.
    auto* root = static_cast<CCNode*>(layer);
#endif
    if (root->getChildByID("render-pause-graph-menu")) return;

    auto* label = CCLabelBMFont::create("GRAFICA", "chatFont.fnt");
    if (!label) return;
    label->setScale(0.72f);
    label->setColor({125, 255, 145});

    auto* item = createRenderLabelMenuItem(label, target, selector);
    if (!item) return;

    auto const rawSize = label->getContentSize();
    auto const buttonWidth = rawSize.width * label->getScaleX() + 18.f;
    auto const buttonHeight = rawSize.height * label->getScaleY() + 14.f;

    CCPoint buttonPosition{};
    bool const hasClearSpace = findFreePauseButtonPosition(
        root, buttonWidth, buttonHeight, buttonPosition
    );

    if (!hasClearSpace) {
        label->setScale(0.54f);
        auto const compactSize = label->getContentSize();
        auto const compactWidth = compactSize.width * label->getScaleX() + 14.f;
        auto const compactHeight = compactSize.height * label->getScaleY() + 10.f;
        if (!findFreePauseButtonPosition(
            root, compactWidth, compactHeight, buttonPosition
        )) {
            log::warn("Render pause graph: no collision-free free space found in pause menu");
            return;
        }
    }

    auto* menu = CCMenu::create(item, nullptr);
    if (!menu) return;
    menu->setPosition(buttonPosition);
    menu->setID("render-pause-graph-menu");
    item->setID("render-pause-graph-button");
    root->addChild(menu, 100001);

    log::info(
        "Render pause graph button installed at ({:.1f}, {:.1f}), "
        "pause root {}x{}",
        buttonPosition.x, buttonPosition.y,
        root->getContentSize().width, root->getContentSize().height
    );
}
void installRenderBubble(
    CCNode* root,
    CCObject* target,
    SEL_MenuHandler selector,
    char const* menuId
) {
    if (!root || !target || !selector || !menuId) return;
    if (root->getChildByID(menuId)) return;

    auto* bubble = CCLayer::create();
    if (!bubble) return;
    bubble->setContentSize({64.f, 64.f});

    auto* glass = CCDrawNode::create();
    if (!glass) return;
    glass->setContentSize({64.f, 64.f});
    glass->drawDot({32.f, 32.f}, 31.f, ccColor4F{0.22f, 0.66f, 0.98f, 0.28f});
    glass->drawDot({32.f, 32.f}, 27.f, ccColor4F{0.08f, 0.19f, 0.32f, 0.94f});
    glass->drawDot({32.f, 32.f}, 23.f, ccColor4F{0.12f, 0.32f, 0.49f, 0.92f});
    glass->drawSegment(
        {17.f, 44.f}, {43.f, 44.f}, 1.35f,
        ccColor4F{0.78f, 0.93f, 1.f, 0.82f}
    );
    bubble->addChild(glass, 0);

    auto* glyph = CCLabelBMFont::create("R", "bigFont.fnt");
    if (!glyph) return;
    glyph->setPosition({32.f, 29.f});
    glyph->setScale(0.88f);
    glyph->setColor({235, 248, 255});
    bubble->addChild(glyph, 1);

    auto* item = createRenderLabelMenuItem(bubble, target, selector);
    if (!item) return;
    item->setID("render-glass-bubble-button");

    auto* menu = CCMenu::create(item, nullptr);
    if (!menu) return;

    CCPoint position{};
    constexpr float hitboxWidth = 78.f;
    constexpr float hitboxHeight = 78.f;
    if (!findFreePauseButtonPosition(
            root, hitboxWidth, hitboxHeight, position
        )) {
        auto* director = CCDirector::sharedDirector();
        if (!director) return;
        auto const screen = director->getWinSize();
        position = CCPoint{screen.width - 48.f, screen.height * 0.52f};
    }

    menu->setPosition(position);
    menu->setID(menuId);
    root->addChild(menu, 100002);
}

void installPauseRenderSettingsButton(
    PauseLayer* layer, CCObject* target, SEL_MenuHandler selector
) {
    if (!layer || !target || !selector) return;
#if GEODE_COMP_GD_VERSION >= 22090
    auto* root = static_cast<CCNode*>(layer->m_mainLayer);
    if (!root) root = layer;
#else
    auto* root = static_cast<CCNode*>(layer);
#endif
    installRenderBubble(
        root, target, selector, "render-pause-settings-menu"
    );
}

void openPerformanceGraph(
    CCNode* owner,
    CCObject* closeTarget,
    SEL_MenuHandler closeHandler,
    CCObject* captureTarget,
    SEL_MenuHandler captureHandler,
    CCObject* extremesTarget,
    SEL_MenuHandler extremesHandler
) {
    if (!owner || !closeTarget || !closeHandler
        || !captureTarget || !captureHandler
        || !extremesTarget || !extremesHandler) return;
    if (g_performanceGraphVisible && g_performanceGraphPanel) {
        if (g_performanceGraphOwner == owner) {
            updatePerformanceGraph();
            return;
        }
        closePerformanceGraph();
    }

    auto* director = CCDirector::sharedDirector();
    if (!director) return;
    auto const screen = director->getWinSize();

    auto const panelWidth = std::min(
        screen.width - 16.f, std::max(220.f, screen.width * 0.92f)
    );
    auto const panelHeight = std::min(
        screen.height - 16.f, std::max(210.f, screen.height * 0.94f)
    );
    auto* panel = CCDrawNode::create();
    if (!panel) return;

    panel->setContentSize({panelWidth, panelHeight});
    panel->setAnchorPoint({0.f, 0.f});
    panel->setPosition({
        (screen.width - panelWidth) * 0.5f,
        (screen.height - panelHeight) * 0.5f
    });
    panel->setID("render-performance-graph");
    panel->drawRect(
        {0.f, 0.f}, {panelWidth, panelHeight},
        ccColor4F{0.025f, 0.045f, 0.085f, 0.96f},
        0.f, ccColor4F{0.f, 0.f, 0.f, 0.f}
    );
    owner->addChild(panel, 100000);

    g_performanceGraphPanel = panel;
    g_performanceGraphOwner = owner;

    // Opening the report displays samples from the previous active gameplay capture.
    // Capture is started/stopped explicitly from the panel and survives pause/resume.
    g_performanceGraphVisible = true;

    auto addText = [&](char const* value, CCPoint position, float scale, bool large) {
        auto* label = CCLabelBMFont::create(
            value, large ? "bigFont.fnt" : "chatFont.fnt"
        );
        if (!label) return static_cast<CCLabelBMFont*>(nullptr);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition(position);
        label->setColor({225, 235, 250});
        panel->addChild(label, 10);
        setPerformanceGraphLabel(label, value, scale);
        return label;
    };

    addText(
        "RENDER  |  PERFILADOR EN VIVO",
        {14.f, panelHeight - 20.f}, 0.34f, true
    );
    auto* captureLabel = CCLabelBMFont::create(
        g_performanceCaptureEnabled ? "CAPTURA ACTIVA — DETENER" : "INICIAR CAPTURA",
        "chatFont.fnt"
    );
    if (captureLabel) {
        captureLabel->setScale(0.44f);
        captureLabel->setColor(g_performanceCaptureEnabled
            ? ccColor3B{135, 245, 170} : ccColor3B{145, 205, 255});
        auto* captureItem = createRenderLabelMenuItem(
            captureLabel, captureTarget, captureHandler
        );
        if (captureItem) {
            auto* captureMenu = CCMenu::create(captureItem, nullptr);
            if (captureMenu) {
                captureMenu->setPosition({panelWidth - 150.f, panelHeight - 20.f});
                panel->addChild(captureMenu, 1001);
                g_performanceGraphCaptureLabel = captureLabel;
            }
        }
    }
    addText("FPS (24 s)", {14.f, panelHeight - 48.f}, 0.44f, false);
    addText("FRAME TIME (ms)", {14.f, panelHeight - 112.f}, 0.44f, false);

    auto* extremesLabel = CCLabelBMFont::create("EXTREMOS", "chatFont.fnt");
    if (extremesLabel) {
        extremesLabel->setScale(0.46f);
        extremesLabel->setColor({145, 205, 255});
        auto* extremesItem = createRenderLabelMenuItem(
            extremesLabel, extremesTarget, extremesHandler
        );
        if (extremesItem) {
            auto* extremesMenu = CCMenu::create(extremesItem, nullptr);
            if (extremesMenu) {
                extremesMenu->setPosition({
                    panelWidth - 88.f, panelHeight - 48.f
                });
                extremesMenu->setID("render-fps-extremes-menu");
                extremesItem->setID("render-fps-extremes-button");
                panel->addChild(extremesMenu, 1001);
            }
        }
    }

    g_performanceGraphPrimary = addText(
        "Esperando muestras...", {14.f, 118.f}, 0.54f, false
    );
    g_performanceGraphSecondary = addText(
        "B/CORE/SAVE -- | Q -- | TEX --", {14.f, 102.f}, 0.52f, false
    );
    g_performanceGraphMetrics = addText(
        "GPU N/D | CPU V -- M -- R -- | P --/--", {14.f, 86.f}, 0.50f, false
    );
    g_performanceGraphVisibility = addText(
        "VIS PRE -- AREA -- ENTER -- PART -- REST --", {14.f, 134.f}, 0.42f, false
    ); 
    g_performanceGraphParticleCull = addText(
        "PARTICLE CULL OFF | TEST 0 SKIP 0 SCAN 0 CPU --",
        {14.f, 150.f}, 0.42f, false
    );
    g_performanceGraphDiagnostics = addText(
        "DEBUG: CULL DISABLED | GAME FR:0 | GPU QUERY:N/D",
        {14.f, 166.f}, 0.42f, false
    );
    g_performanceGraphBlockers = addText(
        "BLK U/P/SH/CA/G 0/0/0/0/0 | T/VZ/Z/BL/X6 0/0/0/0/0",
        {14.f, 70.f}, 0.48f, false
    );
    g_performanceGraphOrderSummary = addText(
        "Z 0/0 | UZ 0 ZT 0 PT 0 PU 0 | VZ+ 0 VZ! 0 | ORD Y TR N UC N",
        {14.f, 54.f}, 0.48f, false
    );
    g_performanceGraphOrderFirst = addText(
        "A --", {14.f, 38.f}, 0.46f, false
    );
    g_performanceGraphOrderSecond = addText(
        "B --", {14.f, 22.f}, 0.46f, false
    );
    g_performanceGraphGles = addText(
        rendercore::kGlesCapabilityStatusText, {14.f, 6.f}, 0.44f, false
    );

    g_fpsGraphNode = CCDrawNode::create();
    g_frameTimeGraphNode = CCDrawNode::create();
    if (g_fpsGraphNode && g_frameTimeGraphNode) {
        panel->addChild(g_fpsGraphNode, 5);
        panel->addChild(g_frameTimeGraphNode, 5);
    }
    else {
        closePerformanceGraph();
        return;
    }

    auto* closeLabel = CCLabelBMFont::create("CERRAR X", "chatFont.fnt");
    if (closeLabel) {
        closeLabel->setScale(0.42f);
        closeLabel->setColor({255, 205, 120});
        auto* closeItem = createRenderLabelMenuItem(
            closeLabel, closeTarget, closeHandler
        );
        if (closeItem) {
            auto* closeMenu = CCMenu::create(closeItem, nullptr);
            if (closeMenu) {
                closeMenu->setPosition({panelWidth - 48.f, panelHeight - 20.f});
                panel->addChild(closeMenu, 1000);
            }
        }
    }

    updatePerformanceGraph();
}

void registerSceneResolutionSettingListeners() {
#if !defined(__APPLE__)
    listenForSettingChanges<bool>("scene-resolution-enabled",[](bool) {
        refreshRuntimeSettings();
    });
    listenForSettingChanges<std::int64_t>("scene-resolution-scale",[](std::int64_t value) {
        if (auto* mod = Mod::get()) {
            auto const normalized = std::clamp<std::int64_t>(value, 20, 100);
            if (normalized != value) {
                mod->setSettingValue<std::int64_t>("scene-resolution-scale", normalized);
                return;
            }
        }
        g_sceneResolutionController.reset();
        refreshRuntimeSettings();
    });
    listenForSettingChanges<bool>("scene-resolution-adaptive",[](bool) {
        g_sceneResolutionController.reset();
        refreshRuntimeSettings();
    });
    listenForSettingChanges<std::string>("performance-mode",[](std::string) {
        refreshRuntimeSettings();
    });
#endif
}

void registerDrawDivideSettingListeners() {
    auto* mod=Mod::get(); if(!mod)return;
    g_confirmedDrawDivideProfile=mod->getSettingValue<std::string>("draw-divide-profile");
#if defined(__APPLE__)
    // The current snapshot path has EGL/WGL ownership checks but no EAGL
    // context identity implementation. Keep Draw Divide unavailable on iOS.
    g_confirmedDrawDivideEnabled = false;
    g_cachedDrawDivideEnabled = false;
    if (mod->getSettingValue<bool>("draw-divide")) {
        mod->setSettingValue<bool>("draw-divide", false);
    }
    listenForSettingChanges<bool>("draw-divide",[](bool enabled) {
        if (!enabled) return;
        if (auto* currentMod = Mod::get()) {
            currentMod->setSettingValue<bool>("draw-divide", false);
        }
        createQuickPopup(
            "Draw Divide no disponible en iOS",
            "Esta compilación incluye el resto de Render, pero la captura de escena de Draw Divide todavía no tiene una implementación segura para el contexto gráfico de iOS. El ajuste se mantendrá desactivado; la simulación y el dibujo nativos de Geometry Dash no se modifican.",
            "Cerrar",
            "Entendido",
            [](auto, bool) {}
        );
    });
#else
    g_drawDivideConfirmedVersion =
        mod->getSavedValue<std::string>("draw-divide-confirmed-version", "");
    auto const currentVersion = mod->getVersion().toVString();
    if (g_drawDivideConfirmedVersion != currentVersion) {
        // Never carry an old, previously suspended "true" value into a new
        // renderer implementation without a fresh explicit confirmation.
        if (mod->getSettingValue<bool>("draw-divide")) {
            mod->setSettingValue<bool>("draw-divide", false);
        }
        g_confirmedDrawDivideEnabled = false;
    }
    else {
        g_confirmedDrawDivideEnabled = mod->getSettingValue<bool>("draw-divide");
    }
    g_cachedDrawDivideEnabled = g_confirmedDrawDivideEnabled;
    listenForSettingChanges<bool>("draw-divide",[](bool enabled) {
        if (enabled == g_confirmedDrawDivideEnabled) return;
        auto* currentMod = Mod::get();
        if (!currentMod) return;
        if (!enabled) {
            g_confirmedDrawDivideEnabled = false;
            g_cachedDrawDivideEnabled = false;
            g_drawDivideEngine.reset();
            g_forceFullDrawNext = true;
            g_replayDrawDivideSnapshot = false;
            g_captureDrawDivideSnapshot = false;
            releaseDrawDivideSnapshot();
            return;
        }

        currentMod->setSettingValue<bool>("draw-divide", false);
        createQuickPopup(
            "Activar Draw Divide experimental",
            "Render reutilizará una captura de la escena para reducir los dibujos completos. Geometry Dash seguirá ejecutando su Director, scheduler, controles y físicas nativos en cada ciclo. Las animaciones se actualizarán visualmente con menos frecuencia, por lo que el juego puede verse menos fluido. La captura ocupa memoria de vídeo y añade una copia de pantalla. No se ha probado aún en tu dispositivo. ¿Quieres activarlo?",
            "Cancelar",
            "Activar",
            [](auto, bool confirmed) {
                if (!confirmed) return;
                auto* acceptedMod = Mod::get();
                if (!acceptedMod) return;
                g_confirmedDrawDivideEnabled = true;
                g_drawDivideConfirmedVersion = acceptedMod->getVersion().toVString();
                acceptedMod->setSavedValue<std::string>(
                    "draw-divide-confirmed-version", g_drawDivideConfirmedVersion
                );
                acceptedMod->setSettingValue<bool>("draw-divide", true);
                g_cachedDrawDivideEnabled = true;
                g_drawDivideEngine.reset();
                g_forceFullDrawNext = true;
                g_replayDrawDivideSnapshot = false;
                g_captureDrawDivideSnapshot = false;
            }
        );
    });
#endif
    g_confirmedDrawDivideCustomHz=std::clamp<std::int64_t>(mod->getSettingValue<std::int64_t>("draw-divide-custom-hz"),20,1000);
#if defined(__APPLE__)
    // These settings are retained for consistency, but do not control drawing on iOS.
    listenForSettingChanges<std::string>("draw-divide-profile",[](std::string value) {
        g_confirmedDrawDivideProfile = std::move(value);
    });
    listenForSettingChanges<std::int64_t>("draw-divide-custom-hz",[](std::int64_t value) {
        auto const normalized = std::clamp<std::int64_t>(value, 20, 1000);
        g_confirmedDrawDivideCustomHz = normalized;
        if (normalized != value) {
            if (auto* currentMod = Mod::get()) {
                currentMod->setSettingValue<std::int64_t>("draw-divide-custom-hz", normalized);
            }
        }
    });
#else
    listenForSettingChanges<std::string>("draw-divide-profile",[](std::string value){
        if(value==g_confirmedDrawDivideProfile)return;
        auto* currentMod=Mod::get();if(!currentMod)return;
        if(value=="Auto agresivo (60/45/30)"||value=="Hz nativo"){g_confirmedDrawDivideProfile=value;return;}
        currentMod->setSettingValue<std::string>("draw-divide-profile",g_confirmedDrawDivideProfile);
        createQuickPopup("Confirmar perfil manual",
            "Este perfil cambia la frecuencia de actualización visual. En los ciclos intermedios Render muestra la última captura completa de la escena; Geometry Dash sigue ejecutando su Director y scheduler nativos en todos los ciclos. La animación visual puede sentirse menos fluida y la copia de pantalla tiene un coste propio. Render no cambia los Hz físicos de la pantalla. ¿Quieres continuar?",
            "Cancelar","Estoy seguro",[value=std::move(value)](auto,bool confirmed){
                if(!confirmed)return;g_confirmedDrawDivideProfile=value;
                if(auto* acceptedMod=Mod::get())acceptedMod->setSettingValue<std::string>("draw-divide-profile",value);
            });
    });
    listenForSettingChanges<std::int64_t>("draw-divide-custom-hz",[](std::int64_t value){
        auto* currentMod=Mod::get();if(!currentMod)return;
        auto const normalized=std::clamp<std::int64_t>(value,20,1000);
        if(normalized!=value){currentMod->setSettingValue<std::int64_t>("draw-divide-custom-hz",normalized);return;}
        if(value==g_confirmedDrawDivideCustomHz)return;
        if(g_confirmedDrawDivideProfile!="Personalizado"){g_confirmedDrawDivideCustomHz=value;return;}
        currentMod->setSettingValue<std::int64_t>("draw-divide-custom-hz",g_confirmedDrawDivideCustomHz);
        auto const warning="Vas a guardar "+std::to_string(value)+" FPS como objetivo visual. Los ciclos intermedios mostrarán la última captura completa; el Director y scheduler nativos seguirán ejecutándose en cada ciclo. El objetivo se limitará a los Hz disponibles y una cadencia no alineada puede verse irregular. No se cambia la frecuencia física de la pantalla. ¿Confirmas?";
        createQuickPopup("Confirmar objetivo personalizado",warning.c_str(),"Cancelar","Confirmar",[value](auto,bool confirmed){
            if(!confirmed)return;g_confirmedDrawDivideCustomHz=value;
            if(auto* acceptedMod=Mod::get())acceptedMod->setSettingValue<std::int64_t>("draw-divide-custom-hz",value);
        });
    });
#endif
}

} // namespace

$on_mod(Loaded) {
    registerDrawDivideSettingListeners();
    registerSceneResolutionSettingListeners();
}

class $modify(RenderDirector, CCDirector) {
#if GEODE_COMP_GD_VERSION >= 22090
    void noteInput() {
        noteDrawDivideInteraction(std::chrono::milliseconds(250));
        CCDirector::noteInput();
    }
#endif

    void drawScene() {
        if(g_exactOverlapProofFrameSerial==std::numeric_limits<std::uint64_t>::max()) {
            g_exactOverlapBatchStateRegistry.clear();g_exactOverlapProofFrameSerial=1;
        } else ++g_exactOverlapProofFrameSerial;
        auto const now = std::chrono::steady_clock::now();
        double loopFrameMs = 0.0;
        if (g_lastDrawStart.time_since_epoch().count() != 0) {
            loopFrameMs = std::chrono::duration<double, std::milli>(
                now - g_lastDrawStart
            ).count();
        }
        g_lastDrawStart = now;

        // A long suspension can invalidate EGL/WGL texture names. Drop the
        // snapshot without deleting a potentially reused name in the new context.
        if (loopFrameMs > 1000.0) {
            // A long pause can recycle a native context handle. Delete the GL
            // name only when the current context is demonstrably still its owner.
            bool const contextStillOwnsSnapshot =
                g_drawDivideSnapshotContext != 0
                && g_drawDivideSnapshotContext == currentDrawDivideContextIdentity();
            releaseDrawDivideSnapshot(!contextStillOwnsSnapshot);
            g_drawDivideEngine.reset();
            g_forceFullDrawNext = true;
        }
        if (g_drawDivideSnapshotTexture
            && g_drawDivideSnapshotContext != currentDrawDivideContextIdentity()) {
            releaseDrawDivideSnapshot(true);
            g_drawDivideEngine.reset();
            g_forceFullDrawNext = true;
        }

        auto* runningScene = this->getRunningScene();
        if (g_drawDivideSnapshotOwner
            && g_drawDivideSnapshotOwner != runningScene) {
            releaseDrawDivideSnapshot();
            g_drawDivideEngine.reset();
        }

        // Pause UI must always be rendered by the native scene path. Discard
        // gameplay snapshots and disable reduced-resolution rendering before
        // the Director visits the scene; otherwise a stale cached frame or an
        // active render target can scale/rotate the pause composition on devices
        // whose viewport changes while the game is suspended.
        bool const pauseVisualActive =
            g_pauseMenuActive || g_gameplayPaused || this->isPaused();
        if (pauseVisualActive) {
            if (g_drawDivideSnapshotTexture || g_drawDivideSnapshotReady
                || g_replayDrawDivideSnapshot || g_captureDrawDivideSnapshot) {
                releaseDrawDivideSnapshot();
            }
            g_drawDivideEngine.reset();
            g_replayDrawDivideSnapshot = false;
            g_captureDrawDivideSnapshot = false;
#if !defined(__APPLE__)
            g_sceneResolutionVisitEnabled = false;
#endif
        }

        bool const inGameplay =
            PlayLayer::get() && !LevelEditorLayer::get()
            && !g_gameplayPaused && !g_pauseMenuActive && !this->isPaused();
        if (inGameplay) {
            ++g_gameplayLoopCalls;
        }

        // One frame in eight samples the whole Director scene. On the other
        // frames, non-nested GPU queries sample one native batch, particle draw,
        // and ShaderLayer visit independently.
        g_gpuCaptureThisFrame =
            g_performanceCaptureEnabled && inGameplay && !g_performanceGraphVisible;
        // Probe exact batch state only on the same frame as the 0.5 s report.
        g_exactOverlapCaptureThisFrame =
            g_gpuCaptureThisFrame && g_fpsSampleReady
            && std::chrono::duration<double>(now - g_lastFpsSample).count() >= 0.5;
        if (g_gpuCaptureThisFrame) {
            if (g_captureFramesSinceSample != std::numeric_limits<std::uint32_t>::max()) ++g_captureFramesSinceSample;
            if (g_captureTotalGameplayFrames != std::numeric_limits<std::uint32_t>::max()) ++g_captureTotalGameplayFrames;
        }
        g_gpuMeasureWholeSceneThisFrame = false;
        g_gpuBatchProbeNode = nullptr;
#if !defined(__APPLE__)
        g_gpuBatchProbeAtlas = nullptr;
        g_activeBatchAtlasProbe = nullptr;
        g_batchProbeStart = {};
        g_batchAtlasProbeAttemptedThisFrame = false;
#endif
        g_gpuBatchProbeAttemptedThisFrame = false;
        g_gpuParticleTimerAttemptedThisFrame = false;
        g_gpuShaderTimerAttemptedThisFrame = false;
        if (g_gpuCaptureThisFrame) {
            auto const sequence = g_gpuCaptureFrameCounter++;
            g_gpuMeasureWholeSceneThisFrame = (sequence % 8u) == 0u;
            if (g_gpuMeasureWholeSceneThisFrame) {
                g_gpuBatchProbeTarget = static_cast<std::uint32_t>(
                    rendercore::kNoGpuBatchProfileIndex
                );
            }
            else {
                // Advance only on frames eligible for a batch probe. This keeps
                // B0 and every eighth index from colliding with scene samples.
                g_gpuBatchProbeTarget = static_cast<std::uint32_t>(
                    rendercore::gpuBatchProbeIndex(
                        g_gpuBatchProbeSequence++, g_gpuBatchProfileNodeCount
                    )
                );
                auto const trackedCount = std::min<std::size_t>(
                    g_gpuBatchProfileNodeCount, rendercore::kGpuBatchProfileCapacity
                );
                if (g_gpuBatchProbeTarget < trackedCount) {
                    g_gpuBatchProbeNode = g_gpuBatchProfileNodes[g_gpuBatchProbeTarget];
#if !defined(__APPLE__)
                    g_gpuBatchProbeAtlas = g_gpuBatchProfileAtlases[g_gpuBatchProbeTarget];
#endif
                }
            }
        }
        prepareGpuTimerForCapture();

        bool const drawDivideActive = g_cachedDrawDivideEnabled;
        bool const hasPendingScene = drawDivideActive && this->getNextScene() != nullptr;
        bool const interactionCooldown =
            drawDivideActive && now < g_drawDivideInteractionCooldownUntil;
        if (hasPendingScene) {
            releaseDrawDivideSnapshot();
            g_drawDivideEngine.reset();
        }
        if (!g_cachedDrawDivideEnabled && g_drawDivideSnapshotTexture) {
            releaseDrawDivideSnapshot();
            g_drawDivideEngine.reset();
        }

        bool snapshotReady = drawDivideActive
            && g_drawDivideSnapshotReady
            && g_drawDivideSnapshotTexture
            && g_drawDivideSnapshotSprite
            && g_drawDivideSnapshotOwner == runningScene;
        if (snapshotReady) {
            GLint viewport[4] = {0, 0, 0, 0};
            glGetIntegerv(GL_VIEWPORT, viewport);
            auto const logicalWindowSize = this->getWinSize();
            rendercore::DrawDivideSnapshotGeometry const currentGeometry{
                viewport[0], viewport[1], viewport[2], viewport[3],
                logicalWindowSize.width, logicalWindowSize.height
            };
            if (!rendercore::sameDrawDivideSnapshotGeometry(g_drawDivideSnapshotGeometry, currentGeometry)) {
                releaseDrawDivideSnapshot();
                g_drawDivideEngine.reset();
                g_forceFullDrawNext = true;
                snapshotReady = false;
            }
        }
        g_replayDrawDivideSnapshot = false;
        if (drawDivideActive) {
            if (!pauseVisualActive) {
                rendercore::DrawDivideFrameContext gateContext{};
                gateContext.enabled = g_cachedDrawDivideEnabled;
                gateContext.inGameplay = inGameplay;
                gateContext.paused = g_pauseMenuActive || g_gameplayPaused || this->isPaused();
                gateContext.sceneTransitionPending = hasPendingScene;
                gateContext.interactionCooldown = interactionCooldown;
                gateContext.forceFullDraw = g_forceFullDrawNext;
                gateContext.cachedSceneReady = snapshotReady;
                gateContext.sceneSupportsReplay =
                    runningScene
                    && runningScene->getGrid() == nullptr
                    && !typeinfo_cast<CCTransitionScene*>(runningScene);
                gateContext.sceneVisible = runningScene && runningScene->isVisible();
                gateContext.directorFrame = this->getTotalFrames();
                gateContext.elapsedSeconds = loopFrameMs / 1000.0;
                gateContext.refreshHz = g_displayRefreshHz;
                gateContext.targetHz = g_drawDivideTargetHz;
    
                auto const drawDecision = g_drawDivideEngine.decide(gateContext);
                g_replayDrawDivideSnapshot = drawDecision.shouldReplay();
            }
        }
        g_captureDrawDivideSnapshot =
            !pauseVisualActive
            && drawDivideActive
            && inGameplay
            && !hasPendingScene
            && runningScene
            && runningScene->getGrid() == nullptr
            && !typeinfo_cast<CCTransitionScene*>(runningScene)
            && runningScene->isVisible()
            && g_displayRefreshHz >= 30.0
            && g_drawDivideTargetHz >= 20.0;

        // Clear only the previous request, before entering the native scheduler.
        // Any input event raised during this scheduler update can set it again.
        if (!g_replayDrawDivideSnapshot) {
            g_forceFullDrawNext = false;
        }

        double renderedFrameMs = 0.0;
        if (!g_replayDrawDivideSnapshot) {
            if (g_lastSceneDrawStart.time_since_epoch().count() != 0) {
                renderedFrameMs = std::chrono::duration<double, std::milli>(
                    now - g_lastSceneDrawStart
                ).count();
            }
            g_lastSceneDrawStart = now;
            ++g_sceneDrawFrames;
        }

#if !defined(__APPLE__)
        if (!g_replayDrawDivideSnapshot) {
            double frameBudgetHz = g_displayRefreshHz;
            double const animationInterval = this->getAnimationInterval();
            if (std::isfinite(animationInterval) && animationInterval > 0.0001) {
                double const gameTargetHz = 1.0 / animationInterval;
                if (gameTargetHz >= 20.0 && gameTargetHz <= 1000.0) {
                    frameBudgetHz = frameBudgetHz >= 20.0
                        ? std::min(frameBudgetHz, gameTargetHz) : gameTargetHz;
                }
            }
            if (drawDivideActive && g_drawDivideTargetHz >= 20.0) {
                frameBudgetHz = g_displayRefreshHz >= 20.0
                    ? std::min(g_displayRefreshHz, g_drawDivideTargetHz)
                    : g_drawDivideTargetHz;
            }
            if (!std::isfinite(frameBudgetHz) || frameBudgetHz < 20.0) {
                frameBudgetHz = 60.0;
            }

            rendercore::SceneResolutionInput sceneInput{};
            sceneInput.enabled = g_cachedSceneResolutionEnabled
                && inGameplay
                && !g_gameplayPaused
                && !g_pauseMenuActive
                && !this->isPaused()
                && !hasPendingScene
                && !g_ultraLowDetailActive;
            sceneInput.adaptive = g_cachedSceneResolutionAdaptive;
            sceneInput.requestedPercent = g_cachedSceneResolutionScale;
            sceneInput.minimumPercent = 20;
            sceneInput.frameBudgetHz = frameBudgetHz;
            sceneInput.frameMilliseconds = renderedFrameMs;
            int const oldPercent = g_sceneResolutionPercent;
            g_sceneResolutionPercent = g_sceneResolutionController.update(sceneInput);
            if (oldPercent != g_sceneResolutionPercent) {
                log::info(
                    "Render adaptive scene scale: {}% (budget {:.1f} Hz, scene {:.2f} ms)",
                    g_sceneResolutionPercent, frameBudgetHz, renderedFrameMs
                );
            }
            g_sceneResolutionVisitEnabled = sceneInput.enabled
                && g_sceneResolutionPercent < 100
                && !g_sceneResolutionFaulted;
        }
        else {
            g_sceneResolutionVisitEnabled = false;
        }
#endif

        // CRITICAL INVARIANT: every loop still enters the original Director.
        // It calculates delta time, updates the native scheduler once, handles
        // scene transitions, clears/presents the framebuffer and increments frames.
        // Render only replaces the root scene's visit with a cached full-frame sprite.
        g_particleCullScanBudgetRemaining = kParticleCullScanBudgetPerFrame;
        g_particleCullSystemBudgetRemaining = kParticleCullSystemBudgetPerFrame;
        bool const gpuTimerStarted = beginGpuFrameTimer();
        g_drawDivideVisitRoot = runningScene;
        CCDirector::drawScene();
        finishGpuFrameTimer(gpuTimerStarted);
        g_drawDivideVisitRoot = nullptr;
        g_gpuBatchProbeNode = nullptr;
        g_gpuCaptureThisFrame = false;
        g_gpuMeasureWholeSceneThisFrame = false;

        g_replayDrawDivideSnapshot = false;
        g_captureDrawDivideSnapshot = false;
#if defined(__ANDROID__)
        if (!g_glesCapabilities.ready && now >= g_nextGlesProbe) {
            g_nextGlesProbe = now + std::chrono::seconds(1);
            auto capabilities = rendercore::queryCurrentGlesCapabilities();
            if (capabilities.ready) {
                g_glesCapabilities = std::move(capabilities);
                log::info(
                    "Render GLES inventory: {} | {} | {} | fragment units {}/{} | max texture {} | vertex attributes {} | fragment highp {}",
                    g_glesCapabilities.vendor,
                    g_glesCapabilities.renderer,
                    g_glesCapabilities.version,
                    g_glesCapabilities.maxFragmentTextureUnits,
                    g_glesCapabilities.maxCombinedTextureUnits,
                    g_glesCapabilities.maxTextureSize,
                    g_glesCapabilities.maxVertexAttributes,
                    g_glesCapabilities.fragmentHighFloatPrecision
                );
            }
        }
#endif
        updateFpsCounter(this, now, renderedFrameMs);
        g_exactOverlapCaptureThisFrame = false;
    }
};

#if !defined(__APPLE__)
class $modify(RenderDrawDivideSceneNode, CCNode) {
    void visit() {
        if (!g_cachedDrawDivideEnabled
            && (!g_sceneResolutionVisitEnabled || this != g_drawDivideVisitRoot)) {
            CCNode::visit();
            return;
        }

        // This hook is shared by all Cocos nodes, so keep the hot path to a
        // single pointer comparison. Only the active root scene is special.
        bool const isRunningRoot = this == g_drawDivideVisitRoot;

        if (!g_cachedDrawDivideEnabled) {
            bool const sceneScaleBegun = isRunningRoot
                && beginSceneResolutionPass(CCDirector::sharedDirector(), this);
            CCNode::visit();
            if (sceneScaleBegun) {
                finishSceneResolutionPass(CCDirector::sharedDirector());
            }
            return;
        }

        if (isRunningRoot && !this->isVisible()) {
            releaseDrawDivideSnapshot();
            g_drawDivideEngine.reset();
            g_replayDrawDivideSnapshot = false;
            g_captureDrawDivideSnapshot = false;
        }

        if (isRunningRoot && g_replayDrawDivideSnapshot
            && this->isVisible()) {
            bool const snapshotUsable =
                g_drawDivideSnapshotReady
                && g_drawDivideSnapshotSprite
                && g_drawDivideSnapshotTexture;

            if (snapshotUsable
                && this->getGrid() == nullptr
                && !typeinfo_cast<CCTransitionScene*>(this)) {
                // This node is only a screen-space cached image. The native
                // Director has already run the scheduler for this exact loop.
                g_drawDivideSnapshotSprite->visit();
                return;
            }

            // Fail open: never swap an empty frame if the cache is unavailable.
            releaseDrawDivideSnapshot();
            g_drawDivideEngine.reset();
            g_replayDrawDivideSnapshot = false;
            g_captureDrawDivideSnapshot = g_cachedDrawDivideEnabled;
        }

        auto* sceneDirector = CCDirector::sharedDirector();
        bool const sceneScaleBegun = isRunningRoot
            && !g_replayDrawDivideSnapshot
            && beginSceneResolutionPass(sceneDirector, this);
        CCNode::visit();
        if (sceneScaleBegun) {
            finishSceneResolutionPass(sceneDirector);
        }

        // Capture after the complete scene traversal but before the Director's
        // notification overlay and buffer presentation. HUD notifications remain live.
        if (isRunningRoot && g_captureDrawDivideSnapshot && this->isVisible()) {
            if (!captureDrawDivideSnapshot(this)) {
                g_drawDivideSnapshotReady = false;
            }
        }
    }
};
#endif


class RenderGlassPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_modeStatus = nullptr;
    CCLabelBMFont* m_uldmStatus = nullptr;

    CCMenuItem* createGlassButton(
        char const* title,
        CCObject* target,
        SEL_MenuHandler selector,
        CCPoint position
    ) {
        auto* capsule = CCLayer::create();
        if (!capsule) return nullptr;
        capsule->setContentSize({214.f, 34.f});

        auto* surface = CCDrawNode::create();
        if (!surface) return nullptr;
        surface->setContentSize({214.f, 34.f});
        auto const fill = ccColor4F{0.15f, 0.36f, 0.53f, 0.92f};
        auto const edge = ccColor4F{0.56f, 0.82f, 1.f, 0.72f};
        surface->drawRect(
            {9.f, 0.f}, {205.f, 34.f}, fill, 0.f,
            ccColor4F{0.f, 0.f, 0.f, 0.f}
        );
        surface->drawRect(
            {0.f, 9.f}, {214.f, 25.f}, fill, 0.f,
            ccColor4F{0.f, 0.f, 0.f, 0.f}
        );
        surface->drawDot({9.f, 9.f}, 9.f, fill);
        surface->drawDot({205.f, 9.f}, 9.f, fill);
        surface->drawDot({9.f, 25.f}, 9.f, fill);
        surface->drawDot({205.f, 25.f}, 9.f, fill);
        surface->drawSegment({15.f, 31.f}, {199.f, 31.f}, 0.8f, edge);
        capsule->addChild(surface, 0);

        auto* label = CCLabelBMFont::create(title, "chatFont.fnt");
        if (!label) return nullptr;
        label->setPosition({107.f, 17.f});
        label->setScale(0.48f);
        label->setColor({239, 248, 255});
        capsule->addChild(label, 1);

        auto* item = createRenderLabelMenuItem(capsule, target, selector);
        if (!item) return nullptr;
        item->setPosition(position);
        return item;
    }

    void addStatusLabel(
        char const* text,
        CCPoint position,
        ccColor3B color,
        CCLabelBMFont*& output
    ) {
        output = CCLabelBMFont::create(text, "chatFont.fnt");
        if (!output) return;
        output->setPosition(position);
        output->setScale(0.43f);
        output->setColor(color);
        m_mainLayer->addChild(output, 5);
    }

    void updateStatus() {
        auto* mod = Mod::get();
        if (!mod) return;

        if (m_modeStatus) {
            auto const mode = mod->getSettingValue<std::string>("performance-mode");
            auto const isMaximum = mode == "Máxima potencia";
            m_modeStatus->setString(
                isMaximum ? "PERFIL ACTUAL: MAXIMA POTENCIA"
                          : "PERFIL ACTUAL: ESTABILIDAD"
            );
            m_modeStatus->setColor(
                isMaximum ? ccColor3B{132, 236, 190}
                          : ccColor3B{166, 214, 250}
            );
        }

        if (m_uldmStatus) {
            bool const enabled = mod->getSettingValue<bool>("ultra-low-detail");
            m_uldmStatus->setString(
                enabled ? "ULDM PARA EL PROXIMO NIVEL: ACTIVADO"
                        : "ULDM PARA EL PROXIMO NIVEL: DESACTIVADO"
            );
            m_uldmStatus->setColor(
                enabled ? ccColor3B{132, 236, 190}
                        : ccColor3B{188, 205, 224}
            );
        }
    }

    void onChangePerformanceMode(CCObject*) {
        auto* mod = Mod::get();
        if (!mod) return;
        auto const current = mod->getSettingValue<std::string>("performance-mode");
        mod->setSettingValue<std::string>(
            "performance-mode",
            current == "Máxima potencia"
                ? "Estabilidad sin caídas"
                : "Máxima potencia"
        );
        refreshRuntimeSettings();
        updateStatus();
    }

    void onToggleUldm(CCObject*) {
        auto* mod = Mod::get();
        if (!mod) return;
        bool const current = mod->getSettingValue<bool>("ultra-low-detail");
        mod->setSettingValue<bool>("ultra-low-detail", !current);
        updateStatus();
    }

    void onOpenAllSettings(CCObject*) {
        geode::openSettingsPopup(Mod::get());
    }

    bool init() {
        if (!geode::Popup::init(330.f, 270.f))
            return false;

        this->setTitle("RENDER // GLASS CONTROL");

        auto* glass = CCDrawNode::create();
        if (!glass) return false;
        glass->setContentSize({306.f, 236.f});
        glass->setAnchorPoint({0.f, 0.f});
        auto const fill = ccColor4F{0.025f, 0.075f, 0.13f, 0.82f};
        auto const edge = ccColor4F{0.43f, 0.75f, 0.94f, 0.54f};
        glass->drawRect(
            {12.f, 0.f}, {294.f, 236.f}, fill, 0.f,
            ccColor4F{0.f, 0.f, 0.f, 0.f}
        );
        glass->drawRect(
            {0.f, 12.f}, {306.f, 224.f}, fill, 0.f,
            ccColor4F{0.f, 0.f, 0.f, 0.f}
        );
        glass->drawDot({12.f, 12.f}, 12.f, fill);
        glass->drawDot({294.f, 12.f}, 12.f, fill);
        glass->drawDot({12.f, 224.f}, 12.f, fill);
        glass->drawDot({294.f, 224.f}, 12.f, fill);
        glass->drawSegment({20.f, 222.f}, {286.f, 222.f}, 1.1f, edge);
        glass->drawSegment({20.f, 14.f}, {286.f, 14.f}, 0.7f,
            ccColor4F{0.43f, 0.75f, 0.94f, 0.25f});
        m_mainLayer->addChild(glass, 1);

        auto* subtitle = CCLabelBMFont::create(
            "AJUSTES RAPIDOS  /  RENDER CORE", "chatFont.fnt"
        );
        if (subtitle) {
            subtitle->setPosition({165.f, 218.f});
            subtitle->setScale(0.47f);
            subtitle->setColor({204, 229, 248});
            m_mainLayer->addChild(subtitle, 5);
        }

        addStatusLabel(
            "PERFIL ACTUAL: ESTABILIDAD",
            {165.f, 185.f},
            ccColor3B{166, 214, 250},
            m_modeStatus
        );
        addStatusLabel(
            "ULDM PARA EL PROXIMO NIVEL: DESACTIVADO",
            {165.f, 112.f},
            ccColor3B{188, 205, 224},
            m_uldmStatus
        );

        auto* menu = CCMenu::create();
        if (!menu) return false;
        menu->setPosition({0.f, 0.f});
        menu->setID("render-glass-control-menu");

        auto* modeButton = createGlassButton(
            "CAMBIAR PERFIL DE RENDIMIENTO",
            this, menu_selector(RenderGlassPopup::onChangePerformanceMode),
            {165.f, 153.f}
        );
        auto* uldmButton = createGlassButton(
            "ULDM: ACTIVAR / DESACTIVAR",
            this, menu_selector(RenderGlassPopup::onToggleUldm),
            {165.f, 81.f}
        );
        auto* settingsButton = createGlassButton(
            "ABRIR TODOS LOS AJUSTES",
            this, menu_selector(RenderGlassPopup::onOpenAllSettings),
            {165.f, 42.f}
        );
        if (!modeButton || !uldmButton || !settingsButton) return false;
        menu->addChild(modeButton);
        menu->addChild(uldmButton);
        menu->addChild(settingsButton);
        m_mainLayer->addChild(menu, 10);

        auto* drawDivideNote = CCLabelBMFont::create(
            "DRAW DIVIDE SE CONFIRMA EN AJUSTES COMPLETOS",
            "chatFont.fnt"
        );
        if (drawDivideNote) {
            drawDivideNote->setPosition({165.f, 20.f});
            drawDivideNote->setScale(0.31f);
            drawDivideNote->setColor({166, 193, 218});
            m_mainLayer->addChild(drawDivideNote, 5);
        }

        updateStatus();
        return true;
    }

public:
    static RenderGlassPopup* create() {
        auto* popup = new RenderGlassPopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

void showRenderGlassMenu() {
    auto* popup = RenderGlassPopup::create();
    if (popup) {
        popup->show();
        return;
    }
    geode::openSettingsPopup(Mod::get());
}

class $modify(RenderMenuLayer, MenuLayer) {
    void openRenderMenu(CCObject*) {
        showRenderGlassMenu();
    }

    bool init() {
        if (!MenuLayer::init())
            return false;
        installRenderBubble(
            this, this, menu_selector(RenderMenuLayer::openRenderMenu),
            "render-main-menu-bubble"
        );
        return true;
    }
};

class $modify(RenderPauseLayer, PauseLayer) {
    void openRenderSettings(CCObject*) {
        showRenderGlassMenu();
    }

    void togglePerformanceGraph(CCObject*) {
        if (g_performanceGraphVisible) {
            closePerformanceGraph();
        }
        else {
            openPerformanceGraph(
                this, this, menu_selector(RenderPauseLayer::togglePerformanceGraph),
                this, menu_selector(RenderPauseLayer::togglePerformanceCapture),
                this, menu_selector(RenderPauseLayer::showFpsExtremes)
            );
        }
    }

    void togglePerformanceCapture(CCObject*) {
        ::togglePerformanceCapture();
    }

    void showFpsExtremes(CCObject*) {
        openFpsExtremesOverlay(
            this, menu_selector(RenderPauseLayer::closeFpsExtremes)
        );
    }

    void closeFpsExtremes(CCObject*) {
        dismissFpsExtremesOverlay();
    }

    void customSetup() {
        g_pauseMenuActive = true;
        g_gameplayPaused = true;
        noteDrawDivideInteraction(std::chrono::milliseconds(500));
        PauseLayer::customSetup();
        installPauseGraphButton(
            this, this, menu_selector(RenderPauseLayer::togglePerformanceGraph)
        );
        installPauseRenderSettingsButton(
            this, this, menu_selector(RenderPauseLayer::openRenderSettings)
        );
    }

    void onEnter() {
        g_pauseMenuActive = true;
        g_gameplayPaused = true;
        noteDrawDivideInteraction(std::chrono::milliseconds(500));
        PauseLayer::onEnter();
        closePerformanceGraph();
        addPauseDiagnostics(this);
        // The graph button was installed after native pause controls were built
        // in customSetup(), using their actual hitboxes to select free space.
    }

    void onExit() {
        g_pauseMenuActive = false;
        g_gameplayPaused = false;
        g_forceFullDrawNext = true;
        g_drawDivideEngine.reset();
#if !defined(__APPLE__)
        g_sceneResolutionVisitEnabled = false;
#endif
        noteDrawDivideInteraction(std::chrono::milliseconds(500));
        if (g_performanceGraphOwner == this) closePerformanceGraph();
        PauseLayer::onExit();
    }

    void onResume(CCObject* sender) {
        g_pauseMenuActive = false;
        g_gameplayPaused = false;
        g_forceFullDrawNext = true;
        g_drawDivideEngine.reset();
#if !defined(__APPLE__)
        g_sceneResolutionVisitEnabled = false;
#endif
        noteDrawDivideInteraction(std::chrono::milliseconds(500));
        if (g_performanceGraphOwner == this) closePerformanceGraph();
        g_autoPauseCooldownUntil =
            std::chrono::steady_clock::now() + std::chrono::seconds(5);
        g_autoPauseTriggered = false;
        PauseLayer::onResume(sender);
    }
};

class $modify(RenderTrackedSprite, CCSprite) {
    struct Fields { rendercore::DirtySubtreeState subtree{}; };

public:
    bool markSubtreeDirty() {
        auto* batch = this->getBatchNode();
        if (!batch) return true;
        if (!m_fields->subtree.markDirty()) return true;

        auto* parent = this->getParent();
        while (parent && parent != batch) {
            auto* parentSprite = typeinfo_cast<CCSprite*>(parent);
            if (!parentSprite) {
                if (!g_spriteSubtreeFaulted)
                    log::warn("Render clean-subtree optimization disabled: non-sprite parent in batch tree");
                g_spriteSubtreeFaulted = true;
                g_cachedSkipCleanSpriteSubtrees = false;
                g_spriteSubtreePrimePending = false;
                return false;
            }
            auto* trackedParent = static_cast<RenderTrackedSprite*>(parentSprite);
            if (!trackedParent->m_fields->subtree.markDirty()) return true;
            parent = parent->getParent();
        }
        if (parent != batch) {
            if (!g_spriteSubtreeFaulted)
                log::warn("Render clean-subtree optimization disabled: sprite parent chain did not reach its batch node");
            g_spriteSubtreeFaulted = true;
            g_cachedSkipCleanSpriteSubtrees = false;
            g_spriteSubtreePrimePending = false;
            return false;
        }
        return true;
    }

    void markDirtyIfEnabled() {
        if (g_cachedSkipCleanSpriteSubtrees && !g_spriteSubtreeFaulted)
            this->markSubtreeDirty();
    }

    // These public virtual mutators are present in the Geometry Dash 2.2091
    // bindings. setDirty itself is inline and intentionally not hooked.
    void setPosition(CCPoint const& value) {
        CCSprite::setPosition(value);
        markDirtyIfEnabled();
    }
    void setRotation(float value) {
        CCSprite::setRotation(value);
        markDirtyIfEnabled();
    }
    void setRotationX(float value) {
        CCSprite::setRotationX(value);
        markDirtyIfEnabled();
    }
    void setRotationY(float value) {
        CCSprite::setRotationY(value);
        markDirtyIfEnabled();
    }
    void setSkewX(float value) {
        CCSprite::setSkewX(value);
        markDirtyIfEnabled();
    }
    void setSkewY(float value) {
        CCSprite::setSkewY(value);
        markDirtyIfEnabled();
    }
    void setScaleX(float value) {
        CCSprite::setScaleX(value);
        markDirtyIfEnabled();
    }
    void setScaleY(float value) {
        CCSprite::setScaleY(value);
        markDirtyIfEnabled();
    }
    void setScale(float value) {
        CCSprite::setScale(value);
        markDirtyIfEnabled();
    }
    void setVertexZ(float value) {
        CCSprite::setVertexZ(value);
        markDirtyIfEnabled();
    }
    void setAnchorPoint(CCPoint const& value) {
        CCSprite::setAnchorPoint(value);
        markDirtyIfEnabled();
    }
    void setVisible(bool value) {
        CCSprite::setVisible(value);
        markDirtyIfEnabled();
    }
    void setDirtyRecursively(bool value) {
        CCSprite::setDirtyRecursively(value);
        if (value) markDirtyIfEnabled();
    }
    void setTextureRect(CCRect const& value) {
        CCSprite::setTextureRect(value);
        markDirtyIfEnabled();
    }
    void setTextureRect(CCRect const& value, bool rotated, CCSize const& size) {
        CCSprite::setTextureRect(value, rotated, size);
        markDirtyIfEnabled();
    }
    void setDisplayFrame(CCSpriteFrame* frame) {
        CCSprite::setDisplayFrame(frame);
        markDirtyIfEnabled();
    }
    void setBatchNode(CCSpriteBatchNode* batchNode) {
        CCSprite::setBatchNode(batchNode);
        // Avoid allocating per-sprite tracker fields while the optimization is off.
        // When enabled, the one-time PlayLayer priming pass initializes every descendant.
        if (g_cachedSkipCleanSpriteSubtrees && !g_spriteSubtreeFaulted) {
            m_fields->subtree.resetForPrime();
        }
    }

    void addChild(CCNode* child) {
        CCSprite::addChild(child);
        markDirtyIfEnabled();
    }
    void addChild(CCNode* child, int zOrder) {
        CCSprite::addChild(child, zOrder);
        markDirtyIfEnabled();
    }
    void addChild(CCNode* child, int zOrder, int tag) {
        CCSprite::addChild(child, zOrder, tag);
        markDirtyIfEnabled();
    }
    void removeChild(CCNode* child, bool cleanup) {
        CCSprite::removeChild(child, cleanup);
        markDirtyIfEnabled();
    }
    void removeAllChildrenWithCleanup(bool cleanup) {
        CCSprite::removeAllChildrenWithCleanup(cleanup);
        markDirtyIfEnabled();
    }
    void reorderChild(CCNode* child, int zOrder) {
        CCSprite::reorderChild(child, zOrder);
        markDirtyIfEnabled();
    }

    void updateTransform() {
#if !defined(CC_SPRITE_DEBUG_DRAW) || CC_SPRITE_DEBUG_DRAW == 0
        // Conservative leaf-only fast path: use live Cocos dirty flags, not
        // the custom subtree tracker that remains disabled after the Android
        // stability incident. Never skip branches with children.
        auto* const batchNode = this->getBatchNode();
        if (batchNode && g_spriteForceTraversalDepth == 0) {
            auto* const children = this->getChildren();
            bool const hasChildren = children && children->count() != 0;
            if (rendercore::shouldSkipStatelessCleanBatchLeafTransform(
                    true, false, this->isDirty(), this->m_bRecursiveDirty,
                    hasChildren)) {
                return;
            }
        }
        // A tracked-clean subtree has no pending quad or transform updates.
        // Keep debug-draw builds on the native path.
        bool const subtreeTrackedClean =
            g_cachedSkipCleanSpriteSubtrees
            && !g_spriteSubtreeFaulted
            && this->shouldSkipCleanSubtree();
        if (rendercore::shouldSkipCleanBatchSubtreeTransform(
                g_cachedSkipCleanSpriteSubtrees,
                subtreeTrackedClean,
                this->getBatchNode() != nullptr,
                g_spriteSubtreePrimePending,
                g_spriteForceTraversalDepth != 0,
                this->isDirty(),
                this->m_bRecursiveDirty)) {
            return;
        }
#endif
        bool const forceDescendants =
            g_cachedSkipCleanSpriteSubtrees
            && !g_spriteSubtreeFaulted
            && this->getBatchNode()
            && this->m_bRecursiveDirty;
        if (forceDescendants) ++g_spriteForceTraversalDepth;
        CCSprite::updateTransform();
        if (forceDescendants) --g_spriteForceTraversalDepth;
    }

    bool shouldSkipCleanSubtree() {
        return m_fields->subtree.shouldSkip(
            g_cachedSkipCleanSpriteSubtrees,
            this->getBatchNode() != nullptr,
            g_spriteSubtreePrimePending
        );
    }

    static bool canSkipBatchRootUpdate(
        CCNode* child, CCSpriteBatchNode* batch
    ) {
        // CCSpriteBatchNode accepts CCSprite children only. Match that native
        // contract, but skip the virtual call when this complete branch is clean.
        if (!child || !batch || !g_cachedSkipCleanSpriteSubtrees
            || g_spriteSubtreeFaulted || g_spriteSubtreePrimePending
            || g_spriteForceTraversalDepth != 0) {
            return false;
        }

        auto* sprite = static_cast<CCSprite*>(child);
        if (sprite->getBatchNode() != batch || sprite->isDirty()
            || sprite->m_bRecursiveDirty) {
            return false;
        }

        auto* trackedSprite = static_cast<RenderTrackedSprite*>(sprite);
        return rendercore::shouldSkipCleanBatchSubtreeTransform(
            true,
            trackedSprite->shouldSkipCleanSubtree(),
            true,
            false,
            false,
            false,
            false
        );
    }

    void beginSubtreeTraversal() {
        m_fields->subtree.beginTraversal();
    }

    void resetSubtreeStateForPrime() { m_fields->subtree.resetForPrime(); }
    void markSubtreeStateForPrime() { this->markSubtreeDirty(); }

    static bool primePlayLayer(PlayLayer* layer) {
        if (!layer || !layer->m_batchNodes) return false;
        auto const batchCount = layer->m_batchNodes->count();

        for (unsigned int i=0; i<batchCount; ++i) {
            auto* batch = typeinfo_cast<CCSpriteBatchNode*>(layer->m_batchNodes->objectAtIndex(i));
            if (!batch) {
                log::warn("Render clean-subtree optimization disabled: invalid batch entry");
                g_spriteSubtreeFaulted = true; g_cachedSkipCleanSpriteSubtrees = false;
                g_spriteSubtreePrimePending = false; return false;
            }
            auto* descendants=batch->getDescendants();
            if (!descendants) continue;
            for (unsigned int j=0; j<descendants->count(); ++j) {
                auto* sprite=typeinfo_cast<CCSprite*>(descendants->objectAtIndex(j));
                if (!sprite) {
                    log::warn("Render clean-subtree optimization disabled: non-sprite descendant in batch atlas");
                    g_spriteSubtreeFaulted = true; g_cachedSkipCleanSpriteSubtrees = false;
                    g_spriteSubtreePrimePending = false; return false;
                }
                static_cast<RenderTrackedSprite*>(sprite)->resetSubtreeStateForPrime();
            }
        }
        std::uint64_t spriteCount=0;
        for (unsigned int i=0; i<batchCount; ++i) {
            auto* batch=static_cast<CCSpriteBatchNode*>(layer->m_batchNodes->objectAtIndex(i));
            auto* descendants=batch->getDescendants();
            if (!descendants) continue;
            for (unsigned int j=0; j<descendants->count(); ++j) {
                auto* sprite=static_cast<CCSprite*>(descendants->objectAtIndex(j));
                static_cast<RenderTrackedSprite*>(sprite)->markSubtreeStateForPrime();
                ++spriteCount;
            }
        }
        g_spriteSubtreePrimePending=false;
        log::info("Render clean-subtree tracker primed: batches={} sprites={}",batchCount,spriteCount);
        return true;
    }
};

class $modify(RenderNodeSubtreeTraversal, CCNode) {
    void updateTransform() {
        if (g_cachedSkipCleanSpriteSubtrees && !g_spriteSubtreeFaulted) {
            auto* sprite = typeinfo_cast<CCSprite*>(this);
            if (sprite && sprite->getBatchNode()) {
                auto* trackedSprite = static_cast<RenderTrackedSprite*>(sprite);
                if (g_spriteForceTraversalDepth == 0
                    && trackedSprite->shouldSkipCleanSubtree()) {
                    return;
                }
                // A dirty-recursive frame must visit every descendant. Reset each
                // node's tracker as the native traversal reaches it.
                trackedSprite->beginSubtreeTraversal();
            }
        }
        CCNode::updateTransform();
    }
};

// Sample at most one batch per capture frame, keyed by its original
// index in PlayLayer::m_batchNodes. The atlas draw remains exactly once.

#if !defined(__APPLE__)
// Experimental compact path: one GL draw for an arbitrarily fragmented keep-list.
// The atlas VBO is read-only and must already be clean. The native EBO is never
// modified; client-side indices are used for this draw and the prior EBO binding
// is restored immediately afterwards.
bool drawAtlasWithCompactIndices(
    CCTextureAtlas* atlas,
    std::vector<GLushort> const& indices
) {
    if (!atlas || indices.empty() || !atlas->getTexture()
        || atlas->m_pBuffersVBO[0] == 0 || indices.size() >
            static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())) {
        return false;
    }

    ccGLBindTexture2D(atlas->getTexture()->getName());
    glBindBuffer(GL_ARRAY_BUFFER, atlas->m_pBuffersVBO[0]);
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_PosColorTex);

    GLsizei const stride = static_cast<GLsizei>(sizeof(ccV3F_C4B_T2F));
    glVertexAttribPointer(
        kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void const*>(offsetof(ccV3F_C4B_T2F, vertices))
    );
    glVertexAttribPointer(
        kCCVertexAttrib_Color, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride,
        reinterpret_cast<void const*>(offsetof(ccV3F_C4B_T2F, colors))
    );
    glVertexAttribPointer(
        kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void const*>(offsetof(ccV3F_C4B_T2F, texCoords))
    );

    GLint previousElementBuffer = 0;
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &previousElementBuffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDrawElements(
        GL_TRIANGLES, static_cast<GLsizei>(indices.size()),
        GL_UNSIGNED_SHORT, indices.data()
    );
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLuint>(previousElementBuffer));
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    CC_INCREMENT_GL_DRAWS(1);
    return true;
}
#endif

class $modify(RenderSpriteBatchNode, CCSpriteBatchNode) {
#if !defined(__APPLE__)
    bool drawWithCleanSubtreeFastPath() {
        auto* atlas = this->getTextureAtlas();
        auto* children = this->getChildren();
        if (!atlas || (children && (!children->data
            || (children->data->num > 0 && !children->data->arr)))) {
            return false;
        }

        CC_PROFILER_START("CCSpriteBatchNode - draw");
        if (atlas->getTotalQuads() == 0) {
            return true;
        }

        // Preserve the stock Cocos shader/server-state setup exactly.
        CC_NODE_DRAW_SETUP();

        if (children) {
            auto** objects = children->data->arr;
            auto const count = children->data->num;
            for (unsigned int i = 0; i < count; ++i) {
                auto* child = static_cast<CCNode*>(objects[i]);
                if (!RenderTrackedSprite::canSkipBatchRootUpdate(child, this)) {
                    // Same virtual updateTransform call, same child-array order.
                    child->updateTransform();
                }
            }
        }

        // Re-read after child transforms: atlas membership can change during the
        // update pass. Invalid bounds use the one native batch fallback.
        auto const total = atlas->getTotalQuads();
        if (total > atlas->getCapacity()) {
            CC_PROFILER_STOP("CCSpriteBatchNode - draw");
            return false;
        }

        auto const blend = this->m_blendFunc;
        ccGLBlendFunc(blend.src, blend.dst);
        std::array<float, 16> batchClipMvp{};
        bool const screenCullActive = (g_cachedScreenQuadCull || g_cachedGpuQuadCull)
            && !g_gpuCaptureThisFrame
            && currentBatchClipMvp(batchClipMvp);

        // A cached quad classification belongs to the GL context and exact
        // atlas allocations that were scanned. A context loss invalidates all of
        // them for this level; fail open to Cocos' one native atlas draw.
        auto const contextIdentity = currentDrawDivideContextIdentity();
        if (contextIdentity == 0) {
            rendercore::resetGpuQuadCullForCurrentContext(0);
            g_batchQuadFilterContextFaulted = true;
            g_cachedBatchQuadFilter = false;
            g_batchQuadFilterCache.fill({});
        }
        else if (g_batchQuadFilterContextIdentity == 0) {
            rendercore::resetGpuQuadCullForCurrentContext(contextIdentity);
            g_batchQuadFilterContextIdentity = contextIdentity;
        }
        else if (g_batchQuadFilterContextIdentity != contextIdentity) {
            rendercore::resetGpuQuadCullForCurrentContext(contextIdentity);
            g_batchQuadFilterContextFaulted = true;
            g_cachedBatchQuadFilter = false;
            g_batchQuadFilterCache.fill({});
            log::warn("Render quad filter disabled after GL context replacement; native atlas drawing restored");
        }

        bool filteredDraw = false;
        if ((g_cachedBatchQuadFilter || g_cachedCompactAtlasDraw || screenCullActive) && !g_batchQuadFilterContextFaulted
            && !g_gpuCaptureThisFrame
            && total >= rendercore::kBatchQuadFilterMinTotal
            && !atlas->isDirty()
            && atlas->m_pQuads
            && atlas->getTexture()
            && atlas->m_pBuffersVBO[0] != 0
            && atlas->m_pBuffersVBO[1] != 0
            && !this->m_bManualSortAllChildrenDirty
            && this->getGrid() == nullptr) {
            if (!g_batchQuadFilterStockProgram) {
                auto* shaderCache = CCShaderCache::sharedShaderCache();
                g_batchQuadFilterStockProgram = shaderCache
                    ? shaderCache->programForKey(kCCShader_PositionTextureColor)
                    : nullptr;
            }
            auto* stockProgram = g_batchQuadFilterStockProgram;
            auto* currentProgram = this->getShaderProgram();

            if (stockProgram && currentProgram == stockProgram
                && g_cachedGpuQuadCull && screenCullActive) {
                filteredDraw = rendercore::trySubmitGpuQuadCull(
                    atlas, stockProgram, batchClipMvp, contextIdentity
                );
            }

            if (stockProgram && currentProgram == stockProgram && !filteredDraw
                && !g_cachedAggressiveFrustumCull) {
                auto const atlasAddress = reinterpret_cast<std::uintptr_t>(atlas);
                auto const cacheHash = (atlasAddress >> 4u)
                    ^ (atlasAddress >> 13u) ^ (atlasAddress >> 21u);
                auto const cacheIndex = cacheHash % kBatchQuadFilterCacheCapacity;
                auto& cache = g_batchQuadFilterCache[cacheIndex];
                auto* texture = atlas->getTexture();
                bool const cacheMatches =
                    cache.valid
                    && cache.batch == this
                    && cache.atlas == atlas
                    && cache.texture == texture
                    && cache.shader == currentProgram
                    && cache.totalQuads == total
                    && cache.atlasCapacity == atlas->getCapacity()
                    && cache.contextIdentity == contextIdentity
                    && cache.quadDataIdentity == reinterpret_cast<std::uintptr_t>(atlas->m_pQuads)
                    && cache.vertexVbo == atlas->m_pBuffersVBO[0]
                    && cache.indexVbo == atlas->m_pBuffersVBO[1]
                    && cache.indexDataIdentity == reinterpret_cast<std::uintptr_t>(atlas->m_pIndices)
                    && cache.compactAttempted == (g_cachedCompactAtlasDraw && total <= rendercore::kCompactAtlasMaxQuads && atlas->m_pIndices != nullptr)
                    && cache.screenCullApplied == screenCullActive
                    && (!screenCullActive || cache.screenCullMvp == batchClipMvp);

                if (!cacheMatches) {
                    cache = {};
                    cache.batch = this;
                    cache.atlas = atlas;
                    cache.texture = texture;
                    cache.shader = currentProgram;
                    cache.totalQuads = total;
                    cache.atlasCapacity = atlas->getCapacity();
                    cache.contextIdentity = contextIdentity;
                    cache.quadDataIdentity = reinterpret_cast<std::uintptr_t>(atlas->m_pQuads);
                    cache.vertexVbo = atlas->m_pBuffersVBO[0];
                    cache.indexVbo = atlas->m_pBuffersVBO[1];
                    cache.indexDataIdentity = reinterpret_cast<std::uintptr_t>(atlas->m_pIndices);
                    cache.screenCullApplied = screenCullActive;
                    cache.screenCullMvp = batchClipMvp;
                    cache.valid = true;

                    bool const compactEligible =
                        g_cachedCompactAtlasDraw
                        && total <= rendercore::kCompactAtlasMaxQuads
                        && atlas->m_pIndices;
                    std::size_t compactCacheEntries = 0;
                    if (compactEligible) {
                        for (auto const& entry : g_batchQuadFilterCache) {
                            if (!entry.compactIndices.empty()) ++compactCacheEntries;
                        }
                        cache.compactAttempted = true;
                    }

                    if (compactEligible
                        && compactCacheEntries < kCompactAtlasIndexCacheCapacity) {
                        cache.compactIndicesBuilt = true;
                        auto const scan = rendercore::buildCollapsedQuadIndices(
                            total,
                            [atlas, screenCullActive, batchClipMvp](std::uint32_t index) {
                            return batchQuadIsDiscardable(
                                atlas, index, screenCullActive, batchClipMvp
                            );
                        },
                            [atlas](std::uint32_t quad, std::uint32_t element) {
                                return atlas->m_pIndices[quad * 6u + element];
                            },
                            cache.compactIndices
                        );
                        cache.visibleQuads = scan.visible;
                        cache.hiddenQuads = scan.hidden;
                        cache.compactIndicesBuilt = true;
                        cache.enabled = rendercore::shouldUseCompactAtlasIndices(
                            total, scan, cache.compactIndices.size()
                        );
                        if (!cache.enabled && !cache.compactIndices.empty()) {
                            std::vector<GLushort>().swap(cache.compactIndices);
                        }
                    }
                    else {
                    auto const scan = rendercore::buildCollapsedQuadRuns(
                        total,
                        [atlas, screenCullActive, batchClipMvp](std::uint32_t index) {
                            return batchQuadIsDiscardable(
                                atlas, index, screenCullActive, batchClipMvp
                            );
                        },
                        cache.runs
                    );
                    cache.visibleQuads = scan.visible;
                    cache.hiddenQuads = scan.hidden;
                    cache.runCount = scan.runCount;
                    cache.enabled = rendercore::shouldFilterCollapsedQuadRuns(total, scan);
                    }
                }

                if (cache.enabled) {
                    if (cache.visibleQuads == 0) {
                        // No non-degenerate quad can contribute pixels with the stock
                        // position/texture/color vertex program.
                        filteredDraw = true;
                    }
                    else if (cache.compactIndicesBuilt) {
                        filteredDraw = drawAtlasWithCompactIndices(atlas, cache.compactIndices);
                    }
                    else {
                        for (std::size_t i = 0; i < cache.runCount; ++i) {
                            auto const& run = cache.runs[i];
                            atlas->drawNumberOfQuads(run.count, run.start);
                        }
                        filteredDraw = true;
                    }
                }
            }
            else {
                auto const atlasAddress = reinterpret_cast<std::uintptr_t>(atlas);
                auto const cacheHash = (atlasAddress >> 4u)
                    ^ (atlasAddress >> 13u) ^ (atlasAddress >> 21u);
                auto const cacheIndex = cacheHash % kBatchQuadFilterCacheCapacity;
                auto& cache = g_batchQuadFilterCache[cacheIndex];
                if (cache.atlas == atlas) cache = {};
            }
        }
        else if (g_cachedBatchQuadFilter
            && (!g_gpuCaptureThisFrame || atlas->isDirty())) {
            // Dirty geometry, unsupported GL storage, manual sorting, grids or
            // custom shaders invalidate the cached slot. Capture-only bypass keeps
            // a clean cache warm; a dirty atlas always invalidates it.
            auto const atlasAddress = reinterpret_cast<std::uintptr_t>(atlas);
            auto const cacheHash = (atlasAddress >> 4u)
                ^ (atlasAddress >> 13u) ^ (atlasAddress >> 21u);
            auto const cacheIndex = cacheHash % kBatchQuadFilterCacheCapacity;
            auto& cache = g_batchQuadFilterCache[cacheIndex];
            if (cache.atlas == atlas) cache = {};
        }

        if (!filteredDraw) {
            // Atlas dirty, non-stock vertex shader, too-fragmented atlas, or too
            // little hidden geometry: keep Cocos' single native atlas draw.
            atlas->drawQuads();
        }

        CC_PROFILER_STOP("CCSpriteBatchNode - draw");
        return true;
    }
#endif

    void draw() {
        if (g_cachedSkipCleanSpriteSubtrees && g_spriteSubtreePrimePending)
            RenderTrackedSprite::primePlayLayer(PlayLayer::get());
        bool gpuStarted = false;
        bool const selectedForCapture =
            g_gpuCaptureThisFrame && !g_gpuMeasureWholeSceneThisFrame
            && this == g_gpuBatchProbeNode
            && rendercore::shouldAttemptGpuRegionProbe(
                g_gpuCaptureThisFrame,
                g_gpuMeasureWholeSceneThisFrame,
                g_gpuBatchProbeAttemptedThisFrame
            );
        std::chrono::steady_clock::time_point cpuDrawStart{};
        if (selectedForCapture) {
            // Keep CPU measurement independent from timer-query availability.
            g_gpuBatchProbeAttemptedThisFrame = true;
            gpuStarted = beginGpuRegionTimer(g_gpuBatchTimeWindows[g_gpuBatchProbeTarget]);
            cpuDrawStart = std::chrono::steady_clock::now();
#if !defined(__APPLE__)
            g_activeBatchAtlasProbe = g_gpuBatchProbeAtlas;
            g_batchProbeStart = cpuDrawStart;
#endif
        }
        bool customDrawCompleted = false;
#if !defined(__APPLE__)
        bool const useCleanSubtreeBatchPath =
            rendercore::shouldUseCleanSubtreeBatchDrawPath(
                g_cachedSkipCleanSpriteSubtrees,
                g_spriteSubtreeFaulted,
                g_spriteSubtreePrimePending,
                PlayLayer::get() != nullptr,
                LevelEditorLayer::get() != nullptr
            );
        if (useCleanSubtreeBatchPath) {
            customDrawCompleted = this->drawWithCleanSubtreeFastPath();
        }
#endif
        bool nativeBatchDrawCalled=false;
        if(!customDrawCompleted) {
            // Exactly one stock fallback draw when the custom path is disabled
            // or rejects an unknown atlas/children storage state.
            CCSpriteBatchNode::draw();
            nativeBatchDrawCalled=true;
        }
#if !defined(__APPLE__)
        if(nativeBatchDrawCalled)captureExactOverlapBatchState(this);
#endif
        if (selectedForCapture) {
            auto const cpuDrawEnd = std::chrono::steady_clock::now();
            auto const elapsedMs = std::chrono::duration<double, std::milli>(cpuDrawEnd - cpuDrawStart).count();
            g_cpuBatchTimeWindows[g_gpuBatchProbeTarget].addMilliseconds(elapsedMs);
#if !defined(__APPLE__)
            g_activeBatchAtlasProbe = nullptr;
            g_batchProbeStart = {};
#endif
        }
        if (gpuStarted) finishGpuRegionTimer(true);
    }
};


// ShaderLayer compatibility path:
// setupShader(bool) is not exposed as a stable hook in the 2.2091 bindings, so this
// hooks the virtual visit() instead. The game's stock setup has already created
// m_renderTexture by the time it is visited. We replace that target once, keeping
// aspect ratio and updating the same size fields used by ShaderLayer::visit/update.
class $modify(RenderShaderLayer, ShaderLayer) {
    void setRenderTargetAntiAlias(bool enabled) {
#if defined(__APPLE__)
        // ShaderLayer::toggleAntiAlias has no iOS symbol in Geometry Dash
        // 2.2091. Mirror its texture-filtering effect without calling it.
        m_antiAlias = enabled;
        auto* renderSprite = m_renderTexture ? m_renderTexture->getSprite() : nullptr;
        auto* texture = renderSprite ? renderSprite->getTexture() : nullptr;
        if (texture) {
            if (enabled) texture->setAntiAliasTexParameters();
            else texture->setAliasTexParameters();
        }
#else
        this->toggleAntiAlias(enabled);
#endif
    }

    struct Fields {
        CCRenderTexture* cappedRT = nullptr;
        CCRenderTexture* backupRT = nullptr;

        CCSize oldTextureContent{0.f, 0.f};
        CCSize oldTargetTexture{0.f, 0.f};
        CCSize oldScreenSize{0.f, 0.f};
        CCSize oldTargetExtra{0.f, 0.f};
        float oldScaleFactor = 1.f;
        bool oldAntiAlias = true;

        std::uint8_t pendingVisits = 0;
        std::uint8_t stableVisits = 0;
        CCRenderTexture* lastAuditedRT = nullptr;
    };

    void logRenderTargetAudit(
        char const* phase, CCRenderTexture* target, CCTexture2D* texture
    ) {
        if (!shaderRtDebugEnabled() || !target || !texture) return;

        auto* director = CCDirector::get();
        auto* view = director ? director->getOpenGLView() : nullptr;
        CCSize const frameSize = view ? view->getFrameSize() : CCSize{0.f, 0.f};
        CCSize const winSize = director ? director->getWinSize() : CCSize{0.f, 0.f};
        CCSize const visibleSize = director ? director->getVisibleSize() : CCSize{0.f, 0.f};
        float const contentScale = director ? director->m_fContentScaleFactor : 0.f;

        std::array<GLint, 4> viewport{};
        GLint framebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
        glGetIntegerv(GL_VIEWPORT, viewport.data());

        auto const pixels = texture->getContentSizeInPixels();
        auto const points = texture->getContentSize();
        double const textureArea =
            static_cast<double>(std::max(0.f, pixels.width))
            * static_cast<double>(std::max(0.f, pixels.height));
        double const viewportArea =
            static_cast<double>(std::max(0, viewport[2]))
            * static_cast<double>(std::max(0, viewport[3]));
        double const areaRatio = viewportArea > 0.0 ? textureArea / viewportArea : 0.0;
        double const widthRatio = frameSize.width > 0.f
            ? static_cast<double>(pixels.width) / frameSize.width : 0.0;
        double const heightRatio = frameSize.height > 0.f
            ? static_cast<double>(pixels.height) / frameSize.height : 0.0;

        log::info(
            "Render ShaderLayer audit [{}]: RT={}x{} px / {}x{} pt; "
            "view-frame={}x{} px; entry-viewport=({}, {}) {}x{} px; "
            "framebuffer={}; RT/frame={:.3f}x{:.3f}; RT/viewport-area={:.3f}x; "
            "win={}x{} pt; visible={}x{} pt; contentScale={:.3f}; "
            "textureContent={}x{}; targetTexture={}x{}; screen={}x{}; "
            "targetExtra={}x{}; scaleFactor={:.4f}; antiAlias={}",
            phase,
            pixels.width, pixels.height, points.width, points.height,
            frameSize.width, frameSize.height,
            viewport[0], viewport[1], viewport[2], viewport[3],
            framebuffer,
            widthRatio, heightRatio, areaRatio,
            winSize.width, winSize.height,
            visibleSize.width, visibleSize.height,
            contentScale,
            m_textureContentSize.width, m_textureContentSize.height,
            m_targetTextureSize.width, m_targetTextureSize.height,
            m_screenSize.width, m_screenSize.height,
            m_targetTextureSizeExtra.width, m_targetTextureSizeExtra.height,
            m_scaleFactor, m_antiAlias
        );
    }

    void restoreOriginalRenderTarget() {
        auto* backup = m_fields->backupRT;
        auto* current = m_renderTexture;

        if (!backup || !current || current != m_fields->cappedRT || !m_sprite) {
            return;
        }

        auto* backupSprite = backup->getSprite();
        auto* backupTexture = backupSprite ? backupSprite->getTexture() : nullptr;
        if (!backupTexture) {
            return;
        }

        // The retained backup reference becomes the ShaderLayer-owned reference.
        m_sprite->setTexture(backupTexture);
        current->release();
        m_renderTexture = backup;

        m_textureContentSize = m_fields->oldTextureContent;
        m_targetTextureSize = m_fields->oldTargetTexture;
        m_screenSize = m_fields->oldScreenSize;
        m_targetTextureSizeExtra = m_fields->oldTargetExtra;
        m_scaleFactor = m_fields->oldScaleFactor;
        this->setRenderTargetAntiAlias(m_fields->oldAntiAlias);

        m_fields->backupRT = nullptr;
        m_fields->cappedRT = nullptr;
        m_fields->stableVisits = 0;
    }

    bool validateCappedRenderTarget() {
        if (!m_renderTexture || !m_sprite || m_renderTexture != m_fields->cappedRT) {
            return false;
        }

        auto* rtSprite = m_renderTexture->getSprite();
        auto* texture = rtSprite ? rtSprite->getTexture() : nullptr;
        if (!texture || m_sprite->getTexture() != texture) {
            return false;
        }

        auto const actualPixels = texture->getContentSizeInPixels();
        if (!finiteSize(actualPixels)) {
            return false;
        }

        if (!finiteSize(m_targetTextureSize)
            || std::abs(actualPixels.width - m_targetTextureSize.width) > 1.f
            || std::abs(actualPixels.height - m_targetTextureSize.height) > 1.f
            || !std::isfinite(m_scaleFactor)
            || m_scaleFactor <= 0.f) {
            return false;
        }

        return true;
    }

    bool applyCappedRenderTarget() {
        auto* director = CCDirector::get();
        if (!director || !m_renderTexture || !m_sprite) {
            return false;
        }

        auto* oldRT = m_renderTexture;
        auto* oldRtSprite = oldRT->getSprite();
        auto* oldTexture = oldRtSprite ? oldRtSprite->getTexture() : nullptr;
        if (!oldTexture) {
            return false;
        }

        auto const stockPixels = oldTexture->getContentSizeInPixels();
        if (shaderRtDebugEnabled() && m_fields->lastAuditedRT != oldRT) {
            logRenderTargetAudit("stock-before-cap", oldRT, oldTexture);
            m_fields->lastAuditedRT = oldRT;
        }
        auto const winSize = director->getWinSize();
        auto const scale = static_cast<float>(
            std::clamp<double>(effectiveRenderScale(), 0.25, 0.75)
        );

        if (!finiteSize(stockPixels) || !finiteSize(winSize)
            || !std::isfinite(scale) || scale <= 0.f || scale >= 1.f) {
            return false;
        }

        int const width = static_cast<int>(std::floor(stockPixels.width * scale));
        int const height = static_cast<int>(std::floor(stockPixels.height * scale));
        if (width < 64 || height < 64
            || width >= static_cast<int>(stockPixels.width)
            || height >= static_cast<int>(stockPixels.height)) {
            return false;
        }

        auto const oldContentScale = director->m_fContentScaleFactor;
        if (!std::isfinite(oldContentScale) || oldContentScale <= 0.f) {
            return false;
        }

        // CCRenderTexture dimensions are pixel dimensions when the Cocos content
        // scale factor is 1. Restore the game's value immediately after allocation.
        director->m_fContentScaleFactor = 1.f;
        auto* replacement = CCRenderTexture::create(
            width, height, kCCTexture2DPixelFormat_RGBA8888
        );
        director->m_fContentScaleFactor = oldContentScale;

        if (!replacement) {
            return false;
        }

        auto* replacementSprite = replacement->getSprite();
        auto* replacementTexture =
            replacementSprite ? replacementSprite->getTexture() : nullptr;
        if (!replacementTexture) {
            return false;
        }

        auto const replacementPixels =
            replacementTexture->getContentSizeInPixels();
        auto const replacementContent = replacementTexture->getContentSize();

        // Verify the driver actually created a texture close to the requested size.
        // Do not mutate the live ShaderLayer unless this check passes.
        if (!finiteSize(replacementPixels)
            || !finiteSize(replacementContent)
            || std::abs(replacementPixels.width - static_cast<float>(width)) > 1.f
            || std::abs(replacementPixels.height - static_cast<float>(height)) > 1.f
            || replacementPixels.width >= stockPixels.width
            || replacementPixels.height >= stockPixels.height) {
            return false;
        }

        auto* backupSpriteTexture = oldTexture;
        (void)backupSpriteTexture;

        // Keep the original target alive briefly as a rollback copy. If the first
        // few visits reveal inconsistent state, restore it before the game's visit.
        oldRT->retain();
        replacement->retain();

        m_fields->backupRT = oldRT;
        m_fields->oldTextureContent = m_textureContentSize;
        m_fields->oldTargetTexture = m_targetTextureSize;
        m_fields->oldScreenSize = m_screenSize;
        m_fields->oldTargetExtra = m_targetTextureSizeExtra;
        m_fields->oldScaleFactor = m_scaleFactor;
        m_fields->oldAntiAlias = m_antiAlias;

        m_sprite->setTexture(replacementTexture);
        oldRT->release(); // release the old ShaderLayer-owned reference
        m_renderTexture = replacement;

        m_textureContentSize = replacementContent;
        m_targetTextureSize = replacementPixels;
        m_screenSize = replacementPixels;
        m_targetTextureSizeExtra = CCSize{0.f, 0.f};
        m_scaleFactor = replacementPixels.height / winSize.height;
        m_sprite->setTextureRect(CCRect{
            -1.f, -1.f, replacementPixels.width + 2.f, replacementPixels.height + 2.f
        });

        // Nearest filtering makes the reduced internal target visibly pixelated.
        this->setRenderTargetAntiAlias(false);

        m_fields->cappedRT = replacement;
        m_fields->stableVisits = 0;

        if (!validateCappedRenderTarget()) {
            restoreOriginalRenderTarget();
            return false;
        }

        if (shaderRtDebugEnabled()) {
            double const originalArea =
                static_cast<double>(stockPixels.width) * stockPixels.height;
            double const cappedArea =
                static_cast<double>(replacementPixels.width) * replacementPixels.height;
            double const retainedAreaPercent = originalArea > 0.0
                ? (cappedArea / originalArea) * 100.0 : 0.0;
            log::info(
                "Render ShaderLayer cap: {}x{} -> {}x{} px; "
                "linear-scale={:.3f}; retained-area={:.2f}%; reduced-area={:.2f}%; "
                "filter=nearest",
                stockPixels.width, stockPixels.height,
                replacementPixels.width, replacementPixels.height,
                scale, retainedAreaPercent, 100.0 - retainedAreaPercent
            );
        }
        m_fields->lastAuditedRT = replacement;
        return true;
    }

    void visit() {
        bool const enabled = shaderRtEnabled();

        // This is a gameplay-only quality/performance setting. The editor preview
        // and menus keep the game's original render target.
        bool const inGameplay = PlayLayer::get() && !LevelEditorLayer::get();

        // Capture one native target snapshot even when the experimental cap is OFF.
        if (!enabled && inGameplay && shaderRtDebugEnabled()
            && m_renderTexture && m_renderTexture != m_fields->cappedRT
            && m_renderTexture != m_fields->lastAuditedRT) {
            auto* renderSprite = m_renderTexture->getSprite();
            auto* texture = renderSprite ? renderSprite->getTexture() : nullptr;
            if (texture) {
                logRenderTargetAudit("stock-no-cap", m_renderTexture, texture);
                m_fields->lastAuditedRT = m_renderTexture;
            }
        }

        if (enabled && inGameplay) {
            auto* currentRT = m_renderTexture;

            if (m_fields->cappedRT && currentRT == m_fields->cappedRT) {
                if (!validateCappedRenderTarget()) {
                    restoreOriginalRenderTarget();
                    disableShaderRtAfterFault("post-swap render-target validation failed");
                }
                else if (m_fields->backupRT) {
                    ++m_fields->stableVisits;
                    if (m_fields->stableVisits >= 3) {
                        m_fields->backupRT->release();
                        m_fields->backupRT = nullptr;
                    }
                }
            }
            else {
                // The game can rebuild ShaderLayer after a reset/resize. If it did,
                // the new stock pointer is different; drop any old backup and cap
                // the newly-created target instead.
                if (m_fields->backupRT) {
                    m_fields->backupRT->release();
                    m_fields->backupRT = nullptr;
                }
                m_fields->cappedRT = nullptr;
                m_fields->stableVisits = 0;

                if (!currentRT || !m_sprite || !m_sprite->getTexture()) {
                    if (++m_fields->pendingVisits > 10) {
                        disableShaderRtAfterFault(
                            "ShaderLayer render target did not become ready after 10 visits"
                        );
                    }
                }
                else {
                    m_fields->pendingVisits = 0;
                    if (!applyCappedRenderTarget()) {
                        disableShaderRtAfterFault(
                            "invalid stock dimensions, allocation failure, or replacement verification failed"
                        );
                    }
                }
            }
        }

        bool gpuTimerStarted = false;
        if (g_gpuCaptureThisFrame && !g_gpuMeasureWholeSceneThisFrame
            && rendercore::shouldAttemptGpuRegionProbe(
                g_gpuCaptureThisFrame,
                g_gpuMeasureWholeSceneThisFrame,
                g_gpuShaderTimerAttemptedThisFrame
            )) {
            g_gpuShaderTimerAttemptedThisFrame = true;
            gpuTimerStarted = beginGpuRegionTimer(g_gpuShaderTimeWindow);
        }
        ShaderLayer::visit();
        if (gpuTimerStarted) finishGpuRegionTimer(true);
    }
};

// Particle controls are visual-only:
// - cap limits allocated/active particle count per system;
// - update interval batches elapsed time to reduce simulation work;
// - disable-particles skips both simulation and drawing.
class $modify(RenderParticleSystemQuad, CCParticleSystemQuad) {
    struct Fields {
        float accumulatedDelta = 0.f;
        rendercore::ParticleUpdateSchedule updateSchedule{};
        std::uint32_t updateStaggerOrdinal = 0;
        bool updateStaggerOrdinalAssigned = false;
        rendercore::ParticleUpdateCullCache offscreenCull{};
    };

    bool shouldCullOffscreen() {
        if (!g_cachedCullOffscreenParticles || !PlayLayer::get()
            || LevelEditorLayer::get() || g_gameplayPaused || g_pauseMenuActive) {
            m_fields->offscreenCull.reset();
            return false;
        }
        auto* director = CCDirector::sharedDirector();
        if (!director) {
            m_fields->offscreenCull.reset();
            return false;
        }
        auto const frame = static_cast<std::uint32_t>(director->getTotalFrames());
        auto& cache = m_fields->offscreenCull;
        // Visible/unknown verdicts retain the 4-frame refresh. A proven offscreen
        // system is frozen by this hook; revalidate its exact world/viewport context
        // every call and rescan only on context change or a 120-frame safety audit.
        std::uint32_t const refreshInterval = cache.offscreen()
            ? 120u : kParticleCullVerdictRefreshFrames;
        bool const needsContext = !cache.valid() || cache.offscreen()
            || cache.needsRefresh(frame, kParticleCullVerdictRefreshFrames);
        if (!needsContext) return false;

        rendercore::ParticleCullContextKey context{};
        auto reason=rendercore::ParticleCullReason::InvalidStorage;
        if(!buildParticleCullContextKey(this,context,reason)) {
            cache.reset();
            return false;
        }
        if(cache.needsRefresh(frame,refreshInterval,context)) {
            bool const profileCull=g_performanceCaptureEnabled&&!g_performanceGraphVisible;
            auto const started=profileCull?std::chrono::steady_clock::now()
                :std::chrono::steady_clock::time_point{};
            std::uint32_t scanned=0;
            bool const offscreen=particleSystemCompletelyOffscreen(this,scanned,reason);
            if(profileCull) {
                auto const elapsed=std::chrono::duration<double,std::milli>(
                    std::chrono::steady_clock::now()-started
                ).count();
                g_particleCullCpuWindow.addMilliseconds(elapsed);
                g_particleCullDiagnostics.record(reason);
                if(g_particleCullChecks!=std::numeric_limits<std::uint32_t>::max())
                    ++g_particleCullChecks;
                if(scanned>std::numeric_limits<std::uint32_t>::max()-g_particleCullScannedParticles)
                    g_particleCullScannedParticles=std::numeric_limits<std::uint32_t>::max();
                else g_particleCullScannedParticles+=scanned;
                if(reason==rendercore::ParticleCullReason::BudgetExhausted
                    &&g_particleCullBudgetExhausted!=std::numeric_limits<std::uint32_t>::max())
                    ++g_particleCullBudgetExhausted;
                if(offscreen&&g_particleCullSkipped!=std::numeric_limits<std::uint32_t>::max())
                    ++g_particleCullSkipped;
            }
            cache.store(frame,offscreen,context);
        }
        return cache.shouldSkip(frame,refreshInterval,context);
    }

    bool initWithTotalParticles(unsigned int total, bool flag) {
        return CCParticleSystemQuad::initWithTotalParticles(
            limitParticlePool(total), flag
        );
    }

    void setTotalParticles(unsigned int total) {
        CCParticleSystemQuad::setTotalParticles(limitParticlePool(total));
    }

    void update(float dt) {
        if (particlesDisabled()) {
            m_fields->accumulatedDelta = 0.f;
            m_fields->updateSchedule.reset();
            m_fields->offscreenCull.reset();
            return;
        }

        // Maximum Power (or the manual culling switch) skips simulation and drawing
        // for particle systems proven completely outside the viewport.
        if (shouldCullOffscreen()) {
            m_fields->accumulatedDelta = 0.f;
            m_fields->updateSchedule.reset();
            return;
        }

        auto const interval = static_cast<std::uint8_t>(
            std::clamp<unsigned int>(
                std::max<unsigned int>(
                    static_cast<unsigned int>(g_cachedParticleInterval),
                    g_autoParticleInterval
                ),
                1u, 4u
            )
        );

        if (interval <= 1) {
            m_fields->accumulatedDelta = 0.f;
            m_fields->updateSchedule.reset();
            ++g_particleUpdateCalls;
            CCParticleSystemQuad::update(dt);
            return;
        }

        if (!m_fields->updateStaggerOrdinalAssigned) {
            m_fields->updateStaggerOrdinal = g_particleUpdateScheduleSequence.fetch_add(1u, std::memory_order_relaxed);
            m_fields->updateStaggerOrdinalAssigned = true;
        }

        m_fields->accumulatedDelta += dt;
        if (!m_fields->updateSchedule.shouldUpdate(interval, m_fields->updateStaggerOrdinal)) return;

        auto const combinedDelta = m_fields->accumulatedDelta;
        m_fields->accumulatedDelta = 0.f;
        ++g_particleUpdateCalls;
        CCParticleSystemQuad::update(combinedDelta);
    }

    void draw() {
        if (particlesDisabled()) return;
        if (shouldCullOffscreen()) return;
        if (m_uParticleCount == 0) return;
        ++g_particleDrawCalls;
        bool gpuTimerStarted = false;
        if (g_gpuCaptureThisFrame && !g_gpuMeasureWholeSceneThisFrame
            && rendercore::shouldAttemptGpuRegionProbe(
                g_gpuCaptureThisFrame,
                g_gpuMeasureWholeSceneThisFrame,
                g_gpuParticleTimerAttemptedThisFrame
            )) {
            g_gpuParticleTimerAttemptedThisFrame = true;
            gpuTimerStarted = beginGpuRegionTimer(g_gpuParticleTimeWindow);
        }
        CCParticleSystemQuad::draw();
        if (gpuTimerStarted) finishGpuRegionTimer(true);
    }
};


class $modify(RenderPhase3SpawnTrigger, SpawnTriggerGameObject) {
#if GEODE_COMP_GD_VERSION >= 22090
    void triggerObject(
        GJBaseGameLayer* layer, int uniqueID, std::vector<int> const* remapKeys
    ) {
#else
    void triggerObject(
        GJBaseGameLayer* layer, int uniqueID, gd::vector<int> const* remapKeys
    ) {
#endif
        bool const eligible = g_cachedPhase3SpawnThrottle
            && PlayLayer::get()
            && layer == static_cast<GJBaseGameLayer*>(PlayLayer::get())
            && layer && !layer->m_isEditor && m_isMultiTriggered
            && std::isfinite(m_spawnDelay) && m_spawnDelay >= 0.f
            && m_spawnDelay <= 0.05f && std::isfinite(m_delayRange)
            && std::fabs(m_delayRange) <= 0.0001f
            // Group remapping can redirect this trigger to gameplay objects.
            // Any remap therefore disables the optimization.
            && (!remapKeys || remapKeys->size() == 0)
            && isPhase3PureDecorativeGroup(layer, m_targetGroupID);
        if (!eligible) {
            SpawnTriggerGameObject::triggerObject(layer, uniqueID, remapKeys);
            return;
        }
        if (g_ultraLowDetailActive) {
            auto const now = std::chrono::steady_clock::now();
            auto const found = g_phase3SpawnLastActivation.find(this);
            if (found != g_phase3SpawnLastActivation.end()) {
                auto const elapsed = std::chrono::duration<double>(now - found->second).count();
                if (rendercore::phase3ShouldSuppressSpawnRepeat(elapsed, 0.25)) {
                    if (g_phase3SpawnCallsSuppressed != std::numeric_limits<std::uint32_t>::max())
                        ++g_phase3SpawnCallsSuppressed;
                    return;
                }
            }
            g_phase3SpawnLastActivation[this] = now;
            SpawnTriggerGameObject::triggerObject(layer, uniqueID, remapKeys);
            return;
        }
        float const originalDelay = m_spawnDelay;
        float const adjustedDelay = rendercore::phase3AdjustedSpawnDelay(originalDelay);
        if (adjustedDelay > originalDelay) {
            m_spawnDelay = adjustedDelay;
            if (g_phase3SpawnDelaysAdjusted != std::numeric_limits<std::uint32_t>::max())
                ++g_phase3SpawnDelaysAdjusted;
        }
        SpawnTriggerGameObject::triggerObject(layer, uniqueID, remapKeys);
        m_spawnDelay = originalDelay;
    }
};

class $modify(RenderLabelFastPath, CCLabelBMFont) {
    void setString(char const* newString) {
        if (newString) {
            auto const* current = this->getString();
            if (current && std::strcmp(current, newString) == 0) return;
        }
        CCLabelBMFont::setString(newString);
    }

    void setString(char const* newString, bool needUpdateLabel) {
        if (needUpdateLabel && newString) {
            auto const* current = this->getString();
            if (current && std::strcmp(current, newString) == 0) return;
        }
        CCLabelBMFont::setString(newString, needUpdateLabel);
    }

    void setString(unsigned short* newString, bool needUpdateLabel) {
        // Wide-character updates cannot be compared safely with the UTF-8 string
        // returned by getString(); preserve the native implementation.
        CCLabelBMFont::setString(newString, needUpdateLabel);
    }
};

class $modify(RenderPlayLayer, PlayLayer) {
    struct Fields {
        geode::Label* fpsLabel = nullptr;
        geode::Label* deviceLabel = nullptr;
        CCMenu* graphMenu = nullptr;
        GJGameLevel* ldmLevel = nullptr;
        bool originalLevelLdmToggle = false;
        bool changedLevelLdmToggle = false;
    };

    void onEnterTransitionDidFinish() {
        PlayLayer::onEnterTransitionDidFinish();
        auto const now = std::chrono::steady_clock::now();
        g_levelStartedAt = now;
        g_lastGameplayPostUpdate = now;
        g_autoPauseCooldownUntil = now + std::chrono::seconds(3);
        log::info("Render critical-lag watchdog armed after level transition");
    }

    void updateVisibility(float dt) {
        if (!g_performanceCaptureEnabled || g_performanceGraphVisible) {
            g_visibilityMs = 0.0;
            PlayLayer::updateVisibility(dt);
            return;
        }

        bool const rootCall = g_visibilityBreakdownDepth == 0;
        if (!rootCall) {
            ++g_visibilityBreakdownDepth;
            PlayLayer::updateVisibility(dt);
            --g_visibilityBreakdownDepth;
            return;
        }

        g_visibilityPreCallMs = 0.0;
        g_visibilityEnterCallMs = 0.0;
        g_visibilityAreaCallMs = 0.0;
        g_visibilityParticleCallMs = 0.0;
        ++g_visibilityBreakdownDepth;

        auto const started = std::chrono::steady_clock::now();
        PlayLayer::updateVisibility(dt);
        auto const elapsedMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();

        --g_visibilityBreakdownDepth;
        auto const otherMs = rendercore::visibilityRemainderMilliseconds(
            elapsedMs, g_visibilityPreCallMs, g_visibilityAreaCallMs,
            g_visibilityEnterCallMs, g_visibilityParticleCallMs
        );
        g_visibilityTimeWindow.addMilliseconds(elapsedMs);
        g_visibilityPreWindow.addMilliseconds(g_visibilityPreCallMs);
        g_visibilityEnterWindow.addMilliseconds(g_visibilityEnterCallMs);
        g_visibilityAreaWindow.addMilliseconds(g_visibilityAreaCallMs);
        g_visibilityParticleWindow.addMilliseconds(g_visibilityParticleCallMs);
        g_visibilityOtherWindow.addMilliseconds(otherMs);
    }

    void togglePerformanceGraph(CCObject*) {
        if (g_performanceGraphVisible) {
            closePerformanceGraph();
        }
        else {
            openPerformanceGraph(
                this, this, menu_selector(RenderPlayLayer::togglePerformanceGraph),
                this, menu_selector(RenderPlayLayer::togglePerformanceCapture),
                this, menu_selector(RenderPlayLayer::showFpsExtremes)
            );
        }
    }

    void togglePerformanceCapture(CCObject*) {
        ::togglePerformanceCapture();
    }

    void showFpsExtremes(CCObject*) {
        openFpsExtremesOverlay(
            this, menu_selector(RenderPlayLayer::closeFpsExtremes)
        );
    }

    void closeFpsExtremes(CCObject*) {
        dismissFpsExtremesOverlay();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto const now = std::chrono::steady_clock::now();
        if (g_lastGameplayPostUpdate.time_since_epoch().count() == 0) {
            g_lastGameplayPostUpdate = now;
            return;
        }

        auto const elapsedMs = std::chrono::duration<double, std::milli>(
            now - g_lastGameplayPostUpdate
        ).count();
        g_lastGameplayPostUpdate = now;

        if (!g_autoPauseOnCriticalLag
            || g_autoPauseTriggered
            || !std::isfinite(elapsedMs)
            || elapsedMs < static_cast<double>(g_criticalLagThresholdMs)
            || g_levelStartedAt.time_since_epoch().count() == 0
            || now - g_levelStartedAt < std::chrono::seconds(3)
            || (g_autoPauseCooldownUntil.time_since_epoch().count() != 0
                && now < g_autoPauseCooldownUntil)) {
            return;
        }

        // Pause after the gameplay update lifecycle, not while the renderer
        // is executing CCDirector::drawScene().
        if (PlayLayer::get() != this
            || this->m_hasCompletedLevel
            || this->m_levelEndAnimationStarted) {
            return;
        }

        g_autoPauseTriggered = true;
        g_autoPauseFrameMs = elapsedMs;
        g_lastFrameMs = elapsedMs;
        g_worstFrameMs = std::max(g_worstFrameMs, elapsedMs);
        log::warn(
            "Render critical-lag watchdog: {:.1f} ms between PlayLayer updates "
            "(threshold {} ms, FPS {:.1f}, display {:.1f} Hz)",
            elapsedMs, g_criticalLagThresholdMs, g_measuredFps, g_displayRefreshHz
        );
        this->pauseGame(false);
    }

#if GEODE_COMP_GD_VERSION >= 22090
    bool init(GJGameLevel* level, bool dontCreateObjects) {
#else
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
#endif
        g_loadedLevelObjectCount = 0;
        restoreObjectGlowReduction();
        restorePhase3TextVisibility();
        g_phase3AreaThrottle.reset();
        g_phase3SpawnLastActivation.clear();
        g_phase3DenseGlowsHidden = 0;
        g_phase3TextObjectsHidden = 0;
        g_phase3AreaCallsDeferred = 0;
        g_phase3SpawnCallsSuppressed = 0;
        g_phase3SpawnDelaysAdjusted = 0;
#if !defined(__APPLE__)
        // Reuse the previous level's target when its GL context is still valid.
        if (g_sceneResolutionFaulted
            || (g_sceneResolutionContext != 0
                && g_sceneResolutionContext != currentDrawDivideContextIdentity())) {
            releaseSceneResolutionTargets();
        }
        g_sceneResolutionFaulted = false;
        g_sceneResolutionController.reset();
        g_sceneResolutionPercent = 100;
        g_sceneResolutionVisitEnabled = false;
#endif
        g_governorGlowRelief = false;
#if !defined(__APPLE__)
        g_batchQuadFilterCache.fill({});
        g_batchQuadFilterContextIdentity = 0;
        g_batchQuadFilterStockProgram = nullptr;
        g_batchQuadFilterContextFaulted = false;
#endif
        detectRenderDevice();
        m_fields->ldmLevel = nullptr;
        m_fields->changedLevelLdmToggle = false;
        m_fields->originalLevelLdmToggle = false;

        g_ultraLowDetailActive = false;
        g_ultraLowDetailSkippedPlatformer = false;
        g_ultraLowDetailRequested = false;
        auto* mod = Mod::get();
        bool const astralDivinityProfile = mod && level
            && rendercore::shouldEnableAstralDivinityUltraLdm(
                static_cast<int>(level->m_levelID),
                mod->getSettingValue<bool>("astral-divinity-auto-ldm")
            );
        g_ultraLowDetailRequested = mod
            && (mod->getSettingValue<bool>("ultra-low-detail")
                || astralDivinityProfile);

        // Use Geometry Dash's native LDM loading path: only creator-marked
        // High Detail objects are filtered. No per-object render hook is installed.
        // Astral Divinity can opt into its native ULDM profile automatically.
        // Platformer levels are excluded to protect their checkpoint saves.
        if (g_ultraLowDetailRequested && level) {
            if (level->m_levelLength == 5) {
                g_ultraLowDetailSkippedPlatformer = true;
                log::warn("Render ULDM skipped: platformer level detected");
            }
            else {
                m_fields->ldmLevel = level;
                m_fields->originalLevelLdmToggle = level->m_lowDetailModeToggled;
                m_fields->changedLevelLdmToggle = true;
                level->m_lowDetailModeToggled = true;
                g_ultraLowDetailActive = true;
            }
        }

        refreshRuntimeSettings();
#if GEODE_COMP_GD_VERSION >= 22090
        if (!PlayLayer::init(level, dontCreateObjects)) {
#else
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
#endif
            if (m_fields->changedLevelLdmToggle && m_fields->ldmLevel) {
                m_fields->ldmLevel->m_lowDetailModeToggled =
                    m_fields->originalLevelLdmToggle;
            }
            m_fields->changedLevelLdmToggle = false;
            m_fields->ldmLevel = nullptr;
            g_ultraLowDetailActive = false;
            refreshRuntimeSettings();
            return false;
        }

        g_loadedLevelObjectCount = this->m_objects
            ? static_cast<std::uint32_t>(this->m_objects->count()) : 0u;
        refreshRuntimeSettings();
        if (g_loadedLevelObjectCount >= rendercore::kLargeLevelObjectThreshold) {
            log::info(
                "Render large-level policy: {} objects, particle update interval {} frames",
                g_loadedLevelObjectCount, g_cachedParticleInterval
            );
        }

        if (g_ultraLowDetailActive) {
            this->m_lowDetailMode = true;
            this->m_extraLDM = true;
            log::info(
                "Render ULDM enabled ({}): native High Detail filtering, Extra LDM, "
                "particles disabled, ShaderLayer downscale bypassed",
                astralDivinityProfile ? "Astral Divinity profile" : "manual setting"
            );
        }

        g_fpsLabel = nullptr;
        g_deviceLabel = nullptr;
        g_gameplayPaused = false;
        g_pauseMenuActive = false;
        g_forceFullDrawNext = false;
        g_drawDivideInteractionCooldownUntil = {};
        g_gameplayLoopCalls = 0;
        g_lastGameplayLoopCalls = 0;
        g_measuredTps = 0.0;
        g_drawDivideEngine.reset();
        g_displaySyncPlanner.reset();
        g_drawDivideTargetHz = 0.0;
        g_drawDivideTargetAligned = false;
        g_fpsSampleReady = true;
        g_displayRefreshHz = 0.0;
        g_lastRefreshProbe = {};
        g_autoParticleInterval = g_cachedParticleInterval;
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;

        g_measuredFps = 0.0;
        g_averageFrameMs = 0.0;
        g_lastFrameMs = 0.0;
        g_worstFrameMs = 0.0;
        g_particleUpdateCalls = 0;
        g_particleDrawCalls = 0;
        g_particleUpdatesPerSecond = 0;
        g_particleDrawsPerSecond = 0;
        g_autoPauseTriggered = false;
        g_autoPauseFrameMs = 0.0;
        g_governorParticleRelief = false;
        g_severeFpsSamples = 0;
        g_sessionPeakFrameMs = 0.0;
        g_visibilityMs = 0.0;
        g_performanceCaptureEnabled = false;
        resetPerformanceCaptureData();
        g_nativeBatchCount = 0;
        g_nativeQuadCount = 0;
        g_nativeTextureCount = 0;
        g_renderCoreCandidateDraws = 0;
        g_renderCoreMergeSavings = 0;
        g_renderCoreBlockers = {};
        g_batchOrderDiagnostics = {};
        closePerformanceGraph();

        if (g_cachedReduceObjectGlow) applyObjectGlowReduction(this);
        applyPhase3DenseGlowReduction(this);
        applyPhase3TextCascadeReduction(this);

        auto const now = std::chrono::steady_clock::now();
        g_levelStartedAt = now;
        g_lastDrawStart = now;
        g_lastGameplayPostUpdate = now;
        g_autoPauseCooldownUntil = now + std::chrono::seconds(3);
        g_lastDirectorFrame = CCDirector::sharedDirector()->getTotalFrames();
        g_lastFpsSample = now;

        if (Mod::get()->getSettingValue<bool>("show-fps")) {
            auto label = geode::Label::create(
                "FPS -- | DISPLAY -- | FRAME --", "chatFont.fnt"
            );
            if (label) {
                auto const size = CCDirector::sharedDirector()->getWinSize();
                label->setAnchorPoint({1.f, 1.f});
                label->setPosition({size.width - 12.f, size.height - 10.f});
                label->setScale(0.48f);
                label->setOpacity(235);
                label->setColor({210, 165, 255});
                label->setID("render-fps-hud");
                this->addChild(label, 100000);
                m_fields->fpsLabel = label;
                g_fpsLabel = label;
            }
        }

        if (Mod::get()->getSettingValue<bool>("show-device-info")) {
            auto label = geode::Label::create(
                "Device | profile | mode", "chatFont.fnt"
            );
            if (label) {
                auto const size = CCDirector::sharedDirector()->getWinSize();
                label->setAnchorPoint({1.f, 1.f});
                label->setPosition({size.width - 12.f, size.height - 27.f});
                label->setScale(0.36f);
                label->setOpacity(220);
                label->setColor({175, 195, 225});
                label->setID("render-device-hud");
                this->addChild(label, 100000);
                m_fields->deviceLabel = label;
                g_deviceLabel = label;
            }
        }

        if (Mod::get()->getSettingValue<bool>("performance-graph")) {
            auto* graphLabel = CCLabelBMFont::create("GRAFICA", "chatFont.fnt");
            if (graphLabel) {
                graphLabel->setScale(0.78f);
                auto* graphItem = createRenderLabelMenuItem(
                    graphLabel, this,
                    menu_selector(RenderPlayLayer::togglePerformanceGraph)
                );
                if (graphItem) {
                    auto* graphMenu = CCMenu::create(graphItem, nullptr);
                    if (graphMenu) {
                        auto const graphScreenSize =
                            CCDirector::sharedDirector()->getWinSize();
                        graphMenu->setPosition({
                            54.f, graphScreenSize.height - 28.f
                        });
                        this->addChild(graphMenu, 100001);
                        m_fields->graphMenu = graphMenu;
                    }
                }
            }
        }

        return true;
    }

    void onExit() {
        log::info(
            "Render Phase 3 runtime: dense glow hidden={}, duplicate long Text 914 hidden={}, "
            "decorative Area updates deferred={}, decorative Spawn repeats suppressed={}, Spawn delays raised={}",
            g_phase3DenseGlowsHidden, g_phase3TextObjectsHidden,
            g_phase3AreaCallsDeferred, g_phase3SpawnCallsSuppressed,
            g_phase3SpawnDelaysAdjusted
        );
        restorePhase3TextVisibility();
        g_phase3SpawnLastActivation.clear();
        g_phase3AreaThrottle.reset();
        g_performanceCaptureEnabled = false;
#if !defined(__APPLE__)
        g_batchQuadFilterCache.fill({});
#endif
        g_visibilityBreakdownDepth = 0;
        g_gpuTimerResetPending = true;
        g_gpuCaptureThisFrame = false;
        g_gpuMeasureWholeSceneThisFrame = false;
        prepareGpuTimerForCapture();
        g_gpuBatchProfileNodes.fill(nullptr);
        g_gpuBatchMetadata.fill({});
        g_gpuBatchProfileNodeCount = 0;
        closePerformanceGraph();
        restoreObjectGlowReduction();
        if (m_fields->fpsLabel && g_fpsLabel == m_fields->fpsLabel) {
            g_fpsLabel = nullptr;
        }
        if (m_fields->deviceLabel && g_deviceLabel == m_fields->deviceLabel) {
            g_deviceLabel = nullptr;
        }

        // Restore the per-level LDM toggle before the game releases/saves the level.
        if (m_fields->changedLevelLdmToggle && m_fields->ldmLevel) {
            m_fields->ldmLevel->m_lowDetailModeToggled =
                m_fields->originalLevelLdmToggle;
        }
        m_fields->changedLevelLdmToggle = false;
        m_fields->ldmLevel = nullptr;

        g_ultraLowDetailActive = false;
        g_ultraLowDetailRequested = false;
        g_ultraLowDetailSkippedPlatformer = false;
        g_fpsSampleReady = false;
        g_gameplayPaused = false;
        g_pauseMenuActive = false;
        g_forceFullDrawNext = false;
        g_drawDivideInteractionCooldownUntil = {};
        g_drawDivideEngine.reset();
        g_displaySyncPlanner.reset();
        g_drawDivideTargetHz = 0.0;
        g_drawDivideTargetAligned = false;
        g_autoPauseTriggered = false;
        g_autoPauseFrameMs = 0.0;
        g_governorParticleRelief = false;
        g_governorGlowRelief = false;
        g_severeFpsSamples = 0;
        g_levelStartedAt = {};
        g_lastDrawStart = {};
        g_lastGameplayPostUpdate = {};
        g_autoPauseCooldownUntil = {};
        g_autoParticleInterval = 1;
        g_loadedLevelObjectCount = 0;
        g_lowFpsSamples = 0;
        g_stableFpsSamples = 0;
        g_particleUpdateCalls = 0;
        g_particleDrawCalls = 0;
#if !defined(__APPLE__)
        retainSceneResolutionTargetForRestart();
        g_sceneResolutionController.reset();
        g_sceneResolutionPercent = 100;
        g_sceneResolutionVisitEnabled = false;
#endif
        refreshRuntimeSettings();

        PlayLayer::onExit();
    }};

class $modify(RenderBaseGameLayer, GJBaseGameLayer) {
    void preUpdateVisibility(float dt) {
        if (g_visibilityBreakdownDepth == 0) {
            GJBaseGameLayer::preUpdateVisibility(dt);
            return;
        }
        auto const started = std::chrono::steady_clock::now();
        GJBaseGameLayer::preUpdateVisibility(dt);
        g_visibilityPreCallMs += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();
    }

    void updateEnterEffects(float dt) {
        if (g_visibilityBreakdownDepth == 0) {
            GJBaseGameLayer::updateEnterEffects(dt);
            return;
        }
        auto const started = std::chrono::steady_clock::now();
        GJBaseGameLayer::updateEnterEffects(dt);
        g_visibilityEnterCallMs += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();
    }

#if GEODE_COMP_GD_VERSION >= 22090
    void processAreaEffects(
        std::vector<EnterEffectInstance>* effects,
        GJAreaActionType type, float dt, bool visibleFrame
    ) {
#else
    void processAreaEffects(
        gd::vector<EnterEffectInstance>* effects,
        GJAreaActionType type, float dt, bool visibleFrame
    ) {
#endif
        auto const actionIndex = static_cast<std::size_t>(type);
        if (g_cachedPhase3AreaThrottle && phase3AreaEffectsAreDecorative(this, effects)) {
            float combinedDt = dt;
            float const targetHz = g_ultraLowDetailActive ? 30.f : 45.f;
            auto const contextKey = phase3AreaEffectsIdentity(effects);
            if (g_phase3AreaThrottle.shouldDefer(
                    actionIndex, dt, targetHz, combinedDt, contextKey
                )) {
                if (g_phase3AreaCallsDeferred != std::numeric_limits<std::uint32_t>::max())
                    ++g_phase3AreaCallsDeferred;
                return;
            }
            dt = combinedDt;
        }
        else {
            // Drop any pending time when this action is no longer safely eligible.
            g_phase3AreaThrottle.reset(actionIndex);
        }
        if (g_visibilityBreakdownDepth == 0) {
            GJBaseGameLayer::processAreaEffects(effects, type, dt, visibleFrame);
            return;
        }
        auto const started = std::chrono::steady_clock::now();
        GJBaseGameLayer::processAreaEffects(effects, type, dt, visibleFrame);
        g_visibilityAreaCallMs += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();
    }

    void updateParticles(float dt) {
        if (g_visibilityBreakdownDepth == 0) {
            GJBaseGameLayer::updateParticles(dt);
            return;
        }
        auto const started = std::chrono::steady_clock::now();
        GJBaseGameLayer::updateParticles(dt);
        g_visibilityParticleCallMs += std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        noteDrawDivideInteraction(std::chrono::milliseconds(250));
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processMoveActions() {
        // The native move pass iterates its dynamic-calculation and active
        // move-node collections. Keep the original path if either has work.
        // A missing manager fails open and calls the native implementation.
        if (auto* effectManager = this->m_effectManager) {
#if GEODE_COMP_GD_VERSION >= 22090
            if (!rendercore::shouldProcessMoveActions(
                    effectManager->m_dynamicMoveCalculations.size(),
                    effectManager->m_moveActionVector.size()
                )) {
                return;
            }
#else
            if (!rendercore::shouldProcessMoveActions(
                    effectManager->m_unkVector708.size(),
                    effectManager->m_unkVector6c0.size()
                )) {
                return;
            }
#endif
        }
        if (!g_performanceCaptureEnabled || g_performanceGraphVisible) {
            GJBaseGameLayer::processMoveActions();
            return;
        }
        auto const started = std::chrono::steady_clock::now();
        GJBaseGameLayer::processMoveActions();
        auto const elapsedMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();
        g_moveActionsWindow.addMilliseconds(elapsedMs);
    }

    void processRotationActions() {
        // Skip only when every native rotation action collection is empty.
        // Any registered vector/map entry keeps the original routine active.
        if (auto* effectManager = this->m_effectManager) {
#if GEODE_COMP_GD_VERSION >= 22090
            if (!rendercore::shouldProcessRotationActions(
                    effectManager->m_rotationActionVector.size(),
                    effectManager->m_rotationActionMap.size(),
                    effectManager->m_rotationActionCenterMap.size()
                )) {
                return;
            }
#else
            if (!rendercore::shouldProcessRotationActions(
                    effectManager->m_unkVector5b0.size(),
                    effectManager->m_unkMap5c8.size(),
                    effectManager->m_unkMap770.size()
                )) {
                return;
            }
#endif
        }
        if (!g_performanceCaptureEnabled || g_performanceGraphVisible) {
            GJBaseGameLayer::processRotationActions();
            return;
        }
        auto const started = std::chrono::steady_clock::now();
        GJBaseGameLayer::processRotationActions();
        auto const elapsedMs = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started
        ).count();
        g_rotationActionsWindow.addMilliseconds(elapsedMs);
    }

    void processFollowActions() {
        // The native routine returns immediately when its follow-action vector
        // is empty. Preserve the native path whenever a manager is unavailable.
        if (auto* effectManager = this->m_effectManager) {
#if GEODE_COMP_GD_VERSION >= 22090
            if (!rendercore::shouldProcessFollowActions(
                    effectManager->m_followActionVector.size()
                )) {
                return;
            }
#else
            if (!rendercore::shouldProcessFollowActions(
                    effectManager->m_unkVector6d8.size()
                )) {
                return;
            }
#endif
        }
        GJBaseGameLayer::processFollowActions();
    }
};


#if !defined(__APPLE__)
class $modify(RenderTextureOpacityCapture, CCTexture2D) {
    bool initWithData(void const* data,CCTexture2DPixelFormat format,
        unsigned int width,unsigned int height,CCSize const& contentSize) {
        invalidateTextureOpacity(this);
        return CCTexture2D::initWithData(data,format,width,height,contentSize);
    }
    bool initWithPVRFile(char const* file) {
        invalidateTextureOpacity(this); return CCTexture2D::initWithPVRFile(file);
    }
    bool initWithETCFile(char const* file) {
        invalidateTextureOpacity(this); return CCTexture2D::initWithETCFile(file);
    }
    void releaseGLTexture() {
        invalidateTextureOpacity(this); CCTexture2D::releaseGLTexture();
    }
    bool initWithImage(CCImage* image) {
        invalidateTextureOpacity(this);
        bool const initialized=CCTexture2D::initWithImage(image);
        if(!initialized||!image) return initialized;
        auto* const pixels=image->getData();
        auto const iw=static_cast<std::uint32_t>(image->getWidth());
        auto const ih=static_cast<std::uint32_t>(image->getHeight());
        rendercore::TextureOpacitySourceInfo const source{
            iw,ih,getPixelsWide(),getPixelsHigh(),image->getBitsPerComponent(),
            image->hasAlpha(),getPixelFormat()==kCCTexture2DPixelFormat_RGBA8888,
            pixels!=nullptr,getMaxS(),getMaxT()
        };
        if(!rendercore::isEligibleRgba8TextureSource(source)||!getName()
            ||glIsTexture(getName())!=GL_TRUE) return initialized;
        std::size_t bytes=0;
        if(!rendercore::checkedRgba8ByteCount(iw,ih,bytes)) return initialized;
        // CCImage::getDataLen() is width*height pixels, not bytes. For
        // alpha/RGBA8888 Cocos uploads width*height 32-bit source pixels.
        rendercore::TextureOpacityProof proof;
        auto const stride=static_cast<std::size_t>(iw)*4;
        if(proof.buildRGBA8(pixels,bytes,iw,ih,stride))
            g_textureOpacityRegistry.store(textureOpacityIdentity(this),std::move(proof));
        return initialized;
    }
};
#endif
