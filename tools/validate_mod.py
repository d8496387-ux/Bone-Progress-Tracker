#!/usr/bin/env python3
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
manifest = json.loads((ROOT / "mod.json").read_text(encoding="utf-8"))
version = manifest.get("version", "")
CRASH_CONTAINMENT_BUILD = version in {"v0.10.56-beta.2", "v0.10.57-beta.1", "v0.10.58-beta.1", "v0.10.59-beta.1", "v0.10.60-beta.1", "v0.10.61-beta.1", "v0.10.62-beta.1", "v0.10.63-beta.1", "v0.10.64-beta.1", "v0.10.65-beta.1", "v0.10.66-beta.1", "v0.10.67-beta.1", "v0.10.68-beta.1", "v0.10.69-beta.1", "v0.10.70-beta.1", "v0.10.71-beta.1", "v0.10.72-beta.1", "v0.10.73-beta.1", "v0.10.74-beta.1", "v0.10.75-beta.1", "v0.10.76-beta.1", "v0.10.77-beta.1", "v0.10.78-beta.1"}
if not re.fullmatch(r"v\d+\.\d+\.\d+(-(alpha|beta|prerelease)(\.\d+)?)?", version):
    raise SystemExit(f"Invalid Geode version: {version!r}")
if manifest.get("id") != "damian.render" or manifest.get("name") != "Render":
    raise SystemExit("Unexpected mod ID or display name")
if manifest.get("geode") != "6.1.0":
    raise SystemExit("Geode SDK version must be 6.1.0")
gd = manifest.get("gd", {})
if (gd.get("android") != "2.2091" or gd.get("win") != "2.2091"):
    raise SystemExit("Android and Windows must target Geometry Dash 2.2091")

cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
match = re.search(r"^project\(damian\.render VERSION (\d+\.\d+\.\d+)\)$", cmake, re.M)
base_version = version[1:].split("-", 1)[0]
if not match or match.group(1) != base_version:
    raise SystemExit(f"Version mismatch: mod.json={base_version}, CMake={match.group(1) if match else 'missing'}")
if not re.search(r"^[ \t]*target_link_libraries\(\$\{PROJECT_NAME\}[ \t]+user32[ \t]+opengl32\)[ \t]*$", cmake, re.M):
    raise SystemExit("Windows User32/OpenGL link dependencies are missing or have an unexpected CMake signature")
if not re.search(r"^[ \t]*target_link_libraries\(\$\{PROJECT_NAME\}[ \t]+EGL\)[ \t]*$", cmake, re.M):
    raise SystemExit("Android EGL context dependency is missing or has an unexpected CMake signature")

source_files = [p for p in (ROOT / "src").rglob("*") if p.suffix in {".cpp", ".hpp", ".h"}]
source = "\n".join(p.read_text(encoding="utf-8") for p in source_files)
settings = manifest.get("settings", {})
code_keys = set(re.findall(r'getSettingValue<[^>]+>\(\s*"([^"]+)"', source))
scene_enabled = settings.get("scene-resolution-enabled", {})
scene_scale = settings.get("scene-resolution-scale", {})
scene_adaptive = settings.get("scene-resolution-adaptive", {})
if scene_enabled.get("type") != "bool" or scene_enabled.get("default") is not False:
    raise SystemExit("Full-scene resolution must remain opt-in outside Maximum Power")
if (scene_scale.get("type") != "int" or scene_scale.get("default") != 80
    or scene_scale.get("min") != 20 or scene_scale.get("max") != 100):
    raise SystemExit("Full-scene scale must be bounded to 20-100%, default 80%")
if scene_adaptive.get("type") != "bool" or scene_adaptive.get("default") is not True:
    raise SystemExit("Full-scene adaptive controller default must be enabled")
scene_controller = (ROOT / "src/renderer/SceneResolutionController.hpp").read_text(encoding="utf-8")
if ("std::clamp(input.requestedPercent, 20, 100)" not in scene_controller
    or "std::clamp(input.minimumPercent, 20, requested)" not in scene_controller):
    raise SystemExit("Full-scene controller must enforce the 20-100% range")
if "m_pressureFrames >= 3" not in scene_controller or "m_calmFrames >= 120" not in scene_controller:
    raise SystemExit("Full-scene controller must use slow-down / gradual-recovery hysteresis")
if set(settings) != code_keys:
    raise SystemExit(
        f"Setting key mismatch: manifest-only={sorted(set(settings)-code_keys)}, "
        f"code-only={sorted(code_keys-set(settings))}"
    )
draw_divide_setting = settings.get("draw-divide", {})
if draw_divide_setting.get("default") is not False:
    raise SystemExit("Experimental Draw Divide must remain disabled by default")
draw_divide_description = draw_divide_setting.get("description", "").lower()
if not all(word in draw_divide_description for word in ("experimental", "scheduler", "captura")):
    raise SystemExit("Draw Divide must disclose its cached-scene method and native scheduler continuity")
custom_hz_setting = settings.get("draw-divide-custom-hz", {})
if (custom_hz_setting.get("type") != "int" or custom_hz_setting.get("default") != 60
    or custom_hz_setting.get("min") != 20 or custom_hz_setting.get("max") != 1000):
    raise SystemExit("Custom sync target must be an integer in the 20-1000 FPS range")
if "Personalizado" not in settings.get("draw-divide-profile", {}).get("one-of", []):
    raise SystemExit("Custom profile is missing from sync options")

fixed_draw_divide_profiles = (
    "Fijo 90 FPS", "Fijo 120 FPS", "Fijo 144 FPS", "Fijo 240 FPS", "Fijo 360 FPS", "Fijo 480 FPS"
)
profile_options = settings.get("draw-divide-profile", {}).get("one-of", [])
planner_source = (ROOT / "src/renderer/DisplaySyncPlanner.hpp").read_text(encoding="utf-8")
for label, enum_name in (
    ("Fijo 90 FPS", "Fixed90"), ("Fijo 120 FPS", "Fixed120"),
    ("Fijo 144 FPS", "Fixed144"),
    ("Fijo 240 FPS", "Fixed240"), ("Fijo 360 FPS", "Fixed360"),
    ("Fijo 480 FPS", "Fixed480"),
):
    if label not in profile_options:
        raise SystemExit(f"Draw Divide profile option is missing: {label}")
    if f"DrawDivideProfile::{enum_name}" not in planner_source:
        raise SystemExit(f"Draw Divide planner enum is missing: {enum_name}")
    if label not in source:
        raise SystemExit(f"Draw Divide setting mapper is missing: {label}")
if "std::min(refreshHz, requestedTarget)" not in planner_source:
    raise SystemExit("Draw Divide must clamp fixed targets to the physical display refresh")


for key, item in settings.items():
    name, description = item.get("name"), item.get("description")
    if not isinstance(name, str) or not name.strip() or name != name.strip():
        raise SystemExit(f"Setting {key} has an invalid display name")
    if not isinstance(description, str) or not description.strip():
        raise SystemExit(f"Setting {key} has an empty description")
    name.encode("utf-8")
    description.encode("utf-8")
    kind, default = item.get("type"), item.get("default")
    if kind == "bool" and type(default) is not bool:
        raise SystemExit(f"Setting {key} default must be bool")
    if kind == "int" and type(default) is not int:
        raise SystemExit(f"Setting {key} default must be int")
    if kind == "float" and (isinstance(default, bool) or not isinstance(default, (int, float))):
        raise SystemExit(f"Setting {key} default must be numeric")
    if kind == "string" and not isinstance(default, str):
        raise SystemExit(f"Setting {key} default must be string")
    if "min" in item and default < item["min"]:
        raise SystemExit(f"Setting {key} default below min")
    if "max" in item and default > item["max"]:
        raise SystemExit(f"Setting {key} default above max")
    if "one-of" in item and default not in item["one-of"]:
        raise SystemExit(f"Setting {key} default is outside one-of")

capabilities_source = (ROOT / "src/renderer/RenderCapabilities.cpp").read_text(encoding="utf-8")
if not re.search(
    r"#if defined\(__ANDROID__\)\s+#include <GLES2/gl2\.h>",
    capabilities_source,
):
    raise SystemExit("GLES2 headers must be isolated to Android builds")
if "GlesCapabilities queryCurrentGlesCapabilities() {\n    return {};\n}" not in capabilities_source:
    raise SystemExit("Desktop builds must provide a GLES capability stub")
if "kGlesCapabilityProbeSupported" not in source or "kGlesCapabilityStatusText" not in source:
    raise SystemExit("Platform-specific GLES capability status is missing")
if ("hasDisjointTimerQuery" not in capabilities_source
    or 'hasExtensionToken(extensions, "GL_EXT_disjoint_timer_query")' not in capabilities_source):
    raise SystemExit("GPU timer queries must require the exact extension token")
main_source = (ROOT / "src/main.cpp").read_text(encoding="utf-8")
if "g_sceneResolutionFaulted = true;" not in main_source:
    raise SystemExit("Full-scene render-target fault must force a native fallback")
if "glCheckFramebufferStatus(kSceneResolutionFramebuffer)" not in main_source:
    raise SystemExit("Full-scene framebuffer completeness must be verified")
if "finishSceneResolutionPass(sceneDirector);" not in main_source:
    raise SystemExit("Full-scene render target must be composited after scene traversal")
if "g_cachedSceneResolutionEnabled" not in main_source or "performance-mode" not in main_source:
    raise SystemExit("Full-scene resolution must be wired to performance-mode and settings")
mobile_optimizations_source = (ROOT / "src/renderer/MobileRenderOptimizations.hpp").read_text(encoding="utf-8")
if "kHeavyLevelObjectThreshold = 50000" not in mobile_optimizations_source:
    raise SystemExit("Adaptive glow reduction must scale on dense levels from 50,000 objects")
if "void sortDescending()" not in mobile_optimizations_source or "siftDown(std::size_t index)" not in mobile_optimizations_source:
    raise SystemExit("Glow selection must use the bounded heap and sort once after scanning")
if ("g_governorGlowRelief" not in main_source
    or "updateEmergencyDecorationRelief" not in main_source
    or "rendercore::kMaxGlowOptimizationCount" not in main_source):
    raise SystemExit("Emergency decoration relief must temporarily scale only the largest glow sprites")
