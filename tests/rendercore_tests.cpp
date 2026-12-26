#include "RenderCore.hpp"
#include "Phase3RuntimePolicy.hpp"
#include "ExactOverlapDiagnostics.hpp"
#include "TextureOpacityProof.hpp"
#include "TextureOpacityRegistry.hpp"
#include "TextureOpacitySampling.hpp"
#include "ExactOverlapBatchState.hpp"
#include "RenderCapabilities.hpp"
#include "PerformanceExtremes.hpp"
#include "MobileRenderOptimizations.hpp"
#include "DrawDivideFrameGate.hpp"
#include "DrawDivideEngine.hpp"
#include "DrawDivideSnapshotGeometry.hpp"
#include "SceneResolutionController.hpp"
#include "DisplaySyncPlanner.hpp"
#include "GpuTimeWindow.hpp"
#include "CpuPhaseWindow.hpp"
#include "GpuBatchProfile.hpp"
#include "GpuBatchMetadata.hpp"
#include "VisibilityBreakdown.hpp"
#include "ParticleCull.hpp"
#include "ParticleCullDiagnostics.hpp"
#include "ParticleUpdateCull.hpp"
#include "LargeLevelWorkloadPolicy.hpp"
#include "ParticleUpdateSchedule.hpp"
#include "DirtySubtreeGate.hpp"
#include "CleanBatchSpriteFastPath.hpp"
#include "BatchQuadRunFilter.hpp"
#include "AtlasDirtyRange.hpp"
#include "QuadClipCull.hpp"
#include "GpuComputeGate.hpp"
#include "ActionListGate.hpp"
#include "TriggerActionMath.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <limits>
#include <string_view>
#include <utility>
#include <vector>

using rendercore::BatchPlanner;
using rendercore::NativeBatchInput;
using rendercore::RenderStateKey;