if ("g_performanceCaptureEnabled && !g_performanceGraphVisible" not in main_source
    or "recordPerformanceSample();" not in main_source):
    raise SystemExit("Performance history must be collected during hidden gameplay capture")
if ("void resetPerformanceCaptureData()" not in main_source
    or "g_performanceSamples.fill(PerformanceSample{});" not in main_source
    or "g_performanceSampleCount = 0;" not in main_source):
    raise SystemExit("A new capture session must clear the previous measurement window")
if ("if (!g_performanceCaptureEnabled || g_performanceGraphVisible)" not in main_source
    or "g_visibilityMs = 0.0;" not in main_source
    or "g_moveActionsWindow.discard();" not in main_source
    or "g_rotationActionsWindow.discard();" not in main_source
    or "g_moveActionsWindow.addMilliseconds(elapsedMs);" not in main_source
    or "g_rotationActionsWindow.addMilliseconds(elapsedMs);" not in main_source):
    raise SystemExit("Per-frame phase timers must aggregate only during hidden capture and reset each window")
if ("rendercore::shouldEnableShaderRenderTargetCap(" not in main_source
    or "rendercore::maximumPowerPreset(" not in main_source
    or "rendercore::effectiveGlowBudget(" not in main_source):
    raise SystemExit("Maximum-power ShaderLayer/particle/glow optimization policy is missing")

if not re.search(
    r"#if defined\(__ANDROID__\)\s+if \(!g_glesCapabilities\.ready && now >= g_nextGlesProbe\)",
    main_source,
):
    raise SystemExit("GLES capability probing must be Android-only")

if "Mod::get()->getVersion().toVString()" not in source:
    raise SystemExit("HUD must read the loaded mod version from Geode metadata")

if "class $modify(RenderMenuItem, CCMenuItem)" in source:
    raise SystemExit("Unsafe global CCMenuItem hook detected")

director_start = main_source.find("class $modify(RenderDirector, CCDirector)")
director_end = main_source.find("class $modify(RenderPauseLayer, PauseLayer)")
if director_start < 0 or director_end <= director_start:
    raise SystemExit("RenderDirector Draw Divide hook is missing")
director_source = main_source[director_start:director_end]
if "void noteInput()" not in director_source or "CCDirector::noteInput();" not in director_source:
    raise SystemExit("Draw Divide must force a full draw for general Director input")
if "CCDirector::drawScene();" not in director_source:
    raise SystemExit("Every loop must execute the complete native Director entry point")
if "CCMenuItemLabel::create(" in main_source:
    raise SystemExit("iOS must not reference the unavailable CCMenuItemLabel target factory")
if "CCMenuItem* createRenderLabelMenuItem(" not in main_source or "CCMenuItem::create(target, selector)" not in main_source:
    raise SystemExit("Cross-platform CCMenuItem label helper is missing")
if "this->toggleAntiAlias(" in main_source and "#else\n        this->toggleAntiAlias(enabled);\n#endif" not in main_source:
    raise SystemExit("ShaderLayer::toggleAntiAlias must remain isolated to non-Apple builds")
if "#if defined(__APPLE__)" not in main_source or "texture->setAliasTexParameters()" not in main_source:
    raise SystemExit("iOS ShaderLayer filtering must avoid the unavailable toggleAntiAlias symbol")
if "g_drawDivideEngine.decide(gateContext)" not in director_source:
    raise SystemExit("Draw Divide must use the tested decision engine")
if "scheduler->CCScheduler::update" in director_source or "this->calculateDeltaTime();" in director_source:
    raise SystemExit("Draw Divide must not manually advance the scheduler or Director clock")
if "if (!shouldRender)" in director_source or "shouldRender =" in director_source:
    raise SystemExit("Draw Divide must not return early from the native Director loop")
if "g_drawDivideVisitRoot = runningScene;" not in director_source:
    raise SystemExit("The root-scene hook must be scoped to the native Director draw call")
if "#include <Geode/modify/CCNode.hpp>" not in main_source:
    raise SystemExit("Draw Divide CCNode visit hook must include the Geode CCNode modifier header")
scene_hook_start = main_source.find("class $modify(RenderDrawDivideSceneNode, CCNode)")
scene_hook_end = main_source.find("class $modify(RenderPauseLayer, PauseLayer)")
if scene_hook_start < 0 or scene_hook_end <= scene_hook_start:
    raise SystemExit("Draw Divide root-node visit hook is missing")
scene_hook = main_source[scene_hook_start:scene_hook_end]
if "g_drawDivideSnapshotSprite->visit();" not in scene_hook or "captureDrawDivideSnapshot(this)" not in scene_hook:
    raise SystemExit("Cached scene replay/capture path is incomplete")
if "glCopyTexSubImage2D(" not in main_source or "ccGLBindTexture2D(0)" not in main_source:
    raise SystemExit("Snapshot copy must use OpenGL and restore Cocos' texture state cache")
if "isDefaultDrawDivideFramebufferBound()" not in main_source:
    raise SystemExit("Snapshot capture must reject off-screen framebuffers")
if "auto const copyError = glGetError();" not in main_source:
    raise SystemExit("Snapshot copy must fail open when OpenGL reports an error")
if "currentDrawDivideContextIdentity()" not in main_source:
    raise SystemExit("Snapshot textures must be tied to the current platform GL context")
if '"renderer/DrawDivideSnapshotGeometry.hpp"' not in main_source:
    raise SystemExit("Draw Divide must validate complete snapshot geometry")
if "sameDrawDivideSnapshotGeometry" not in main_source or "g_drawDivideSnapshotGeometry" not in main_source:
    raise SystemExit("Snapshot reuse must validate viewport origin, dimensions and logical window size")
if "g_drawDivideConfirmedVersion" not in main_source or "draw-divide-confirmed-version" not in main_source:
    raise SystemExit("Old saved Draw Divide values must require version-specific confirmation")
if 'g_cachedDrawDivideEnabled = mod->getSettingValue<bool>("draw-divide");' not in main_source:
    raise SystemExit("The saved Draw Divide setting is not wired to the runtime")
if ("listenForSettingChanges<std::string>" not in main_source
    or "listenForSettingChanges<std::int64_t>" not in main_source
    or "listenForSettingChanges<bool>" not in main_source
    or "createQuickPopup(" not in main_source):
    raise SystemExit("Draw Divide profile, custom FPS and main toggle changes must use confirmation listeners")
if "Activar Draw Divide experimental" not in main_source:
    raise SystemExit("The main Draw Divide toggle must require explicit confirmation")
if "draw-divide-confirmed-version" not in main_source or "setSavedValue<std::string>" not in main_source:
    raise SystemExit("Draw Divide activation consent must be persisted against the current mod version")
if "detected > 1000.0" not in main_source or "refreshRate > 1000.f" not in main_source:
    raise SystemExit("Display refresh range must remain validated from 30 to 1000 Hz")
if any(token in source for token in ("ChangeDisplaySettingsEx", "ANativeWindow_setFrameRate", "setPreferredDisplayModeId")):
    raise SystemExit("Render must not change the physical display refresh mode")
if "class DisplaySyncPlanner" not in (ROOT / "src/renderer/DisplaySyncPlanner.hpp").read_text(encoding="utf-8"):
    raise SystemExit("The pure display sync planner is missing")

tests_source = (ROOT / "tests/rendercore_tests.cpp").read_text(encoding="utf-8")
action_gate_source = (ROOT / "src/renderer/ActionListGate.hpp").read_text(encoding="utf-8")
if not all(name in action_gate_source for name in ("shouldProcessMoveActions", "shouldProcessRotationActions", "shouldProcessFollowActions")):
    raise SystemExit("Empty action-list fast paths are missing")

if '#include "renderer/ActionListGate.hpp"' not in main_source:
    raise SystemExit("Runtime action-list gate header is not included")
for action_gate_token in (
    "rendercore::shouldProcessMoveActions(",
    "rendercore::shouldProcessRotationActions(",
    "effectManager->m_dynamicMoveCalculations.size()",
    "effectManager->m_moveActionVector.size()",
    "effectManager->m_rotationActionVector.size()",
    "effectManager->m_rotationActionMap.size()",
    "effectManager->m_rotationActionCenterMap.size()",
    "effectManager->m_unkVector708.size()",
    "effectManager->m_unkVector6c0.size()",
    "effectManager->m_unkVector5b0.size()",
    "effectManager->m_unkMap5c8.size()",
    "effectManager->m_unkMap770.size()",
    "rendercore::shouldProcessFollowActions(",
    "effectManager->m_followActionVector.size()",
    "effectManager->m_unkVector6d8.size()",
):
    if action_gate_token not in main_source:
        raise SystemExit(f"Move/Rotate/Follow empty-pass fast path is missing a compatibility guard: {action_gate_token}")
if "aggressive-frustum-culling" not in settings:
    raise SystemExit("Aggressive frustum-culling setting is missing")
if "experimental-custom-move-rotate" not in settings:
    raise SystemExit("Custom Move/Rotate setting is missing")
trigger_math = (ROOT / "src/renderer/TriggerActionMath.hpp").read_text(encoding="utf-8")
if not all(name in trigger_math for name in ("calculateDynamicMoveDelta", "shouldProcessRotationCommand", "canProcessIsolatedRotation")):
    raise SystemExit("Custom Move/Rotate math helpers are missing")
if '#include "TriggerActionMath.hpp"' not in tests_source:
    raise SystemExit("Host tests must include custom trigger action math")
required_draw_divide_tests = (
    "testDrawDivideFrameGateRequiresWarmupAndCachedScene",
    "testDrawDivideFrameGateFailsOpenOutsideSafeGameplayStates",
    "testDrawDivideFrameGateReplaysAtFortyFiveHzFromTwoFortyHzLoop",
    "testDrawDivideFrameGateHandlesThirtySevenPointFiveHzOnSixtyHzLoop",
    "testDrawDivideFrameGateReanchorsAfterInputAndHitch",
    "testDrawDivideFrameGateFailsOpenForInvalidPacingValues",
    "testDrawDivideEngineReportsEveryUnsafeSceneState",
    "testDrawDivideEngineRejectsInvalidPacingInputs",
    "testDrawDivideEngineReplaysOnlyBetweenValidFullFrames",
    "testDrawDivideEngineReanchorsWhenTargetChanges",
    "testDrawDivideEngineReanchorsAfterPauseOrInput",
    "testDrawDivideEngineFailsOpenAfterLongFrameHitch",
    "testDrawDividePacerAcceptsOneThousandFpsCustomTarget",
    "testDrawDivideSnapshotGeometryTracksViewportAndLogicalWindow",
    "testDrawDivideSnapshotGeometryRejectsInvalidValuesAndAllowsFloatNoise",
)
if '#include "DrawDivideFrameGate.hpp"' not in tests_source:
    raise SystemExit("Host tests must include the pure Draw Divide frame gate")
if '#include "DrawDivideSnapshotGeometry.hpp"' not in tests_source:
    raise SystemExit("Host tests must include the Draw Divide snapshot geometry validator")
for test_name in required_draw_divide_tests:
    if f"{test_name}();" not in tests_source or f"void {test_name}(" not in tests_source:
        raise SystemExit(f"Draw Divide host regression test is missing or unregistered: {test_name}")
if '#include "ParticleUpdateSchedule.hpp"' not in tests_source:
    raise SystemExit("Particle update scheduling host tests are missing")
if ('#include "renderer/ParticleUpdateSchedule.hpp"' not in main_source
    or "m_fields->updateSchedule.shouldUpdate(" not in main_source
    or "g_particleUpdateScheduleSequence.fetch_add(" not in main_source):
    raise SystemExit("Staggered particle update runtime integration is incomplete")
for schedule_test in (
    "testParticleUpdateSchedulePreservesNativeCadence",
    "testParticleUpdateScheduleStaggersInitialUpdates",
    "testParticleUpdateScheduleKeepsStaggerAcrossCycles",
    "testParticleUpdateScheduleBalancesSystemsAcrossFrames",
    "testParticleUpdateScheduleRephasesWhenIntervalChanges",
):
    if f"{schedule_test}();" not in tests_source or f"void {schedule_test}(" not in tests_source:
        raise SystemExit(f"Particle update schedule regression test missing: {schedule_test}")

if "Render platform-neutral tests passed (220 cases)." not in tests_source:
    raise SystemExit("Host test count has not been updated for the Render optimization overhaul")

for ui_marker in (
    "class RenderGlassPopup : public geode::Popup",
    "void showRenderGlassMenu()",
    '"render-pause-settings-menu"',
    '"render-main-menu-bubble"',
    "void openRenderMenu(CCObject*)",
):
    if ui_marker not in main_source:
        raise SystemExit(f"Render glass menu integration missing: {ui_marker}")


for draw_test in (
    "testDisplaySyncPlannerSupportsNinetyThroughFourEightyFixedProfiles",
    "testDisplaySyncPlannerClampsHighFixedProfilesToPhysicalRefresh",
):
    if f"{draw_test}();" not in tests_source or f"void {draw_test}(" not in tests_source:
        raise SystemExit(f"Draw Divide high-rate profile regression test missing: {draw_test}")

clean_batch_fast_path = (ROOT / "src/renderer/CleanBatchSpriteFastPath.hpp").read_text(encoding="utf-8")
if ("constexpr bool shouldSkipCleanBatchLeafTransform(" not in clean_batch_fast_path
    or "constexpr bool shouldSkipCleanBatchSubtreeTransform(" not in clean_batch_fast_path):
    raise SystemExit("Clean batch leaf/subtree fast-path helpers are missing")
if ('#include "renderer/CleanBatchSpriteFastPath.hpp"' not in main_source
    or "rendercore::shouldSkipCleanBatchSubtreeTransform(" not in main_source):
    raise SystemExit("Clean batch subtree fast-path runtime gate is missing")
for guard in ("this->shouldSkipCleanSubtree()", "this->getBatchNode() != nullptr",
              "g_spriteSubtreePrimePending", "g_spriteForceTraversalDepth != 0",
              "this->isDirty()", "this->m_bRecursiveDirty",               "#if !defined(CC_SPRITE_DEBUG_DRAW) || CC_SPRITE_DEBUG_DRAW == 0"):
    if guard not in main_source:
        raise SystemExit(f"Clean batch leaf fast path is missing safety guard: {guard}")
if settings.get("skip-clean-sprite-subtrees", {}).get("default") is not False:
    raise SystemExit("Manual clean-sprite fast path toggle must remain off by default")
if CRASH_CONTAINMENT_BUILD:
    if ("g_cachedSkipCleanSpriteSubtrees = false;" not in main_source
        or '(void)mod->getSettingValue<bool>("skip-clean-sprite-subtrees");' not in main_source):
        raise SystemExit("Crash-containment build must keep the native transform/batch traversal active")
else:
    if ("shouldEnableCleanSpriteSubtreeOptimization(" not in clean_batch_fast_path
        or "rendercore::shouldEnableCleanSpriteSubtreeOptimization(" not in main_source
        or "maximumPowerMode" not in main_source):
        raise SystemExit("Maximum-performance mode must activate the guarded clean-sprite CPU fast path")
for policy_test in (
    "testCleanSubtreeOptimizationEnablesForMaximumPowerMode",
    "testCleanSubtreeOptimizationCanBeEnabledManually",
    "testCleanSubtreeOptimizationStaysOffInStabilityByDefault",
    "testCleanSubtreeOptimizationFailsOpenAfterTrackerFault",
):
    if f"{policy_test}();" not in tests_source or f"void {policy_test}(" not in tests_source:
        raise SystemExit(f"Clean subtree activation policy regression test missing: {policy_test}")

if ("testCleanBatchSubtreeFastPathSkipsVerifiedBranchesAndFailsOpen();" not in tests_source
    or "void testCleanBatchSubtreeFastPathSkipsVerifiedBranchesAndFailsOpen(" not in tests_source):
    raise SystemExit("Clean batch subtree fast-path regression test is missing or unregistered")

if ("testCleanSubtreeBatchDrawPathIsGameplayOnlyAndFailsOpen();" not in tests_source
    or "void testCleanSubtreeBatchDrawPathIsGameplayOnlyAndFailsOpen(" not in tests_source):
    raise SystemExit("Batch-level clean subtree draw gate test is missing or unregistered")
if ("rendercore::shouldUseCleanSubtreeBatchDrawPath(" not in main_source
    or "#if !defined(__APPLE__)\n    bool drawWithCleanSubtreeFastPath()" not in main_source
    or "this->drawWithCleanSubtreeFastPath();" not in main_source
    or "CC_NODE_DRAW_SETUP();" not in main_source
    or "ccGLBlendFunc(blend.src, blend.dst);" not in main_source
    or "atlas->drawQuads();" not in main_source
    or "CCSpriteBatchNode::draw();" not in main_source):
    raise SystemExit("Batch-level fast path must preserve the stock shader/blend/atlas sequence and iOS fallback")

batch_quad_filter = (ROOT / "src/renderer/BatchQuadRunFilter.hpp").read_text(encoding="utf-8")
if ("constexpr bool shouldFilterCollapsedQuadRuns(" not in batch_quad_filter
    or "buildCollapsedQuadRuns(" not in batch_quad_filter
    or "struct BatchQuadPosition" not in batch_quad_filter
    or "inline bool isDegenerateBatchQuad(" not in batch_quad_filter
    or '#include "renderer/BatchQuadRunFilter.hpp"' not in main_source
    or "rendercore::buildCollapsedQuadRuns(" not in main_source
    or "rendercore::shouldFilterCollapsedQuadRuns(" not in main_source
    or "rendercore::isDegenerateBatchQuad(" not in main_source):
    raise SystemExit("Collapsed/degenerate atlas quad filter helper or runtime path is missing")
for guard in (
    "!atlas->isDirty()",
    "atlas->m_pBuffersVBO[0] != 0",
    "atlas->m_pBuffersVBO[1] != 0",
    "this->m_bManualSortAllChildrenDirty",
    "this->getGrid() == nullptr",
    "currentProgram == stockProgram",
    "atlas->drawNumberOfQuads(run.count, run.start);",
    "g_batchQuadFilterCache",
):
    if guard not in main_source:
        raise SystemExit(f"Collapsed quad filter is missing conservative guard or native range draw: {guard}")
if ("CCShaderCache::sharedShaderCache()" not in main_source
    or "kCCShader_PositionTextureColor" not in main_source
    or "#include <Geode/cocos/shaders/CCShaderCache.h>" not in main_source
    or "#include <Geode/cocos/shaders/CCGLProgram.h>" not in main_source):
    raise SystemExit("Collapsed quad filter must require the stock passthrough shader program")
if ("g_batchQuadFilterContextFaulted" not in main_source
    or "g_batchQuadFilterContextIdentity != contextIdentity" not in main_source
    or "g_batchQuadFilterContextFaulted = true;" not in main_source
    or "cache.contextIdentity == contextIdentity" not in main_source
    or "cache.quadDataIdentity == reinterpret_cast<std::uintptr_t>(atlas->m_pQuads)" not in main_source
    or "cache.vertexVbo == atlas->m_pBuffersVBO[0]" not in main_source
    or "cache.indexVbo == atlas->m_pBuffersVBO[1]" not in main_source
    or "g_batchQuadFilterContextIdentity = 0;" not in main_source):
    raise SystemExit("Collapsed quad filter must fail open and invalidate cache on GL context or atlas allocation changes")

    "testCompactAtlasIndicesPreserveAtlasOrderAcrossFragmentedQuads",
    "testCompactAtlasIndicesRequireMeaningfulRemovalAndLargeBatch",
    "testCompactAtlasIndicesCanSkipFullyCollapsedBatch",