namespace {
RenderStateKey safeState() {
    RenderStateKey state{};
    state.parentIdentity = 1;
    state.shaderProgramIdentity = 2;
    state.cameraState = {
        0.f, 0.f, 207.5f,
        0.f, 0.f, 0.f,
        0.f, 1.f, 0.f
    };
    state.cameraStateKnown = true;
    state.transform = {1.f, 0.f, 0.f, 1.f, 0.f, 0.f};
    state.mergeable = true;
    return state;
}

NativeBatchInput batch(
    std::int32_t z, std::uint32_t texture, std::uint16_t src,
    std::uint16_t dst, std::uint32_t quads, RenderStateKey state
) {
    return NativeBatchInput{z, texture, src, dst, quads, state};
}

void testCompatibleAdjacentBatchesMerge() {
    BatchPlanner p;
    auto state = safeState();
    assert(p.append(batch(0, 10, 1, 771, 12, state)));
    assert(p.append(batch(0, 20, 1, 771, 8, state)));
    assert(p.inputBatchCount() == 2);
    assert(p.ranges().size() == 1);
    assert(p.ranges()[0].textureCount == 2);
    assert(p.ranges()[0].nativeBatchCount == 2);
    assert(p.ranges()[0].quadCount == 20);
    assert(p.mergeSavings() == 1);
}

void testTransformProgramAndParentBarriers() {
    auto base = safeState();
    auto changed = base;
    changed.transform[4] = 0.25f;
    BatchPlanner transform;
    assert(transform.append(batch(0, 1, 1, 771, 1, base)));
    assert(transform.append(batch(0, 2, 1, 771, 1, changed)));
    assert(transform.ranges().size() == 2);
    assert(transform.blockerCount(rendercore::MergeBlocker::Transform) == 1);

    changed = base;
    changed.shaderProgramIdentity = 90;
    BatchPlanner program;
    assert(program.append(batch(0, 1, 1, 771, 1, base)));
    assert(program.append(batch(0, 2, 1, 771, 1, changed)));
    assert(program.ranges().size() == 2);
    assert(program.blockerCount(rendercore::MergeBlocker::Shader) == 1);

    changed = base;
    changed.parentIdentity = 91;
    BatchPlanner parent;
    assert(parent.append(batch(0, 1, 1, 771, 1, base)));
    assert(parent.append(batch(0, 2, 1, 771, 1, changed)));
    assert(parent.ranges().size() == 2);
    assert(parent.blockerCount(rendercore::MergeBlocker::Parent) == 1);
}

void testCameraStateAndGridBarriers() {
    auto base = safeState();
    auto changed = base;
    // Separate camera objects with identical parameters are equivalent.
    BatchPlanner equivalentCameras;
    assert(equivalentCameras.append(batch(0, 1, 1, 771, 1, base)));
    assert(equivalentCameras.append(batch(0, 2, 1, 771, 1, changed)));
    assert(equivalentCameras.ranges().size() == 1);
    assert(equivalentCameras.blockerCount(rendercore::MergeBlocker::Camera) == 0);

    changed.cameraState[0] = 0.25f;
    BatchPlanner differentCameras;
    assert(differentCameras.append(batch(0, 1, 1, 771, 1, base)));
    assert(differentCameras.append(batch(0, 2, 1, 771, 1, changed)));
    assert(differentCameras.ranges().size() == 2);
    assert(differentCameras.blockerCount(rendercore::MergeBlocker::Camera) == 1);

    changed = base;
    changed.cameraStateKnown = false;
    BatchPlanner unknownCamera;
    assert(unknownCamera.append(batch(0, 1, 1, 771, 1, base)));
    assert(unknownCamera.append(batch(0, 2, 1, 771, 1, changed)));
    assert(unknownCamera.ranges().size() == 2);
    assert(unknownCamera.blockerCount(rendercore::MergeBlocker::Camera) == 1);

    changed = base;
    changed.gridIdentity = 93;
    changed.mergeable = false;
    BatchPlanner grid;
    assert(grid.append(batch(0, 1, 1, 771, 1, changed)));
    assert(grid.append(batch(0, 2, 1, 771, 1, changed)));
    assert(grid.ranges().size() == 2);
    assert(grid.blockerCount(rendercore::MergeBlocker::Grid) == 1);
}

void testSignedZAndBlendAreExact() {
    BatchPlanner p;
    auto state = safeState();
    assert(p.append(batch(-1, 1, 1, 771, 1, state)));
    assert(p.append(batch(0, 2, 1, 771, 1, state)));
    assert(p.append(batch(0, 3, 2, 771, 1, state)));
    assert(p.ranges().size() == 3);
    assert(p.blockerCount(rendercore::MergeBlocker::ZOrder) == 1);
    assert(p.blockerCount(rendercore::MergeBlocker::Blend) == 1);
    assert(p.ranges()[0].zOrder == -1);
    assert(p.ranges()[1].zOrder == 0);
    assert(p.ranges()[2].blendSrc == 2);
}

void testUnknownStateFailsClosed() {
    BatchPlanner p;
    auto state = safeState();
    state.mergeable = false;
    assert(p.append(batch(0, 1, 1, 771, 1, state)));
    assert(p.append(batch(0, 2, 1, 771, 1, state)));
    assert(p.ranges().size() == 2);
    assert(p.mergeSavings() == 0);
    assert(p.blockerCount(rendercore::MergeBlocker::UnknownState) == 1);
}

void testSixTextureBoundary() {
    BatchPlanner p;
    auto state = safeState();
    for (std::uint32_t i = 1; i <= 7; ++i) {
        assert(p.append(batch(0, i, 1, 771, 1, state)));
    }
    assert(p.ranges().size() == 2);
    assert(p.ranges()[0].textureCount == rendercore::kMaxTexturesPerRange);
    assert(p.ranges()[0].nativeBatchCount == 6);
    assert(p.ranges()[1].firstNativeBatch == 6);
    assert(p.mergeSavings() == 5);
    assert(p.blockerCount(rendercore::MergeBlocker::TextureLimit) == 1);
}

void testAbaOrderIsPreserved() {
    BatchPlanner p;
    auto a = safeState();
    auto b = a;
    b.vertexZ = 1.f;
    assert(p.append(batch(0, 10, 1, 771, 1, a)));
    assert(p.append(batch(0, 20, 1, 771, 1, b)));
    assert(p.append(batch(0, 30, 1, 771, 1, a)));
    assert(p.ranges().size() == 3);
    assert(p.ranges()[0].firstNativeBatch == 0);
    assert(p.ranges()[1].firstNativeBatch == 1);
    assert(p.ranges()[2].firstNativeBatch == 2);
    assert(p.ranges()[0].textures[0] == 10);
    assert(p.ranges()[1].textures[0] == 20);
    assert(p.ranges()[2].textures[0] == 30);
}

void testInvalidInputsAreRejected() {
    BatchPlanner p;
    auto state = safeState();
    assert(!p.append(batch(0, 0, 1, 771, 4, state)));
    assert(!p.append(batch(0, 10, 1, 771, 0, state)));
    assert(p.inputBatchCount() == 0);
    assert(p.rejectedBatchCount() == 2);
    assert(p.ranges().empty());
}

void testQuadTotalsUse64Bits() {
    BatchPlanner p;
    auto state = safeState();
    assert(p.append(batch(0, 1, 1, 771, 0xfffffff0u, state)));
    assert(p.append(batch(0, 2, 1, 771, 0x30u, state)));
    assert(p.ranges().size() == 1);
    assert(p.ranges()[0].quadCount == 0x100000020ull);
    assert(p.inputQuadCount() == 0x100000020ull);
}

void testGlesCapabilityProbeIsAndroidOnly() {
#if !defined(__ANDROID__)
    static_assert(!rendercore::kGlesCapabilityProbeSupported);
    auto const capabilities = rendercore::queryCurrentGlesCapabilities();
    assert(!capabilities.ready);
    assert(capabilities.version.empty());
    assert(std::string_view(rendercore::kGlesCapabilityStatusText).find("solo en Android") != std::string_view::npos);
#endif
}

void testExtensionParsingUsesWholeTokens() {
    std::string_view extensions =
        "GL_OES_element_index_uint GL_OES_vertex_array_object GL_EXT_disjoint_timer_query GL_EXT_other";
    assert(rendercore::hasExtensionToken(
        extensions, "GL_OES_element_index_uint"
    ));
    assert(rendercore::hasExtensionToken(
        extensions, "GL_OES_vertex_array_object"
    ));
    assert(rendercore::hasExtensionToken(
        extensions, "GL_EXT_disjoint_timer_query"
    ));
    assert(!rendercore::hasExtensionToken(
        extensions, "GL_OES_element_index"
    ));
    assert(!rendercore::hasExtensionToken(
        extensions, "GL_EXT_other_suffix"
    ));
    assert(!rendercore::hasExtensionToken(extensions, ""));
    assert(!rendercore::hasExtensionToken(
        extensions, "GL_EXT_other GL_X"
    ));
}

void testBatchOrderTraceSummarizesZAndParents() {
    rendercore::BatchOrderTrace trace;
    trace.append(0, 0, 100, 0.f);
    trace.append(3, 2, 100, 0.f);
    trace.append(5, 2, 200, 1.f);
    trace.append(9, -1, 200, 0.f);
    trace.append(11, -1, 200, std::numeric_limits<float>::quiet_NaN());

    auto const& d = trace.diagnostics();
    assert(d.batchCount == 5);
    assert(d.sequenceCount == 5);
    assert(d.distinctZOrderCount == 3);
    assert(d.zOrderTransitions == 2);
    assert(d.parentTransitions == 1);
    assert(d.distinctParentCount == 2);
    assert(d.nonZeroVertexZCount == 1);
    assert(d.invalidVertexZCount == 1);
    assert(!d.zOrderNondecreasing);
    assert(!d.sequenceTruncated);
    assert(d.sequence[0].sourceIndex == 0);
    assert(d.sequence[1].sourceIndex == 3);
    assert(d.sequence[2].sourceIndex == 5);
    assert(d.sequence[3].sourceIndex == 9);
    assert(d.sequence[4].sourceIndex == 11);
    assert(d.sequence[0].parentGroup == 0);
    assert(d.sequence[2].parentGroup == 1);
    assert(d.sequence[2].vertexZ == 1.f);
}

void testBatchOrderTraceTruncatesOnlyDisplayedSequence() {
    rendercore::BatchOrderTrace trace;
    for (std::uint32_t i = 0; i < 20; ++i) {
        trace.append(i, static_cast<std::int32_t>(i % 3), 100, 0.f);
    }
    auto const& d = trace.diagnostics();
    assert(d.batchCount == 20);
    assert(d.sequenceCount == rendercore::kOrderTraceSequenceCapacity);
    assert(d.sequenceTruncated);
    assert(d.distinctZOrderCount == 3);
    assert(d.distinctParentCount == 1);
    assert(d.zOrderTransitions > 0);
}

void testBatchOrderTraceSignalsUniqueCapacity() {
    rendercore::BatchOrderTrace trace;
    for (std::uint32_t i = 0; i < 70; ++i) {
        trace.append(
            i,
            static_cast<std::int32_t>(i),
            static_cast<std::uintptr_t>(i + 1),
            0.f
        );
    }
    auto const& d = trace.diagnostics();
    assert(d.batchCount == 70);
    assert(d.distinctZOrderCount == rendercore::kOrderTraceUniqueCapacity);
    assert(d.distinctParentCount == rendercore::kOrderTraceUniqueCapacity);
    assert(d.uniqueCountsTruncated);
    assert(d.sequenceTruncated);
    assert(d.zOrderTransitions == 69);
    assert(d.parentTransitions == 69);
}

void testClearResetsCounters() {
    BatchPlanner p;
    assert(!p.append(batch(0, 0, 1, 771, 1, safeState())));
    p.clear();
    assert(p.inputBatchCount() == 0);
    assert(p.rejectedBatchCount() == 0);
    assert(p.inputQuadCount() == 0);
    assert(p.ranges().empty());
}

struct FpsSampleForTest {
    double fps = 0.0;
    bool paused = false;
};

void testFpsExtremesKeepFirstTiesAndIgnoreNonFinite() {
    auto const nan = std::numeric_limits<double>::quiet_NaN();
    std::array<FpsSampleForTest, 6> samples{{
        {60.0}, {24.0}, {83.0}, {nan}, {24.0}, {90.0}
    }};
    auto const result = rendercore::findFpsExtremeIndices(
        samples.size(),
        [&](std::size_t i) -> FpsSampleForTest const& { return samples[i]; },
        [](FpsSampleForTest const& sample) { return !sample.paused; }
    );
    assert(result.found);
    assert(result.minimumIndex == 1);
    assert(result.maximumIndex == 5);
}

void testFpsExtremesHandleEmptyAndInvalidWindows() {
    std::array<FpsSampleForTest, 2> samples{{
        {std::numeric_limits<double>::quiet_NaN()},
        {std::numeric_limits<double>::infinity()}
    }};
    auto const empty = rendercore::findFpsExtremeIndices(
        0, [&](std::size_t i) -> FpsSampleForTest const& { return samples[i]; },
        [](FpsSampleForTest const& sample) { return !sample.paused; }
    );
    auto const invalid = rendercore::findFpsExtremeIndices(
        samples.size(),
        [&](std::size_t i) -> FpsSampleForTest const& { return samples[i]; },
        [](FpsSampleForTest const& sample) { return !sample.paused; }
    );
    assert(!empty.found);
    assert(!invalid.found);
}


void testFpsExtremesExcludePausedSamples() {
    std::array<FpsSampleForTest, 5> samples{{
        {93.1, true}, {42.0, false}, {120.0, true}, {58.5, false}, {0.8, true}
    }};
    auto const result = rendercore::findFpsExtremeIndices(
        samples.size(),
        [&](std::size_t i) -> FpsSampleForTest const& { return samples[i]; },
        [](FpsSampleForTest const& sample) { return !sample.paused; }
    );
    assert(result.found);
    assert(result.minimumIndex == 1);
    assert(result.maximumIndex == 3);
    assert(result.eligibleCount == 2);
}

void testFpsExtremesHaveNoResultWhenAllSamplesArePaused() {
    std::array<FpsSampleForTest, 2> samples{{
        {93.1, true}, {90.0, true}
    }};
    auto const result = rendercore::findFpsExtremeIndices(
        samples.size(),
        [&](std::size_t i) -> FpsSampleForTest const& { return samples[i]; },
        [](FpsSampleForTest const& sample) { return !sample.paused; }
    );
    assert(!result.found);
    assert(result.eligibleCount == 0);
}


void testTopScoreSelectorKeepsTwentyLargestAndStableTies() {
    rendercore::TopScoreSelector<int, 20> selector;
    for (int value = 0; value < 30; ++value) {
        selector.insert(value, static_cast<double>(value));
    }
    assert(selector.size() == 20);
    selector.sortDescending();
    assert(selector.at(0).value == 29);
    assert(selector.at(19).value == 10);

    rendercore::TopScoreSelector<int, 3> tied;
    assert(tied.insert(1, 5.0));
    assert(tied.insert(2, 5.0));
    assert(tied.insert(3, 5.0));
    assert(!tied.insert(4, 5.0));
    tied.sortDescending();
    assert(tied.at(0).value == 1);
    assert(tied.at(2).value == 3);
}

void testTopScoreSelectorRejectsInvalidScoresAndOrdersLargestFirst() {
    rendercore::TopScoreSelector<int, 4> selector;
    assert(!selector.insert(1, 0.0));
    assert(!selector.insert(2, -1.0));
    assert(!selector.insert(3, std::numeric_limits<double>::quiet_NaN()));
    assert(selector.insert(4, 12.0));
    assert(selector.insert(5, 30.0));
    assert(selector.insert(6, 22.0));
    selector.sortDescending();
    assert(selector.at(0).value == 5);
    assert(selector.at(1).value == 6);
    assert(selector.at(2).value == 4);
}

void testTopScoreSelectorMatchesStableReferenceForLargeInput() {
    constexpr std::size_t kCapacity = 64;
    rendercore::TopScoreSelector<int, kCapacity> selector;
    std::vector<std::pair<int, double>> reference;
    reference.reserve(5000);

    for (int value = 0; value < 5000; ++value) {
        auto const score = static_cast<double>((value * 73) % 997 + 1);
        selector.insert(value, score);
        reference.emplace_back(value, score);
    }

    std::stable_sort(
        reference.begin(), reference.end(),
        [](auto const& left, auto const& right) {
            return left.second > right.second;
        }
    );
    reference.resize(kCapacity);
    selector.sortDescending();

    assert(selector.size() == kCapacity);
    for (std::size_t i = 0; i < kCapacity; ++i) {
        assert(selector.at(i).value == reference[i].first);
        assert(selector.at(i).score == reference[i].second);
    }
}


void testGpuTimeWindowAveragesCompletedSamples() {
    rendercore::GpuTimeWindow window;
    assert(window.addNanoseconds(4'000'000));
    assert(window.addNanoseconds(6'000'000));
    auto const result = window.consume();
    assert(result.sampleCount == 2);
    assert(std::abs(result.averageMilliseconds - 5.0) < 1.0e-9);
}
void testGpuTimeWindowRejectsInvalidSamples() {
    rendercore::GpuTimeWindow window;
    assert(!window.addNanoseconds(0));
    assert(!window.addNanoseconds(
        rendercore::GpuTimeWindow::kMaximumFrameNanoseconds + 1));
    auto const result = window.consume();
    assert(result.sampleCount == 0);
    assert(result.averageMilliseconds == 0.0);
}
void testGpuTimeWindowConsumeStartsANewInterval() {
    rendercore::GpuTimeWindow window;
    assert(window.addNanoseconds(7'500'000));
    auto const first = window.consume();
    auto const second = window.consume();
    assert(first.sampleCount == 1);
    assert(std::abs(first.averageMilliseconds - 7.5) < 1.0e-9);
    assert(second.sampleCount == 0);
    assert(second.averageMilliseconds == 0.0);
    assert(window.addNanoseconds(2'000'000));
    auto const third = window.consume();
    assert(third.sampleCount == 1);
    assert(std::abs(third.averageMilliseconds - 2.0) < 1.0e-9);
}

void testDrawDividePacerTargetsNinetyHzFromTwoHundredFortyHz() {
    rendercore::DrawDividePacer pacer;
    std::size_t rendered = 0;
    for (int i = 0; i < 240; ++i) {
        if (pacer.shouldRender(1.0 / 240.0, 90.0)) {
            ++rendered;
        }
    }
    assert(rendered >= 89);
    assert(rendered <= 91);
}

void testDrawDividePacerUsesPerLoopElapsedTimeWithJitter() {
    rendercore::DrawDividePacer pacer;
    std::size_t rendered = 0;
    double totalElapsed = 0.0;

    // 225 loop calls with alternating 300 Hz / 180 Hz intervals total
    // approximately one second. The target follows elapsed time, not call count.
    for (int i = 0; i < 225; ++i) {
        auto const delta = (i % 2 == 0) ? (1.0 / 300.0) : (1.0 / 180.0);
        totalElapsed += delta;
        if (pacer.shouldRender(delta, 90.0)) {
            ++rendered;
        }
    }

    assert(totalElapsed > 0.99 && totalElapsed < 1.01);
    assert(rendered >= 89);
    assert(rendered <= 91);
}

void testDrawDividePacerStartsWithFullFrameAndReanchorsOnRefreshChange() {
    rendercore::DrawDividePacer pacer;

    // Even when the game loop is much faster than the display, the first
    // director call after activation must complete a native draw.
    assert(pacer.shouldRender(1.0 / 360.0, 90.0));
    assert(!pacer.shouldRender(1.0 / 360.0, 90.0));

    // A meaningful display-rate change begins with another complete frame.
    assert(pacer.shouldRender(1.0 / 360.0, 120.0));
    assert(!pacer.shouldRender(1.0 / 360.0, 120.0));

    // Explicit resets (for input/pause transitions) have the same guarantee.
    pacer.reset();
    assert(pacer.shouldRender(1.0 / 360.0, 120.0));
}

void testDrawDividePacerFailsOpenForInvalidInputs() {
    rendercore::DrawDividePacer pacer;
    auto const nan = std::numeric_limits<double>::quiet_NaN();
    auto const infinity = std::numeric_limits<double>::infinity();

    assert(pacer.shouldRender(nan, 90.0));
    assert(pacer.shouldRender(infinity, 90.0));
    assert(pacer.shouldRender(1.0 / 90.0, nan));
    assert(pacer.shouldRender(1.0 / 90.0, infinity));
    assert(pacer.shouldRender(0.0, 90.0));
    assert(pacer.shouldRender(-1.0 / 90.0, 90.0));
    assert(pacer.shouldRender(1.0 / 90.0, 20.0));
    assert(pacer.shouldRender(1.0 / 90.0, 1001.0));
    assert(pacer.shouldRender(1.0 / 400.0, 400.0));
}

void testDisplaySyncPlannerAlignsAcrossDisplayRates(){
    using rendercore::DisplaySyncPlanner; using rendercore::DrawDivideProfile;
    constexpr std::array<double,17> rates{30,48,50,60,72,75,90,120,144,165,240,360,400,480,500,540,1000};
    for(auto hz:rates){DisplaySyncPlanner p;auto plan=p.update(0.0,hz,DrawDivideProfile::Adaptive);
        assert(plan.valid&&plan.targetHz>=20.0&&plan.targetHz<=60.0&&plan.targetHz<=hz&&plan.refreshAligned&&plan.refreshDivisor>=1);}
}
void testDisplaySyncPlannerAdaptiveGovernorStepsDownInSync(){
    rendercore::DisplaySyncPlanner p; using rendercore::DrawDivideProfile;
    auto plan=p.update(0.0,90.0,DrawDivideProfile::Adaptive); assert(plan.targetHz==45.0&&plan.refreshDivisor==2);
    plan=p.update(35.0,90.0,DrawDivideProfile::Adaptive); assert(plan.targetHz==45.0);
    plan=p.update(35.0,90.0,DrawDivideProfile::Adaptive); assert(plan.targetHz==30.0&&plan.refreshDivisor==3&&p.reductionLevel()==1);
    for(int i=0;i<12;++i){plan=p.update(60.0,90.0,DrawDivideProfile::Adaptive);assert(plan.targetHz==30.0);}
}
void testDisplaySyncPlannerManualProfilesClampAndFlagCadence(){
    rendercore::DisplaySyncPlanner p; using rendercore::DrawDivideProfile;
    auto plan=p.update(0.0,90.0,DrawDivideProfile::NativeRefresh); assert(plan.valid&&plan.targetHz==90.0&&plan.refreshAligned);
    plan=p.update(0.0,90.0,DrawDivideProfile::Fixed60); assert(plan.valid&&plan.targetHz==60.0&&!plan.refreshAligned);
    plan=p.update(0.0,90.0,DrawDivideProfile::Fixed45); assert(plan.valid&&plan.targetHz==45.0&&plan.refreshAligned);
    plan=p.update(0.0,75.0,DrawDivideProfile::Fixed45); assert(plan.valid&&plan.targetHz==45.0&&!plan.refreshAligned);
    plan=p.update(0.0,75.0,DrawDivideProfile::Custom,60.0); assert(plan.valid&&plan.targetHz==60.0&&!plan.refreshAligned);
    plan=p.update(0.0,75.0,DrawDivideProfile::Custom,90.0); assert(plan.valid&&plan.targetHz==75.0&&plan.clampedToDisplay);
}

void testDisplaySyncPlannerSupportsNinetyThroughFourEightyFixedProfiles() {
    using rendercore::DisplaySyncPlanner;
    using rendercore::DrawDivideProfile;
    DisplaySyncPlanner planner;
    auto plan = planner.update(0.0, 480.0, DrawDivideProfile::Fixed90);
    assert(plan.valid && plan.targetHz == 90.0 && !plan.clampedToDisplay);
    plan = planner.update(0.0, 480.0, DrawDivideProfile::Fixed120);
    assert(plan.valid && plan.targetHz == 120.0 && plan.refreshAligned);
    plan = planner.update(0.0, 480.0, DrawDivideProfile::Fixed144);
    assert(plan.valid && plan.targetHz == 144.0 && !plan.refreshAligned);
    plan = planner.update(0.0, 480.0, DrawDivideProfile::Fixed240);
    assert(plan.valid && plan.targetHz == 240.0 && plan.refreshAligned);
    plan = planner.update(0.0, 480.0, DrawDivideProfile::Fixed360);
    assert(plan.valid && plan.targetHz == 360.0 && !plan.refreshAligned);
    plan = planner.update(0.0, 480.0, DrawDivideProfile::Fixed480);
    assert(plan.valid && plan.targetHz == 480.0 && plan.refreshAligned);
}

void testDisplaySyncPlannerClampsHighFixedProfilesToPhysicalRefresh() {
    using rendercore::DisplaySyncPlanner;
    using rendercore::DrawDivideProfile;
    DisplaySyncPlanner planner;
    auto plan = planner.update(0.0, 60.0, DrawDivideProfile::Fixed90);
    assert(plan.valid && plan.targetHz == 60.0 && plan.clampedToDisplay);
    plan = planner.update(0.0, 90.0, DrawDivideProfile::Fixed120);
    assert(plan.valid && plan.targetHz == 90.0 && plan.clampedToDisplay);
    plan = planner.update(0.0, 120.0, DrawDivideProfile::Fixed240);
    assert(plan.valid && plan.targetHz == 120.0 && plan.clampedToDisplay);
    plan = planner.update(0.0, 240.0, DrawDivideProfile::Fixed360);
    assert(plan.valid && plan.targetHz == 240.0 && plan.clampedToDisplay);
    plan = planner.update(0.0, 360.0, DrawDivideProfile::Fixed480);
    assert(plan.valid && plan.targetHz == 360.0 && plan.clampedToDisplay);
}

void testDisplaySyncPlannerRejectsUnsupportedRatesAndTargets(){
    rendercore::DisplaySyncPlanner p; using rendercore::DrawDivideProfile;
    assert(!p.update(0.0,29.9,DrawDivideProfile::Adaptive).valid);
    assert(!p.update(0.0,1001.0,DrawDivideProfile::Adaptive).valid);
    assert(!p.update(0.0,90.0,DrawDivideProfile::Custom,19.9).valid);
    assert(!p.update(0.0,90.0,DrawDivideProfile::Custom,1001.0).valid);
}

void testDrawDividePacerCanTargetFortyFiveFramesFromTwoFortyCalls() {
    rendercore::DrawDividePacer pacer;
    std::size_t rendered = 0;
    for (int i = 0; i < 240; ++i) {
        if (pacer.shouldRender(1.0 / 240.0, 90.0, 45.0)) ++rendered;
    }
    assert(rendered >= 44);
    assert(rendered <= 46);
    assert(pacer.shouldRender(1.0 / 240.0, 90.0, 30.0));
}

rendercore::DrawDivideFrameContext makeEligibleDrawDivideContext() {
    rendercore::DrawDivideFrameContext context{};
    context.enabled = true;
    context.inGameplay = true;
    context.cachedSceneReady = true;
    context.sceneSupportsReplay = true;
    context.sceneVisible = true;
    context.directorFrame = 200;
    context.elapsedSeconds = 1.0 / 240.0;
    context.refreshHz = 90.0;
    context.targetHz = 45.0;
    return context;
}

void testDrawDivideFrameGateRequiresWarmupAndCachedScene() {
    rendercore::DrawDivideFrameGate gate;
    auto context = makeEligibleDrawDivideContext();
    context.directorFrame = 149;
    assert(!gate.shouldReplayCachedScene(context));
    context.directorFrame = 150;
    context.cachedSceneReady = false;
    assert(!gate.shouldReplayCachedScene(context));
    context.cachedSceneReady = true;
    assert(!gate.shouldReplayCachedScene(context)); // first eligible frame anchors
    context.sceneVisible = false;
    assert(!gate.shouldReplayCachedScene(context));
    context.sceneVisible = true;
    assert(!gate.shouldReplayCachedScene(context));
}

void testDrawDivideFrameGateFailsOpenOutsideSafeGameplayStates() {
    rendercore::DrawDivideFrameGate gate;
    auto context = makeEligibleDrawDivideContext();
    assert(!gate.shouldReplayCachedScene(context)); // first frame is complete
    context.paused = true;
    assert(!gate.shouldReplayCachedScene(context));
    context.paused = false;
    context.sceneTransitionPending = true;
    assert(!gate.shouldReplayCachedScene(context));
    context.sceneTransitionPending = false;
    context.interactionCooldown = true;
    assert(!gate.shouldReplayCachedScene(context));
    context.interactionCooldown = false;
    context.forceFullDraw = true;
    assert(!gate.shouldReplayCachedScene(context));
    context.forceFullDraw = false;
    context.sceneSupportsReplay = false;
    assert(!gate.shouldReplayCachedScene(context));
    context.sceneSupportsReplay = true;
    context.sceneVisible = false;
    assert(!gate.shouldReplayCachedScene(context));
    context.sceneVisible = true;
    context.inGameplay = false;
    assert(!gate.shouldReplayCachedScene(context));
    context.inGameplay = true;
    context.enabled = false;
    assert(!gate.shouldReplayCachedScene(context));
}

void testDrawDivideFrameGateReplaysAtFortyFiveHzFromTwoFortyHzLoop() {
    rendercore::DrawDivideFrameGate gate;
    auto context = makeEligibleDrawDivideContext();
    std::size_t drawn = 0;
    std::size_t replayed = 0;
    for (int i = 0; i < 240; ++i) {
        context.directorFrame = static_cast<unsigned int>(200 + i);
        if (gate.shouldReplayCachedScene(context)) ++replayed;
        else ++drawn;
    }
    assert(drawn >= 44 && drawn <= 46);
    assert(replayed >= 194 && replayed <= 196);
    assert(drawn + replayed == 240);
}

void testDrawDivideFrameGateHandlesThirtySevenPointFiveHzOnSixtyHzLoop() {
    rendercore::DrawDivideFrameGate gate;
    auto context = makeEligibleDrawDivideContext();
    context.refreshHz = 75.0;
    context.targetHz = 37.5;
    context.elapsedSeconds = 1.0 / 60.0;
    std::size_t drawn = 0;
    std::size_t replayed = 0;
    for (int i = 0; i < 600; ++i) {
        context.directorFrame = static_cast<unsigned int>(200 + i);
        if (gate.shouldReplayCachedScene(context)) ++replayed;
        else ++drawn;
    }
    assert(drawn >= 370 && drawn <= 380);
    assert(replayed + drawn == 600);
}

void testDrawDivideFrameGateReanchorsAfterInputAndHitch() {
    rendercore::DrawDivideFrameGate gate;
    auto context = makeEligibleDrawDivideContext();
    assert(!gate.shouldReplayCachedScene(context));
    bool replayed = false;
    for (int i = 0; i < 8 && !replayed; ++i) {
        replayed = gate.shouldReplayCachedScene(context);
    }
    assert(replayed);

    context.forceFullDraw = true;
    assert(!gate.shouldReplayCachedScene(context));
    context.forceFullDraw = false;
    assert(!gate.shouldReplayCachedScene(context));
    replayed = false;
    for (int i = 0; i < 8 && !replayed; ++i) {
        replayed = gate.shouldReplayCachedScene(context);
    }
    assert(replayed);

    context.elapsedSeconds = 0.2;
    assert(!gate.shouldReplayCachedScene(context)); // hitch forces a complete draw
    context.elapsedSeconds = 1.0 / 240.0;
    bool replayedAfterHitch = false;
    for (int i = 0; i < 8 && !replayedAfterHitch; ++i) {
        replayedAfterHitch = gate.shouldReplayCachedScene(context);
    }
    assert(replayedAfterHitch); // replay resumes after the target interval accrues
}

void testDrawDivideFrameGateFailsOpenForInvalidPacingValues() {
    rendercore::DrawDivideFrameGate gate;
    auto context = makeEligibleDrawDivideContext();
    assert(!gate.shouldReplayCachedScene(context));
    context.elapsedSeconds = 0.0;
    assert(!gate.shouldReplayCachedScene(context));
    context.elapsedSeconds = -1.0;
    assert(!gate.shouldReplayCachedScene(context));
    context.elapsedSeconds = 1.0 / 240.0;
    context.refreshHz = 0.0;
    assert(!gate.shouldReplayCachedScene(context));
    context.refreshHz = 90.0;
    context.targetHz = 1001.0;
    assert(!gate.shouldReplayCachedScene(context));
}

void testDrawDividePacerAcceptsOneThousandFpsCustomTarget() {
    rendercore::DrawDividePacer pacer;
    assert(pacer.shouldRender(1.0 / 1000.0, 1000.0, 1000.0));
    assert(pacer.shouldRender(1.0 / 1000.0, 1000.0, 1000.0));
}

void testDrawDivideEngineReportsEveryUnsafeSceneState() {
    using rendercore::DrawDivideEngine;
    using rendercore::DrawDivideFrameReason;
    DrawDivideEngine engine;
    auto context = makeEligibleDrawDivideContext();
    context.enabled = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::Disabled);
    context = makeEligibleDrawDivideContext(); context.inGameplay = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::OutsideGameplay);
    context = makeEligibleDrawDivideContext(); context.paused = true;
    assert(engine.decide(context).reason == DrawDivideFrameReason::Paused);
    context = makeEligibleDrawDivideContext(); context.sceneTransitionPending = true;
    assert(engine.decide(context).reason == DrawDivideFrameReason::SceneTransition);
    context = makeEligibleDrawDivideContext(); context.interactionCooldown = true;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InputCooldown);
    context = makeEligibleDrawDivideContext(); context.forceFullDraw = true;
    assert(engine.decide(context).reason == DrawDivideFrameReason::ForcedFullFrame);
    context = makeEligibleDrawDivideContext(); context.cachedSceneReady = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::SnapshotUnavailable);
    context = makeEligibleDrawDivideContext(); context.sceneSupportsReplay = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::UnsupportedScene);
    context = makeEligibleDrawDivideContext(); context.sceneVisible = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::SceneHidden);
    context = makeEligibleDrawDivideContext();
    context.directorFrame = DrawDivideEngine::kWarmupFrames - 1;
    assert(engine.decide(context).reason == DrawDivideFrameReason::Warmup);
}