for quad_test in (
    "testCollapsedQuadRunFilterPreservesAtlasOrder",
    "testCollapsedQuadRunFilterRequiresMeaningfulSavings",
    "testCollapsedQuadRunFilterFailsOpenWhenTooFragmented",
    "testCollapsedQuadRunFilterCanRemoveEntirelyEmptyAtlas",
    "testDegenerateQuadFilterDetectsZeroWidthGeometry",
    "testDegenerateQuadFilterDetectsZeroHeightGeometry",
    "testDegenerateQuadFilterDetectsThreeCoincidentVertices",
    "testDegenerateQuadFilterDetectsOppositeDuplicatePairs",
    "testDegenerateQuadFilterKeepsQuadWhenOnlyOneTriangleIsDegenerate",
    "testDegenerateQuadFilterFailsOpenForNonFinitePosition",
):
    if f"{quad_test}();" not in tests_source or f"void {quad_test}(" not in tests_source:
        raise SystemExit(f"Collapsed quad filter regression test missing or unregistered: {quad_test}")



compact_index_filter = batch_quad_filter
if ("buildCollapsedQuadIndices(" not in compact_index_filter
    or "shouldUseCompactAtlasIndices(" not in compact_index_filter
    or "rendercore::buildCollapsedQuadIndices(" not in main_source
    or "rendercore::shouldUseCompactAtlasIndices(" not in main_source
    or "drawAtlasWithCompactIndices(" not in main_source
    or "glDrawElements(" not in main_source
    or "GL_ELEMENT_ARRAY_BUFFER_BINDING" not in main_source
    or "atlas->m_pIndices[quad * 6u + element]" not in main_source):
    raise SystemExit("Experimental compact atlas index path is incomplete")
if (settings.get("experimental-compact-atlas-draw", {}).get("default") is not False
    or 'getSettingValue<bool>("experimental-compact-atlas-draw")' not in main_source):
    raise SystemExit("Experimental compact atlas path must have an explicit opt-in toggle defaulting off")



atlas_dirty_range = (ROOT / "src/renderer/AtlasDirtyRange.hpp").read_text(encoding="utf-8")
quad_clip_cull = (ROOT / "src/renderer/QuadClipCull.hpp").read_text(encoding="utf-8")
if CRASH_CONTAINMENT_BUILD:
    if ('#include <Geode/modify/CCTextureAtlas.hpp>' in main_source
        or "class $modify(RenderTextureAtlas, CCTextureAtlas)" in main_source
        or "uploadTrackedAtlasDirtyRange(" in main_source
        or "AtlasDirtyRangeTracker" in main_source):
        raise SystemExit("Crash-containment build must not install CCTextureAtlas detours or atlas tracking")
else:
    if ("AtlasDirtyRangeTracker" not in atlas_dirty_range
        or "planPartialUpload(" not in atlas_dirty_range
        or "markRawAccess()" not in atlas_dirty_range
        or '#include "renderer/AtlasDirtyRange.hpp"' not in main_source
        or "uploadTrackedAtlasDirtyRange(" not in main_source
        or "noteAtlasQuadUpdate(" not in main_source
        or "markAtlasRawQuadAccess(" not in main_source):
        raise SystemExit("Atlas partial VBO update tracking or structural/raw-access invalidation is missing")
if ("isQuadFullyOutsideClip(" not in quad_clip_cull
    or '#include "renderer/QuadClipCull.hpp"' not in main_source
    or "currentBatchClipMvp(" not in main_source
    or "batchQuadIsDiscardable(" not in main_source
    or "cache.screenCullMvp == batchClipMvp" not in main_source):
    raise SystemExit("Per-quad clip-space culling or matrix-keyed atlas cache is missing")
for experimental_setting in ("experimental-partial-atlas-upload", "experimental-screen-quad-culling"):
    if settings.get(experimental_setting, {}).get("default") is not False:
        raise SystemExit(f"{experimental_setting} must remain opt-in")
for optimization_test in (
    "testAtlasDirtyRangeTracksSingleQuadUpdate",
    "testAtlasDirtyRangeMergesMultipleQuadUpdates",
    "testAtlasDirtyRangeRejectsWideSpan",
    "testAtlasDirtyRangeInvalidatesAfterStructuralMutation",
    "testAtlasDirtyRangeInvalidatesWhenStorageIdentityChanges",
    "testAtlasDirtyRangeRequiresSameGlContext",
    "testAtlasDirtyRangeRawPointerAccessPermanentlyDisablesPartialUpload",
    "testAtlasDirtyRangeRejectsOutOfBoundsUpdate",
    "testQuadClipCullingRejectsAllFourOutsideSides",
    "testQuadClipCullingKeepsIntersectingAndMarginGeometry",
    "testQuadClipCullingFailsOpenForNonFiniteAndBehindEyeVertices",
):
    if f"{optimization_test}();" not in tests_source or f"void {optimization_test}(" not in tests_source:
        raise SystemExit(f"Atlas optimization regression test missing or unregistered: {optimization_test}")

gpu_gate = (ROOT / "src/renderer/GpuComputeGate.hpp").read_text(encoding="utf-8")
gpu_cull = (ROOT / "src/renderer/GpuQuadCull.cpp").read_text(encoding="utf-8")
if ("evaluateGpuComputeSupport(" not in gpu_gate
    or "trySubmitGpuQuadCull(" not in gpu_cull
    or "kGlComputeShader" not in gpu_cull
    or "glDispatchCompute" not in gpu_cull
    or "glMemoryBarrier" not in gpu_cull
    or '#include "renderer/GpuQuadCull.hpp"' not in main_source
    or (not CRASH_CONTAINMENT_BUILD and "rendercore::trySubmitGpuQuadCull(" not in main_source)
    or "rendercore::resetGpuQuadCullForCurrentContext(" not in main_source):
    raise SystemExit("Runtime-guarded GPU compute quad culling path is incomplete")
if CRASH_CONTAINMENT_BUILD and (
    "g_cachedGpuQuadCull = false;" not in main_source
    or '(void)mod->getSettingValue<bool>("experimental-gpu-quad-culling");' not in main_source
):
    raise SystemExit("Crash-containment build must leave GPU atlas culling disabled")
if (settings.get("experimental-gpu-quad-culling", {}).get("default") is not False
    or 'getSettingValue<bool>("experimental-gpu-quad-culling")' not in main_source):
    raise SystemExit("GPU compute quad culling must have a separate opt-in toggle defaulting off")
for gpu_cull_test in (
    "testGpuComputeGateAcceptsGles31WhenFunctionsArePresent",
    "testGpuComputeGateRejectsGles30",
    "testGpuComputeGateAcceptsDesktop43",
    "testGpuComputeGateRejectsDesktop42",
    "testGpuComputeGateRejectsMissingFunctionsAndUnsupportedPlatform",
    "testGpuComputeGateRejectsVaoAndTriangleStripBuilds",
):
    if f"{gpu_cull_test}();" not in tests_source or f"void {gpu_cull_test}(" not in tests_source:
        raise SystemExit(f"GPU compute capability regression missing or unregistered: {gpu_cull_test}")

if ("constexpr bool shouldUseCleanSubtreeBatchDrawPath(" not in clean_batch_fast_path
    or "rendercore::shouldUseCleanSubtreeBatchDrawPath(" not in main_source
    or "bool drawWithCleanSubtreeFastPath()" not in main_source
    or "this->drawWithCleanSubtreeFastPath();" not in main_source
    or "CC_NODE_DRAW_SETUP();" not in main_source
    or "ccGLBlendFunc(blend.src, blend.dst);" not in main_source
    or "atlas->drawQuads();" not in main_source):
    raise SystemExit("Batch-level clean-subtree draw path or native shader/blend/atlas sequence is missing")
if ("#include <Geode/cocos/include/ccMacros.h>" not in main_source
    or "#include <Geode/cocos/shaders/ccGLStateCache.h>" not in main_source
    or "#include <Geode/cocos/support/CCProfiling.h>" not in main_source):
    raise SystemExit("Native batch draw setup, blend or profiling headers are missing")


for leaf_test in (
    "testStatelessCleanBatchLeafFastPathUsesLiveDirtyFlags",
    "testCleanBatchLeafFastPathSkipsVerifiedCleanLeaf",
    "testCleanBatchLeafFastPathStaysNativeWhenDisabled",
    "testCleanBatchLeafFastPathRequiresCleanSubtreeTracker",
    "testCleanBatchLeafFastPathRequiresBatchMembership",
    "testCleanBatchLeafFastPathDoesNotSkipDuringPriming",
    "testCleanBatchLeafFastPathDoesNotSkipForcedTraversal",
    "testCleanBatchLeafFastPathDoesNotSkipDirtySprite",
    "testCleanBatchLeafFastPathDoesNotSkipRecursiveDirtySprite",
    "testCleanBatchLeafFastPathDoesNotSkipSpriteWithChildren",
):
    if f"{leaf_test}();" not in tests_source or f"void {leaf_test}(" not in tests_source:
        raise SystemExit(f"Clean batch leaf fast-path regression test missing: {leaf_test}")

if ("testMaximumPowerPresetsReduceParticleAndShaderWork();" not in tests_source
    or "void testMaximumPowerPresetsReduceParticleAndShaderWork(" not in tests_source):
    raise SystemExit("Maximum-power tiered particle/shader policy regression test is missing")
if "testTopScoreSelectorMatchesStableReferenceForLargeInput();" not in tests_source:
    raise SystemExit("The bounded glow selector must be stress-tested against a stable reference")
if "Render platform-neutral tests passed (220 cases)." not in tests_source:
    raise SystemExit("Host test count must include GPU time-window tests")
if '#include "GpuTimeWindow.hpp"' not in tests_source or '#include "renderer/GpuTimeWindow.hpp"' not in main_source:
    raise SystemExit("GPU time accumulator include/test wiring is incomplete")
for gpu_test in (
    "testGpuTimeWindowAveragesCompletedSamples",
    "testGpuTimeWindowRejectsInvalidSamples",
    "testGpuTimeWindowConsumeStartsANewInterval",
):
    if f"{gpu_test}();" not in tests_source or f"void {gpu_test}(" not in tests_source:
        raise SystemExit(f"GPU time accumulator regression test missing: {gpu_test}")
if '#include "CpuPhaseWindow.hpp"' not in tests_source or '#include "renderer/CpuPhaseWindow.hpp"' not in main_source:
    raise SystemExit("CPU visibility phase accumulator include/test wiring is incomplete")