void testDrawDivideEngineRejectsInvalidPacingInputs() {
    using rendercore::DrawDivideEngine;
    using rendercore::DrawDivideFrameReason;
    DrawDivideEngine engine;
    auto context = makeEligibleDrawDivideContext(); context.elapsedSeconds = 0.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InvalidPacing);
    context = makeEligibleDrawDivideContext(); context.refreshHz = 29.9;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InvalidPacing);
    context = makeEligibleDrawDivideContext(); context.refreshHz = 1001.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InvalidPacing);
    context = makeEligibleDrawDivideContext(); context.targetHz = 19.9;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InvalidPacing);
    context = makeEligibleDrawDivideContext(); context.targetHz = 1001.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InvalidPacing);
}

void testDrawDivideEngineReplaysOnlyBetweenValidFullFrames() {
    using rendercore::DrawDivideEngine;
    using rendercore::DrawDivideFrameReason;
    DrawDivideEngine engine;
    auto context = makeEligibleDrawDivideContext();
    context.targetHz = 45.0;
    context.elapsedSeconds = 1.0 / 240.0;
    auto decision = engine.decide(context);
    assert(!decision.shouldReplay());
    assert(decision.reason == DrawDivideFrameReason::TargetChanged);
    std::size_t nativeDraws = 1;
    std::size_t replays = 0;
    for (int frame = 1; frame < 240; ++frame) {
        context.directorFrame = static_cast<unsigned int>(200 + frame);
        decision = engine.decide(context);
        if (decision.shouldReplay()) {
            ++replays;
            assert(decision.reason == DrawDivideFrameReason::ReplayInterval);
        }
        else {
            ++nativeDraws;
            assert(decision.reason == DrawDivideFrameReason::NativeFrameDue);
        }
    }
    assert(nativeDraws >= 44 && nativeDraws <= 46);
    assert(replays >= 194 && replays <= 196);
    assert(nativeDraws + replays == 240);
}

void testDrawDivideEngineReanchorsWhenTargetChanges() {
    using rendercore::DrawDivideEngine;
    using rendercore::DrawDivideFrameReason;
    DrawDivideEngine engine;
    auto context = makeEligibleDrawDivideContext();
    context.targetHz = 45.0;
    context.elapsedSeconds = 1.0 / 240.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::TargetChanged);
    assert(engine.decide(context).reason == DrawDivideFrameReason::ReplayInterval);
    context.targetHz = 90.0;
    auto const changed = engine.decide(context);
    assert(!changed.shouldReplay());
    assert(changed.reason == DrawDivideFrameReason::TargetChanged);
}

void testDrawDivideEngineReanchorsAfterPauseOrInput() {
    using rendercore::DrawDivideEngine;
    using rendercore::DrawDivideFrameReason;
    DrawDivideEngine engine;
    auto context = makeEligibleDrawDivideContext();
    context.targetHz = 45.0;
    context.elapsedSeconds = 1.0 / 240.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::TargetChanged);
    context.paused = true;
    assert(engine.decide(context).reason == DrawDivideFrameReason::Paused);
    context.paused = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::TargetChanged);
    context.interactionCooldown = true;
    assert(engine.decide(context).reason == DrawDivideFrameReason::InputCooldown);
    context.interactionCooldown = false;
    assert(engine.decide(context).reason == DrawDivideFrameReason::TargetChanged);
}

void testDrawDivideEngineFailsOpenAfterLongFrameHitch() {
    using rendercore::DrawDivideEngine;
    using rendercore::DrawDivideFrameReason;
    DrawDivideEngine engine;
    auto context = makeEligibleDrawDivideContext();
    context.targetHz = 45.0;
    context.elapsedSeconds = 1.0 / 240.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::TargetChanged);
    context.elapsedSeconds = 0.2;
    auto const hitch = engine.decide(context);
    assert(!hitch.shouldReplay());
    assert(hitch.reason == DrawDivideFrameReason::LongFrameHitch);
    context.elapsedSeconds = 1.0 / 240.0;
    assert(engine.decide(context).reason == DrawDivideFrameReason::ReplayInterval);
}

void testAstralDivinityProfileMatchesOnlyItsOfficialLevelId() {
    using rendercore::shouldEnableAstralDivinityUltraLdm;
    assert(shouldEnableAstralDivinityUltraLdm(58811846, true));
    assert(!shouldEnableAstralDivinityUltraLdm(58811846, false));
    assert(!shouldEnableAstralDivinityUltraLdm(58811847, true));
    assert(!shouldEnableAstralDivinityUltraLdm(0, true));
}

void testAdaptiveGlowBudgetScalesOnlyDenseLevelsAndStaysBounded() {
    using rendercore::effectiveGlowBudget;
    assert(effectiveGlowBudget(20, 49999, true) == 20);
    assert(effectiveGlowBudget(20, 50000, true) == 40);
    assert(effectiveGlowBudget(20, 150000, false) == 20);
    assert(effectiveGlowBudget(40, 150000, true) == 64);
    assert(effectiveGlowBudget(100, 150000, true) == 64);
    assert(effectiveGlowBudget(0, 150000, true) == 0);
    assert(effectiveGlowBudget(20, 49999, true, true) == 40);
    assert(effectiveGlowBudget(20, 50000, true, true) == 64);
    assert(effectiveGlowBudget(0, 150000, true, true) == 0);
}

void testMaximumPowerPresetsReduceParticleAndShaderWork() {
    using rendercore::DevicePerformanceTier;
    using rendercore::maximumPowerPreset;
    auto const low = maximumPowerPreset(DevicePerformanceTier::Low);
    auto const medium = maximumPowerPreset(DevicePerformanceTier::Medium);
    auto const high = maximumPowerPreset(DevicePerformanceTier::High);
    assert(low.shaderLayerScale == 0.30 && low.particleCap == 16 && low.particleUpdateInterval == 4);
    assert(medium.shaderLayerScale == 0.42 && medium.particleCap == 24 && medium.particleUpdateInterval == 3);
    assert(high.shaderLayerScale == 0.58 && high.particleCap == 48 && high.particleUpdateInterval == 3);
    assert(rendercore::shouldEnableShaderRenderTargetCap(false, true, true, false));
    assert(!rendercore::shouldEnableShaderRenderTargetCap(false, true, false, false));
    assert(!rendercore::shouldEnableShaderRenderTargetCap(false, false, true, false));
    assert(rendercore::shouldEnableShaderRenderTargetCap(true, false, false, false));
    assert(!rendercore::shouldEnableShaderRenderTargetCap(true, true, true, true));
}

void testDrawDivideSnapshotGeometryTracksViewportAndLogicalWindow() {
    using rendercore::DrawDivideSnapshotGeometry;
    using rendercore::sameDrawDivideSnapshotGeometry;
    DrawDivideSnapshotGeometry const original{0, 0, 1080, 2400, 360.f, 800.f};
    assert(rendercore::isValidDrawDivideSnapshotGeometry(original));
    assert(sameDrawDivideSnapshotGeometry(original, original));
    auto shiftedX = original; shiftedX.viewportX = 12;
    assert(!sameDrawDivideSnapshotGeometry(original, shiftedX));
    auto shiftedY = original; shiftedY.viewportY = 8;
    assert(!sameDrawDivideSnapshotGeometry(original, shiftedY));
    auto resizedViewport = original; resizedViewport.viewportWidth = 2400; resizedViewport.viewportHeight = 1080;
    assert(!sameDrawDivideSnapshotGeometry(original, resizedViewport));
    auto resizedLogicalWindow = original; resizedLogicalWindow.logicalWidth = 400.f; resizedLogicalWindow.logicalHeight = 900.f;
    assert(!sameDrawDivideSnapshotGeometry(original, resizedLogicalWindow));
}

void testDrawDivideSnapshotGeometryRejectsInvalidValuesAndAllowsFloatNoise() {
    using rendercore::DrawDivideSnapshotGeometry;
    using rendercore::isValidDrawDivideSnapshotGeometry;
    using rendercore::sameDrawDivideSnapshotGeometry;
    DrawDivideSnapshotGeometry const original{-4, 2, 1920, 1080, 640.f, 360.f};
    auto rounded = original; rounded.logicalWidth += 0.005f; rounded.logicalHeight -= 0.005f;
    assert(sameDrawDivideSnapshotGeometry(original, rounded));
    auto changedBeyondTolerance = original; changedBeyondTolerance.logicalWidth += 0.02f;
    assert(!sameDrawDivideSnapshotGeometry(original, changedBeyondTolerance));
    auto invalidPixels = original; invalidPixels.viewportWidth = 0;
    assert(!isValidDrawDivideSnapshotGeometry(invalidPixels));
    auto invalidLogicalSize = original; invalidLogicalSize.logicalHeight = 0.f;
    assert(!isValidDrawDivideSnapshotGeometry(invalidLogicalSize));
    auto nonFiniteLogicalSize = original; nonFiniteLogicalSize.logicalWidth = std::numeric_limits<float>::infinity();
    assert(!isValidDrawDivideSnapshotGeometry(nonFiniteLogicalSize));
}
void testDrawDividePacerFailsOpenAndResetsAfterHitch() {
    rendercore::DrawDividePacer pacer;
    assert(pacer.shouldRender(1.0 / 60.0, 90.0));
    assert(!pacer.shouldRender(1.0 / 360.0, 90.0));
    assert(pacer.shouldRender(0.2, 90.0));
    assert(pacer.shouldRender(1.0 / 60.0, 0.0));
}

void testCpuPhaseWindowAveragesAndTracksPeak() {
    rendercore::CpuPhaseWindow window;
    assert(window.addMilliseconds(1.0));
    assert(window.addMilliseconds(3.0));
    auto const result = window.consume();
    assert(result.sampleCount == 2);
    assert(std::abs(result.averageMilliseconds - 2.0) < 0.0001);
    assert(std::abs(result.peakMilliseconds - 3.0) < 0.0001);
}

void testCpuPhaseWindowRejectsInvalidSamples() {
    rendercore::CpuPhaseWindow window;
    assert(!window.addMilliseconds(0.0));
    assert(!window.addMilliseconds(-1.0));
    assert(!window.addMilliseconds(std::numeric_limits<double>::quiet_NaN()));
    assert(!window.addMilliseconds(std::numeric_limits<double>::infinity()));
    assert(window.addMilliseconds(2.0));
    auto const result = window.consume();
    assert(result.sampleCount == 1);
    assert(std::abs(result.averageMilliseconds - 2.0) < 0.0001);
}

void testCpuPhaseWindowConsumeStartsANewInterval() {
    rendercore::CpuPhaseWindow window;
    assert(window.addMilliseconds(4.0));
    auto const first = window.consume();
    assert(first.sampleCount == 1);
    auto const empty = window.consume();
    assert(empty.sampleCount == 0);
    assert(empty.averageMilliseconds == 0.0);
    assert(empty.peakMilliseconds == 0.0);
    assert(window.addMilliseconds(6.0));
    auto const second = window.consume();
    assert(second.sampleCount == 1);
    assert(std::abs(second.averageMilliseconds - 6.0) < 0.0001);
}


void testGpuRegionProbeAttemptGateIsSingleShot() {
    using rendercore::shouldAttemptGpuRegionProbe;
    assert(shouldAttemptGpuRegionProbe(true, false, false));
    assert(!shouldAttemptGpuRegionProbe(false, false, false));
    assert(!shouldAttemptGpuRegionProbe(true, true, false));
    assert(!shouldAttemptGpuRegionProbe(true, false, true));

    for (bool capture : {false, true}) {
        for (bool sceneWide : {false, true}) {
            for (bool attempted : {false, true}) {
                auto const expected = capture && !sceneWide && !attempted;
                assert(shouldAttemptGpuRegionProbe(capture, sceneWide, attempted) == expected);
            }
        }
    }
}

void testGpuBatchProbeRotatesStableIndices() {
    using rendercore::gpuBatchProbeIndex;
    using rendercore::isGpuBatchProbeIndex;
    assert(gpuBatchProbeIndex(0, 3) == 0);
    assert(gpuBatchProbeIndex(1, 3) == 1);
    assert(gpuBatchProbeIndex(2, 3) == 2);
    assert(gpuBatchProbeIndex(3, 3) == 0);
    assert(gpuBatchProbeIndex(4, 3) == 1);
    assert(isGpuBatchProbeIndex(1, 1, 3));
    assert(!isGpuBatchProbeIndex(0, 1, 3));
}

void testGpuBatchProbeCoversOneHundredTwelveStableIndices() {
    using rendercore::gpuBatchProbeIndex;
    using rendercore::isGpuBatchProbeIndex;
    using rendercore::kGpuBatchProfileCapacity;
    assert(kGpuBatchProfileCapacity == 112);
    assert(gpuBatchProbeIndex(0, 112) == 0);
    assert(gpuBatchProbeIndex(7, 112) == 7);
    assert(gpuBatchProbeIndex(8, 112) == 8);
    assert(gpuBatchProbeIndex(111, 112) == 111);
    assert(gpuBatchProbeIndex(112, 112) == 0);
    assert(gpuBatchProbeIndex(113, 112) == 1);
    assert(isGpuBatchProbeIndex(111, 111, 112));
    assert(!isGpuBatchProbeIndex(112, 0, 112));
}

void testGpuBatchProbeSequenceAdvancesOnlyOnEligibleFrames() {
    using rendercore::gpuBatchProbeIndex;
    std::uint64_t batchSequence = 0;
    std::array<std::size_t, 7> selected{};
    std::size_t selectedCount = 0;
    // Scene-wide sample frame zero is excluded; the first eligible frame
    // still selects B0 because it owns an independent sequence.
    for (std::uint64_t frame = 0; frame < 8; ++frame) {
        if ((frame % 8u) == 0u) continue;
        selected[selectedCount++] = gpuBatchProbeIndex(batchSequence++, 112);
    }
    assert(selectedCount == selected.size());
    for (std::size_t i = 0; i < selected.size(); ++i) {
        assert(selected[i] == i);
    }
}

void testGpuBatchProbeRejectsEmptyAndOutOfRangeTargets() {
    using rendercore::gpuBatchProbeIndex;
    using rendercore::isGpuBatchProbeIndex;
    using rendercore::kNoGpuBatchProfileIndex;
    assert(gpuBatchProbeIndex(0, 0) == kNoGpuBatchProfileIndex);
    assert(!isGpuBatchProbeIndex(0, kNoGpuBatchProfileIndex, 0));
    assert(!isGpuBatchProbeIndex(3, 0, 3));
    assert(!isGpuBatchProbeIndex(0, 3, 3));
}


void testGpuBatchMetadataRecognizesStableSnapshots() {
    rendercore::GpuBatchMetadata const empty{};
    assert(rendercore::sameGpuBatchWorkload(empty, empty));

    rendercore::GpuBatchMetadata snapshot{};
    snapshot.nodeIdentity = 0x1234u;
    snapshot.quadCount = 120;
    snapshot.atlasCapacity = 256;
    snapshot.childCount = 4;
    snapshot.descendantCount = 83;
    snapshot.textureName = 7;
    snapshot.textureWidthPixels = 1024;
    snapshot.textureHeightPixels = 512;
    snapshot.visible = true;
    snapshot.hasAtlas = true;
    snapshot.hasTexture = true;
    assert(rendercore::sameGpuBatchWorkload(snapshot, snapshot));
}

void testGpuBatchMetadataSeparatesDifferentNodesAndWorkloads() {
    rendercore::GpuBatchMetadata base{};
    base.nodeIdentity = 0x1234u;
    base.quadCount = 120;
    base.atlasCapacity = 256;
    base.childCount = 4;
    base.descendantCount = 83;
    base.textureName = 7;
    base.textureWidthPixels = 1024;
    base.textureHeightPixels = 512;
    base.visible = true;
    base.hasAtlas = true;
    base.hasTexture = true;

    auto changed = base;
    changed.nodeIdentity++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.quadCount++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.atlasCapacity++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.childCount++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.descendantCount++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.textureName++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.textureWidthPixels++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.textureHeightPixels++;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.visible = false;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.hasAtlas = false;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
    changed = base;
    changed.hasTexture = false;
    assert(!rendercore::sameGpuBatchWorkload(base, changed));
}

void testGpuBatchMetadataDefaultsDoNotAliasRealBatch() {
    rendercore::GpuBatchMetadata const empty{};
    auto populated = empty;
    populated.nodeIdentity = 0x1u;
    assert(!rendercore::sameGpuBatchWorkload(empty, populated));
}

void testVisibilityRemainderSubtractsMeasuredPhases() {
    auto const other = rendercore::visibilityRemainderMilliseconds(
        9.0, 3.0, 1.0, 2.0, 1.0
    );
    assert(std::abs(other - 2.0) < 0.0001);
}

void testVisibilityRemainderIgnoresInvalidPhaseTimes() {
    auto const other = rendercore::visibilityRemainderMilliseconds(
        10.0, 2.0, -1.0,
        std::numeric_limits<double>::quiet_NaN(),
        3.0
    );
    assert(std::abs(other - 5.0) < 0.0001);
}

void testVisibilityRemainderNeverReturnsNegativeOrNonFinite() {
    using limits = std::numeric_limits<double>;
    assert(rendercore::visibilityRemainderMilliseconds(
        4.0, 3.0, 2.0, 1.0, 1.0
    ) == 0.0);
    assert(rendercore::visibilityRemainderMilliseconds(
        0.0, 0.0, 0.0, 0.0, 0.0
    ) == 0.0);
    assert(rendercore::visibilityRemainderMilliseconds(
        limits::quiet_NaN(), 0.0, 0.0, 0.0, 0.0
    ) == 0.0);
    assert(rendercore::visibilityRemainderMilliseconds(
        limits::infinity(), 0.0, 0.0, 0.0, 0.0
    ) == 0.0);
}



void testParticleUpdateCullCacheStartsFailOpen() {
    rendercore::ParticleUpdateCullCache cache;
    assert(!cache.valid());
    assert(cache.needsRefresh(100, 4));
    assert(!cache.shouldSkip(100, 4));
}

void testParticleUpdateCullCacheReusesRecentOffscreenVerdict() {
    rendercore::ParticleUpdateCullCache cache;
    cache.store(100, true);
    assert(cache.valid() && cache.offscreen());
    for (std::uint32_t frame = 100; frame < 104; ++frame) {
        assert(!cache.needsRefresh(frame, 4));
        assert(cache.shouldSkip(frame, 4));
    }
    assert(cache.needsRefresh(104, 4));
    assert(!cache.shouldSkip(104, 4));
}

void testParticleUpdateCullCacheNeverSkipsVisibleOrExpiredVerdicts() {
    rendercore::ParticleUpdateCullCache cache;
    cache.store(20, false);
    assert(!cache.shouldSkip(20, 4));
    assert(!cache.shouldSkip(23, 4));
    assert(cache.needsRefresh(24, 4));
    cache.store(24, true);
    assert(cache.shouldSkip(25, 4));
    cache.reset();
    assert(!cache.valid());
    assert(cache.needsRefresh(25, 4));
    assert(!cache.shouldSkip(25, 4));
}

void testParticleUpdateCullCacheRequiresMatchingContext() {
    rendercore::ParticleUpdateCullCache cache;
    rendercore::ParticleCullContextKey context{};
    context.values[0]=10.0; context.particleCount=48;
    context.positionMode=2; context.valid=true;
    cache.store(100,true,context);
    assert(cache.shouldSkip(101,120,context));
    assert(!cache.needsRefresh(101,120,context));
    auto moved=context; moved.values[0]=11.0;
    assert(cache.needsRefresh(101,120,moved));
    assert(!cache.shouldSkip(101,120,moved));
}

void testParticleUpdateCullCacheAuditsStableOffscreenContext() {
    rendercore::ParticleUpdateCullCache cache;
    rendercore::ParticleCullContextKey context{};
    context.values[6]=0.0; context.values[8]=800.0;
    context.particleCount=96; context.valid=true;
    cache.store(200,true,context);
    assert(cache.shouldSkip(319,120,context));
    assert(cache.needsRefresh(320,120,context));
    assert(!cache.shouldSkip(320,120,context));
    cache.store(320,true,context);
    auto resized=context; resized.values[8]=900.0;
    assert(cache.needsRefresh(321,120,resized));
    assert(!cache.shouldSkip(321,120,resized));
}

void testParticleUpdateCullCacheKeepsShortRefreshForVisibleVerdicts() {
    rendercore::ParticleUpdateCullCache cache;
    rendercore::ParticleCullContextKey context{};
    context.valid=true;
    cache.store(40,false,context);
    assert(!cache.shouldSkip(41,4,context));
    assert(cache.needsRefresh(44,4,context));
}

void testParticleUpdateCullCacheHandlesFrameCounterWrap() {
    rendercore::ParticleUpdateCullCache cache;
    auto const last = std::numeric_limits<std::uint32_t>::max() - 1u;
    cache.store(last, true);
    assert(cache.shouldSkip(0u, 4u));
    assert(!cache.needsRefresh(0u, 4u));
    cache.store(100u, true);
    assert(cache.needsRefresh(0u, 4u));
    assert(!cache.shouldSkip(0u, 4u));
}

void testParticleCullViewportProbeSchedule() {
    using rendercore::shouldProbeParticleCullViewport;
    assert(!shouldProbeParticleCullViewport(0));
    assert(shouldProbeParticleCullViewport(1));
    assert(!shouldProbeParticleCullViewport(2));
    assert(!shouldProbeParticleCullViewport(3));
    assert(shouldProbeParticleCullViewport(4));
    assert(!shouldProbeParticleCullViewport(5));
    assert(!shouldProbeParticleCullViewport(7));
    assert(shouldProbeParticleCullViewport(8));
    assert(shouldProbeParticleCullViewport(12));
    assert(shouldProbeParticleCullViewport(112));
}

void testParticleCullAffineBoundsMatchFourCornerOracle() {
    using rendercore::ParticleCullBounds;
    using rendercore::ParticleCullBasis;
    using rendercore::ParticleCullPositionMode;
    using rendercore::ParticleCullViewport;

    struct ParticlePoint {
        double x;
        double y;
        double size;
    };
    constexpr std::array<ParticlePoint, 4> particles{{
        {-80.0, 25.0, 12.0},
        {-15.0, -40.0, 20.0},
        {38.0, 65.0, 8.0},
        {62.0, -10.0, 15.0}
    }};

    double left = std::numeric_limits<double>::infinity();
    double right = -std::numeric_limits<double>::infinity();
    double bottom = std::numeric_limits<double>::infinity();
    double top = -std::numeric_limits<double>::infinity();
    ParticleCullBounds bounds;
    for (auto const& particle : particles) {
        auto const pad = std::abs(particle.size) * 0.7072;
        left = std::min(left, particle.x - pad);
        right = std::max(right, particle.x + pad);
        bottom = std::min(bottom, particle.y - pad);
        top = std::max(top, particle.y + pad);
        assert(bounds.include(
            particle.x, particle.y, 0.0, 0.0, particle.size,
            ParticleCullPositionMode::Grouped, 0.0, 0.0
        ));
    }

    // Exercise identity, rotation, reflection, non-uniform scale and shear.
    constexpr std::array<ParticleCullBasis, 8> transforms{{
        {0.0, 0.0, 1.0, 0.0, 0.0, 1.0},
        {20.0, -10.0, 0.0, 1.0, -1.0, 0.0},
        {-30.0, 15.0, 0.7071067811865476, 0.7071067811865476,
            -0.7071067811865476, 0.7071067811865476},
        {11.0, 7.0, -1.25, 0.0, 0.0, 0.75},
        {-5.0, -17.0, 1.5, 0.25, -0.4, 0.8},
        {35.0, 21.0, 0.5, -1.0, 0.75, 0.25},
        {-42.0, 8.0, -0.6, -0.8, 1.1, -0.3},
        {6.0, -26.0, 2.0, 0.0, 1.25, 0.5}
    }};

    ParticleCullViewport const viewport{-35.0, -30.0, 55.0, 50.0, true};
    constexpr double margin = 1.75;
    for (auto const& basis : transforms) {
        double const cornerX[4] = {
            basis.originX + left * basis.xAxisX + bottom * basis.yAxisX,
            basis.originX + right * basis.xAxisX + bottom * basis.yAxisX,
            basis.originX + left * basis.xAxisX + top * basis.yAxisX,
            basis.originX + right * basis.xAxisX + top * basis.yAxisX
        };
        double const cornerY[4] = {
            basis.originY + left * basis.xAxisY + bottom * basis.yAxisY,
            basis.originY + right * basis.xAxisY + bottom * basis.yAxisY,
            basis.originY + left * basis.xAxisY + top * basis.yAxisY,
            basis.originY + right * basis.xAxisY + top * basis.yAxisY
        };
        auto const oldLeft = *std::min_element(std::begin(cornerX), std::end(cornerX));
        auto const oldRight = *std::max_element(std::begin(cornerX), std::end(cornerX));
        auto const oldBottom = *std::min_element(std::begin(cornerY), std::end(cornerY));
        auto const oldTop = *std::max_element(std::begin(cornerY), std::end(cornerY));
        bool const oracleIntersects = !(
            oldRight < viewport.left - margin
            || oldLeft > viewport.right + margin
            || oldTop < viewport.bottom - margin
            || oldBottom > viewport.top + margin
        );
        bool const oracleOutside = !oracleIntersects;

        assert(bounds.intersectsViewport(basis, viewport, margin) == oracleIntersects);
        assert(bounds.completelyOutside(basis, viewport, margin) == oracleOutside);
    }
}

void testParticleCullStrideNeverMissesIntersectingParticles() {
    using rendercore::ParticleCullBasis;
    using rendercore::ParticleCullBounds;
    using rendercore::ParticleCullPositionMode;
    using rendercore::ParticleCullViewport;
    using rendercore::shouldProbeParticleCullViewport;

    ParticleCullBasis const basis{};
    ParticleCullViewport const viewport{0.0, 0.0, 100.0, 100.0, true};

    // Put one visible particle at every possible position in a 32-particle
    // sequence. The stride must never let the final culling decision skip it.
    for (std::uint32_t visibleIndex = 0; visibleIndex < 32; ++visibleIndex) {
        ParticleCullBounds bounds;
        bool earlyVisible = false;
        for (std::uint32_t i = 0; i < 32; ++i) {
            double const x = i == visibleIndex ? 50.0 : -500.0;
            assert(bounds.include(
                x, 50.0, 0.0, 0.0, 4.0,
                ParticleCullPositionMode::Grouped, 0.0, 0.0
            ));
            auto const scanned = i + 1;
            if (shouldProbeParticleCullViewport(scanned)
                && bounds.intersectsViewport(basis, viewport, 0.0)) {
                earlyVisible = true;
                break;
            }
        }
        assert(earlyVisible || !bounds.completelyOutside(basis, viewport, 0.0));
    }

    // A fully offscreen system is still rejected; only its expensive viewport
    // transform checks are sampled less frequently.
    ParticleCullBounds offscreen;
    std::uint32_t probes = 0;
    for (std::uint32_t i = 1; i <= 32; ++i) {
        assert(offscreen.include(
            -500.0, 50.0, 0.0, 0.0, 4.0,
            ParticleCullPositionMode::Grouped, 0.0, 0.0
        ));
        if (shouldProbeParticleCullViewport(i)) {
            ++probes;
            assert(!offscreen.intersectsViewport(basis, viewport, 0.0));
        }
    }
    assert(probes == 9);
    assert(offscreen.completelyOutside(basis, viewport, 0.0));
}

void testParticleCullAffineBoundsHandlesLargeCancellationConservatively() {
    rendercore::ParticleCullBounds bounds;
    using mode = rendercore::ParticleCullPositionMode;
    assert(bounds.include(1.0e12, 1.0e12, 0.0, 0.0, 64.0, mode::Grouped, 0.0, 0.0));
    assert(bounds.include(1.0e12 + 128.0, 1.0e12 - 96.0, 0.0, 0.0, 32.0, mode::Grouped, 0.0, 0.0));

    rendercore::ParticleCullBasis const basis{
        -1.0e12, -1.0e12, 1.0000000000000002, 0.0, 0.0, 1.0
    };
    // The viewport starts exactly at the lower edge from the four-corner
    // reference calculation. Outward error padding must keep this visible.
    rendercore::ParticleCullViewport const viewport{
        -45.260498046875, -118.63037109375,
        150.630615234375, 45.2607421875, true
    };
    assert(bounds.intersectsViewport(basis, viewport, 0.0));
    assert(!bounds.completelyOutside(basis, viewport, 0.0));
}

void testParticleCullBoundsGroupedParticlesFullyOffscreen(){
 rendercore::ParticleCullBounds b;assert(b.include(-400,50,0,0,12,rendercore::ParticleCullPositionMode::Grouped,0,0));
 rendercore::ParticleCullBasis a{};rendercore::ParticleCullViewport v{0,0,100,100,true};assert(b.completelyOutside(a,v,0));
}
void testParticleCullBoundsKeepsIntersectingParticles(){
 rendercore::ParticleCullBounds b;assert(b.include(-6,50,0,0,12,rendercore::ParticleCullPositionMode::Grouped,0,0));
 rendercore::ParticleCullBasis a{};rendercore::ParticleCullViewport v{0,0,100,100,true};assert(!b.completelyOutside(a,v,0));
}
void testParticleCullBoundsRebasesRelativeParticles(){
 rendercore::ParticleCullBounds b;assert(b.include(80,50,80,50,4,rendercore::ParticleCullPositionMode::Relative,260,50));
 rendercore::ParticleCullBasis a{};rendercore::ParticleCullViewport v{0,0,100,100,true};assert(b.completelyOutside(a,v,0));
}
void testParticleCullBoundsRebasesFreeParticles(){
 rendercore::ParticleCullBounds b;assert(b.include(80,50,80,50,4,rendercore::ParticleCullPositionMode::Free,300,50));
 rendercore::ParticleCullBasis a{};rendercore::ParticleCullViewport v{0,0,100,100,true};assert(b.completelyOutside(a,v,0));
}
void testParticleCullBoundsProtectsRotatedQuadCorners(){
 rendercore::ParticleCullBounds b;assert(b.include(-6.8,50,0,0,10,rendercore::ParticleCullPositionMode::Grouped,0,0));
 rendercore::ParticleCullBasis a{};rendercore::ParticleCullViewport v{0,0,100,100,true};assert(!b.completelyOutside(a,v,0));
}
void testParticleCullBoundsFailsOpenForInvalidDataAndTransforms(){
 rendercore::ParticleCullBounds bad;assert(!bad.include(std::numeric_limits<double>::quiet_NaN(),0,0,0,8,rendercore::ParticleCullPositionMode::Grouped,0,0));
 rendercore::ParticleCullBasis a{};rendercore::ParticleCullViewport v{0,0,100,100,true};assert(!bad.completelyOutside(a,v,0));
 rendercore::ParticleCullBounds good;assert(good.include(-400,50,0,0,8,rendercore::ParticleCullPositionMode::Grouped,0,0));
 a.xAxisX=std::numeric_limits<double>::infinity();assert(!good.completelyOutside(a,v,0));
 a={};v.valid=false;assert(!good.completelyOutside(a,v,0));
}

void testParticleCullBoundsCanStopAtFirstViewportIntersection() {
    rendercore::ParticleCullBounds bounds;
    assert(bounds.include(45, 50, 0, 0, 12, rendercore::ParticleCullPositionMode::Grouped, 0, 0));
    rendercore::ParticleCullBasis const basis{};
    rendercore::ParticleCullViewport const viewport{0, 0, 100, 100, true};
    assert(bounds.intersectsViewport(basis, viewport, 0));
    assert(!bounds.completelyOutside(basis, viewport, 0));
}
void testDirtySubtreeGateSkipsOnlyVerifiedCleanBatchedNodes() {
    rendercore::DirtySubtreeState state;
    assert(!state.shouldSkip(false,true,false));
    assert(!state.shouldSkip(true,false,false));
    assert(!state.shouldSkip(true,true,true));
    assert(!state.shouldSkip(true,true,false));
    state.beginTraversal();
    assert(state.shouldSkip(true,true,false));
}
void testDirtySubtreeStatePropagatesNewlyDirtyBranchesOnce() {
    rendercore::DirtySubtreeState child, parent;
    assert(child.markDirty());
    assert(parent.markDirty());
    assert(!child.markDirty());
    assert(!parent.markDirty());
}
void testDirtySubtreeStateResetsPropagationAfterTraversal() {
    rendercore::DirtySubtreeState state;
    assert(state.markDirty());
    state.beginTraversal();
    assert(!state.dirty && !state.ancestorsMarked);
    assert(state.markDirty());
    assert(state.dirty && state.ancestorsMarked);
}
void testDirtySubtreeStateReprimesAfterParentChange() {
    rendercore::DirtySubtreeState state;
    assert(state.markDirty());
    state.beginTraversal();
    state.resetForPrime();
    assert(state.dirty && !state.ancestorsMarked);
    assert(state.markDirty());
}

void testCleanSubtreeOptimizationEnablesForMaximumPowerMode() {
    assert(rendercore::shouldEnableCleanSpriteSubtreeOptimization(false, true, false));
}

void testCleanSubtreeOptimizationCanBeEnabledManually() {
    assert(rendercore::shouldEnableCleanSpriteSubtreeOptimization(true, false, false));
}

void testCleanSubtreeOptimizationStaysOffInStabilityByDefault() {
    assert(!rendercore::shouldEnableCleanSpriteSubtreeOptimization(false, false, false));
}

void testCleanSubtreeOptimizationFailsOpenAfterTrackerFault() {
    assert(!rendercore::shouldEnableCleanSpriteSubtreeOptimization(true, true, true));
}

void testCollapsedQuadRunFilterPreservesAtlasOrder() {
    std::array<rendercore::BatchQuadRun, rendercore::kBatchQuadFilterMaxRuns> runs{};
    std::array<bool, 8> collapsed{{false, false, true, true, false, false, true, false}};
    auto const scan = rendercore::buildCollapsedQuadRuns(
        static_cast<std::uint32_t>(collapsed.size()),
        [&collapsed](std::uint32_t index) { return collapsed[index]; },
        runs
    );
    assert(!scan.tooFragmented);
    assert(scan.visible == 5);
    assert(scan.hidden == 3);
    assert(scan.runCount == 3);
    assert(runs[0].start == 0 && runs[0].count == 2);
    assert(runs[1].start == 4 && runs[1].count == 2);
    assert(runs[2].start == 7 && runs[2].count == 1);
}

void testCollapsedQuadRunFilterRequiresMeaningfulSavings() {
    std::array<rendercore::BatchQuadRun, rendercore::kBatchQuadFilterMaxRuns> runs{};
    auto const enough = rendercore::buildCollapsedQuadRuns(
        256, [](std::uint32_t index) { return index < 64; }, runs
    );
    assert(rendercore::shouldFilterCollapsedQuadRuns(256, enough));
    auto const tooFew = rendercore::buildCollapsedQuadRuns(
        256, [](std::uint32_t index) { return index < 31; }, runs
    );
    assert(!rendercore::shouldFilterCollapsedQuadRuns(256, tooFew));
    auto const tooSmall = rendercore::buildCollapsedQuadRuns(
        128, [](std::uint32_t index) { return index < 64; }, runs
    );
    assert(!rendercore::shouldFilterCollapsedQuadRuns(128, tooSmall));

    auto const twoRunsEnough = rendercore::buildCollapsedQuadRuns(
        256,
        [](std::uint32_t index) { return index < 80 || (index >= 180 && index < 240); },
        runs
    );
    assert(twoRunsEnough.runCount == 2 && twoRunsEnough.hidden == 140);
    assert(rendercore::shouldFilterCollapsedQuadRuns(256, twoRunsEnough));

    auto const twoRunsTooFew = rendercore::buildCollapsedQuadRuns(
        256,
        [](std::uint32_t index) { return index < 40 || (index >= 160 && index < 190); },
        runs
    );
    assert(twoRunsTooFew.runCount == 2 && twoRunsTooFew.hidden == 70);
    assert(!rendercore::shouldFilterCollapsedQuadRuns(256, twoRunsTooFew));
}