for phase_test in (
    "testCpuPhaseWindowAveragesAndTracksPeak",
    "testCpuPhaseWindowRejectsInvalidSamples",
    "testCpuPhaseWindowConsumeStartsANewInterval",
):
    if f"{phase_test}();" not in tests_source or f"void {phase_test}(" not in tests_source:
        raise SystemExit(f"CPU phase window regression test missing: {phase_test}")
if '#include "GpuBatchProfile.hpp"' not in tests_source or '#include "renderer/GpuBatchProfile.hpp"' not in main_source:
    raise SystemExit("GPU batch profile helper include/test wiring is incomplete")
for batch_test in (
    "testGpuBatchProbeRotatesStableIndices",
    "testGpuBatchProbeCoversOneHundredTwelveStableIndices",
    "testGpuBatchProbeSequenceAdvancesOnlyOnEligibleFrames",
    "testGpuBatchProbeRejectsEmptyAndOutOfRangeTargets",
):
    if f"{batch_test}();" not in tests_source or f"void {batch_test}(" not in tests_source:
        raise SystemExit(f"GPU batch profile regression test missing: {batch_test}")
if "kGpuBatchProfileCapacity = 112;" not in (ROOT / "src/renderer/GpuBatchProfile.hpp").read_text(encoding="utf-8"):
    raise SystemExit("GPU batch profiler must cover 112 original m_batchNodes indices")
batch_metadata_source = (ROOT / "src/renderer/GpuBatchMetadata.hpp").read_text(encoding="utf-8")
for metadata_field in (
    "nodeIdentity", "quadCount", "atlasCapacity", "childCount",
    "descendantCount", "textureName", "textureWidthPixels",
    "textureHeightPixels", "sameGpuBatchWorkload",
):
    if metadata_field not in batch_metadata_source:
        raise SystemExit(f"Read-only GPU batch metadata contract is missing: {metadata_field}")
if '#include "renderer/GpuBatchMetadata.hpp"' not in main_source or '#include "GpuBatchMetadata.hpp"' not in tests_source:
    raise SystemExit("GPU batch metadata include wiring is incomplete")
for metadata_test in (
    "testGpuBatchMetadataRecognizesStableSnapshots",
    "testGpuBatchMetadataSeparatesDifferentNodesAndWorkloads",
    "testGpuBatchMetadataDefaultsDoNotAliasRealBatch",
):
    if f"{metadata_test}();" not in tests_source or f"void {metadata_test}(" not in tests_source:
        raise SystemExit(f"GPU batch metadata regression test is missing or unregistered: {metadata_test}")
if CRASH_CONTAINMENT_BUILD:
    if ("class $modify(RenderTextureAtlas, CCTextureAtlas)" in main_source
        or "CCTextureAtlas::drawQuads();" in main_source):
        raise SystemExit("Crash-containment build must preserve the native CCTextureAtlas vtable path")
else:
    atlas_hook_start = main_source.find("class $modify(RenderTextureAtlas, CCTextureAtlas)")
    atlas_hook_end = main_source.find("// ShaderLayer compatibility path:", atlas_hook_start)
    if atlas_hook_start < 0 or atlas_hook_end <= atlas_hook_start:
        raise SystemExit("TextureAtlas drawQuads diagnostic hook is missing")
    atlas_hook = main_source[atlas_hook_start:atlas_hook_end]
    if (atlas_hook.count("CCTextureAtlas::drawQuads();") != 2
        or "this->isDirty()" not in atlas_hook
        or "g_batchAtlasProbeAttemptedThisFrame" not in atlas_hook):
        raise SystemExit("TextureAtlas hook must preserve one native call and capture VBO dirty state")
    if "#if !defined(__APPLE__)\nclass $modify(RenderTextureAtlas, CCTextureAtlas)" not in main_source:
        raise SystemExit("TextureAtlas hook must be excluded from iOS")
if ("g_activeBatchAtlasProbe = g_gpuBatchProbeAtlas;" not in main_source
    or "g_batchProbeStart = cpuDrawStart;" not in main_source
    or "g_gpuBatchProbeAtlas = g_gpuBatchProfileAtlases[g_gpuBatchProbeTarget];" not in main_source
    or "g_cpuBatchPreAtlasTimeWindows" not in main_source
    or "g_cpuAtlasDrawTimeWindows" not in main_source
    or "batchPreAtlasWeightedMs" not in main_source):
    raise SystemExit("Selected atlas phase timing is incomplete")

batch_capture_start = main_source.find("void captureGpuBatchNodes(PlayLayer* layer)")
batch_capture_end = main_source.find("void captureNativeRenderStats(PlayLayer* layer)", batch_capture_start)
if batch_capture_start < 0 or batch_capture_end <= batch_capture_start:
    raise SystemExit("Read-only GPU batch metadata capture function is missing")
batch_capture_source = main_source[batch_capture_start:batch_capture_end]
for metadata_api in (
    "getTotalQuads()", "getCapacity()", "getChildrenCount()",
    "getDescendants()", "getContentSizeInPixels()", "texture->getName()",
    "sameGpuBatchWorkload", "g_gpuBatchTimeWindows[i].discard()",
):
    if metadata_api not in batch_capture_source:
        raise SystemExit(f"GPU batch metadata capture is missing {metadata_api}")
batch_capture_code = re.sub(r"//[^\n]*", "", batch_capture_source)
if "std::vector" in batch_capture_code or re.search(r"\bnew\s+[A-Za-z_:]", batch_capture_code):
    raise SystemExit("GPU batch metadata capture must use fixed storage and no dynamic allocation")
if ("m_discardPending" not in main_source or "discardWindow(" not in main_source
    or "discardGpuRegionTimingWindow(" not in main_source):
    raise SystemExit("Changed batches must detach pending asynchronous timer results safely")
batch_draw_start = main_source.find("class $modify(RenderSpriteBatchNode, CCSpriteBatchNode)")
batch_draw_end = main_source.find("// ShaderLayer compatibility path:", batch_draw_start)
if batch_draw_start < 0 or batch_draw_end <= batch_draw_start:
    raise SystemExit("Native CCSpriteBatchNode draw hook is missing")
batch_draw_source = main_source[batch_draw_start:batch_draw_end]
if batch_draw_source.count("CCSpriteBatchNode::draw();") != 1:
    raise SystemExit("GPU batch metadata must preserve exactly one native batch draw call")
if "B%zu Q%u/%u C%u D%u T%ux%u V%c" not in main_source:
    raise SystemExit("GRAFICA must show metadata for the hottest GPU batches")
if "gpuBatchProbeIndex(\n                        g_gpuBatchProbeSequence++" not in main_source:
    raise SystemExit("Batch probe rotation must advance independently of whole-scene samples")
if "TopScoreSelector<std::size_t, 4>" not in main_source or "batchWeightedMs" not in main_source:
    raise SystemExit("GPU batch report must rank weighted history rather than only the latest interval")
if ("this == g_gpuBatchProbeNode" not in batch_draw_source
    or "g_gpuBatchProbeNode = g_gpuBatchProfileNodes[g_gpuBatchProbeTarget];" not in main_source
    or "beginGpuRegionTimer(" not in batch_draw_source
    or "g_gpuBatchTimeWindows[g_gpuBatchProbeTarget]" not in batch_draw_source
    or "%sB%zu:%.2f/%llu" not in main_source):
    raise SystemExit("GPU batch timing must use the cached node while retaining the original m_batchNodes index")
cpu_draw_start = batch_draw_source.find("cpuDrawStart = std::chrono::steady_clock::now();")
cpu_native_draw = batch_draw_source.find("CCSpriteBatchNode::draw();")
cpu_draw_end = batch_draw_source.find("cpuDrawEnd = std::chrono::steady_clock::now();")
if not (0 <= cpu_draw_start < cpu_native_draw < cpu_draw_end):
    raise SystemExit("CPU batch wall timer must bracket the native draw call")
if batch_draw_source.count("CCSpriteBatchNode::draw();") != 1:
    raise SystemExit("CPU batch profiling must preserve exactly one native batch draw call")
if "g_cpuBatchTimeWindows[g_gpuBatchProbeTarget].addMilliseconds(elapsedMs);" not in batch_draw_source:
    raise SystemExit("CPU batch wall timer must store results by original batch index")
if ("g_performanceCaptureEnabled && !g_performanceGraphVisible" not in main_source
    or "g_gpuCaptureThisFrame =" not in main_source
    or "g_performanceGraphCaptureLabel" not in main_source):
    raise SystemExit("Hidden gameplay capture must be independent from graph visibility")
if ("CCSpriteBatchNode::draw();" not in main_source
    or "beginGpuRegionTimer(g_gpuParticleTimeWindow)" not in main_source
    or "beginGpuRegionTimer(g_gpuShaderTimeWindow)" not in main_source):
    raise SystemExit("GPU subregion sampling must cover batches, particles and ShaderLayer")
if "g_visibilityTimeWindow.addMilliseconds(elapsedMs)" not in main_source:
    raise SystemExit("Visibility CPU phase must accumulate average and peak measurements")
if ("g_cpuBatchTimeWindows" not in main_source
    or "cpuBatches[i] = g_cpuBatchTimeWindows[i].consume();" not in main_source
    or "sample.cpuBatchMs[i] = cpuBatches[i].averageMilliseconds;" not in main_source
    or "sample.cpuBatchSampleCounts[i] = cpuBatches[i].sampleCount;" not in main_source):
    raise SystemExit("Per-batch CPU wall-time windows must be accumulated into capture samples")
if ("g_cpuBatchTimeWindows[i].discard();" not in main_source
    or "discardCpuAtlasProbeWindows(i);" not in main_source
    or "g_cpuBatchPreAtlasTimeWindows[index].discard();" not in main_source
    or "g_cpuAtlasDrawTimeWindows[index].discard();" not in main_source):
    raise SystemExit("Per-batch CPU/atlas timing must reset between capture sessions")
if ("batchCpuWeightedMs" not in main_source
    or "sameGpuBatchWorkload(" not in main_source
    or "CPUcall B%zu:%.3f/%llu" not in main_source):
    raise SystemExit("Per-batch CPU timing must be workload-matched and displayed separately from GPU time")