void testCollapsedQuadRunFilterFailsOpenWhenTooFragmented() {
    std::array<rendercore::BatchQuadRun, rendercore::kBatchQuadFilterMaxRuns> runs{};
    auto const scan = rendercore::buildCollapsedQuadRuns(
        512, [](std::uint32_t index) { return (index & 1u) != 0; }, runs
    );
    assert(scan.tooFragmented);
    assert(!rendercore::shouldFilterCollapsedQuadRuns(512, scan));
}

void testCollapsedQuadRunFilterCanRemoveEntirelyEmptyAtlas() {
    std::array<rendercore::BatchQuadRun, rendercore::kBatchQuadFilterMaxRuns> runs{};
    auto const scan = rendercore::buildCollapsedQuadRuns(
        512, [](std::uint32_t) { return true; }, runs
    );
    assert(!scan.tooFragmented);
    assert(scan.visible == 0 && scan.hidden == 512);
    assert(scan.runCount == 0);
    assert(rendercore::shouldFilterCollapsedQuadRuns(512, scan));
}


void testDegenerateQuadFilterDetectsZeroWidthGeometry() {
    using Position = rendercore::BatchQuadPosition;
    assert(rendercore::isDegenerateBatchQuad(
        Position{0.0, 1.0, 0.0}, Position{0.0, 0.0, 0.0},
        Position{0.0, 1.0, 0.0}, Position{0.0, 0.0, 0.0}
    ));
}

void testDegenerateQuadFilterDetectsZeroHeightGeometry() {
    using Position = rendercore::BatchQuadPosition;
    assert(rendercore::isDegenerateBatchQuad(
        Position{0.0, 1.0, 0.0}, Position{0.0, 1.0, 0.0},
        Position{1.0, 1.0, 0.0}, Position{1.0, 1.0, 0.0}
    ));
}

void testDegenerateQuadFilterDetectsThreeCoincidentVertices() {
    using Position = rendercore::BatchQuadPosition;
    assert(rendercore::isDegenerateBatchQuad(
        Position{2.0, 3.0, 0.0}, Position{2.0, 3.0, 0.0},
        Position{2.0, 3.0, 0.0}, Position{8.0, 9.0, 0.0}
    ));
}

void testDegenerateQuadFilterDetectsOppositeDuplicatePairs() {
    using Position = rendercore::BatchQuadPosition;
    assert(rendercore::isDegenerateBatchQuad(
        Position{0.0, 0.0, 0.0}, Position{1.0, 1.0, 0.0},
        Position{1.0, 1.0, 0.0}, Position{0.0, 0.0, 0.0}
    ));
}

void testDegenerateQuadFilterKeepsQuadWhenOnlyOneTriangleIsDegenerate() {
    using Position = rendercore::BatchQuadPosition;
    assert(!rendercore::isDegenerateBatchQuad(
        Position{0.0, 0.0, 0.0}, Position{0.0, 0.0, 0.0},
        Position{1.0, 0.0, 0.0}, Position{0.0, 1.0, 0.0}
    ));
}

void testDegenerateQuadFilterFailsOpenForNonFinitePosition() {
    using Position = rendercore::BatchQuadPosition;
    auto const nan = std::numeric_limits<double>::quiet_NaN();
    assert(!rendercore::isDegenerateBatchQuad(
        Position{0.0, 0.0, 0.0}, Position{0.0, 0.0, 0.0},
        Position{1.0, 0.0, 0.0}, Position{nan, 1.0, 0.0}
    ));
}


void testDegenerateQuadFastClassifierFindsAlternateAtLastVertex() {
    using Position = rendercore::BatchQuadPosition;
    assert(rendercore::isDegenerateBatchQuad(
        Position{1.0, 2.0, 0.0}, Position{1.0, 2.0, 0.0},
        Position{1.0, 2.0, 0.0}, Position{4.0, 5.0, 0.0}
    ));
}

void testDegenerateQuadFastClassifierRejectsThirdUniquePosition() {
    using Position = rendercore::BatchQuadPosition;
    assert(!rendercore::isDegenerateBatchQuad(
        Position{0.0, 0.0, 0.0}, Position{1.0, 0.0, 0.0},
        Position{0.0, 1.0, 0.0}, Position{0.0, 0.0, 0.0}
    ));
}


void testCompactAtlasIndicesPreserveAtlasOrderAcrossFragmentedQuads() {
    std::vector<std::uint16_t> indices;
    auto const scan = rendercore::buildCollapsedQuadIndices(
        8,
        [](std::uint32_t q) { return (q & 1u) == 0; },
        [](std::uint32_t q, std::uint32_t element) {
            static constexpr std::uint16_t pattern[6] = {0, 1, 2, 3, 2, 1};
            return static_cast<std::uint16_t>(q * 4u + pattern[element]);
        },
        indices
    );
    assert(scan.visible == 4 && scan.hidden == 4);
    assert(indices.size() == 24);
    for (std::uint32_t kept = 0; kept < 4; ++kept) {
        std::uint32_t const sourceQuad = kept * 2u + 1u;
        std::uint16_t const base = static_cast<std::uint16_t>(sourceQuad * 4u);
        std::size_t const offset = static_cast<std::size_t>(kept) * 6u;
        assert(indices[offset + 0] == base + 0);
        assert(indices[offset + 1] == base + 1);
        assert(indices[offset + 2] == base + 2);
        assert(indices[offset + 3] == base + 3);
        assert(indices[offset + 4] == base + 2);
        assert(indices[offset + 5] == base + 1);
    }
    assert(rendercore::shouldUseCompactAtlasIndices(8, scan, indices.size()) == false);
}

void testCompactAtlasIndicesRequireMeaningfulRemovalAndLargeBatch() {
    std::vector<std::uint16_t> indices;
    auto const small = rendercore::buildCollapsedQuadIndices(
        255, [](std::uint32_t q) { return q < 64; },
        [](std::uint32_t q, std::uint32_t e) { return static_cast<std::uint16_t>(q * 4u + e); },
        indices
    );
    assert(!rendercore::shouldUseCompactAtlasIndices(255, small, indices.size()));

    auto const lowSavings = rendercore::buildCollapsedQuadIndices(
        512, [](std::uint32_t q) { return q < 100; },
        [](std::uint32_t q, std::uint32_t e) { return static_cast<std::uint16_t>(q * 4u + e); },
        indices
    );
    assert(!rendercore::shouldUseCompactAtlasIndices(512, lowSavings, indices.size()));

    auto const enough = rendercore::buildCollapsedQuadIndices(
        512, [](std::uint32_t q) { return q < 160; },
        [](std::uint32_t q, std::uint32_t e) { return static_cast<std::uint16_t>(q * 4u + e); },
        indices
    );
    assert(rendercore::shouldUseCompactAtlasIndices(512, enough, indices.size()));
}

void testCompactAtlasIndicesCanSkipFullyCollapsedBatch() {
    std::vector<std::uint16_t> indices;
    auto const scan = rendercore::buildCollapsedQuadIndices(
        512, [](std::uint32_t) { return true; },
        [](std::uint32_t q, std::uint32_t e) { return static_cast<std::uint16_t>(q * 4u + e); },
        indices
    );
    assert(scan.visible == 0 && scan.hidden == 512);
    assert(indices.empty());
    assert(rendercore::shouldUseCompactAtlasIndices(512, scan, indices.size()));
}


void testAtlasDirtyRangeTracksSingleQuadUpdate() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 512, 1024, 7};
    tracker.markFullUpload(identity);
    assert(tracker.synchronized());
    assert(tracker.noteQuadUpdate(identity, 19));
    auto const plan = tracker.planPartialUpload(identity);
    assert(plan.partial && plan.firstQuad == 19 && plan.quadCount == 1);
    tracker.completePartialUpload();
    assert(!tracker.hasPendingRange());
}

void testAtlasDirtyRangeMergesMultipleQuadUpdates() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 512, 1024, 7};
    tracker.markFullUpload(identity);
    assert(tracker.noteQuadUpdate(identity, 120));
    assert(tracker.noteQuadUpdate(identity, 124));
    assert(tracker.noteQuadUpdate(identity, 121));
    auto const plan = tracker.planPartialUpload(identity);
    assert(plan.partial && plan.firstQuad == 120 && plan.quadCount == 5);
}

void testAtlasDirtyRangeRejectsWideSpan() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 100, 128, 7};
    tracker.markFullUpload(identity);
    assert(tracker.noteQuadUpdate(identity, 0));
    assert(tracker.noteQuadUpdate(identity, 80));
    assert(!tracker.planPartialUpload(identity).partial);
}

void testAtlasDirtyRangeInvalidatesAfterStructuralMutation() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 512, 1024, 7};
    tracker.markFullUpload(identity);
    tracker.noteQuadUpdate(identity, 5);
    tracker.markStructuralMutation();
    assert(!tracker.synchronized());
    assert(!tracker.planPartialUpload(identity).partial);
    tracker.markFullUpload(identity);
    assert(tracker.synchronized());
}

void testAtlasDirtyRangeInvalidatesWhenStorageIdentityChanges() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 512, 1024, 7};
    tracker.markFullUpload(identity);
    auto changed = identity;
    changed.quadData = 20;
    assert(!tracker.noteQuadUpdate(changed, 5));
    assert(!tracker.planPartialUpload(changed).partial);
}

void testAtlasDirtyRangeRequiresSameGlContext() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 512, 1024, 7};
    tracker.markFullUpload(identity);
    tracker.noteQuadUpdate(identity, 5);
    auto changed = identity;
    changed.context = 99;
    assert(!tracker.planPartialUpload(changed).partial);
}

void testAtlasDirtyRangeRawPointerAccessPermanentlyDisablesPartialUpload() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 512, 1024, 7};
    tracker.markFullUpload(identity);
    tracker.markRawAccess();
    tracker.markFullUpload(identity);
    assert(tracker.rawAccessUnsafe());
    assert(!tracker.synchronized());
    assert(!tracker.noteQuadUpdate(identity, 5));
    assert(!tracker.planPartialUpload(identity).partial);
}

void testAtlasDirtyRangeRejectsOutOfBoundsUpdate() {
    rendercore::AtlasDirtyRangeTracker tracker;
    rendercore::AtlasBufferIdentity identity{1, 2, 3, 32, 64, 7};
    tracker.markFullUpload(identity);
    assert(!tracker.noteQuadUpdate(identity, 32));
    assert(!tracker.planPartialUpload(identity).partial);
}

void testQuadClipCullingRejectsAllFourOutsideSides() {
    using P = rendercore::QuadClipPosition;
    auto quad = [](double left, double bottom, double right, double top) {
        return std::array<P, 4>{{
            {left, top, 1.0}, {left, bottom, 1.0},
            {right, top, 1.0}, {right, bottom, 1.0}
        }};
    };
    assert(rendercore::isQuadFullyOutsideClip(quad(-2.0, -0.2, -1.5, 0.2)));
    assert(rendercore::isQuadFullyOutsideClip(quad(1.5, -0.2, 2.0, 0.2)));
    assert(rendercore::isQuadFullyOutsideClip(quad(-0.2, 1.5, 0.2, 2.0)));
    assert(rendercore::isQuadFullyOutsideClip(quad(-0.2, -2.0, 0.2, -1.5)));
}

void testQuadClipCullingKeepsIntersectingAndMarginGeometry() {
    using P = rendercore::QuadClipPosition;
    std::array<P, 4> crossing{{{-1.2, 0.2, 1}, {-1.2, -0.2, 1}, {-0.8, 0.2, 1}, {-0.8, -0.2, 1}}};
    std::array<P, 4> withinMargin{{{-1.015, 0.2, 1}, {-1.015, -0.2, 1}, {-1.01, 0.2, 1}, {-1.01, -0.2, 1}}};
    assert(!rendercore::isQuadFullyOutsideClip(crossing));
    assert(!rendercore::isQuadFullyOutsideClip(withinMargin));
}

void testQuadClipCullingFailsOpenForNonFiniteAndBehindEyeVertices() {
    using P = rendercore::QuadClipPosition;
    std::array<P, 4> outside{{{3, 0, 1}, {3, 0.2, 1}, {4, 0, 1}, {4, 0.2, 1}}};
    auto invalid = outside;
    invalid[2].x = std::numeric_limits<double>::quiet_NaN();
    auto behind = outside;
    behind[3].w = -1.0;
    assert(!rendercore::isQuadFullyOutsideClip(invalid));
    assert(!rendercore::isQuadFullyOutsideClip(behind));
}


void testGpuComputeGateAcceptsGles31WhenFunctionsArePresent() {
    auto const result = rendercore::evaluateGpuComputeSupport("OpenGL ES 3.1 V@123", true, false, true, false, false);
    assert(result.supported && result.major == 3 && result.minor == 1);
}

void testGpuComputeGateRejectsGles30() {
    assert(!rendercore::evaluateGpuComputeSupport("OpenGL ES 3.0 V@123", true, false, true, false, false).supported);
}

void testGpuComputeGateAcceptsDesktop43() {
    auto const result = rendercore::evaluateGpuComputeSupport("4.3.0 Vendor", false, true, true, false, false);
    assert(result.supported && result.major == 4 && result.minor == 3);
}

void testGpuComputeGateRejectsDesktop42() {
    assert(!rendercore::evaluateGpuComputeSupport("4.2.0 Vendor", false, true, true, false, false).supported);
}

void testGpuComputeGateRejectsMissingFunctionsAndUnsupportedPlatform() {
    assert(!rendercore::evaluateGpuComputeSupport("OpenGL ES 3.2", true, false, false, false, false).supported);
    assert(!rendercore::evaluateGpuComputeSupport("4.6", false, false, true, false, false).supported);
}

void testGpuComputeGateRejectsVaoAndTriangleStripBuilds() {
    assert(!rendercore::evaluateGpuComputeSupport("OpenGL ES 3.1", true, false, true, true, false).supported);
    assert(!rendercore::evaluateGpuComputeSupport("4.6", false, true, true, false, true).supported);
}
void testCleanSubtreeBatchDrawPathIsGameplayOnlyAndFailsOpen() {
    using rendercore::shouldUseCleanSubtreeBatchDrawPath;
    assert(shouldUseCleanSubtreeBatchDrawPath(true, false, false, true, false));
    assert(!shouldUseCleanSubtreeBatchDrawPath(false, false, false, true, false));
    assert(!shouldUseCleanSubtreeBatchDrawPath(true, true, false, true, false));
    assert(!shouldUseCleanSubtreeBatchDrawPath(true, false, true, true, false));
    assert(!shouldUseCleanSubtreeBatchDrawPath(true, false, false, false, false));
    assert(!shouldUseCleanSubtreeBatchDrawPath(true, false, false, true, true));
}

void testCleanBatchSubtreeFastPathSkipsVerifiedBranchesAndFailsOpen() {
    using rendercore::shouldSkipCleanBatchSubtreeTransform;
    assert(shouldSkipCleanBatchSubtreeTransform(true, true, true, false, false, false, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(false, true, true, false, false, false, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(true, false, true, false, false, false, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(true, true, false, false, false, false, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(true, true, true, true, false, false, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(true, true, true, false, true, false, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(true, true, true, false, false, true, false));
    assert(!shouldSkipCleanBatchSubtreeTransform(true, true, true, false, false, false, true));
}

void testStatelessCleanBatchLeafFastPathUsesLiveDirtyFlags() {
    using rendercore::shouldSkipStatelessCleanBatchLeafTransform;
    assert(shouldSkipStatelessCleanBatchLeafTransform(true, false, false, false, false));
    assert(!shouldSkipStatelessCleanBatchLeafTransform(false, false, false, false, false));
    assert(!shouldSkipStatelessCleanBatchLeafTransform(true, true, false, false, false));
    assert(!shouldSkipStatelessCleanBatchLeafTransform(true, false, true, false, false));
    assert(!shouldSkipStatelessCleanBatchLeafTransform(true, false, false, true, false));
    assert(!shouldSkipStatelessCleanBatchLeafTransform(true, false, false, false, true));
}

void testCleanBatchLeafFastPathSkipsVerifiedCleanLeaf() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, true, false, false, false, false, false) == true);
}

void testCleanBatchLeafFastPathStaysNativeWhenDisabled() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(false, true, true, false, false, false, false, false) == false);
}

void testCleanBatchLeafFastPathRequiresCleanSubtreeTracker() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, false, true, false, false, false, false, false) == false);
}

void testCleanBatchLeafFastPathRequiresBatchMembership() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, false, false, false, false, false, false) == false);
}

void testCleanBatchLeafFastPathDoesNotSkipDuringPriming() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, true, true, false, false, false, false) == false);
}

void testCleanBatchLeafFastPathDoesNotSkipForcedTraversal() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, true, false, true, false, false, false) == false);
}

void testCleanBatchLeafFastPathDoesNotSkipDirtySprite() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, true, false, false, true, false, false) == false);
}

void testCleanBatchLeafFastPathDoesNotSkipRecursiveDirtySprite() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, true, false, false, false, true, false) == false);
}

void testCleanBatchLeafFastPathDoesNotSkipSpriteWithChildren() {
    assert(rendercore::shouldSkipCleanBatchLeafTransform(true, true, true, false, false, false, false, true) == false);
}

void testParticleCullDiagnosticsIdentifiesDominantReason() {
    rendercore::ParticleCullDiagnostics diagnostics;
    diagnostics.record(rendercore::ParticleCullReason::Culled);
    diagnostics.record(rendercore::ParticleCullReason::Batched);
    diagnostics.record(rendercore::ParticleCullReason::Batched);
    diagnostics.record(rendercore::ParticleCullReason::VisibleEarlyExit);
    assert(diagnostics.total() == 4);
    assert(diagnostics.dominantReason() == rendercore::ParticleCullReason::Batched);
    assert(diagnostics.dominantCount() == 2);
    assert(std::string_view(rendercore::particleCullReasonName(diagnostics.dominantReason())) == "BATCHED");
    diagnostics.reset();
    assert(diagnostics.total() == 0);
    assert(diagnostics.dominantReason() == rendercore::ParticleCullReason::Count);
}

} // namespace