if '#include "VisibilityBreakdown.hpp"' not in tests_source or '#include "renderer/VisibilityBreakdown.hpp"' not in main_source:
    raise SystemExit("Visibility breakdown helper include/test wiring is incomplete")
for visibility_test in (
    "testVisibilityRemainderSubtractsMeasuredPhases",
    "testVisibilityRemainderIgnoresInvalidPhaseTimes",
    "testVisibilityRemainderNeverReturnsNegativeOrNonFinite",
):
    if f"{visibility_test}();" not in tests_source or f"void {visibility_test}(" not in tests_source:
        raise SystemExit(f"Visibility breakdown regression test missing: {visibility_test}")
for visibility_hook in (
    "void preUpdateVisibility(float dt)",
    "void updateEnterEffects(float dt)",
    "void processAreaEffects(",
    "void updateParticles(float dt)",
    "g_visibilityBreakdownDepth",
    "g_visibilityAreaWindow.addMilliseconds",
    "g_visibilityOtherWindow.addMilliseconds",
):
    if visibility_hook not in main_source:
        raise SystemExit(f"Visibility phase profiling hook missing: {visibility_hook}")
if '#if GEODE_COMP_GD_VERSION >= 22090' not in main_source or 'gd::vector<EnterEffectInstance>* effects' not in main_source:
    raise SystemExit("Area-effect profiling must preserve the 2.2081/2.2091 vector ABI")
if ("GL_QUERY_RESULT_AVAILABLE_EXT" not in main_source
    or "GL_QUERY_RESULT_EXT" not in main_source
    or "PFNGLGETQUERYOBJECTUI64VEXTPROC" not in main_source
    or "eglGetProcAddress" not in main_source):
    raise SystemExit("GPU timer must use dynamically resolved asynchronous query functions")
if "glFinish(" in main_source:
    raise SystemExit("GPU diagnostics must not force a synchronous glFinish")
timer_begin = director_source.find("bool const gpuTimerStarted = beginGpuFrameTimer();")
native_draw = director_source.find("CCDirector::drawScene();")
timer_end = director_source.find("finishGpuFrameTimer(gpuTimerStarted);")
if not (0 <= timer_begin < native_draw < timer_end):
    raise SystemExit("GPU timer must bracket, not replace, native Director rendering")

interaction_start = main_source.find("void noteDrawDivideInteraction(")
interaction_end = main_source.find("#if defined(__ANDROID__)", interaction_start)
interaction_source = main_source[interaction_start:interaction_end]
if "g_forceFullDrawNext = true;" not in interaction_source:
    raise SystemExit("Draw Divide input must force the next complete frame")
if not re.search(
    r"#if defined\(__ANDROID__\)\s+#include <GLES2/gl2\.h>\s+#include <EGL/egl\.h>\s+#include <Geode/cocos/platform/android/jni/JniHelper\.h>",
    source,
):
    raise SystemExit("GLES2/EGL/JNI headers must remain isolated to Android builds")
if not re.search(
    r"#elif defined\(__APPLE__\)\s+#include <TargetConditionals\.h>\s+#include <OpenGLES/ES2/gl\.h>\s+#include <OpenGLES/ES2/glext\.h>",
    source,
):
    raise SystemExit("iOS builds must include the Apple OpenGLES ES2 headers")
if not re.search(r"#if defined\(__APPLE__\).*?Draw Divide no disponible en iOS", source, re.S):
    raise SystemExit("Draw Divide must remain explicitly unavailable on iOS until EAGL context support exists")
if "#if !defined(__APPLE__)\nclass $modify(RenderDrawDivideSceneNode, CCNode)" not in main_source:
    raise SystemExit("The CCNode cached-scene replay hook must be excluded from iOS builds")
if "wglGetCurrentContext()" not in main_source or "eglGetCurrentContext()" not in main_source:
    raise SystemExit("Draw Divide must validate the owning EGL/WGL context before reusing a texture")
workflow_source = (ROOT / ".github/workflows/android64.yml").read_text(encoding="utf-8")
if not re.search(r"- target: Android64\s+runner: ubuntu-latest\s+label: Android ARM64", workflow_source):
    raise SystemExit("GitHub Actions must build Android ARM64")
if not re.search(r"- target: Win64\s+runner: windows-latest\s+label: Windows x64", workflow_source):
    raise SystemExit("GitHub Actions must build Windows x64")
if "damian.render.android64.so" not in workflow_source or "damian.render.dll" not in workflow_source:
    raise SystemExit("The combined package must verify Android ARM64 and Windows x64 binaries")
if "#elif defined(_WIN32)" not in source or "EnumDisplaySettingsW" not in source:
    raise SystemExit("Windows display adapter is missing")
if "GlobalMemoryStatusEx" not in source or "GetSystemInfo" not in source:
    raise SystemExit("Windows hardware detection is missing")
for doc in ("about.md", "changelog.md"):
    content = (ROOT / doc).read_text(encoding="utf-8")
    if version not in content:
        raise SystemExit(f"{doc} does not mention current version {version}")
    headings = re.findall(
        r"^##\s+(v\d+\.\d+\.\d+(?:-(?:alpha|beta|prerelease)(?:\.\d+)?)?)\b",
        content,
        re.M,
    )
    if not headings or headings[0] != version:
        first = headings[0] if headings else "none"
        raise SystemExit(f"{doc} latest version heading is {first}; expected {version}")


if '#include "ParticleCull.hpp"' not in tests_source or '#include "renderer/ParticleCull.hpp"' not in main_source:
    raise SystemExit("Particle culling helper include/test wiring is incomplete")
if '#include "ParticleCullDiagnostics.hpp"' not in tests_source or '#include "renderer/ParticleCullDiagnostics.hpp"' not in main_source:
    raise SystemExit("Particle culling diagnostics include/test wiring is incomplete")
if ("bounds.intersectsViewport" not in main_source
    or "shouldProbeParticleCullViewport(scanned)" not in main_source):
    raise SystemExit("Particle culling viewport-probe checkpoints are missing")
particle_update_cull_source = (ROOT / "src/renderer/ParticleUpdateCull.hpp").read_text(encoding="utf-8")
if not all(token in particle_update_cull_source for token in (
    "needsRefresh", "shouldSkip", "store", "reset"
)):
    raise SystemExit("Particle update-cull cache is missing its fail-open/expiry contract")
for particle_update_test in (
    "testParticleUpdateCullCacheStartsFailOpen",
    "testParticleUpdateCullCacheReusesRecentOffscreenVerdict",
    "testParticleUpdateCullCacheNeverSkipsVisibleOrExpiredVerdicts",
    "testParticleUpdateCullCacheHandlesFrameCounterWrap",
):
    if f"{particle_update_test}();" not in tests_source or f"void {particle_update_test}(" not in tests_source:
        raise SystemExit(f"Particle update-cull regression test missing: {particle_update_test}")
particle_cull_source = (ROOT / "src/renderer/ParticleCull.hpp").read_text(encoding="utf-8")
if ("kParticleCullViewportProbeStride = 4" not in particle_cull_source
    or "worldHalfWidth" not in particle_cull_source
    or "worldHalfHeight" not in particle_cull_source
    or "std::nextafter" not in particle_cull_source
    or "32.0 * std::numeric_limits<double>::epsilon()" not in particle_cull_source):
    raise SystemExit("Particle culling affine center/extents optimization is missing")
for particle_cull_test in (
    "testParticleCullViewportProbeSchedule",
    "testParticleCullStrideNeverMissesIntersectingParticles",
    "testParticleCullAffineBoundsMatchFourCornerOracle",
    "testParticleCullAffineBoundsHandlesLargeCancellationConservatively",
    "testParticleCullBoundsGroupedParticlesFullyOffscreen",
    "testParticleCullBoundsKeepsIntersectingParticles",
    "testParticleCullBoundsRebasesRelativeParticles",
    "testParticleCullBoundsRebasesFreeParticles",
    "testParticleCullBoundsProtectsRotatedQuadCorners",
    "testParticleCullBoundsFailsOpenForInvalidDataAndTransforms",
    "testParticleCullBoundsCanStopAtFirstViewportIntersection",
    "testParticleCullDiagnosticsIdentifiesDominantReason",
):
    if f"{particle_cull_test}();" not in tests_source or f"void {particle_cull_test}(" not in tests_source:
        raise SystemExit(f"Particle culling regression test missing: {particle_cull_test}")
for particle_cull_guard in (
    "g_cachedCullOffscreenParticles",
    "particleSystemCompletelyOffscreen",
    "rendercore::ParticleUpdateCullCache",
    "m_fields->offscreenCull",
    "shouldCullOffscreen()",
    "system->getBatchNode()",
    "system->m_bWorldPosUninitialized",
    "kParticleCullScanBudgetPerFrame",
    "kParticleCullSystemBudgetPerFrame",
    "CCParticleSystemQuad::update(dt);",
    "CCParticleSystemQuad::draw();",
):
    if particle_cull_guard not in main_source:
        raise SystemExit(f"Particle culling safety guard missing: {particle_cull_guard}")
if 'getSettingValue<bool>("cull-offscreen-particles")' not in main_source:
    raise SystemExit("Particle culling setting is not connected to runtime cache")
if '|| g_cachedAggressiveFrustumCull || maximumPowerMode' not in main_source:
    raise SystemExit("Maximum Power must activate conservative offscreen particle culling")
toggle = main_source[main_source.find("void togglePerformanceCapture()"):main_source.find("void closePerformanceGraph()")]
if not toggle or toggle.find("recordPerformanceSample();") < 0 or toggle.find("recordPerformanceSample();") > toggle.find("g_performanceCaptureEnabled = false;"):
    raise SystemExit("Capture stop must flush its final partial sample")
if "g_performanceGraphDiagnostics" not in main_source or "particleCullReasonName" not in main_source:
    raise SystemExit("Particle culling debugger is missing")
if "g_captureTotalGameplayFrames" not in main_source:
    raise SystemExit("Debugger frame count missing")