void testActionListGateSkipsEmptyMoveActions() {
    assert(!rendercore::shouldProcessMoveActions(0, 0));
}
void testActionListGateKeepsRegisteredMoveActions() {
    assert(rendercore::shouldProcessMoveActions(1, 0));
    assert(rendercore::shouldProcessMoveActions(0, 1));
}
void testActionListGateSkipsEmptyRotationActions() {
    assert(!rendercore::shouldProcessRotationActions(0, 0, 0));
}
void testActionListGateKeepsRegisteredRotationActions() {
    assert(rendercore::shouldProcessRotationActions(1, 0, 0));
    assert(rendercore::shouldProcessRotationActions(0, 1, 0));
    assert(rendercore::shouldProcessRotationActions(0, 0, 1));
}
void testActionListGateSkipsEmptyFollowActions() {
    assert(!rendercore::shouldProcessFollowActions(0));
}
void testActionListGateKeepsRegisteredFollowActions() {
    assert(rendercore::shouldProcessFollowActions(1));
}

void testDynamicMoveDeltaIdentityDoesNotMove() {
    rendercore::DynamicMoveDelta delta;
    assert(rendercore::calculateDynamicMoveDelta(0.f, 0.f, 0.f, 3.f, -2.f, delta));
    assert(std::fabs(delta.x) < 0.0001f);
    assert(std::fabs(delta.y) < 0.0001f);
}
void testDynamicMoveDeltaUsesNegativeRotationOffset() {
    rendercore::DynamicMoveDelta delta;
    assert(rendercore::calculateDynamicMoveDelta(90.f, 0.f, 0.f, 2.f, 0.f, delta));
    assert(std::fabs(delta.x + 2.f) < 0.0002f);
    assert(std::fabs(delta.y + 2.f) < 0.0002f);
}
void testDynamicMoveDeltaAppliesPerAxisScaleAfterRotation() {
    rendercore::DynamicMoveDelta delta;
    assert(rendercore::calculateDynamicMoveDelta(90.f, 0.5f, -0.5f, 2.f, 0.f, delta));
    assert(std::fabs(delta.x + 2.f) < 0.0002f);
    assert(std::fabs(delta.y + 1.f) < 0.0002f);
}
void testDynamicMoveDeltaRejectsNonFiniteInputs() {
    rendercore::DynamicMoveDelta delta;
    auto const nan = std::numeric_limits<float>::quiet_NaN();
    assert(!rendercore::calculateDynamicMoveDelta(nan, 0.f, 0.f, 1.f, 1.f, delta));
    assert(!rendercore::calculateDynamicMoveDelta(0.f, 0.f, 0.f, nan, 1.f, delta));
}
void testCustomMoveApplyGatePreservesForcedZeroDelta() {
    assert(!rendercore::shouldApplyMoveDelta(0.0, 0.0, false));
    assert(rendercore::shouldApplyMoveDelta(0.0, 0.0, true));
    assert(rendercore::shouldApplyMoveDelta(1.0, 0.0, false));
    assert(rendercore::shouldApplyMoveDelta(0.0, -1.0, false));
}
void testCustomRotationGateRejectsMixedActionsAndStaleCommands() {
    assert(rendercore::canProcessIsolatedRotation(true, true, true, true, true, true, true, true));
    assert(!rendercore::canProcessIsolatedRotation(false, true, true, true, true, true, true, true));
    assert(!rendercore::canProcessIsolatedRotation(true, true, true, true, true, true, true, false));
    assert(rendercore::shouldProcessRotationCommand(7, 7, false));
    assert(!rendercore::shouldProcessRotationCommand(6, 7, false));
    assert(!rendercore::shouldProcessRotationCommand(7, 7, true));
}

rendercore::ExactOverlapQuadSample makeExactOverlapQuad(std::uintptr_t batch, std::uintptr_t atlas, std::uint32_t order) {
    rendercore::ExactOverlapQuadSample sample{};
    sample.batchIdentity = batch; sample.atlasIdentity = atlas; sample.drawOrder = order;
    sample.perimeter = {{{0.f,1.f,0.f},{0.f,0.f,0.f},{1.f,0.f,0.f},{1.f,1.f,0.f}}};
    sample.vertexAlphaOpaque = true;
    return sample;
}

void testExactOverlapFindsOnlyLaterIdenticalGeometry() {
    auto first = makeExactOverlapQuad(1,2,4); auto second = makeExactOverlapQuad(1,2,9);
    std::reverse(second.perimeter.begin(), second.perimeter.end());
    std::vector<rendercore::ExactOverlapQuadSample> samples{first,second};
    auto const report = rendercore::analyzeExactOverlapQuads(samples);
    assert(report.scannedQuads==2 && report.validQuads==2 && report.duplicateGroups==1);
    assert(report.geometryHiddenQuads==1 && report.safeHiddenQuads==0);
    assert(report.blockedTextureAlpha==1);
}

void testExactOverlapSeparatesDifferentBatches() {
    std::vector<rendercore::ExactOverlapQuadSample> samples{makeExactOverlapQuad(1,3,1),makeExactOverlapQuad(2,3,2)};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.duplicateGroups==0 && report.geometryHiddenQuads==0);
}

void testExactOverlapSeparatesDifferentAtlases() {
    std::vector<rendercore::ExactOverlapQuadSample> samples{makeExactOverlapQuad(1,3,1),makeExactOverlapQuad(1,4,2)};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.duplicateGroups==0);
}

void testExactOverlapRequiresBitExactCoordinates() {
    auto first=makeExactOverlapQuad(1,3,1); auto second=makeExactOverlapQuad(1,3,2);
    second.perimeter[2].x=std::nextafter(1.f,2.f);
    std::vector<rendercore::ExactOverlapQuadSample> samples{first,second};
    assert(rendercore::analyzeExactOverlapQuads(samples).duplicateGroups==0);
}

void testExactOverlapRejectsDegenerateAndNonConvexGeometry() {
    auto degenerate=makeExactOverlapQuad(1,3,1); degenerate.perimeter[3]=degenerate.perimeter[2];
    auto nonConvex=makeExactOverlapQuad(1,3,2);
    nonConvex.perimeter={{{0.f,1.f,0.f},{0.f,0.f,0.f},{0.25f,0.25f,0.f},{1.f,1.f,0.f}}};
    std::vector<rendercore::ExactOverlapQuadSample> samples{degenerate,nonConvex};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.validQuads==0 && report.rejectedGeometry==2);
}

void testExactOverlapRejectsNonFiniteGeometry() {
    auto invalid=makeExactOverlapQuad(1,3,1); invalid.perimeter[2].x=std::numeric_limits<float>::quiet_NaN();
    std::vector<rendercore::ExactOverlapQuadSample> samples{invalid};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.validQuads==0 && report.rejectedGeometry==1);
}

void testExactOverlapProvesOnlyWhenEveryRenderConditionIsKnown() {
    auto first=makeExactOverlapQuad(1,3,1); auto second=makeExactOverlapQuad(1,3,2);
    for(auto* item : {&first,&second}) { item->textureAlphaKnownOpaque=true; item->shaderBlendKnownOpaque=true; item->clipStateKnownEquivalent=true; item->stableForFrame=true; }
    std::vector<rendercore::ExactOverlapQuadSample> samples{first,second};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.geometryHiddenQuads==1 && report.safeHiddenQuads==1);
}

void testExactOverlapRejectsTranslucentVertexAlpha() {
    auto first=makeExactOverlapQuad(1,3,1); auto second=makeExactOverlapQuad(1,3,2); second.vertexAlphaOpaque=false;
    std::vector<rendercore::ExactOverlapQuadSample> samples{first,second};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.geometryHiddenQuads==1 && report.safeHiddenQuads==0 && report.blockedVertexAlpha==1);
}

void testExactOverlapRejectsAmbiguousAtlasOrder() {
    std::vector<rendercore::ExactOverlapQuadSample> samples{makeExactOverlapQuad(1,3,7),makeExactOverlapQuad(1,3,7)};
    auto const report=rendercore::analyzeExactOverlapQuads(samples);
    assert(report.duplicateGroups==1 && report.ambiguousOrderGroups==1 && report.geometryHiddenQuads==0);
}


std::vector<std::uint8_t> makeTextureOpacityImage(std::uint32_t w,std::uint32_t h,std::size_t stride=0) {
    if(!stride) stride=static_cast<std::size_t>(w)*4;
    std::vector<std::uint8_t> pixels(stride*h,0);
    for(std::uint32_t y=0;y<h;++y) for(std::uint32_t x=0;x<w;++x)
        pixels[static_cast<std::size_t>(y)*stride+x*4+3]=255;
    return pixels;
}
rendercore::TextureOpacitySamplingState safeTextureOpacitySampling() { return {true,true,true}; }
void testTextureOpacityProofAcceptsOpaqueRegion() {
    auto p=makeTextureOpacityImage(16,16); rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64)); assert(proof.valid());
    assert(proof.regionOpaque({0.25f,0.75f,0.25f,0.75f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofRejectsTransparentTexel() {
    auto p=makeTextureOpacityImage(16,16); p[(8*16+8)*4+3]=0; rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64));
    assert(!proof.regionOpaque({0.25f,0.75f,0.25f,0.75f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofIncludesLinearFilterGuard() {
    auto p=makeTextureOpacityImage(16,16); p[(4*16+3)*4+3]=128; rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64));
    assert(!proof.regionOpaque({0.25f,0.5f,0.25f,0.5f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofHonorsRowStride() {
    constexpr std::size_t stride=16*4+16; auto p=makeTextureOpacityImage(16,16,stride);
    rendercore::TextureOpacityProof proof; assert(proof.buildRGBA8(p.data(),p.size(),16,16,stride));
    assert(proof.regionOpaque({0.25f,0.75f,0.25f,0.75f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofRejectsUnknownSamplingState() {
    auto p=makeTextureOpacityImage(16,16); rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64));
    assert(!proof.regionOpaque({0.25f,0.75f,0.25f,0.75f},{false,true,true}));
    assert(!proof.regionOpaque({0.25f,0.75f,0.25f,0.75f},{true,false,true}));
    assert(!proof.regionOpaque({0.25f,0.75f,0.25f,0.75f},{true,true,false}));
}
void testTextureOpacityProofRejectsInvalidUvBounds() {
    auto p=makeTextureOpacityImage(16,16); rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64));
    assert(!proof.regionOpaque({-0.1f,0.5f,0.25f,0.75f},safeTextureOpacitySampling()));
    assert(!proof.regionOpaque({0.7f,0.5f,0.25f,0.75f},safeTextureOpacitySampling()));
    assert(!proof.regionOpaque({0.25f,std::numeric_limits<float>::infinity(),0.25f,0.75f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofRejectsShortBuffer() {
    auto p=makeTextureOpacityImage(16,16); rendercore::TextureOpacityProof proof;
    assert(!proof.buildRGBA8(p.data(),p.size()-1,16,16,64)); assert(!proof.valid());
}
void testTextureOpacityProofRejectsMixedAlphaTile() {
    auto p=makeTextureOpacityImage(16,16); p[(1*16+1)*4+3]=0; rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64));
    assert(!proof.regionOpaque({0.25f,0.3f,0.25f,0.3f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofRejectsOversizedTileGrid() {
    std::uint8_t single=255; rendercore::TextureOpacityProof proof;
    assert(!proof.buildRGBA8(&single,std::numeric_limits<std::size_t>::max(),8192,8192,8192u*4u));
    assert(!proof.valid());
}
void testTextureOpacityProofClampsGuardAtTextureEdge() {
    auto p=makeTextureOpacityImage(16,16); rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64));
    assert(proof.regionOpaque({0.f,0.5f,0.f,0.5f},safeTextureOpacitySampling()));
}
void testTextureOpacityProofResetInvalidatesMask() {
    auto p=makeTextureOpacityImage(16,16); rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(p.data(),p.size(),16,16,64)); proof.reset(); assert(!proof.valid());
    assert(!proof.regionOpaque({0.1f,0.9f,0.1f,0.9f},safeTextureOpacitySampling()));
}


rendercore::TextureOpacityProof makeRegistryOpaqueProof() {
    auto pixels=makeTextureOpacityImage(8,8); rendercore::TextureOpacityProof proof;
    assert(proof.buildRGBA8(pixels.data(),pixels.size(),8,8,32)); return proof;
}
rendercore::TextureOpacityIdentity makeTextureOpacityIdentity(std::uint32_t n) {
    return {static_cast<std::uintptr_t>(0x1000u+n),100u+n,200u+n,8u,8u,1u};
}
void testTextureOpacityRegistryMatchesExactIdentity() {
    rendercore::TextureOpacityRegistry r; auto k=makeTextureOpacityIdentity(1);
    assert(r.store(k,makeRegistryOpaqueProof())); assert(r.size()==1); auto p=r.find(k); assert(p&&p->valid());
}
void testTextureOpacityRegistryRejectsReusedObjectAddress() {
    rendercore::TextureOpacityRegistry r; auto k=makeTextureOpacityIdentity(2);
    assert(r.store(k,makeRegistryOpaqueProof())); auto n=k; ++n.objectId;
    assert(r.find(k)); assert(r.find(n)==nullptr);
}
void testTextureOpacityRegistryRejectsReusedGlName() {
    rendercore::TextureOpacityRegistry r; auto k=makeTextureOpacityIdentity(3);
    assert(r.store(k,makeRegistryOpaqueProof())); auto n=k; ++n.textureName;
    assert(r.find(n)==nullptr);
}
void testTextureOpacityRegistryRejectsChangedDimensionsAndFormat() {
    rendercore::TextureOpacityRegistry r; auto k=makeTextureOpacityIdentity(4);
    assert(r.store(k,makeRegistryOpaqueProof())); auto n=k; ++n.width; assert(r.find(n)==nullptr);
    n=k; ++n.pixelFormat; assert(r.find(n)==nullptr);
}
void testTextureOpacityRegistryInvalidatesBeforeTextureReinitialization() {
    rendercore::TextureOpacityRegistry r; auto k=makeTextureOpacityIdentity(5);
    assert(r.store(k,makeRegistryOpaqueProof())); r.invalidate(k.objectAddress,k.objectId);
    assert(r.size()==0&&r.find(k)==nullptr);
}
void testTextureOpacityRegistryEvictsLeastRecentlyUsedWithoutRetainingObjects() {
    rendercore::TextureOpacityRegistry r;
    for(std::uint32_t i=1;i<=rendercore::TextureOpacityRegistry::kCapacity;++i)
        assert(r.store(makeTextureOpacityIdentity(i),makeRegistryOpaqueProof()));
    auto hot=makeTextureOpacityIdentity(1); assert(r.find(hot));
    auto extra=makeTextureOpacityIdentity(static_cast<std::uint32_t>(rendercore::TextureOpacityRegistry::kCapacity+1));
    assert(r.store(extra,makeRegistryOpaqueProof())); assert(r.find(hot));
    assert(r.find(makeTextureOpacityIdentity(2))==nullptr); assert(r.find(extra));
    assert(r.size()==rendercore::TextureOpacityRegistry::kCapacity);
}
void testTextureOpacityRegistryRejectsIncompleteIdentity() {
    rendercore::TextureOpacityRegistry r; auto k=makeTextureOpacityIdentity(6);
    k.objectId=0; assert(!r.store(k,makeRegistryOpaqueProof()));
    k=makeTextureOpacityIdentity(6); k.textureName=0; assert(!r.store(k,makeRegistryOpaqueProof()));
    assert(r.size()==0);
}
void testTextureOpacitySourceRequiresRgbaAlpha8AndExactDimensions() {
    rendercore::TextureOpacitySourceInfo s{16,16,16,16,8,true,true,true,1.f,1.f};
    assert(rendercore::isEligibleRgba8TextureSource(s)); s.hasAlpha=false; assert(!rendercore::isEligibleRgba8TextureSource(s));
    s.hasAlpha=true;s.bitsPerComponent=4;assert(!rendercore::isEligibleRgba8TextureSource(s));
    s.bitsPerComponent=8;s.rgba8888=false;assert(!rendercore::isEligibleRgba8TextureSource(s));
    s.rgba8888=true;s.textureWidth=32;assert(!rendercore::isEligibleRgba8TextureSource(s));
}
void testTextureOpacitySourceRejectsPaddedUvRangesAndMissingData() {
    rendercore::TextureOpacitySourceInfo s{16,16,16,16,8,true,true,true,0.5f,1.f};
    assert(!rendercore::isEligibleRgba8TextureSource(s));s.maxS=1.f;s.maxT=0.75f;
    assert(!rendercore::isEligibleRgba8TextureSource(s));s.maxT=1.f;s.dataAvailable=false;
    assert(!rendercore::isEligibleRgba8TextureSource(s));
}
void testTextureOpacitySourceByteCountChecksOverflow() {
    std::size_t b=0;assert(rendercore::checkedRgba8ByteCount(16,16,b));assert(b==1024);
    assert(!rendercore::checkedRgba8ByteCount(0,16,b));
    assert(!rendercore::checkedRgba8ByteCount(std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::uint32_t>::max(),b));
}
void testTextureOpacitySamplerAcceptsLinearClampWithoutMipmaps() {
    rendercore::TextureOpacitySamplerParameters p{false,0x2601,0x2601,0x812F,0x812F,false,false,false,false,0.f};
    auto s=rendercore::classifyTextureOpacitySampler(p);
    assert(s.mipmapsKnownDisabled&&s.wrapClampToEdgeKnown&&s.filterFootprintKnownWithinOneTexel);
}
void testTextureOpacitySamplerRejectsMipmapsAndMipmapFilters() {
    rendercore::TextureOpacitySamplerParameters p{true,0x2601,0x2601,0x812F,0x812F,false,false,false,false,0.f};
    assert(!rendercore::classifyTextureOpacitySampler(p).mipmapsKnownDisabled);
    p.hasMipmaps=false;p.minFilter=0x2703;auto s=rendercore::classifyTextureOpacitySampler(p);
    assert(!s.mipmapsKnownDisabled&&!s.filterFootprintKnownWithinOneTexel);
}
void testTextureOpacitySamplerRejectsNonClampWrapping() {
    rendercore::TextureOpacitySamplerParameters p{false,0x2600,0x2600,0x2901,0x812F,false,false,false,false,0.f};
    assert(!rendercore::classifyTextureOpacitySampler(p).wrapClampToEdgeKnown);
}
void testTextureOpacitySamplerRejectsUnknownFilters() {
    rendercore::TextureOpacitySamplerParameters p{false,0x2601,0x2600,0x812F,0x812F,false,false,false,false,0.f};
    assert(rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
    p.magFilter=0x2602;assert(!rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
}
void testTextureOpacitySamplerRejectsBoundSamplerObjects() {
    rendercore::TextureOpacitySamplerParameters p{false,0x2601,0x2601,0x812F,0x812F,true,true,false,false,0.f};
    assert(!rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
    p.samplerObjectBound=false;assert(rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
}
void testTextureOpacitySamplerRejectsUnknownOrEnabledAnisotropy() {
    rendercore::TextureOpacitySamplerParameters p{false,0x2601,0x2601,0x812F,0x812F,false,false,true,false,1.f};
    assert(!rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
    p.anisotropyValueKnown=true;assert(rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
    p.anisotropy=2.f;assert(!rendercore::classifyTextureOpacitySampler(p).filterFootprintKnownWithinOneTexel);
}

void testExactOverlapShaderBlendAcceptsCanonicalStraightAlpha() {
 rendercore::ExactOverlapShaderBlendParameters p{};p.queryComplete=true;p.currentProgram=p.nodeProgram=p.stockProgram=7;
 p.colorWriteMask={true,true,true,true};p.blendingEnabled=true;
 p.sourceRgb=p.sourceAlpha=rendercore::exactOverlapGl::kSrcAlpha;
 p.destinationRgb=p.destinationAlpha=rendercore::exactOverlapGl::kOneMinusSrcAlpha;
 p.equationRgb=p.equationAlpha=rendercore::exactOverlapGl::kFuncAdd;
 assert(rendercore::provesExactOverlapOpaqueOutput(p));
}
void testExactOverlapShaderBlendAcceptsPremultipliedAlpha() {
 rendercore::ExactOverlapShaderBlendParameters p{};p.queryComplete=true;p.currentProgram=p.nodeProgram=p.stockProgram=9;
 p.colorWriteMask={true,true,true,true};p.blendingEnabled=true;
 p.sourceRgb=p.sourceAlpha=rendercore::exactOverlapGl::kOne;
 p.destinationRgb=p.destinationAlpha=rendercore::exactOverlapGl::kOneMinusSrcAlpha;
 p.equationRgb=p.equationAlpha=rendercore::exactOverlapGl::kFuncAdd;
 assert(rendercore::provesExactOverlapOpaqueOutput(p));
}
void testExactOverlapShaderBlendAcceptsBlendDisabled() {
 rendercore::ExactOverlapShaderBlendParameters p{};p.queryComplete=true;p.currentProgram=p.nodeProgram=p.stockProgram=3;
 p.colorWriteMask={true,true,true,true};p.blendingEnabled=false;
 assert(rendercore::provesExactOverlapOpaqueOutput(p));
}
void testExactOverlapShaderBlendRejectsNonCanonicalProgram() {
 rendercore::ExactOverlapShaderBlendParameters p{};p.queryComplete=true;p.currentProgram=p.nodeProgram=4;p.stockProgram=5;
 p.colorWriteMask={true,true,true,true};assert(!rendercore::provesExactOverlapOpaqueOutput(p));
 p.nodeProgram=p.stockProgram;assert(!rendercore::provesExactOverlapOpaqueOutput(p));
}
void testExactOverlapShaderBlendRejectsMaskedChannels() {
 rendercore::ExactOverlapShaderBlendParameters p{};p.queryComplete=true;p.currentProgram=p.nodeProgram=p.stockProgram=7;
 p.colorWriteMask={true,true,true,false};p.blendingEnabled=false;
 assert(!rendercore::provesExactOverlapOpaqueOutput(p));
}
void testExactOverlapShaderBlendRejectsUnknownFactorsAndEquations() {
 rendercore::ExactOverlapShaderBlendParameters p{};p.queryComplete=true;p.currentProgram=p.nodeProgram=p.stockProgram=7;
 p.colorWriteMask={true,true,true,true};p.blendingEnabled=true;
 p.sourceRgb=p.sourceAlpha=rendercore::exactOverlapGl::kSrcAlpha;
 p.destinationRgb=p.destinationAlpha=rendercore::exactOverlapGl::kOneMinusSrcAlpha;
 p.equationRgb=p.equationAlpha=rendercore::exactOverlapGl::kFuncAdd;
 assert(rendercore::provesExactOverlapOpaqueOutput(p));
 p.destinationAlpha=0x0304;assert(!rendercore::provesExactOverlapOpaqueOutput(p));
 p.destinationAlpha=rendercore::exactOverlapGl::kOneMinusSrcAlpha;p.equationRgb=0x800A;
 assert(!rendercore::provesExactOverlapOpaqueOutput(p));
 p.equationRgb=rendercore::exactOverlapGl::kFuncAdd;p.queryComplete=false;
 assert(!rendercore::provesExactOverlapOpaqueOutput(p));
}
void testExactOverlapClipAcceptsOnlyKnownUnclipped2DState() {
 rendercore::ExactOverlapClipParameters p{};p.queryComplete=true;p.ancestorGridKnownAbsent=true;
 p.stencilEnabled=p.scissorEnabled=p.depthEnabled=false;
 p.sampleAlphaToCoverageEnabled=p.sampleCoverageEnabled=false;p.alphaTestEnabled=p.colorLogicOpEnabled=false;
 assert(rendercore::provesExactOverlapClipEquivalent(p));
}
void testExactOverlapClipRejectsEveryUnknownOrActiveBarrier() {
 rendercore::ExactOverlapClipParameters p{};p.queryComplete=true;p.ancestorGridKnownAbsent=true;
 p.stencilEnabled=p.scissorEnabled=p.depthEnabled=false;p.sampleAlphaToCoverageEnabled=p.sampleCoverageEnabled=false;
 p.alphaTestEnabled=p.colorLogicOpEnabled=false;assert(rendercore::provesExactOverlapClipEquivalent(p));
 p.ancestorGridKnownAbsent=false;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.ancestorGridKnownAbsent=true;p.stencilEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.stencilEnabled=false;p.scissorEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.scissorEnabled=false;p.depthEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.depthEnabled=false;p.sampleAlphaToCoverageEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.sampleAlphaToCoverageEnabled=false;p.sampleCoverageEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.sampleCoverageEnabled=false;p.alphaTestEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.alphaTestEnabled=false;p.colorLogicOpEnabled=true;assert(!rendercore::provesExactOverlapClipEquivalent(p));
 p.colorLogicOpEnabled=false;p.queryComplete=false;assert(!rendercore::provesExactOverlapClipEquivalent(p));
}
rendercore::ExactOverlapBatchIdentity exactOverlapTestIdentity() {
 rendercore::ExactOverlapBatchIdentity id{};id.contextIdentity=1;id.batchAddress=2;id.batchObjectId=3;
 id.atlasAddress=4;id.atlasObjectId=5;id.textureAddress=6;id.textureObjectId=7;id.textureName=8;
 id.quadDataAddress=9;id.indexDataAddress=10;id.totalQuads=16;id.atlasCapacity=32;
 id.vertexVbo=11;id.indexVbo=12;return id;
}
void testExactOverlapBatchStateRegistryRequiresExactIdentityAndFrame() {
 rendercore::ExactOverlapBatchStateRegistry registry;rendercore::ExactOverlapBatchStateSnapshot s{};
 s.identity=exactOverlapTestIdentity();s.frameSerial=55;
 s.shaderBlendKnownOpaque=s.clipStateKnownEquivalent=s.stableForFrame=true;assert(registry.record(s));
 auto p=registry.find(s.identity,55);assert(p.shaderBlendKnownOpaque&&p.clipStateKnownEquivalent&&p.stableForFrame);
 assert(!registry.find(s.identity,56).stableForFrame);auto changed=s.identity;changed.batchObjectId++;
 assert(!registry.find(changed,55).shaderBlendKnownOpaque);changed=s.identity;changed.indexVbo++;
 assert(!registry.find(changed,55).stableForFrame);
}
void testExactOverlapBatchStateRegistryRejectsRepeatedDrawInOneFrame() {
 rendercore::ExactOverlapBatchStateRegistry registry;rendercore::ExactOverlapBatchStateSnapshot s{};
 s.identity=exactOverlapTestIdentity();s.frameSerial=77;
 s.shaderBlendKnownOpaque=s.clipStateKnownEquivalent=s.stableForFrame=true;
 assert(registry.record(s));assert(!registry.record(s));auto p=registry.find(s.identity,77);
 assert(!p.shaderBlendKnownOpaque&&!p.clipStateKnownEquivalent&&!p.stableForFrame);
}
void testExactOverlapBatchStateRegistryRejectsInvalidAndClearedSnapshots() {
 rendercore::ExactOverlapBatchStateRegistry registry;rendercore::ExactOverlapBatchStateSnapshot s{};
 s.identity=exactOverlapTestIdentity();s.frameSerial=1;s.stableForFrame=true;assert(registry.record(s));
 registry.clear();assert(!registry.find(s.identity,1).stableForFrame);s.frameSerial=0;assert(!registry.record(s));
 s.frameSerial=2;s.identity.indexDataAddress=0;assert(!registry.record(s));
}


void testSceneResolutionDisabledRestoresNativeScale() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.requestedPercent = 75;
    assert(controller.update(input) == 75);
    input.enabled = false;
    assert(controller.update(input) == 100);
}

void testSceneResolutionFixedScaleAndBounds() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.adaptive = false;
    input.requestedPercent = 20;
    assert(controller.update(input) == 20);
    input.requestedPercent = 0;
    assert(controller.update(input) == 20);
    input.requestedPercent = 88;
    assert(controller.update(input) == 88);
}

void testSceneResolutionStepsDownOnlyAfterSustainedPressure() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.adaptive = true;
    input.requestedPercent = 80;
    input.minimumPercent = 50;
    input.frameBudgetHz = 60.0;
    input.frameMilliseconds = 24.0;
    assert(controller.update(input) == 80);
    assert(controller.update(input) == 80);
    assert(controller.update(input) == 80);
    assert(controller.update(input) == 70);
}

void testSceneResolutionCooldownPreventsRepeatedAllocationSteps() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.requestedPercent = 80;
    input.frameBudgetHz = 60.0;
    input.frameMilliseconds = 24.0;
    controller.update(input);
    controller.update(input);
    controller.update(input);
    assert(controller.update(input) == 70);
    for (int i = 0; i < 12; ++i) assert(controller.update(input) == 70);
    assert(controller.update(input) == 70);
    assert(controller.update(input) == 70);
    assert(controller.update(input) == 60);
}

void testSceneResolutionRecoversMoreSlowlyThanItDrops() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.requestedPercent = 80;
    input.minimumPercent = 50;
    input.frameBudgetHz = 60.0;
    input.frameMilliseconds = 24.0;
    controller.update(input);
    controller.update(input);
    controller.update(input);
    assert(controller.update(input) == 70);
    input.frameMilliseconds = 12.0;
    for (int i = 0; i < 150; ++i) controller.update(input);
    assert(controller.percent() == 75);
}

void testSceneResolutionIgnoresInvalidTimingSamples() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.requestedPercent = 80;
    assert(controller.update(input) == 80);
    input.frameBudgetHz = 0.0;
    input.frameMilliseconds = 250.0;
    for (int i = 0; i < 20; ++i) assert(controller.update(input) == 80);
}

void testSceneResolutionAdaptiveOffUsesRequestedScaleImmediately() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.adaptive = false;
    input.requestedPercent = 80;
    assert(controller.update(input) == 80);
    input.requestedPercent = 65;
    assert(controller.update(input) == 65);
}

void testSceneResolutionNeverDropsBelowFloorOrAboveRequest() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.requestedPercent = 55;
    input.minimumPercent = 50;
    input.frameBudgetHz = 60.0;
    input.frameMilliseconds = 40.0;
    assert(controller.update(input) == 55);
    assert(controller.update(input) == 55);
    assert(controller.update(input) == 55);
    assert(controller.update(input) == 50);
    for (int i = 0; i < 100; ++i) assert(controller.update(input) >= 50);
}

void testSceneResolutionAdaptiveCanReachTwentyPercentFloor() {
    rendercore::SceneResolutionController controller;
    rendercore::SceneResolutionInput input{};
    input.enabled = true;
    input.adaptive = true;
    input.requestedPercent = 80;
    input.minimumPercent = 20;
    input.frameBudgetHz = 60.0;
    input.frameMilliseconds = 40.0;

    assert(controller.update(input) == 80);
    for (int i = 0; i < 240; ++i) {
        controller.update(input);
    }
    assert(controller.percent() == 20);
    for (int i = 0; i < 80; ++i) {
        controller.update(input);
        assert(controller.percent() == 20);
    }
}


void testPhase3DenseGlowKeepsLargestOnly() {
    std::vector<rendercore::Phase3GlowSample> samples{
        {0.0, 0.0, 100.0}, {1.0, 1.0, 80.0},
        {3.0, 2.0, 60.0}, {4.0, 3.0, 40.0}
    };
    auto const mask = rendercore::phase3DenseGlowSuppressionMask(samples, 15.0, 4);
    assert(mask.size() == 4 && !mask[0] && mask[1] && mask[2] && mask[3]);
}
void testPhase3DenseGlowFailsOpenForSparseAndInvalidSamples() {
    std::vector<rendercore::Phase3GlowSample> sparse{
        {0.0, 0.0, 10.0}, {1.0, 0.0, 9.0}, {2.0, 0.0, 8.0}
    };
    auto const sparseMask = rendercore::phase3DenseGlowSuppressionMask(sparse);
    for (bool value : sparseMask) assert(!value);
    std::vector<rendercore::Phase3GlowSample> invalid{
        {0.0, 0.0, 10.0}, {1.0, 0.0, 9.0}, {2.0, 0.0, 8.0},
        {std::numeric_limits<double>::quiet_NaN(), 0.0, 7.0}
    };
    auto const invalidMask = rendercore::phase3DenseGlowSuppressionMask(invalid);
    for (bool value : invalidMask) assert(!value);
    std::vector<rendercore::Phase3GlowSample> separated{
        {0.0, 0.0, 10.0}, {30.0, 0.0, 9.0}, {60.0, 0.0, 8.0}, {90.0, 0.0, 7.0}
    };
    auto const separatedMask = rendercore::phase3DenseGlowSuppressionMask(separated);
    for (bool value : separatedMask) assert(!value);
}
void testPhase3AreaThrottleCombinesDeltaAndResets() {
    rendercore::Phase3AreaThrottle throttle;
    float combined = 0.f;
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xA1u));
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xA1u));
    assert(!throttle.shouldDefer(0, 0.02f, 30.f, combined, 0xA1u));
    assert(combined >= 0.039f);
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xA1u));
    assert(combined == 0.01f);
}
void testPhase3AreaThrottleSeparatesEffectContexts() {
    rendercore::Phase3AreaThrottle throttle;
    float combined = 0.f;
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xA1u));
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xA1u));

    // A changed set must not inherit the previous set's accumulated delta.
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xB2u));
    assert(!throttle.shouldDefer(0, 0.03f, 30.f, combined, 0xB2u));
    assert(combined >= 0.039f && combined <= 0.041f);

    throttle.reset(0);
    assert(throttle.shouldDefer(0, 0.01f, 30.f, combined, 0xB2u));
}

void testPhase3AreaThrottleFailsOpenForInvalidInputs() {
    rendercore::Phase3AreaThrottle throttle;
    float combined = 0.f;
    assert(!throttle.shouldDefer(99, 0.016f, 30.f, combined, 0xA1u));
    assert(combined == 0.016f);
    assert(!throttle.shouldDefer(0, std::numeric_limits<float>::quiet_NaN(), 30.f, combined, 0xA1u));
    assert(std::isnan(combined));
    assert(!throttle.shouldDefer(0, 0.01f, 0.f, combined, 0xA1u));
    assert(combined == 0.01f);
}
void testPhase3SpawnDelayAndCooldownPolicy() {
    assert(std::fabs(rendercore::phase3AdjustedSpawnDelay(0.02f) - 0.08f) < 1e-6f);
    assert(std::fabs(rendercore::phase3AdjustedSpawnDelay(0.05f) - 0.15f) < 1e-6f);
    assert(rendercore::phase3AdjustedSpawnDelay(0.06f) == 0.06f);
    assert(rendercore::phase3ShouldSuppressSpawnRepeat(0.10));
    assert(!rendercore::phase3ShouldSuppressSpawnRepeat(0.25));
    assert(!rendercore::phase3ShouldSuppressSpawnRepeat(-0.01));
    assert(!rendercore::phase3ShouldSuppressSpawnRepeat(std::numeric_limits<double>::quiet_NaN()));
}


void testParticleUpdateSchedulePreservesNativeCadence() {
    rendercore::ParticleUpdateSchedule schedule;
    for (std::uint32_t frame = 0; frame < 32; ++frame) assert(schedule.shouldUpdate(1, 17));
}

void testParticleUpdateScheduleStaggersInitialUpdates() {
    std::array<std::uint32_t, 4> firstUpdate{};
    for (std::uint32_t ordinal = 0; ordinal < 4; ++ordinal) {
        rendercore::ParticleUpdateSchedule schedule;
        for (std::uint32_t frame = 1; frame <= 4; ++frame) {
            if (schedule.shouldUpdate(4, ordinal)) { firstUpdate[ordinal] = frame; break; }
        }
    }
    assert((firstUpdate == std::array<std::uint32_t, 4>{4, 3, 2, 1}));
}