test_main_position = tests_source.find("int main() {")
for particle_cull_test in (
    "testParticleCullBoundsGroupedParticlesFullyOffscreen",
    "testParticleCullBoundsKeepsIntersectingParticles",
    "testParticleCullBoundsRebasesRelativeParticles",
    "testParticleCullBoundsRebasesFreeParticles",
    "testParticleCullBoundsProtectsRotatedQuadCorners",
    "testParticleCullBoundsFailsOpenForInvalidDataAndTransforms",
    "testParticleCullBoundsCanStopAtFirstViewportIntersection",
    "testParticleCullDiagnosticsIdentifiesDominantReason",
):
    if tests_source.find(f"void {particle_cull_test}(") > test_main_position:
        raise SystemExit(f"Particle culling test must be defined before main(): {particle_cull_test}")


main_graph_position = main_source.find("void updatePerformanceGraph()")
cull_graph_position = main_source.find("if (g_performanceGraphParticleCull)", main_graph_position)
visibility_graph_position = main_source.find("if (g_performanceGraphVisibility)", main_graph_position)
if not (main_graph_position >= 0 and 0 <= cull_graph_position < visibility_graph_position):
    raise SystemExit("Particle cull graph label must be a separate block before the visibility row")
if main_source.count("bool const gpuTimerStarted = beginGpuFrameTimer();") != 1:
    raise SystemExit("The Director must declare exactly one whole-scene GPU timer per frame")

exact_overlap_header = (ROOT / "src/renderer/ExactOverlapDiagnostics.hpp").read_text(encoding="utf-8")
for marker in ("analyzeExactOverlapQuads(", "validConvexPerimeter(", "textureAlphaKnownOpaque", "shaderBlendKnownOpaque", "clipStateKnownEquivalent", "stableForFrame", "safeHiddenQuads", "ambiguousOrderGroups"):
    if marker not in exact_overlap_header: raise SystemExit(f"Exact-overlap proof gate missing: {marker}")
for test_name in ("testExactOverlapFindsOnlyLaterIdenticalGeometry","testExactOverlapSeparatesDifferentBatches","testExactOverlapSeparatesDifferentAtlases","testExactOverlapRequiresBitExactCoordinates","testExactOverlapRejectsDegenerateAndNonConvexGeometry","testExactOverlapRejectsNonFiniteGeometry","testExactOverlapProvesOnlyWhenEveryRenderConditionIsKnown","testExactOverlapRejectsTranslucentVertexAlpha","testExactOverlapRejectsAmbiguousAtlasOrder"):
    if f"{test_name}();" not in tests_source or f"void {test_name}(" not in tests_source: raise SystemExit(f"Exact-overlap test missing or unregistered: {test_name}")
capture_start = main_source.find("void captureExactOverlapDiagnostics(")
capture_end = main_source.find("void recordPerformanceSample()", capture_start)
capture_source = main_source[capture_start:capture_end]
if (capture_start < 0 or capture_end <= capture_start or "kExactOverlapScanBudget = 8192" not in main_source
    or "captureExactOverlapDiagnostics(PlayLayer::get());" not in main_source
    or "sample.textureAlphaKnownOpaque = false;" not in capture_source
    or "sample.shaderBlendKnownOpaque = span.batchState.shaderBlendKnownOpaque;" not in capture_source
    or "sample.clipStateKnownEquivalent = span.batchState.clipStateKnownEquivalent;" not in capture_source
    or "sample.stableForFrame = span.batchState.stableForFrame;" not in capture_source
    or "g_exactOverlapBatchStateRegistry.find(" not in capture_source
    or "g_exactOverlapBatchStateRegistry.record(snapshot);" not in main_source
    or "g_exactOverlapCaptureThisFrame" not in main_source
    or "setVisible(false)" in capture_source):
    raise SystemExit("Exact-overlap analysis must be bounded, tied to the same native batch/frame, diagnostic-only and fail closed")


texture_opacity_header = (ROOT / "src/renderer/TextureOpacityProof.hpp").read_text(encoding="utf-8")
for marker in ("TextureUvBounds", "TextureOpacitySamplingState", "buildRGBA8(", "regionOpaque(", "kTileSize=8", "kMaxTileCells=65536", "mipmapsKnownDisabled", "wrapClampToEdgeKnown", "filterFootprintKnownWithinOneTexel"):
    if marker not in texture_opacity_header:
        raise SystemExit(f"Texture opacity proof gate missing: {marker}")
for test_name in (
    "testTextureOpacityProofAcceptsOpaqueRegion",
    "testTextureOpacityProofRejectsTransparentTexel",
    "testTextureOpacityProofIncludesLinearFilterGuard",
    "testTextureOpacityProofHonorsRowStride",
    "testTextureOpacityProofRejectsUnknownSamplingState",
    "testTextureOpacityProofRejectsInvalidUvBounds",
    "testTextureOpacityProofRejectsShortBuffer",
    "testTextureOpacityProofRejectsMixedAlphaTile",
    "testTextureOpacityProofRejectsOversizedTileGrid",
    "testTextureOpacityProofClampsGuardAtTextureEdge",
    "testTextureOpacityProofResetInvalidatesMask",
):
    if f"{test_name}();" not in tests_source or f"void {test_name}(" not in tests_source:
        raise SystemExit(f"Texture opacity test missing or unregistered: {test_name}")
texture_registry_header = (ROOT / "src/renderer/TextureOpacityRegistry.hpp").read_text(encoding="utf-8")
for marker in ("struct TextureOpacityIdentity", "objectAddress", "objectId", "textureName", "class TextureOpacityRegistry", "kCapacity=16", "invalidate(", "checkedRgba8ByteCount(", "isEligibleRgba8TextureSource("):
    if marker not in texture_registry_header:
        raise SystemExit(f"Texture opacity identity/lifetime gate missing: {marker}")
texture_sampler_header = (ROOT / "src/renderer/TextureOpacitySampling.hpp").read_text(encoding="utf-8")
for marker in ("classifyTextureOpacitySampler(", "mipmapsKnownDisabled", "wrapClampToEdgeKnown", "filterFootprintKnownWithinOneTexel", "samplerObjectBound", "anisotropy"):
    if marker not in texture_sampler_header:
        raise SystemExit(f"Texture sampler proof gate missing: {marker}")
for test_name in (
    "testTextureOpacityRegistryMatchesExactIdentity",
    "testTextureOpacityRegistryRejectsReusedObjectAddress",
    "testTextureOpacityRegistryRejectsReusedGlName",
    "testTextureOpacityRegistryRejectsChangedDimensionsAndFormat",
    "testTextureOpacityRegistryInvalidatesBeforeTextureReinitialization",
    "testTextureOpacityRegistryEvictsLeastRecentlyUsedWithoutRetainingObjects",
    "testTextureOpacityRegistryRejectsIncompleteIdentity",
    "testTextureOpacitySourceRequiresRgbaAlpha8AndExactDimensions",
    "testTextureOpacitySourceRejectsPaddedUvRangesAndMissingData",
    "testTextureOpacitySourceByteCountChecksOverflow",
    "testTextureOpacitySamplerAcceptsLinearClampWithoutMipmaps",
    "testTextureOpacitySamplerRejectsMipmapsAndMipmapFilters",
    "testTextureOpacitySamplerRejectsNonClampWrapping",
    "testTextureOpacitySamplerRejectsUnknownFilters",
    "testTextureOpacitySamplerRejectsBoundSamplerObjects",
    "testTextureOpacitySamplerRejectsUnknownOrEnabledAnisotropy",
):
    if f"{test_name}();" not in tests_source or f"void {test_name}(" not in tests_source:
        raise SystemExit(f"Texture opacity lifecycle/sampler test missing or unregistered: {test_name}")
if ("class $modify(RenderTextureOpacityCapture, CCTexture2D)" not in main_source
    or "CCTexture2D::initWithImage(image)" not in main_source
    or "CCTexture2D::initWithData(" not in main_source
    or "CCTexture2D::initWithPVRFile(file)" not in main_source
    or "CCTexture2D::initWithETCFile(file)" not in main_source
    or "CCTexture2D::releaseGLTexture()" not in main_source
    or "image->getBitsPerComponent()" not in main_source
    or "image->hasAlpha()" not in main_source
    or "kCCTexture2DPixelFormat_RGBA8888" not in main_source
    or "getMaxS()" not in main_source or "getMaxT()" not in main_source
    or "g_textureOpacityRegistry.find(identity)" not in main_source
    or "queryTextureOpacitySamplingState(texture)" not in main_source
    or "span.opacityProof->regionOpaque(" not in main_source
    or "image->getDataLen()" in main_source
    or "CCTexture2D::~" in main_source):
    raise SystemExit("Texture opacity runtime capture, association or invalidation is incomplete")
if ("sample.shaderBlendKnownOpaque = span.batchState.shaderBlendKnownOpaque;" not in capture_source
    or "sample.clipStateKnownEquivalent = span.batchState.clipStateKnownEquivalent;" not in capture_source
    or "sample.stableForFrame = span.batchState.stableForFrame;" not in capture_source
    or "g_exactOverlapBatchStateRegistry.find(" not in capture_source
    or "setVisible(false)" in capture_source
    or "drawNumberOfQuads(" in capture_source):
    raise SystemExit("Phase 4 state proofs must be same-frame, bounded and diagnostic-only; native draws must remain intact")
if "class $modify(RenderTextureOpacityCapture, CCTextureAtlas)" in main_source:
    raise SystemExit("Do not add CCTextureAtlas hooks while the Android crash remains unconfirmed")


print(f"{version}")
print(f"Validated {len(settings)} settings; Android ARM64 + Windows x64 metadata and platform guards are consistent.", file=sys.stderr)



dirty_subtree_header = (ROOT / "src/renderer/DirtySubtreeGate.hpp").read_text(encoding="utf-8")
if ("struct DirtySubtreeState" not in dirty_subtree_header
    or "shouldSkip(bool enabled, bool batched, bool priming)" not in dirty_subtree_header):
    raise SystemExit("Dirty-subtree gate helper is missing")
required_dirty_subtree_tests = (
    "testDirtySubtreeGateSkipsOnlyVerifiedCleanBatchedNodes",
    "testDirtySubtreeStatePropagatesNewlyDirtyBranchesOnce",
    "testDirtySubtreeStateResetsPropagationAfterTraversal",
    "testDirtySubtreeStateReprimesAfterParentChange",
)
for test_name in required_dirty_subtree_tests:
    if f"{test_name}();" not in tests_source or f"void {test_name}(" not in tests_source:
        raise SystemExit(f"Dirty-subtree regression test is missing or unregistered: {test_name}")
if manifest.get("settings", {}).get("skip-clean-sprite-subtrees", {}).get("default") is not False:
    raise SystemExit("Manual clean sprite subtree toggle must remain off by default")
if CRASH_CONTAINMENT_BUILD:
    if "g_cachedSkipCleanSpriteSubtrees = false;" not in main_source:
        raise SystemExit("Crash-containment build must disable clean-subtree pruning")
else:
    if ("rendercore::shouldEnableCleanSpriteSubtreeOptimization(" not in main_source
        or "maximumPowerMode" not in main_source
        or "g_spriteSubtreeFaulted" not in main_source):
        raise SystemExit("Maximum-performance clean-subtree activation or fail-open guard is missing")
if ("class $modify(RenderTrackedSprite, CCSprite)" not in main_source
    or "class $modify(RenderNodeSubtreeTraversal, CCNode)" not in main_source
    or "RenderTrackedSprite::primePlayLayer(PlayLayer::get())" not in main_source
    or "CCNode::updateTransform();" not in main_source
    or "shouldSkipCleanSubtree()" not in main_source):
    raise SystemExit("Clean sprite subtree pruning hook or native recursive fallback is missing")
if "g_spriteSubtreeFaulted" not in main_source or "non-sprite parent in batch tree" not in main_source:
    raise SystemExit("Unknown sprite tree structure must fail open")

if ("void setDirty(bool dirty)" in main_source
    or "CCSprite::setDirty(dirty);" in main_source):
    raise SystemExit("Do not hook inline CCSprite::setDirty; use exported mutation methods")
required_sprite_mutators = (
    "void setPosition(CCPoint const& value)",
    "void setRotation(float value)",
    "void setRotationX(float value)",
    "void setRotationY(float value)",
    "void setSkewX(float value)",
    "void setSkewY(float value)",
    "void setScaleX(float value)",
    "void setScaleY(float value)",
    "void setScale(float value)",
    "void setVertexZ(float value)",
    "void setAnchorPoint(CCPoint const& value)",
    "void setVisible(bool value)",
    "void setDirtyRecursively(bool value)",
    "void setTextureRect(CCRect const& value)",
    "void setTextureRect(CCRect const& value, bool rotated, CCSize const& size)",
    "void setDisplayFrame(CCSpriteFrame* frame)",
    "void addChild(CCNode* child)",
    "void addChild(CCNode* child, int zOrder)",
    "void addChild(CCNode* child, int zOrder, int tag)",
    "void removeChild(CCNode* child, bool cleanup)",
    "void removeAllChildrenWithCleanup(bool cleanup)",
    "void reorderChild(CCNode* child, int zOrder)",
)
for method in required_sprite_mutators:
    if method not in main_source:
        raise SystemExit(f"Dirty-subtree mutation hook is missing: {method}")
if "g_spriteForceTraversalDepth == 0" not in main_source:
    raise SystemExit("Native recursive dirty traversal must be preserved for dirty subtrees")
if ("void updateTransform() {" not in main_source
    or "bool const forceDescendants =" not in main_source
    or "g_spriteForceTraversalDepth" not in main_source
    or "if (g_spriteForceTraversalDepth == 0" not in main_source):
    raise SystemExit("Dirty-recursive frames must force complete native descendant traversal")
if ("m_fields->subtree.resetForPrime();" not in main_source
    or "if (g_cachedSkipCleanSpriteSubtrees && !g_spriteSubtreeFaulted) {\n            m_fields->subtree.resetForPrime();\n        }" not in main_source
    or "markDirtyIfEnabled();" not in main_source):
    raise SystemExit("Sprite tracker must allocate lazily only when the optimization is enabled")


if main_source.count("void updateTransform() {") < 2:
    raise SystemExit("Expected one CCSprite and one CCNode transform hook")
sprite_hook_start = main_source.find("class $modify(RenderTrackedSprite, CCSprite)")
node_hook_start = main_source.find("class $modify(RenderNodeSubtreeTraversal, CCNode)")
sprite_hook_end = main_source.find("};", sprite_hook_start)
sprite_hook = main_source[sprite_hook_start:node_hook_start]
if (sprite_hook.count("void updateTransform() {") != 1
    or "bool shouldSkipCleanSubtree() {" not in sprite_hook
    or "bool shouldSkipCleanSubtree() const" in sprite_hook):
    raise SystemExit("Sprite tracker transform wrapper/accessor must be unique and mutable")
if "g_cachedSkipCleanSpriteSubtrees\n            && !g_spriteSubtreeFaulted" not in sprite_hook:
    raise SystemExit("Recursive traversal guard must bypass all runtime cost when the feature is off")

required_gpu_region_probe_tests = (
    "testGpuRegionProbeAttemptGateIsSingleShot",
)
for test_name in required_gpu_region_probe_tests:
    if f"{test_name}();" not in tests_source or f"void {test_name}(" not in tests_source:
        raise SystemExit(f"GPU region probe regression test is missing or unregistered: {test_name}")

batch_probe_start = main_source.find("class $modify(RenderSpriteBatchNode, CCSpriteBatchNode)")
batch_probe_end = main_source.find("// ShaderLayer compatibility path:", batch_probe_start)
if batch_probe_start < 0 or batch_probe_end < 0:
    raise SystemExit("GPU batch probe hook is missing")
batch_probe_hook = main_source[batch_probe_start:batch_probe_end]
if "this == g_gpuBatchProbeNode" not in batch_probe_hook:
    raise SystemExit("GPU batch profiling must select its batch by cached pointer identity")
batch_probe_draw_start = batch_probe_hook.find("    void draw() {")
if batch_probe_draw_start < 0:
    raise SystemExit("GPU batch draw wrapper is missing")
batch_probe_draw_source = batch_probe_hook[batch_probe_draw_start:]
if "for (" in batch_probe_draw_source or "while (" in batch_probe_draw_source:
    raise SystemExit("GPU batch draw wrapper must not scan the 112-entry batch list")
if batch_probe_hook.count("CCSpriteBatchNode::draw();") != 1:
    raise SystemExit("GPU profiling must preserve exactly one native batch draw call")
if "g_gpuBatchProbeNode = g_gpuBatchProfileNodes[g_gpuBatchProbeTarget];" not in main_source:
    raise SystemExit("GPU batch probe pointer must be resolved once before scene traversal")
for marker in (
    "rendercore::shouldAttemptGpuRegionProbe(",
    "g_gpuParticleTimerAttemptedThisFrame = true;",
    "g_gpuShaderTimerAttemptedThisFrame = true;",
):
    if marker not in main_source:
        raise SystemExit(f"GPU region capture attempt gate is missing: {marker}")


drawdivide_hook_start = main_source.find("class $modify(RenderDrawDivideSceneNode, CCNode)")
drawdivide_hook_end = main_source.find("class $modify(RenderPauseLayer", drawdivide_hook_start)
if drawdivide_hook_start < 0 or drawdivide_hook_end <= drawdivide_hook_start:
    raise SystemExit("Draw Divide CCNode visit hook is missing")
drawdivide_hook = main_source[drawdivide_hook_start:drawdivide_hook_end]
if "if (!g_cachedDrawDivideEnabled)" not in drawdivide_hook:
    raise SystemExit("CCNode visit hook must bypass Draw Divide logic when the feature is disabled")
if "CCNode::visit();\n            return;" not in drawdivide_hook:
    raise SystemExit("Disabled Draw Divide path must call native CCNode::visit exactly once")

director_draw_start = main_source.find("void drawScene()", main_source.find("class $modify(RenderDirector, CCDirector)"))
director_draw_end = main_source.find("\n};", director_draw_start)
director_draw_hook = main_source[director_draw_start:director_draw_end]
if "if (drawDivideActive)" not in director_draw_hook or "DrawDivideFrameContext gateContext{};" not in director_draw_hook:
    raise SystemExit("Draw Divide frame context should only be assembled when Draw Divide is active")
if director_draw_hook.find("if (drawDivideActive)") > director_draw_hook.find("DrawDivideFrameContext gateContext{};"):
    raise SystemExit("Draw Divide frame context is not protected by the active-feature guard")
if main_source.count("g_gpuCaptureThisFrame && !g_gpuMeasureWholeSceneThisFrame") < 3:
    raise SystemExit("GPU hooks must skip profiler checks when capture is inactive or scene-wide")
if main_source.count("if (gpuTimerStarted) finishGpuRegionTimer(true);") != 2:
    raise SystemExit("ShaderLayer and particle GPU timer finish calls must be conditional")
if "if (gpuStarted) finishGpuRegionTimer(true);" not in main_source:
    raise SystemExit("Batch GPU timer finish must be conditional")

shader_hook_start = main_source.find("class $modify(RenderShaderLayer, ShaderLayer)")
shader_hook_end = main_source.find("// Particle controls are visual-only:", shader_hook_start)
if shader_hook_start < 0 or shader_hook_end <= shader_hook_start:
    raise SystemExit("ShaderLayer render-target hook is missing")
shader_hook = main_source[shader_hook_start:shader_hook_end]
for marker in (
    "logRenderTargetAudit(",
    "getFrameSize()",
    "GL_FRAMEBUFFER_BINDING",
    "GL_VIEWPORT",
    "RT/viewport-area=",
    "stock-no-cap",
    "stock-before-cap",
    "retainedAreaPercent",
    "m_fields->lastAuditedRT",
):
    if marker not in shader_hook:
        raise SystemExit(f"ShaderLayer target/viewport audit is missing: {marker}")
if manifest.get("settings", {}).get("shader-rt-debug", {}).get("enable-if"):
    raise SystemExit("ShaderLayer diagnostics must remain available with the cap disabled")