void testParticleUpdateScheduleKeepsStaggerAcrossCycles() {
    rendercore::ParticleUpdateSchedule schedule;
    std::array<std::uint32_t, 3> dueFrames{};
    std::uint32_t dueCount = 0;
    for (std::uint32_t frame = 1; frame <= 10; ++frame) {
        if (schedule.shouldUpdate(4, 2)) { assert(dueCount < dueFrames.size()); dueFrames[dueCount++] = frame; }
    }
    assert(dueCount == 3);
    assert((dueFrames == std::array<std::uint32_t, 3>{2, 6, 10}));
}

void testParticleUpdateScheduleBalancesSystemsAcrossFrames() {
    std::array<rendercore::ParticleUpdateSchedule, 16> schedules{};
    for (std::uint32_t frame = 0; frame < 16; ++frame) {
        std::uint32_t updatesThisFrame = 0;
        for (std::uint32_t ordinal = 0; ordinal < schedules.size(); ++ordinal)
            if (schedules[ordinal].shouldUpdate(4, ordinal)) ++updatesThisFrame;
        assert(updatesThisFrame == 4);
    }
}

void testParticleUpdateScheduleRephasesWhenIntervalChanges() {
    rendercore::ParticleUpdateSchedule schedule;
    assert(!schedule.shouldUpdate(4, 1));
    assert(!schedule.shouldUpdate(4, 1));
    assert(schedule.shouldUpdate(2, 1));
    assert(!schedule.shouldUpdate(2, 1));
    assert(schedule.shouldUpdate(2, 1));
    schedule.reset();
    assert(schedule.shouldUpdate(4, 3));
}

void testLargeLevelParticleWorkloadPolicy() {
    using rendercore::largeLevelParticleInterval;
    using rendercore::kLargeLevelObjectThreshold;
    using rendercore::kVeryLargeLevelObjectThreshold;
    using rendercore::kExtremeLevelObjectThreshold;

    assert(largeLevelParticleInterval(0, true) == 1);
    assert(largeLevelParticleInterval(kLargeLevelObjectThreshold - 1, true) == 1);
    assert(largeLevelParticleInterval(kLargeLevelObjectThreshold, true) == 2);
    assert(largeLevelParticleInterval(kVeryLargeLevelObjectThreshold - 1, true) == 2);
    assert(largeLevelParticleInterval(kVeryLargeLevelObjectThreshold, true) == 3);
    assert(largeLevelParticleInterval(kExtremeLevelObjectThreshold, true) == 4);
    assert(largeLevelParticleInterval(100000, false) == 1);
    assert(largeLevelParticleInterval(1000000, true) == 4);
}

int main() {

    testCompatibleAdjacentBatchesMerge();
    testTransformProgramAndParentBarriers();
    testCameraStateAndGridBarriers();
    testSignedZAndBlendAreExact();
    testUnknownStateFailsClosed();
    testSixTextureBoundary();
    testAbaOrderIsPreserved();
    testInvalidInputsAreRejected();
    testQuadTotalsUse64Bits();
    testExtensionParsingUsesWholeTokens();
    testGlesCapabilityProbeIsAndroidOnly();
    testBatchOrderTraceSummarizesZAndParents();
    testBatchOrderTraceTruncatesOnlyDisplayedSequence();
    testBatchOrderTraceSignalsUniqueCapacity();
    testClearResetsCounters();
    testFpsExtremesKeepFirstTiesAndIgnoreNonFinite();
    testFpsExtremesHandleEmptyAndInvalidWindows();
    testFpsExtremesExcludePausedSamples();
    testFpsExtremesHaveNoResultWhenAllSamplesArePaused();
    testTopScoreSelectorKeepsTwentyLargestAndStableTies();
    testTopScoreSelectorRejectsInvalidScoresAndOrdersLargestFirst();
    testTopScoreSelectorMatchesStableReferenceForLargeInput();
    testGpuTimeWindowAveragesCompletedSamples();
    testGpuTimeWindowRejectsInvalidSamples();
    testGpuTimeWindowConsumeStartsANewInterval();
    testDrawDividePacerTargetsNinetyHzFromTwoHundredFortyHz();
    testDrawDividePacerUsesPerLoopElapsedTimeWithJitter();
    testDrawDividePacerFailsOpenAndResetsAfterHitch();
    testDrawDividePacerStartsWithFullFrameAndReanchorsOnRefreshChange();
    testDrawDividePacerFailsOpenForInvalidInputs();
    testAstralDivinityProfileMatchesOnlyItsOfficialLevelId();
    testMaximumPowerPresetsReduceParticleAndShaderWork();
    testAdaptiveGlowBudgetScalesOnlyDenseLevelsAndStaysBounded();
    testDisplaySyncPlannerAlignsAcrossDisplayRates();
    testDisplaySyncPlannerAdaptiveGovernorStepsDownInSync();
    testDisplaySyncPlannerManualProfilesClampAndFlagCadence();
    testDisplaySyncPlannerSupportsNinetyThroughFourEightyFixedProfiles();
    testDisplaySyncPlannerClampsHighFixedProfilesToPhysicalRefresh();
    testDisplaySyncPlannerRejectsUnsupportedRatesAndTargets();
    testDrawDividePacerCanTargetFortyFiveFramesFromTwoFortyCalls();
    testDrawDivideFrameGateRequiresWarmupAndCachedScene();
    testDrawDivideFrameGateFailsOpenOutsideSafeGameplayStates();
    testDrawDivideFrameGateReplaysAtFortyFiveHzFromTwoFortyHzLoop();
    testDrawDivideFrameGateHandlesThirtySevenPointFiveHzOnSixtyHzLoop();
    testDrawDivideFrameGateReanchorsAfterInputAndHitch();
    testDrawDivideFrameGateFailsOpenForInvalidPacingValues();
    testDrawDivideSnapshotGeometryTracksViewportAndLogicalWindow();
    testDrawDivideSnapshotGeometryRejectsInvalidValuesAndAllowsFloatNoise();
    testDrawDividePacerAcceptsOneThousandFpsCustomTarget();
    testDrawDivideEngineReportsEveryUnsafeSceneState();
    testDrawDivideEngineRejectsInvalidPacingInputs();
    testDrawDivideEngineReplaysOnlyBetweenValidFullFrames();
    testDrawDivideEngineReanchorsWhenTargetChanges();
    testDrawDivideEngineReanchorsAfterPauseOrInput();
    testDrawDivideEngineFailsOpenAfterLongFrameHitch();
    testCpuPhaseWindowAveragesAndTracksPeak();
    testCpuPhaseWindowRejectsInvalidSamples();
    testCpuPhaseWindowConsumeStartsANewInterval();
    testGpuRegionProbeAttemptGateIsSingleShot();
    testGpuBatchProbeRotatesStableIndices();
    testGpuBatchProbeCoversOneHundredTwelveStableIndices();
    testGpuBatchProbeSequenceAdvancesOnlyOnEligibleFrames();
    testGpuBatchProbeRejectsEmptyAndOutOfRangeTargets();
    testGpuBatchMetadataRecognizesStableSnapshots();
    testGpuBatchMetadataSeparatesDifferentNodesAndWorkloads();
    testGpuBatchMetadataDefaultsDoNotAliasRealBatch();
    testVisibilityRemainderSubtractsMeasuredPhases();
    testVisibilityRemainderIgnoresInvalidPhaseTimes();
    testVisibilityRemainderNeverReturnsNegativeOrNonFinite();
    testParticleUpdateCullCacheStartsFailOpen();
    testParticleUpdateCullCacheReusesRecentOffscreenVerdict();
    testParticleUpdateCullCacheNeverSkipsVisibleOrExpiredVerdicts();
    testParticleUpdateCullCacheHandlesFrameCounterWrap();
    testParticleUpdateCullCacheRequiresMatchingContext();
    testParticleUpdateCullCacheAuditsStableOffscreenContext();
    testParticleUpdateCullCacheKeepsShortRefreshForVisibleVerdicts();
    testParticleCullViewportProbeSchedule();
    testParticleCullAffineBoundsHandlesLargeCancellationConservatively();
    testParticleCullStrideNeverMissesIntersectingParticles();
    testParticleCullAffineBoundsMatchFourCornerOracle();
    testParticleCullBoundsGroupedParticlesFullyOffscreen();
    testParticleCullBoundsKeepsIntersectingParticles();
    testParticleCullBoundsRebasesRelativeParticles();
    testParticleCullBoundsRebasesFreeParticles();
    testParticleCullBoundsProtectsRotatedQuadCorners();
    testParticleCullBoundsFailsOpenForInvalidDataAndTransforms();
    testParticleCullBoundsCanStopAtFirstViewportIntersection();
    testDirtySubtreeGateSkipsOnlyVerifiedCleanBatchedNodes();
    testDirtySubtreeStatePropagatesNewlyDirtyBranchesOnce();
    testDirtySubtreeStateResetsPropagationAfterTraversal();
    testDirtySubtreeStateReprimesAfterParentChange();
    testCleanSubtreeOptimizationEnablesForMaximumPowerMode();
    testCleanSubtreeOptimizationCanBeEnabledManually();
    testCleanSubtreeOptimizationStaysOffInStabilityByDefault();
    testCleanSubtreeOptimizationFailsOpenAfterTrackerFault();
    testCollapsedQuadRunFilterPreservesAtlasOrder();
    testCollapsedQuadRunFilterRequiresMeaningfulSavings();
    testCollapsedQuadRunFilterFailsOpenWhenTooFragmented();
    testCollapsedQuadRunFilterCanRemoveEntirelyEmptyAtlas();
    testDegenerateQuadFilterDetectsZeroWidthGeometry();
    testDegenerateQuadFilterDetectsZeroHeightGeometry();
    testDegenerateQuadFilterDetectsThreeCoincidentVertices();
    testDegenerateQuadFilterDetectsOppositeDuplicatePairs();
    testDegenerateQuadFilterKeepsQuadWhenOnlyOneTriangleIsDegenerate();
    testDegenerateQuadFilterFailsOpenForNonFinitePosition();
    testDegenerateQuadFastClassifierFindsAlternateAtLastVertex();
    testDegenerateQuadFastClassifierRejectsThirdUniquePosition();
    testCompactAtlasIndicesPreserveAtlasOrderAcrossFragmentedQuads();
    testCompactAtlasIndicesRequireMeaningfulRemovalAndLargeBatch();
    testCompactAtlasIndicesCanSkipFullyCollapsedBatch();
    testAtlasDirtyRangeTracksSingleQuadUpdate();
    testAtlasDirtyRangeMergesMultipleQuadUpdates();
    testAtlasDirtyRangeRejectsWideSpan();
    testAtlasDirtyRangeInvalidatesAfterStructuralMutation();
    testAtlasDirtyRangeInvalidatesWhenStorageIdentityChanges();
    testAtlasDirtyRangeRequiresSameGlContext();
    testAtlasDirtyRangeRawPointerAccessPermanentlyDisablesPartialUpload();
    testAtlasDirtyRangeRejectsOutOfBoundsUpdate();
    testQuadClipCullingRejectsAllFourOutsideSides();
    testQuadClipCullingKeepsIntersectingAndMarginGeometry();
    testQuadClipCullingFailsOpenForNonFiniteAndBehindEyeVertices();
    testGpuComputeGateAcceptsGles31WhenFunctionsArePresent();
    testGpuComputeGateRejectsGles30();
    testGpuComputeGateAcceptsDesktop43();
    testGpuComputeGateRejectsDesktop42();
    testGpuComputeGateRejectsMissingFunctionsAndUnsupportedPlatform();
    testGpuComputeGateRejectsVaoAndTriangleStripBuilds();
    testCleanSubtreeBatchDrawPathIsGameplayOnlyAndFailsOpen();
    testCleanBatchSubtreeFastPathSkipsVerifiedBranchesAndFailsOpen();
    testStatelessCleanBatchLeafFastPathUsesLiveDirtyFlags();
    testCleanBatchLeafFastPathSkipsVerifiedCleanLeaf();
    testCleanBatchLeafFastPathStaysNativeWhenDisabled();
    testCleanBatchLeafFastPathRequiresCleanSubtreeTracker();
    testCleanBatchLeafFastPathRequiresBatchMembership();
    testCleanBatchLeafFastPathDoesNotSkipDuringPriming();
    testCleanBatchLeafFastPathDoesNotSkipForcedTraversal();
    testCleanBatchLeafFastPathDoesNotSkipDirtySprite();
    testCleanBatchLeafFastPathDoesNotSkipRecursiveDirtySprite();
    testCleanBatchLeafFastPathDoesNotSkipSpriteWithChildren();
    testActionListGateSkipsEmptyMoveActions();
    testActionListGateKeepsRegisteredMoveActions();
    testActionListGateSkipsEmptyRotationActions();
    testActionListGateKeepsRegisteredRotationActions();
    testActionListGateSkipsEmptyFollowActions();
    testActionListGateKeepsRegisteredFollowActions();
    testDynamicMoveDeltaIdentityDoesNotMove();
    testDynamicMoveDeltaUsesNegativeRotationOffset();
    testDynamicMoveDeltaAppliesPerAxisScaleAfterRotation();
    testDynamicMoveDeltaRejectsNonFiniteInputs();
    testCustomMoveApplyGatePreservesForcedZeroDelta();
    testCustomRotationGateRejectsMixedActionsAndStaleCommands();
    testParticleCullDiagnosticsIdentifiesDominantReason();
    testExactOverlapFindsOnlyLaterIdenticalGeometry();
    testExactOverlapSeparatesDifferentBatches();
    testExactOverlapSeparatesDifferentAtlases();
    testExactOverlapRequiresBitExactCoordinates();
    testExactOverlapRejectsDegenerateAndNonConvexGeometry();
    testExactOverlapRejectsNonFiniteGeometry();
    testExactOverlapProvesOnlyWhenEveryRenderConditionIsKnown();
    testExactOverlapRejectsTranslucentVertexAlpha();
    testExactOverlapRejectsAmbiguousAtlasOrder();
    testTextureOpacityProofAcceptsOpaqueRegion();
    testTextureOpacityProofRejectsTransparentTexel();
    testTextureOpacityProofIncludesLinearFilterGuard();
    testTextureOpacityProofHonorsRowStride();
    testTextureOpacityProofRejectsUnknownSamplingState();
    testTextureOpacityProofRejectsInvalidUvBounds();
    testTextureOpacityProofRejectsShortBuffer();
    testTextureOpacityProofRejectsMixedAlphaTile();
    testTextureOpacityProofRejectsOversizedTileGrid();
    testTextureOpacityProofClampsGuardAtTextureEdge();
    testTextureOpacityProofResetInvalidatesMask();
    testTextureOpacityRegistryMatchesExactIdentity();
    testTextureOpacityRegistryRejectsReusedObjectAddress();
    testTextureOpacityRegistryRejectsReusedGlName();
    testTextureOpacityRegistryRejectsChangedDimensionsAndFormat();
    testTextureOpacityRegistryInvalidatesBeforeTextureReinitialization();
    testTextureOpacityRegistryEvictsLeastRecentlyUsedWithoutRetainingObjects();
    testTextureOpacityRegistryRejectsIncompleteIdentity();
    testTextureOpacitySourceRequiresRgbaAlpha8AndExactDimensions();
    testTextureOpacitySourceRejectsPaddedUvRangesAndMissingData();
    testTextureOpacitySourceByteCountChecksOverflow();
    testTextureOpacitySamplerAcceptsLinearClampWithoutMipmaps();
    testTextureOpacitySamplerRejectsMipmapsAndMipmapFilters();
    testTextureOpacitySamplerRejectsNonClampWrapping();
    testTextureOpacitySamplerRejectsUnknownFilters();
    testTextureOpacitySamplerRejectsBoundSamplerObjects();
    testTextureOpacitySamplerRejectsUnknownOrEnabledAnisotropy();
    testExactOverlapShaderBlendAcceptsCanonicalStraightAlpha();
    testExactOverlapShaderBlendAcceptsPremultipliedAlpha();
    testExactOverlapShaderBlendAcceptsBlendDisabled();
    testExactOverlapShaderBlendRejectsNonCanonicalProgram();
    testExactOverlapShaderBlendRejectsMaskedChannels();
    testExactOverlapShaderBlendRejectsUnknownFactorsAndEquations();
    testExactOverlapClipAcceptsOnlyKnownUnclipped2DState();
    testExactOverlapClipRejectsEveryUnknownOrActiveBarrier();
    testExactOverlapBatchStateRegistryRequiresExactIdentityAndFrame();
    testExactOverlapBatchStateRegistryRejectsRepeatedDrawInOneFrame();
    testExactOverlapBatchStateRegistryRejectsInvalidAndClearedSnapshots();
    testSceneResolutionDisabledRestoresNativeScale();
    testSceneResolutionFixedScaleAndBounds();
    testSceneResolutionStepsDownOnlyAfterSustainedPressure();
    testSceneResolutionCooldownPreventsRepeatedAllocationSteps();
    testSceneResolutionRecoversMoreSlowlyThanItDrops();
    testSceneResolutionIgnoresInvalidTimingSamples();
    testSceneResolutionAdaptiveOffUsesRequestedScaleImmediately();
    testSceneResolutionNeverDropsBelowFloorOrAboveRequest();
    testSceneResolutionAdaptiveCanReachTwentyPercentFloor();
    testPhase3DenseGlowKeepsLargestOnly();
    testPhase3DenseGlowFailsOpenForSparseAndInvalidSamples();
    testPhase3AreaThrottleCombinesDeltaAndResets();
    testPhase3AreaThrottleFailsOpenForInvalidInputs();
    testPhase3AreaThrottleSeparatesEffectContexts();
    testPhase3SpawnDelayAndCooldownPolicy();
    testParticleUpdateSchedulePreservesNativeCadence();
    testParticleUpdateScheduleStaggersInitialUpdates();
    testParticleUpdateScheduleKeepsStaggerAcrossCycles();
    testParticleUpdateScheduleBalancesSystemsAcrossFrames();
    testParticleUpdateScheduleRephasesWhenIntervalChanges();
    testLargeLevelParticleWorkloadPolicy();
    std::cout << "Render platform-neutral tests passed (220 cases).\n";
    return 0;
}
