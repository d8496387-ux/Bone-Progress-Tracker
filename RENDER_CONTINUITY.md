# RENDER — CONTINUITY AND WORK RULES

Last updated: 2026-12-23 (America/Bogota) — v0.10.65-beta.1; full-scene resolution floor 20%

This file is the persistent project handoff. At the beginning of every Render task, read this file and then inspect the live repository. This file is context, not a substitute for checking the current branch, code, workflow, build logs, and artifacts.

> **AVISO OBLIGATORIO:** also read `RENDER_AUDIT_2026-12-18.md` before touching versions, assets, packaging, installation, or testing. A ZIP-valid archive can still contain a Geode-invalid version tag or a corrupt PNG chunk.





## AfterDav particle-update optimization port — v0.10.64-beta.1

- Added Render-native offscreen particle update suppression, without copying restricted AfterDav source.
- Reuses Render's fully-offscreen particle proof and fails open for unsupported hierarchies, cameras, grids, invalid data, or exhausted budgets.
- Shares a four-frame verdict cache across update/draw to avoid scanning the same particle systems twice.
- Automatically enabled in Maximum Power; the existing manual culling switch enables it in other modes.
- Four new host tests cover fail-open defaults, expiry, visible results, reset and frame-counter wrap. Hardware A/B remains required before claiming gains.

## AfterDav 6.2.2 effectiveness review and port decision — 2026-12-23

Reviewed the user-supplied AfterDav release URL and the current Render source on `render-v0.10.57-object-analysis`. This is a feature-level comparison, not a source port or a benchmark. AfterDav's repository changed to a closed-source notice in commit `897df23f17d1c3e17e8f8b0fb6dc56c5de27e9f0`; do not copy/reverse-engineer its binary or claim its internals are known. Release `6.2.2` publishes no controlled FPS or frame-time comparison.

### Feature overlap and disposition

- **Particle budget:** already present in Render through `limit-particles` / `particle-cap`; no duplicate system to import.
- **Auto Lite / performance profiles:** already represented by device profiles, Maximum Power presets, emergency particle relief and glow reduction. Those are visual-quality trade-offs, not guaranteed FPS gains.
- **Dynamic resolution:** Render has `ShaderLayer` render-target scaling selected at level entry. It is not continuously adaptive. A real runtime controller would need safe render-target replacement/reuse, resize/context-loss handling, rollback and hysteresis tied to a valid GPU-time signal. Do not modify the live target until that lifecycle is independently validated.
- **Particle culling:** Render already has opt-in, conservative offscreen culling for individual non-batched particle systems. It scans particle bounds with a per-frame CPU budget; simulation/update is not skipped by that culling path. The setting remains default-off because scan CPU cost versus saved GPU work has not been measured on target devices. Do not enable by default without A/B results.
- **GPU/quad culling:** the implementation and capability gate exist, but atlas filtering, compact drawing and GPU quad culling are forced off by the Android crash-containment path. The prior SIGILL stack ended in `CCTextureAtlas::~CCTextureAtlas()`; that is not proof of root cause. Keep native atlas upload/draw and the current gates unchanged until the affected Android device is retested and the lifetime issue is isolated.
- **Duplicate/overlap removal:** Render has diagnostic geometry and opacity/state proof stages, but `safeHiddenQuads=0`; the evidence does not currently authorize dropping any draw. Keep it diagnostic-only until same-frame shader/blend/clip/occlusion proof and visual A/B are complete.
- **Frame extrapolation:** no verified evidence that AfterDav's advertised historical feature performs renderer frame extrapolation. Render's Draw Divide is cached-scene replay, not extrapolation. Do not describe these as equivalent or import a guessed implementation.
- **FPS Turbo / effect switches:** public historical notes list many effect categories, but the current release does not provide implementation detail or benchmark evidence sufficient to map them safely to Geometry Dash 2.2091 hooks. No speculative hooks added.
- **Glass/render-texture reuse:** historical notes describe reducing allocations for a UI glass backdrop. Render's ShaderLayer target is a different lifecycle; this is not a direct transferable optimization.

### Decision

No new AfterDav code or binary was imported. The documented features that map to real optimizations are already represented in Render; the remaining candidates are undocumented, measurement-dependent, or disabled by an unresolved Android stability incident. Do not claim an FPS gain from this comparison.

### Next implementation gates

1. For dynamic resolution, design a standalone stepwise scale controller with hysteresis and tests first; integrate only after render-target ownership, resize, rollback, context-loss and GPU-time source are proven.
2. For existing particle culling, run controlled per-device A/B on identical level segments and compare frame-time distribution and culling CPU cost; preserve simulation.
3. For GPU quad culling, resolve and reproduce the Android atlas lifetime incident before any reactivation.

The user explicitly requested rendering optimizations only: exclude Orb Buffer, Hazard, Tick Saver, Path Assist, physics/input/timing changes and gameplay assistance.

## Current incident status — v0.10.61-beta.1 (2026-12-23)

- User supplied an Android 13 / arm64-v8a SIGILL crash whose stack terminates inside `cocos2d::CCTextureAtlas::~CCTextureAtlas()`. Treat this as the failing frame, not definitive proof of root cause.
- Experimental hotfix on `render-v0.10.54-experiment`: removes Render's `CCTextureAtlas` detours and atlas dirty-range cache; suspends custom atlas filtering/compute/partial upload, clean-subtree batch path, and custom Move/Rotate processing. Native Cocos atlas and native Geometry Dash Move/Rotate routines are restored. Particle/glow/ShaderLayer controls remain.
- Isolation baseline: `v0.10.56-beta.2`; diagnostic candidate: `v0.10.57-beta.1`; texture/sampler proof candidate: `v0.10.59-beta.1`. The crash remains unresolved until the affected Android device is retested.
- Phase 2 added the RGBA8 opacity-mask helper. Phase 3 captures masks only from eligible `CCTexture2D::initWithImage` sources and associates them through a bounded non-owning registry keyed by object address, monotonic `CCObject::m_uID`, GL texture name, dimensions and pixel format. No texture is retained and no destructor is hooked.
- `CCImage::getDataLen()` is forbidden as an RGBA byte count: Cocos returns width × height pixels. The runtime derives width × height × 4 only after verifying alpha, 8-bpc, RGBA8888 and matching texture dimensions.
- The live sampler is checked during explicit diagnostics and must prove nearest/linear filters, clamp-to-edge wrapping, no mipmaps, no bound sampler object and anisotropy ≤ 1. Unknown GL state fails closed.
- Phase 4 captures shader/blend, clipping and same-frame evidence immediately after each original `CCSpriteBatchNode::draw()`, only on the single Director frame that closes the 0.5 s performance-report interval (hidden-gameplay CAPTURA), not on every frame. This bounds GL state queries to one capture frame per report window. Shader proof accepts only the canonical stock PositionTextureColor program with full RGBA writes and either blending disabled or ADD plus source/destination factors that overwrite the destination for source alpha 1. Clipping proof requires a fully inspected parent chain without grid and stencil/scissor/depth, sample coverage, alpha-test and color logic op disabled. State is keyed by context, object IDs, atlas/texture and buffer identities, and frame serial; repeated draws of one batch in a frame fail closed. `stableForFrame` is not reusable next frame and does not authorize culling. Native rendering and atlas hooks remain unchanged; device validation is pending.
- Last fully audited packages remain v0.10.59-beta.1 (Android ARM64 + Windows x64). Phase 4 + pause settings source is v0.10.61-beta.1; do not replace released files until CI and package audits pass. Geode 6/GD 2.2091 and legacy Geode 5/GD 2.2081 packages include both binaries; iOS is omitted from gd metadata because no iOS binary is shipped. CI and package verification passed.
- Keep production branch `render` untouched. Do not re-enable atlas hooks, partial uploads, custom batch paths or custom Move/Rotate until the affected Android device is retested. Do not claim the destructor was the root cause without a reproducible A/B.

## 1. Repository and target environment

- Repository: https://github.com/d8496387-ux/Bone-Progress-Tracker
- Production branch: `render` (untouched). Current working branch: `render-v0.10.57-object-analysis`.
- Mod ID: `damian.render`
- Project: Render, an experimental performance/diagnostics mod for Geometry Dash Android and Windows x64
- Main test phone: Xiaomi 11 Lite 5G NE, 90 Hz
- Device ABI: Android ARM64 / `arm64-v8a`
- Geometry Dash Android: 2.2.1, build/version `2.2091`
- Geode installed on the phone: v6.1.0

## 2. Project objective and implementation boundaries

Render is intended to provide FPS/diagnostic overlays, particle controls, adaptive performance options, experimental ShaderLayer render-target scaling, device profiles, critical-lag relief, a performance graph, individual glow handling, and RenderCore analysis.

Do not overstate capabilities:
- RenderCore v0.10.2-beta.1 analyses contiguous batch candidates with captured parent/shader/camera/grid/transform/vertex-Z/Z/blend state, exact input-order preservation and host tests.
- It still does not replace Geometry Dash's native renderer and does not issue replacement draw calls. The native path remains authoritative.
- A feature may be described as implemented, compiled, or device-tested only when evidence supports that exact status.
- Never hardcode a release version in the HUD; read the loaded mod metadata with `Mod::get()->getVersion().toVString()`.
- Never claim a device test passed unless the user confirms it.

## 3. Compatibility values for the current target

For the current Geode 6.1.0 SDK build, use these exact values in `mod.json`:

```json
{
  "geode": "6.1.0",
  "gd": {
    "android": "2.2091",
    "win": "2.2091"
  },
  "id": "damian.render",
  "version": "v0.10.24-beta.1"
}
```

Important version-format note:
- For this repository's pinned Geode 6.1.0 build, keep `mod.json.geode` exactly `"6.1.0"` WITHOUT a leading `v`. The current Geode CMake check extracts the shortened version but retains a leading `v`, so `"v6.1.0"` compares as `"v6.1"` against SDK `"6.1"` and fails. This is confirmed by project Actions run `50210263945` and Geode source: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/cmake/GeodeFile.cmake.
- Distinguish the CMake build check from runtime parsing: Geode's `VersionInfo::parse` accepts an optional leading `v`. Do not generalize either behavior to another SDK without inspecting its source and actual build log.
- `mod.json.version` is a separate field. Geode only recognizes the tags `alpha`, `beta`, and `prerelease` (the parser also accepts alias `pr`), with an optional numeric suffix. `-test` is invalid. Source: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/src/utils/VersionInfo.cpp.

## 4. Version and feature history

- `v0.9.1`: earlier Render performance build.
- `v0.10.0-alpha.1`: introduced RenderCore batch-planning analysis.
- `v0.10.1-test.1`: pause-menu graph button placement attempt; package was built for Geode 6.0.0 in a previous run.
- `v0.10.1-test.2`: compatibility/metadata correction for Geode 6.1.0 and pause-button testing. Successfully built; its Android64 package was verified in Actions run `50212493568`.
- `v0.10.1-test.3`: the archive and Android64 ELF compiled and passed prior Actions checks, but its `-test.3` tag is rejected by Geode's VersionInfo parser. Do not treat it as an installable release. Original artifact: 100,925 bytes; SHA-256 `6fde61eafb31bcb7e1a7d361d606d965dca2d2327c196da972773ac082e7816f`.
- `v0.10.1-beta.3`: final source commit `9ad775251b74106e08a70d9f9892c6563ee6ca9d` built successfully in Actions run `50219674213` (validation, Android64 build, package verification and upload all passed; artifact `17191793438`). The user installed it and confirmed Geode now displays the correct version on the Xiaomi. This confirms version identification/installation only, not custom rendering or performance gains.
- `v0.10.2-beta.1`: state-aware shadow planner, theoretical merge-savings metric and 10 host unit cases. Source commit `27b53245aa77ab79a4b042c00fca198fbd7d04bf`; Actions run `50221084635` completed successfully, including host tests, Android64 build, internal package verification and artifact upload. Artifact ID `17193810591`; inner `.geode` 98,626 bytes; SHA-256 `5046e39fc3c7f5534d36e392820c702e33a5fcce24671a367ec611cf05f1a6cc`; ELF64 AArch64, SONAME correct, PNG/manifest/archive valid. New device test pending.

The pause-menu button in test.1/test.2 is intended to be added after native pause controls exist, scan their menu-item hitboxes, and choose an available space in the main pause layer. The user confirmed v0.10.1-beta.3 shows the correct version, but has not yet confirmed the pause button or the v0.10.2-beta.1 graph changes on-device.

## 5. Last known failed build (before the current continuity commit)

- Branch: `render`
- Head commit: `d6264558b86df54cf84b4ae1bd7f7565d9b2bcde`
- Workflow run: `50210263945`
- Result: FAILED
- Metadata validation step: passed
- Android64 build step: failed in CMake
- Packaging and artifact upload: skipped
- Exact failure: target mod Geode version `v6.1.0` did not match installed SDK `6.1.0`.
- No valid `v0.10.1-test.2` artifact was produced by that run.

This repository state was inspected before the continuity update. At that point, both `mod.json` and workflow checks still expected `v6.1.0`; the current commit changes both to `6.1.0`.

## 6. Mandatory workflow for every code/configuration edit

1. Fetch the live `render` branch head. Never assume a remembered commit is still current.
2. Read the exact files being changed, including relevant headers/source, `mod.json`, and build workflow.
3. Inspect related recent commits and failed/successful Actions runs when they affect the change.
4. Preserve existing functionality and keep the edit narrowly scoped to the requested fix.
4a. Before any package build, validate `mod.json.version` against Geode's actual VersionTag grammar; never accept an arbitrary suffix such as `-test` merely because it begins with `v`.
4b. Validate PNG CRCs and actual image decoding, compare every setting key with source references, and validate all defaults/ranges/lists.
4c. For RenderCore changes, run the host-only test executable before Android build. Treat reductions as theoretical until actual GL calls and on-device output are measured.
4d. Never hook/skip `CCSpriteBatchNode::draw` or activate a replacement pipeline until the renderer roadmap's state inventory, geometry capture, rollback, visual comparison and device gates pass.
5. Update this file in the SAME commit as every code, configuration, version, build-workflow, or release-process edit. Add a dated entry under “Change log” describing files changed, the reason, and build result (or mark it pending).
6. Commit changes to branch `render` only after checking the branch head again. Use an expected-head/CAS update; if the branch moved, re-read and reconcile rather than overwriting.
7. Wait for the complete GitHub Actions run triggered by the new commit. Check the final conclusion and every relevant step, including validation, Android64 build, package verification, and artifact upload.
8. If a build fails, inspect its actual log, record the cause here, make the minimal correction, update this file in the same commit, and run the build again.
9. Never reuse an artifact from a failed run or an older commit as though it came from the latest source.

## 7. Mandatory artifact verification and delivery

Only deliver a `.geode` when the latest commit's Actions run is fully successful and the artifact can be verified.

Required checks:
- Download the artifact belonging to the successful run and confirm its commit/run association.
- Extract the workflow artifact wrapper and locate the actual `damian.render.geode`.
- Test the inner `.geode` as an archive (all members readable).
- Validate `logo.png` dimensions, decode IDAT, and verify CRC on every PNG chunk (including PLTE); compare its bytes with the packaged copy. Never transcribe binary Base64 manually. The exact original logo SHA-256 is `1097bf603aa742a17d9bd6da325daa6f5d9510e97e646d082d5c71ee2ccde145`.
- Validate all setting IDs, types, defaults, ranges, and one-of values against the C++ code; check names are ASCII. CI must enforce this.
- Read the inner `mod.json` and confirm ID `damian.render`, exact intended Render version, Geode `6.1.0`, and Geometry Dash `2.2091` for Android and Windows.
- Extract the Android library and confirm ELF64 / AArch64 (`arm64-v8a`) and exact SONAME; verify the Windows DLL is present.
- Calculate SHA-256 and record package size/hash.
- Deliver the actual `.geode` file, not the outer Actions ZIP.
- If any check cannot be completed, say exactly what remains unverified and do not provide a download link.

Permanent user instruction: compile the newest code, wait for the entire build to finish, verify the real package, and only then send the `.geode`.

## 8. User testing and communication

After a verified delivery, ask the user to confirm the installed mod version in Geode and whether the in-game HUD shows the corresponding tester version. For the pause graph issue, request a screenshot of the pause menu if the button is still missing.

Do not ask the user to repeat environment details already recorded here. Keep explanations in Spanish unless the user changes language. Be direct, distinguish compile success from device testing, and never claim unconfirmed results.

## 9. Change log

- 2026-12-22: v0.10.60-beta.1 phase 4: same-frame per-batch shader/blend and clipping proof, identity registry, repeat-draw rejection. Captured after native draw only during explicit CAPTURA. 11 host tests added (183 total); CI/build/package pending.

- 2026-12-21: v0.10.45-beta.1: research across Bismuth developer posts/repository, Level Shaders Fix and Better Visuals. Bismuth's synthetic results are not transferable FPS guarantees; its Windows/OpenGL 4.3 architecture is not a direct Android GLES port and its license disallows distributing AI-modified binaries. Render aggregates native Move/Rotate call timings per capture window (average, peak, count) with CpuPhaseWindow; native methods still run once, unchanged. Diagnostic-only improvement. First CI attempt exposed a stale validator check for the removed last-call scalars; updated validator to require new window accumulation, reset and hidden-capture guard. Runtime behavior unchanged by this validator correction; CI retry pending.

- 2026-12-21: v0.10.34-beta.1 third CI attempt: Android ARM64 and iOS ARM64 builds passed; Windows x64 failed compiling main.cpp because the lambda identifier `near` conflicts with a Windows compiler keyword/macro. Renamed it to `isApproximately`; no culling logic changed. Re-run Windows and all package workflows.

- 2026-12-21: v0.10.34-beta.1 second CI attempt: host validation and tests passed, but Android/iOS compilation found malformed main.cpp integration: particle-cull graph nested in visibility block, duplicate whole-scene GPU timer declaration, and duplicated visibility reset. Fix sibling graph block and timer placement; validator now checks graph block order and exactly one whole-scene timer.

- 2026-12-21: v0.10.34-beta.1 host test scope fix: the six new ParticleCull regression test definitions had been inserted inside main() and are moved into the anonymous namespace before main(). The validator now guards this placement so future tests cannot regress. Runtime code unchanged.

- 2026-12-21: Follow-up documentation formatting fix for v0.10.34-beta.1: separate the new particle-culling headings from the preceding README, TESTING and research headings with proper line breaks. No runtime code changed.

- 2026-12-21: v0.10.33-beta.1 universal and combined-package workflows did not complete: Android/Windows and host validation passed, but both iOS runners were cancelled and merge/package steps were skipped. No complete universal ZIP or three-platform package was produced.
- 2026-12-21: v0.10.34-beta.1 adds opt-in, default-off particle draw culling for individual non-batched systems only. It computes bounds from live particle positions/sizes and emitter world basis; fails open for custom cameras, grids, non-2D rotations, nonzero vertex depth, disconnected scenes, invalid data and uninitialized Free-position origins. Native particle update and dt remain untouched. Work is capped at 8,192 particles and 256 systems per Director frame. Adds six host tests and profiler counters for checks/skips/scanned particles/CPU cost. Device A/B and visual validation remain pending at commit creation.



- 2026-12-21: First v0.10.33-beta.1 validation stopped before compilation because the validator still expected the old per-batch format `B%u:%.2f/%u`; the new HOT summary uses `%sB%zu:%.2f/%llu`. Updated the guard to match the actual output format. No platform binary was built in the failed run.
- 2026-12-21: v0.10.33-beta.1 expands GPU batch timing from 8 to 112 original m_batchNodes indices, decouples batch rotation from the every-eighth whole-scene sample so B0 can receive samples, and ranks the four highest weighted per-call batch averages over the retained 48-sample history. Adds host tests for 112-index coverage and eligible-frame rotation (56 total). Records particle draw culling, partial buffer updates, depth/stencil discard and compatible-batch merging as evidence-gated research only; none is enabled. Preserves native draw, updates, Z-order, shaders, physics and collisions. CI/build result pending at commit creation.


- 2026-12-17: Added this continuity file. Corrected `mod.json` and both workflow Geode-version assertions from `v6.1.0` to `6.1.0`, based on the failure in run `50210263945` and the Geode v6.1.0 CMake check. The resulting `v0.10.1-test.2` Android64 package passed run `50212493568` and was verified.
- 2026-12-17: Prepared `v0.10.1-test.3`: bumped `mod.json`; changed the HUD to read Geode's loaded version through `Mod::get()->getVersion().toVString()`; synchronized README, about, changelog, testing, and build instructions; restricted the Render build workflow to branch `render`; and added a check that the numeric CMake base version matches the manifest version. Actions run `50214310440` completed successfully for this source commit. The inner package hash and size are recorded in the version history above; device testing remains pending.


## 10. RenderCore development state

- Last device-observed build: `v0.10.7-beta.1`; user screenshot confirms separated rows but the diagnostic text remains too small. Current candidate `v0.10.13-beta.1` protects Draw Divide from tap/pause/scene artifacts; top-20 glow, FPS/TPS and pause-filtered extrema remain active.
- v0.10.4: state-aware contiguous planner, camera eye/center/up signature, blocker diagnostics, read-only GLES inventory and host tests. The on-device test confirms `CA:0`; `Z:16` is now the visible barrier.
- Tests cover state equality, transform/program/parent/camera/grid barriers, signed Z, blend, six-texture boundary, preserved A-B-A order, invalid inputs, 64-bit totals, clear/reset, extension tokens, and equivalent/different/unknown camera states.
- The v0.10.4 screenshot reports `B:16 CORE:16 SAVE:0`, `CA:0` and `Z:16`; other blocker counters are zero. Render reports 81.2 FPS / 90 Hz and 12.0 ms for the captured frame, with a session peak of 1618.6 ms. GLES identifies OpenGL ES 3.2 / Adreno 642L. This confirms the new camera signature on-device, not a renderer backend or performance gain.
- Read `RENDER_CORE_ROADMAP.md` before future renderer edits.

## 10A. Mandatory audit record — 2026-12-18

Read `RENDER_AUDIT_2026-12-18.md` before packaging or reinstalling Render. Do not reuse Actions artifact `50218606732`: it compiled, but independent CRC validation rejected its PNG.

Hard stops for every future release:
- Reject `-test` and undocumented prerelease suffixes before building. Use the strict workflow regex; current candidate is `v0.10.24-beta.1`.
- Keep `mod.json.geode` exactly `6.1.0` without `v` for this pinned build. Runtime parser allowance does not override the CMake comparison.
- Validate every PNG chunk CRC and decode the logo; visual appearance alone does not detect a corrupt PLTE.
- Confirm all 26 setting IDs exactly match code, validate types/defaults/ranges/one-of, and keep the display names ASCII for the current game font.
- A user-edited or manually repacked `.geode` is not a CI release. Build from the exact source commit, verify the latest Actions artifact, then keep device testing as a separate unconfirmed state.
- Keep only one package with mod ID `damian.render`; Geode rejects duplicate IDs during queueing. Source: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/src/loader/LoaderImpl.cpp.

## 11. Change log

- 2026-12-18: Audited user-supplied `damian.render.geode` (97,123 bytes; SHA-256 `4867ba6eab8248f0754ea35fe0e67435ffb092d7b4cd0ed5c3aaeb7ff88e57ac`). ZIP valid; manifest `v0.10.1-beta.3`, ID `damian.render`, `geode: v6.1.0`, GD `2.2091`, 20 settings. PNG 128×128; all chunk CRCs pass. Library is ELF64 AArch64 with SONAME `damian.render.android64.so`. Artifact is user-supplied, not tied to a source commit/Actions run and not device-tested. Its `geode: v6.1.0` is accepted by runtime VersionInfo parsing but fails this repository's pinned CMake target comparison; source keeps `6.1.0` without prefix. Root repository `logo.png` had invalid PLTE CRC and is replaced with the verified image from the package. Fourteen setting names normalized to ASCII; all 20 IDs match code and defaults/ranges/lists checked. Source version changed to `v0.10.1-beta.3`, workflow now rejects invalid tags. New Actions build and device test pending.

- 2026-12-18: Incorporated the supplied package audit into source: `mod.json` now uses `v0.10.1-beta.3` and keeps `geode: 6.1.0` without prefix; corrected root PNG from the audited package; changed 14 names to ASCII; added strict version-tag CI validation; updated README, BUILD, TESTING, about, changelog, and `RENDER_AUDIT_2026-12-18.md`. Commit `dfdfed7b0abc42a4255d11a23c072b438a80dbe9`; build status pending because no Actions run was returned for the direct Git ref update. Device test pending.


- 2026-12-18: Reaudited artifact from Actions run `50218606732` and found the source logo transfer had changed three bytes; PLTE and IDAT CRCs failed despite the successful build/package steps. Rejected that artifact. Restored the logo using byte-exact Base64 generated from the original user-uploaded package and expanded CI to validate source PNG chunk CRCs/IDAT, setting IDs and metadata, packaged-logo byte equality, and ELF SONAME. Corrective commit/build and physical device test pending.

- 2026-12-18: Reaudited Actions artifact `50218606732`: build/package steps completed, but independent inspection found PLTE/IDAT CRC failures caused by three altered logo bytes. Rejected the artifact. Restored exact 4,360-byte PNG from the user's original package (SHA-256 `1097bf603aa742a17d9bd6da325daa6f5d9510e97e646d082d5c71ee2ccde145`). Added CI checks for PNG CRC/decompression and package byte equality, settings/code parity and values, ASCII names, ELF AArch64 and SONAME. Corrected Python escape sequences; PNG validator dry-run passed. New Actions run and device test pending.

- 2026-12-18: Actions run `50219372420` detected invalid PLTE CRC in the previous source logo and stopped before compilation; that is the expected safety gate. Re-exported the visually preserved original logo as an optimized 32-color PNG (2,528 bytes; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`); checked 128×128 dimensions, IHDR/PLTE/tRNS/IDAT/IEND CRCs, and IDAT decompression before upload. This is not byte-identical to the user upload but is a verified re-encoding of its visual. New commit/build pending; never install artifacts from runs `50218606732`, `50219202462`, or `50219372420`.

- 2026-12-18: User confirmed v0.10.1-beta.3 now displays correctly in Geode on the Xiaomi. This confirms installed-version identification only. Began v0.10.2-beta.1: added state-aware planner, theoretical merge metric, 10 host tests and CI test gate; bumped manifest/CMake base to 0.10.2 and updated docs/roadmap/audit. Android Actions and new device tests pending.

- 2026-12-18: v0.10.2-beta.1 source commit `27b53245aa77ab79a4b042c00fca198fbd7d04bf` passed GitHub Actions run `50221084635` (host planner tests, Android64 build, Geode package verification and upload). Artifact `17193810591`; inner package 98,626 bytes; SHA-256 `5046e39fc3c7f5534d36e392820c702e33a5fcce24671a367ec611cf05f1a6cc`. Verified manifest `damian.render` / `v0.10.2-beta.1` / Geode `6.1.0` / GD `2.2091`, valid ZIP, valid 128×128 PNG CRC/decompression, 20 setting keys exactly match code, and ELF64 AArch64 with expected SONAME. User has not yet tested this new version physically.


## 12. Continuidad — RenderCore v0.10.3-beta.1 (2026-12-18)

**Capturas del usuario analizadas:**
- Una captura muestra Render `v0.10.2-beta.1`; la otra muestra la versión anterior `v0.10.1-beta.3`. No tratarlas como la misma compilación.
- Ambas muestran `B:16 CORE:16 SAVE:0`: en esas muestras no se encontró ninguna fusión potencial; no hay evidencia de reducción de draw calls.
- El perfilador de Render muestra cerca de 59–60 FPS y unos 15.6–16.4 ms en las muestras visibles. Los picos de sesión mostrados son aproximadamente 879.8 y 941.3 ms; `PEAK` es el máximo del intervalo de sesión, no el tiempo medio actual ni un diagnóstico de la causa.
- El texto de FPS superpuesto arriba usa `PLAY`, mientras que el HUD de Render usa `DISPLAY`; no comparar como si fueran el mismo contador o la misma fuente.
- Los datos confirman que el planner sombra necesita explicar los bloqueos, no que el backend propio ya optimice el nivel.

**Trabajo añadido para v0.10.3-beta.1:**
- `BatchPlanner` guarda exactamente un motivo principal por cada intento de unir un lote al rango previo: estado desconocido, padre, shader, cámara, grid, transformación, vertex Z, Z-order, mezcla o límite de seis texturas.
- El perfilador muestra una fila `BLOQ` con los contadores. Sirve para explicar por qué `SAVE` es cero; no representa llamadas GLES realmente evitadas.
- Se añade `RenderCapabilities.*`: consulta de solo lectura desde `CCDirector::drawScene` sobre el contexto GLES activo. Registra vendor, GPU, versión GLES/GLSL, límites de textura/unidades/atributos/varyings, precisión fragment highp y extensiones relevantes.
- La consulta se reintenta cada segundo mientras el contexto no esté disponible. No cambia estado GL, no usa `glGetError` y no envía geometría.
- Se añaden pruebas host de los bloqueos del planner y del reconocimiento exacto de extensiones.
- Roadmap: fase 2 de inventario GLES parcial implementada; captura de geometría y backend alternativo siguen pendientes.

**Reglas de seguridad y validación que siguen vigentes:**
- No interceptar ni saltar `CCSpriteBatchNode::draw`, ni sustituir el draw nativo.
- `SAVE` y los contadores `BLOQ` son datos del planificador sombra, no FPS ni draw calls reales.
- Leer este archivo y `RENDER_AUDIT_2026-12-18.md` antes de cada tarea; leer además `RENDER_CORE_ROADMAP.md` antes de tocar renderer.
- Mantener `mod.json.geode = "6.1.0"` sin prefijo, usar solo tags Geode admitidas, validar PNG/ajustes/ELF/SONAME y comprobar el artefacto interno tras el build completo.
- La captura muestra `v0.10.2-beta.1` en ejecución, pero no sustituye una confirmación explícita de prueba funcional de la nueva versión `v0.10.3-beta.1`.

**Resultado del commit `33b431726c2a3fd4ca741fd1c70123bfb00e3d1e`:** GitHub Actions run `50223908655` terminó con conclusión `success`. Todos los pasos pasaron: validación de metadatos, recursos y ajustes; 11 pruebas host; compilación Android64; verificación interna del paquete; subida del artefacto.

- Artifact: `17194027938`, `Render-v0.10.3-beta.1-Android64`; wrapper 102,090 bytes; digest SHA-256 `7ef2aa36102e19fbba8a6dd415c0d597e43a86ace5813a296bde63e139b8bb2b`.
- Paquete interno: `damian.render.geode`, 102,437 bytes; SHA-256 `d6c44ce906d0274ed971ee548e74717183e27007814b16f3071e0a39bd8fc495`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.3-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes, todos los nombres ASCII.
- ZIP interno íntegro; logo 128×128, PNG chunks y CRC válidos, IDAT descomprimible; logo SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64; SONAME `damian.render.android64.so`.
- Captura de geometría, backend alternativo y prueba física en el Xiaomi siguen pendientes. No afirmar todavía mejoras de FPS ni reemplazo del renderer nativo.

La auditoría independiente se hizo sobre el artefacto de la ejecución exacta ligada a ese commit.

## 13. Continuidad — firma de cámara refinada (v0.10.4-beta.1)

**Prueba física de v0.10.3-beta.1 aportada por el usuario:**
- La captura confirma que el HUD muestra TESTER v0.10.3-beta.1 y que el panel de Render está operativo.
- La fila del planner muestra B:16 CORE:16 SAVE:0; no hubo fusiones candidatas ni reducción medida de llamadas.
- En BLOQ, el único motivo no cero que se distingue es CA (cámara). Los demás motivos visibles son cero.
- La línea GLES identifica OpenGL ES 3.2 y GPU Adreno 642L. Esto prueba que el inventario se consulta dentro del juego en el Xiaomi; no prueba un backend de dibujo propio.
- El rendimiento visible ronda 54–56 FPS en esa captura. No inferir que Render aumentó FPS a partir de una sola medición.

**Hallazgo de código:** la versión anterior comparaba la dirección de CCCamera*. El header de Cocos en Geode declara que cada CCNode tiene su propio CCCamera y expone los vectores eye/center/up. Por tanto, la dirección del objeto no equivale al estado de cámara y puede producir un bloqueo falso cuando dos objetos distintos tienen los mismos parámetros. Referencias leídas: Geode loader/include/Geode/cocos/base_nodes/CCNode.h y Geode loader/include/Geode/cocos/CCCamera.h.

**Cambio de v0.10.4-beta.1:**
- Añade cameraState[9] y cameraStateKnown al estado del planner.
- Captura los nueve valores eye/center/up mediante getters de CCCamera y exige que sean finitos.
- Compara esos valores exactamente. Una cámara nula, estado no finito o diferencia de vectores sigue siendo un bloqueo CA.
- No elimina la barrera de cámara ni relaja otras comprobaciones. No cambia el orden de lotes ni el renderer nativo.
- Pruebas host: dos estados con mismos vectores se agrupan; diferentes vectores bloquean; cámara desconocida bloquea; grid sigue bloqueando.
- Roadmap: fase 1 de planificación refinada. Inventario GLES permanece como fase 2 parcial. Captura de geometría y backend alternativo siguen pendientes.

**Resultado del commit `db3db25dda1be1ac79043cb80c1573f17495ac2f`:** GitHub Actions run `50306701878` terminó con conclusión `success`. Pasaron validación de metadatos, auditoría de recursos y ajustes, pruebas host del planner, compilación Android64, verificación interna del paquete y subida.

- Artifact: `17231357096`, `Render-v0.10.4-beta.1-Android64`; wrapper ZIP 102,621 bytes; digest SHA-256 `fc4db5601bc3b1cdb68e9e52548c302c26c3bb34fe483c6ef576a0d2680cf840`.
- Paquete interno `damian.render.geode`: 103,001 bytes; SHA-256 `15b6f3360d25b434e6bf6a3bd1b0e52b565e23f98e399f4014d410cbb331b079`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.4-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes y nombres ASCII.
- ZIP interno íntegro; PNG 128×128 con CRC en todos los chunks e IDAT descomprimible; PNG SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64; SONAME `damian.render.android64.so`.
- La inspección independiente del artefacto descargado de esta ejecución coincide con los metadatos y recursos esperados. La prueba física de v0.10.4-beta.1 se confirmó posteriormente; resultado detallado en la sección 14.

La primera ejecución `50306545574` falló únicamente por el manifiesto serializado como cadena; no produjo artefacto y está registrada arriba. No reutilizar artefactos de ese intento.



- 2026-12-18: La primera ejecución de v0.10.4-beta.1, run `50306545574`, falló en `Validate mod metadata` antes de las pruebas host y el build. Causa exacta: `mod.json` se serializó accidentalmente como una cadena JSON en vez de un objeto; `jq` devolvió `Cannot index string with string "geode"`. No hubo compilación ni artefacto. Corrección: reconstruir `mod.json` como objeto JSON desde el manifiesto válido anterior y validar que la raíz sea un objeto antes de consultar sus campos. El siguiente commit corrigió el manifiesto y añadió una validación explícita del tipo de raíz JSON; el build exitoso posterior está registrado en la sección 13.


## 14. Continuidad — prueba de cámara superada; bloqueo por Z pendiente (v0.10.4-beta.1)

**Captura del usuario desde el Xiaomi 11 Lite 5G NE — 2026-12-18:**
- El HUD identifica la versión activa como TESTER v0.10.4-beta.1.
- La fila del planner muestra B:16 CORE:16 SAVE:0.
- Contadores de bloqueo visibles: U:0, P:0, SH:0, CA:0, G:0, T:0, VZ:0, Z:16, BL:0, TX6:0.
- Comparada con la captura de v0.10.3-beta.1, la barrera de cámara cae a cero. La firma basada en eye/center/up resolvió el falso bloqueo observado anteriormente en esta muestra.
- La barrera activa en la nueva muestra es Z-order. El planner no informa ahorros de lotes: B y CORE siguen en 16 y SAVE en cero.
- Render reporta 81.2 FPS / 90 Hz y 12.0 ms en el frame mostrado; PEAK de sesión 1618.6 ms. Son lecturas instantáneas/de sesión y no un benchmark controlado ni prueba de mejora atribuible al mod.
- GLES: OpenGL ES 3.2, GPU Adreno 642L.
- Esto confirma en dispositivo el comportamiento corregido de la firma de cámara y el diagnóstico de bloqueos. No confirma un backend propio ni draw calls reales reducidas.

**Interpretación del bloqueo Z:**
- El planner compara exactamente `getZOrder()` de lotes adyacentes. Cocos documenta que Z-order establece el orden de dibujo relativo entre hermanos y reorganiza la lista de hijos; no equivale a `vertexZ`.
- No eliminar ni relajar esta barrera por el solo hecho de que impida SAVE. Primero hay que caracterizar los valores Z de los 16 lotes, su jerarquía/parent, el orden de `m_batchNodes` y el comportamiento visual de los nodos hermanos.
- Próxima investigación: registrar, en modo diagnóstico de solo lectura, el índice de cada lote, parent, zOrder, vertexZ y orden de visita; comprobar si las diferencias se pueden conservar dentro de una secuencia de geometría combinada. Hasta entonces, mantener la barrera y el render nativo.

**Estado:** v0.10.4-beta.1 está compilada, verificada y probada en el Xiaomi. La captura confirma CA:0 y deja Z como siguiente limitación a investigar. No se ha implementado ni probado todavía un backend de dibujo alternativo.


## 15. Continuidad — traza diagnóstica Z-order (v0.10.5-beta.1)

**Objetivo:** investigar el bloqueo `Z:16` observado en la prueba del Xiaomi de v0.10.4-beta.1 sin relajar ni eliminar la barrera que protege el orden de dibujo.

**Cambios de código:**
- `RenderCore.hpp/.cpp` incorpora `BatchOrderTrace` y `BatchOrderDiagnostics`, con arrays fijos (sin heap allocation) y saturación de contadores.
- Al aceptar cada lote visible/utilizable de `m_batchNodes`, `main.cpp` añade índice original, zOrder, identidad de padre (reducida a ordinal de primera aparición) y vertexZ.
- Calcula lotes totales, Z distintos, transiciones Z adyacentes, transiciones de padre, padres únicos, vertexZ no cero/inválido, monotonicidad no decreciente y secuencia de hasta 16 entradas.
- El perfilador anexa la secuencia `índice:zOrder/Pgrupo` a la línea BLOQ y muestra cuántas entradas se omitieron si supera 16.
- La etiqueta y README aclaran que la secuencia es el orden de iteración de `m_batchNodes`, NO el orden de visita de Cocos ni el orden real de draw calls.
- Se añaden tres pruebas host: estadísticas de Z/padres/vertexZ con índices filtrados y NaN, truncamiento de secuencia y truncamiento de valores únicos sin perder los contadores globales.
- La barrera Z, la jerarquía nativa y la ruta de dibujo se conservan intactas.

**Resultado del commit `4239205da7c8f03555139c962d6bc58ae8277e83`:** GitHub Actions run `50326021748` terminó con conclusión `success`. Pasaron validación de metadatos, PNG/ajustes, 14 pruebas host, compilación Android64, verificación interna del paquete y subida.

- Artifact ID `17240256691`, nombre `Render-v0.10.5-beta.1-Android64`; wrapper 105,901 bytes; SHA-256 `c5659c14faed37763c84ceaf9ec4cf5ea70efad6a4562d64c4e4d7d1ed9c9a0f`.
- Paquete interno `damian.render.geode`: 106,483 bytes; SHA-256 `4f39b0bc8102c378fdd13e9ef13af154ffd615c79c087df2e06f1498d846c163`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.5-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes con nombres ASCII.
- ZIP interno íntegro; logo 128×128; CRC válidos en IHDR/PLTE/tRNS/IDAT/IEND e IDAT descomprimible; SHA-256 del PNG `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64, SONAME exacto `damian.render.android64.so`.
- La auditoría independiente del artefacto de esta ejecución pasó. La prueba física de v0.10.5-beta.1 en el Xiaomi sigue pendiente; la traza no supone fusión de draw calls ni mejora de FPS.


## 16. Continuidad — legibilidad de la traza en móvil (v0.10.6-beta.1)

**Observación de la captura de usuario (Xiaomi 11 Lite 5G NE):**
- v0.10.5-beta.1 muestra la traza, pero el resumen completo y las 16 entradas quedaron concatenados en un único renglón a escala 0.14 y no se leen con claridad.
- En la captura se distinguen las estadísticas habituales, aproximadamente 91.3 FPS / 90 Hz y 11.5 ms en el frame mostrado, pero no es un benchmark. No inferir mejora por Render.

**Cambio de presentación:**
- Aumenta el alto del panel del 72% al 82% de pantalla (respetando el margen).
- Separa el renglón de bloqueos, resumen Z, secuencia y GLES.
- Divide la secuencia en dos renglones, ocho entradas cada uno, con fuente más grande.
- Mantiene el mismo origen de datos y los mismos contadores; no cambia planner ni barrera Z.

**Resultado del commit de código `2336e4944d69827d3dd5a19a08c541f03bfdde52`:** Actions run `50337699742` terminó con `success`. Pasaron validación de metadatos, validación de PNG/ajustes, 14 pruebas host, Android64, verificación interna y subida.

- Artifact ID `17245905160`, `Render-v0.10.6-beta.1-Android64`; wrapper 107,184 bytes; SHA-256 `5f291f963ba2357214fee943a1950b73db05d80ece6f3015de5a4a4b94ca704c`.
- Inner `damian.render.geode`: 107,847 bytes; SHA-256 `71f090f612093bd0dda2d105b776712d2c33b05994760d3373425e8ba799a433`.
- Manifiesto: `damian.render`, `v0.10.6-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes con nombres ASCII.
- ZIP interno íntegro; logo PNG 128×128, CRC válidos en todos los chunks, IDAT descomprimible, SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64, SONAME exacto `damian.render.android64.so`.
- La inspección del artefacto descargado coincide con el manifiesto, la imagen y el binario esperados. La prueba física de v0.10.6-beta.1 en Xiaomi sigue pendiente.


## 17. Continuidad — segunda mejora de legibilidad móvil (v0.10.7-beta.1)

Observación de la captura de usuario de v0.10.6-beta.1:
- Las filas separadas se muestran correctamente, pero la tipografía de métricas, bloqueos y traza continúa demasiado pequeña en el Xiaomi.
- No se afirma caída de FPS causada por el panel ni una mejora de rendimiento por la revisión; la captura aporta una observación de legibilidad.

Cambios:
- Panel: 82% → 90% del alto disponible (mantiene márgenes).
- Encabezados de gráficos: escala 0.28 → 0.33.
- Métricas: primario 0.22 → 0.28; secundario 0.20 → 0.26; bloqueos 0.17 → 0.26; resumen Z 0.16 → 0.25; secuencia A/B 0.15 → 0.25; GLES 0.15 → 0.24.
- Rótulos acortados y agrupados, sin descartar contadores.
- Filas reubicadas y separadas: y=104,88,72,56,40,24,8.
- No cambia el cálculo, la secuencia capturada, el planner, la barrera Z ni el renderer nativo.

Resultado: v0.10.7-beta.1 (source commit `09f958999cba18a16164426c2b83924f9c4ca8de`) pasó Actions run `50340415713` y subió el artifact `17246363718`. La captura del usuario confirma que esa versión está activa y que las filas se muestran, pero la tipografía sigue demasiado pequeña; esta nueva corrección aborda ese bug en v0.10.8-beta.1.


## 18. Continuidad — autoajuste de legibilidad del perfilador (v0.10.8-beta.1)

**Bug observado:** la captura del Xiaomi con v0.10.7-beta.1 muestra las filas separadas, pero el texto continúa demasiado pequeño. Las escalas 0.24–0.28 siguen siendo insuficientes. Además, setString cambia el contenido de las etiquetas, pero el código no recalcula la escala después de que cambie el ancho de la cadena.

**Corrección:**
- Añade setPerformanceGraphLabel. Aplica el texto, obtiene el ancho sin escalar y limita la escala preferida al ancho interior del panel menos 28 unidades.
- Se recalcula la escala después de cada actualización de FPS, métricas, bloqueos, resumen Z, secuencia A/B y GLES.
- Escalas preferidas: primario 0.48; secundario/bloqueos/resumen/secuencia 0.46; GLES 0.42; rótulos de gráficos 0.42; cierre 0.42.
- Al crear cada etiqueta del perfilador se ejecuta el mismo ajuste, después de añadirla al panel para disponer del ancho del padre.
- El ajuste solo cambia la representación en pantalla: planner, secuencia, datos, barrera Z y renderer nativo sin cambios.
- Los textos largos pueden usar una escala efectiva menor para caber sin recortarse.

**Resultado:** v0.10.8-beta.1 (commit 73b579971f16dc7849b9e6ee232545ad4031281f) terminó con Actions run 50358094502, conclusión success: validación de metadatos, PNG/ajustes, 14 pruebas host, Android64, verificación del paquete y subida, todos completados.
- Artifact ID 17253804911, Render-v0.10.8-beta.1-Android64; wrapper 108,232 bytes; SHA-256 fef3ff9331b06f52f99feecaf35e42cde232c7083dea02fdc3eaaaa318bd3a71.
- Inner damian.render.geode: 108,759 bytes; SHA-256 28eb5e3c9dfdfdf8b0def6958115a3a38800313bbc1655298c4e124c43582f7f.
- Manifiesto interno: ID damian.render, v0.10.8-beta.1, Geode 6.1.0, GD Android 2.2091; 20 ajustes y todos sus nombres ASCII.
- ZIP interno íntegro. PNG 128×128 con CRC correctos en IHDR/PLTE/tRNS/IDAT/IEND e IDAT descomprimible; SHA-256 del logo 747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1.
- Biblioteca damian.render.android64.so: ELF64 AArch64, SONAME exacto.
- Prueba de instalación de esta build en el Xiaomi sigue pendiente.

## 19. Auditoría de nombres de versión, UTF-8 y ortografía — v0.10.8-beta.1

**Compatibilidad de versión:**
- mod.json.version = v0.10.8-beta.1; coincide con la gramática permitida por el workflow (alpha/beta/prerelease con sufijo numérico opcional).
- CMakeLists.txt = project(damian.render VERSION 0.10.8); coincide con la base numérica después de quitar v y el sufijo beta.
- mod.json.geode = 6.1.0 sin prefijo v; Geometry Dash = 2.2091.
- El HUD obtiene la versión desde Mod::get()->getVersion().toVString(); no hay una versión antigua escrita manualmente en las cadenas del código.
- Actions run 50358094502 terminó success: validación de versión, PNG/ajustes, 14 pruebas host, Android64, verificación interna y upload, todos correctos.

**Compatibilidad de nombres, tildes y opciones:**
- Los 20 nombres de ajustes son ASCII deliberadamente, para evitar glifos ausentes en el juego. Algunos omiten tildes por presentación (Maximo, Resolucion, Diagnostico, etc.); esto no afecta carga ni claves internas.
- Las descripciones de ajustes son JSON UTF-8 válido y pueden contener tildes; no hay caracteres de reemplazo U+FFFD.
- Los valores acentuados de las opciones (Automático, Estabilidad sin caídas, Máxima potencia) se conservan exactamente en mod.json y coinciden con las comparaciones de C++; no eliminarlos de un solo lado.
- Los 20 IDs de mod.json.settings coinciden con los 20 accesos getSettingValue del código. No hay claves huérfanas, dependencias enable-if rotas, defaults fuera de rango, opciones predeterminadas ausentes ni nombres duplicados.
- No se hallaron faltas de ortografía o codificación que impidan cargar el mod. Los acentos omitidos en nombres son una decisión visual, no una incompatibilidad.

**Artefacto auditado:** wrapper SHA-256 fef3ff9331b06f52f99feecaf35e42cde232c7083dea02fdc3eaaaa318bd3a71; paquete interno SHA-256 28eb5e3c9dfdfdf8b0def6958115a3a38800313bbc1655298c4e124c43582f7f. Device test pendiente.

## 20. Continuidad — redistribución visual del perfilador (v0.10.9-beta.1)

**Captura aportada por el usuario — 2026-12-18:**
- Render aparece abierto en pantalla horizontal y el contador FPS está activo.
- La línea larga de FPS/frame/objetos/peak pasa por la zona inferior de la gráfica de tiempo por frame; las gráficas y la zona de texto quedan visualmente demasiado próximas.
- Las cadenas extensas de diagnóstico se encogen para caber en una sola línea, por lo que los valores son difíciles de leer aunque el ajuste evite el recorte.
- La traza, contadores y GPU sí están presentes en la captura; no se deben eliminar al mejorar el diseño.

**Cambios de v0.10.9-beta.1:**
- Divide la lectura principal en tres filas: FPS/frame/objetos/pico; B/CORE/SAVE/Q/TEX/GLOW; y costes V/M/R con actividad de partículas.
- Acorta el texto de BLOQ, resumen Z, secuencia A/B y capacidades GLES conservando todos sus valores.
- Aumenta el panel a 92% del ancho y 94% del alto disponible.
- Ajusta las líneas base de las gráficas a height - 100 y height - 164, con altura máxima 30; los títulos quedan 22 unidades por encima del máximo de cada curva.
- Coloca las ocho filas de datos entre y=118 y y=6, con separación uniforme de 16 unidades.
- No modifica el muestreo, la planificación sombra, m_batchNodes, la barrera Z, las métricas recogidas ni el renderer nativo.

**Estado:** cambios fuente/documentación preparados; validación CI, build Android64, auditoría del .geode y prueba física quedan pendientes. No afirmar que el texto ya se vea correctamente en el Xiaomi hasta recibir otra captura.


**Cierre de v0.10.9-beta.1 — auditoría final del artefacto (2026-12-18):**
- Commit fuente: `78c080fa9be599f7f2a9892daf8c0ca92f87e116`.
- GitHub Actions run `50363044692`: `completed / success`. Pasaron metadata, PNG/ajustes, 14 pruebas host, build Android64, verificación del paquete y subida.
- Artifact ID `17257180897`, nombre `Render-v0.10.9-beta.1-Android64`; wrapper ZIP 108,756 bytes; SHA-256 `aac433029d3ee07cf09a4c6fddf226d768135b23a4203c5e2c8584d73617b599`.
- Paquete interno `damian.render.geode`: 109,227 bytes; SHA-256 `e3b4837f7fcb31f7c03a31f20ab7200b1861947e52bf1846b2705d2709657f3a`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.9-beta.1`, Geode `6.1.0`, GD Android `2.2091`, 20 ajustes. Las 20 claves coinciden con las 20 lecturas C++.
- ZIP interno válido; logo PNG 128×128 (2,528 bytes), todos los CRC correctos e IDAT descomprimible; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: 369,984 bytes, ELF64 AArch64, SONAME `damian.render.android64.so`; SHA-256 `0e6873e5d441f80ac9a67a095cf6a7e079e508cb3998b59a64a1861386328f2a`.
- La revisión del paquete se hizo independientemente después de descargar el artefacto ligado al commit y al run indicados.
- La prueba física de v0.10.9-beta.1 en el Xiaomi sigue pendiente. No afirmar todavía que la legibilidad se haya validado en dispositivo.


## 21. Continuidad — inspector de extremos FPS (v0.10.10-beta.1)

**Solicitud del usuario:** añadir un botón que muestre información del punto de FPS mínimo y del punto de FPS máximo: FPS, cantidad de objetos y porcentaje del nivel, con una interfaz cómoda.

**Implementación:**
- PerformanceSample incorpora `levelPercent` junto a FPS, frame time y objectCount. Se registra con la misma muestra de 0.5 s mediante `PlayLayer::getCurrentPercent()`; los valores válidos se limitan a 0–100 y los ausentes permanecen como N/D.
- Nuevo botón EXTREMOS dentro del perfilador. Abre dos tarjetas comparativas con FPS MINIMO y FPS MAXIMO.
- Las tarjetas muestran FPS, OBJETOS, NIVEL y FRAME del mismo registro, calculando los extremos sobre el búfer circular de hasta 48 muestras (aprox. 24 s).
- La selección ignora FPS no finitos y conserva el primer punto en caso de empate. No copia el búfer ni asigna memoria dinámica; usa índices de la ventana circular.
- La misma entrada está disponible desde el perfilador abierto en gameplay o pausa. El botón X cierra la tarjeta y cerrar la gráfica limpia la tarjeta si permanece abierta.
- Se añade `PerformanceExtremes.hpp` y dos pruebas host para mínimos/máximos, empates, muestras vacías e infinitos/NaN.
- No se modifica la captura de FPS, el planificador sombra ni el renderer nativo.

**Resultado de CI y paquete:** commit fuente `fa6e4ef7909f7d5915b9d3fbd46d63d9a0fab6c7`; Actions run `50368195200` terminó `completed / success`. Las 16 pruebas host pasaron, Android64 se compiló, el paquete fue verificado y el artefacto se subió. Artifact ID `17258733576` (`Render-v0.10.10-beta.1-Android64`). Wrapper 113,060 bytes; SHA-256 `062b19f02db8b94db3fef81e6675c8b740da5e51a194323a89c45897b69763cb`. Paquete interno `damian.render.geode`: 113,827 bytes; SHA-256 `7857a1199b389ce75ffb6ef7b2d3b087a8c102292c947b81136f7f1674bfd7fc`. Manifiesto `damian.render` / `v0.10.10-beta.1` / Geode `6.1.0` / GD `2.2091`; 20 claves de ajustes coinciden con 20 claves únicas C++. PNG 128×128, todos los CRC correctos e IDAT descomprimible, SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`. Biblioteca AArch64: 378,656 bytes, SONAME `damian.render.android64.so`, SHA-256 `08e5c6221c2ec5f5867c2b0d21ee0d8ab3a206dffd80bf069009bc69ceb727f0`. La prueba física del botón en Xiaomi sigue pendiente; no afirmar que el diseño ya se probó en dispositivo.


**Revisión física posterior:** pendiente de captura del usuario con el botón EXTREMOS abierto. La compilación y auditoría del paquete no prueban por sí solas que la interfaz se vea correctamente en el Xiaomi.


## 22. Continuidad — excluir muestras de la pantalla de pausa (v0.10.11-beta.1)

**Captura del usuario — 2026-12-18:** la tarjeta de extremos de v0.10.10-beta.1 mostró FPS máximo de 93.1 y frame de 10.8 ms, y el usuario confirmó que ese punto fue tomado en pausa. La tarjeta estaba mezclando el rendimiento del nivel con el ritmo de dibujo del menú.

**Corrección:**
- La muestra `PerformanceSample` incorpora el indicador `paused`.
- `g_gameplayPaused` pasa a true en `RenderPauseLayer::onEnter` y vuelve a false en `onResume`, `onExit`, el inicio y el cierre del nivel.
- `recordPerformanceSample` guarda el estado con el mismo intervalo de 0.5 s que FPS, objetos, porcentaje y frame time.
- `findFpsExtremeIndices` recibe un predicado de elegibilidad, cuenta puntos finitos elegibles e ignora los pausados. Las tarjetas seleccionan solo `!sample.paused`.
- El título de las tarjetas ahora indica `SOLO JUEGO` y el número de muestras válidas. Si todas están pausadas/no hay muestras válidas, se muestra SIN MUESTRAS.
- La gráfica principal continúa mostrando FPS del juego y del menú; solo las tarjetas de extremos excluyen pausa.
- Se añaden dos pruebas host: un máximo pausado se ignora y una ventana totalmente pausada no produce extremos.
- No se modifica el intervalo de medición, el planner, el shader, el renderer nativo ni los valores de muestra históricos.

**Validación pendiente en este commit:** 18 pruebas host, Actions Android64, verificación ZIP/PNG/settings/ELF/SONAME, hashes del artefacto y nueva captura física del botón en Xiaomi.

**Entrada de change log:** 2026-12-18 — corregido el cálculo de extremos para no confundir los FPS de la pantalla de pausa con los de gameplay, a partir de la captura real del usuario. v0.10.11-beta.1.


## 23. Continuidad — Draw Divide Android y selección selectiva de 20 objetos (v0.10.12-beta.1)

**Solicitud:** integrar Draw Divide para Android y elegir 20 objetos para optimizar.

**Definición de objeto elegible:** hasta 20 GameObjects que ya tengan un glow sprite visible. Se priorizan por el área de su glow después de aplicar las transformaciones del nodo; empates conservan el orden de recorrido. Render oculta solo esos sprites de brillo. No elimina GameObjects ni cambia sprites principales, colisiones, triggers, físicas o draw calls del resto.

**Draw Divide Android:**
- Nuevo ajuste `draw-divide`, por defecto `false`. Requiere FPS bypass del juego por encima del refresco nativo para producir ciclos adicionales.
- Usa `readAndroidDisplayRefreshRate()` ya existente; si el Hz no es válido, o estamos en menú/editor/pausa, Render llama al director original sin dividir.
- El pacing acumula tiempo de pared entre entradas de `CCDirector::drawScene()` y dibuja una vez por intervalo de refresco. Reinicia fase al cambiar los Hz y falla abierto ante hitches grandes.
- En ciclos omitidos, si el director no está pausado, ejecuta `CCScheduler::update(getDeltaTime())`, procesa `getNextScene()/setNextScene()` y omite el visit/clear/swap completo. No llama `calculateDeltaTime_()`.
- FPS del perfilador representa los frames completos dibujados; TPS representa los ciclos del bucle de gameplay. El HUD muestra ambos.
- No altera RenderCore, el orden Z, shaders, buffers GLES o la ruta de dibujo nativa.

**Implementación de top-20:** `TopScoreSelector<Value,20>` usa una tabla fija sin heap. El score es área transformada del glow sprite; se guarda visibilidad original y se restaura al salir del nivel. Se añade el ajuste Draw Divide en mod.json (21 IDs totales; lecturas C++ sincronizadas).

**Pruebas host añadidas:** cuatro casos para top-20, empates/orden/score inválido, pacing a 90 Hz a partir de 240 llamadas/s y fallback ante hitches/Hz inválidos. El workflow compila los tests con C++20 y warnings tratados como error.

**Limitaciones de validación:** un build Android64 no confirma que el bypass del juego invoque drawScene con mayor frecuencia que el panel en todos los dispositivos. Draw Divide permanece desactivado por defecto hasta prueba física en el Xiaomi. Requiere comparar FPS visual vs TPS y revisar controles/física antes de recomendarlo.

**Resultado de CI y paquete — commit `c1710fae17812c17e72f28c0df4413c6f98bb943`:** Actions run `50382333016` terminó `completed / success`. Pasaron metadata, recursos/21 ajustes, 22 pruebas host, compilación Android64, verificación y subida.
- Artifact ID `17262784871`, nombre `Render-v0.10.12-beta.1-Android64`; wrapper 116,455 bytes; SHA-256 `491525d68a9f4be939988aee75164f6274d3db30265a4423da1b09259f7be41e`.
- Paquete interno `damian.render.geode`: 117,094 bytes; SHA-256 `5114bfdfe4c6702c5a9c52005f63bbd6a44d69a7525a5d9d2dbb078ea5594f20`.
- Manifiesto: `damian.render`, `v0.10.12-beta.1`, Geode `6.1.0`, GD Android `2.2091`, 21 settings. Las claves C++ y el manifiesto coinciden.
- Logo PNG 128×128, 2,528 bytes, CRC correctos e IDAT válido; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: 381,976 bytes, ELF64 AArch64, SONAME exacto; SHA-256 `27a25ae2118341bf749b2a382e50369ea0b281b7737e328094516c7aa345725e`.
- Prueba física del Draw Divide y de la selección top-20 en el Xiaomi todavía pendiente; la build no demuestra una mejora de rendimiento real.


**Ajuste de pacing tras CI inicial:** la primera ejecución host de v0.10.12 detectó que la tolerancia epsilon anterior podía marcar un dibujo cuando el acumulador todavía estaba por debajo del intervalo; como no se descontaba ese intervalo, repetía el dibujo. Se eliminó la tolerancia: el render ahora ocurre solo si el acumulador alcanzó el intervalo y entonces se conserva el residuo con `fmod`. El test simulado de 240 ciclos/s a 90 Hz acepta 89–91 renders. La ejecución final `50382333016` superó los 22 casos host, compilación y paquete Android64.


## 24. Continuidad — corregir estática visual al interactuar (v0.10.13-beta.1)

**Reporte:** estática visual tipo TV al tocar durante gameplay y al interactuar con el menú de pausa, con Draw Divide activado.

**Identificación por revisión del port:**
- v0.10.12 medía el pacing con el tiempo de pared local entre entradas al hook, en vez de sincronizarlo con CCDirector::getActualDeltaTime() como Draw Divide original.
- El estado de pausa se activaba en PauseLayer::onEnter, después del inicio de customSetup; tampoco existían hooks para la selección/activación de botones Cocos ni protección explícita para press/release de gameplay.
- Las interacciones cambian estados visuales mientras el director puede estar en fase de omisión. Esto encaja con la estática reportada, pero se considera causa probable hasta una prueba física repetible.

**Corrección:**
- Pacer sincronizado con getActualDeltaTime().
- Helper drawDivideMaySkip bloquea skipping si no hay gameplay estable, hay pausa, escena pendiente, cooldown o dibujo completo forzado.
- Pausa marcada antes de PauseLayer::customSetup y mantenida hasta onResume/onExit.
- GJBaseGameLayer::handleButton aplica cooldown de 80 ms después de press/release.
- CCMenuItem::selected/unselected aplica 80 ms y activate 250 ms de dibujo completo; apertura/salida del menú pausa utiliza 500 ms.
- Se conserva el ciclo original: CCScheduler::update() seguido por setNextScene() en loops omitidos; si se cambia de escena, el siguiente ciclo debe ejecutar un dibujo completo.
- La lógica de cooldown y pacing se reinicia al iniciar/cerrar el nivel.
- Nuevo test host para los estados de seguridad.

**Pendiente:** 23 pruebas host, compilación Android64, auditoría del paquete .geode y prueba física en Xiaomi. No marcar la estática como resuelta hasta confirmar gameplay, taps, menú de pausa, reanudar, reiniciar y salir.


**Corrección de build v0.10.13:** la primera CI pasó los 23 tests host, pero C++ Android falló porque Geode requiere un include explícito de modificación para cada clase de $modify. Se agregó <Geode/modify/CCMenuItem.hpp> para el nuevo hook RenderMenuItem. Repetir Android64 y validar otras firmas antes de entregar.


## 25. Continuidad — anclar el primer dibujo al rearmar Draw Divide (v0.10.14-beta.1)

**Motivo:** después de que un toque/pausa reinicia el pacer o cambia la frecuencia de pantalla, la primera llamada válida podía quedar por debajo del intervalo objetivo y omitirse. Aunque el cooldown ya hubiera pasado, el primer ciclo de vuelta a Draw Divide podía no presentar un frame nuevo.

**Mejora:**
- Cuando DrawDividePacer no tiene un Hz de referencia o detecta un cambio significativo (>= 0.1 Hz), fija el nuevo objetivo, limpia el acumulador y devuelve `true` inmediatamente.
- El primer ciclo de cada fase termina así en un dibujo nativo completo; la acumulación empieza en la siguiente iteración.
- Los resets usados por input, pausa, salida de pausa y fallback heredan la garantía sin añadir hooks ni trabajo por frame.
- Los valores delta/Hz NaN, infinitos, cero, negativos o fuera de 30–360 Hz continúan fallando de forma segura y fuerzan el dibujo nativo.
- Los hitches mantienen su dibujo inmediato y borran la fase pendiente.
- No se modifica el scheduler, setNextScene, lógica de físicas, renderer, ni el valor por defecto del ajuste (false).

**Pruebas añadidas:** un caso para primer dibujo/reset/cambio de 90 a 120 Hz y otro para NaN, infinito, cero, negativo y Hz fuera de rango. La suite pasa de 23 a 25 casos.

**Estado al crear este commit:** validación host, CI, compilación Android64, inspección del paquete y prueba física en Xiaomi pendientes. No afirmar que la estática esté resuelta en dispositivo hasta recibir confirmación.


### Primer intento de CI v0.10.14 — corrección de registro de pruebas

Actions run `50442050338` pasó metadatos y validación de PNG/21 ajustes, pero falló al compilar las pruebas host: los dos casos nuevos estaban definidos y el ejecutable no los invocaba desde `main()`; `-Werror=unused-function` detuvo el job. Se añadieron ambas llamadas al registro de casos. Android64 no se ejecutó en ese intento porque el job host falla antes.


## 26. Crash Android SIGILL en CCMenuItem::unselected — v0.10.15-beta.1

**Evidencia aportada por el usuario (2026-12-19):**
- Geode v6.1.0, Android 13 / arm64-v8a, GD 2.2091.
- Signal 4 / SIGILL, Faulty Lib `libcocos2dcpp.so`, Faulty Mod `<Unknown>`.
- PC: `libcocos2dcpp.so + 0xd654e8`, simbolizado como `cocos2d::CCMenuItem::unselected() + 0x0`.
- La pila incluye una dirección de trampoline/hook no simbolizada y `CCMenuItemSprite::unselected() + 0x10`.
- El código de v0.10.13–v0.10.14 añadía un hook global `RenderMenuItem : CCMenuItem` para selected/unselected/activate y llamaba al método original a través de la modificación Geode. La dirección y el método del crash coinciden con la ruta hooked `unselected()`.

**Diagnóstico:** evidencia fuerte de incompatibilidad/fallo en el hook global CCMenuItem, aunque la confirmación causal final necesita retest físico. La indicación `Faulty Mod: <Unknown>` no identifica ni exonera al hook.

**Corrección en v0.10.15-beta.1:**
- Retirar la clase completa `RenderMenuItem : CCMenuItem` y el include `Geode/modify/CCMenuItem.hpp`.
- Mantener PauseLayer marcado desde `customSetup()` y excluido de Draw Divide hasta `onResume/onExit`; no necesita hook por botón mientras la capa completa está excluida.
- Mantener `GJBaseGameLayer::handleButton` para press/release de gameplay.
- Agregar una comprobación CI que falla si vuelve a aparecer la declaración del hook global.
- No añadir otro hook global sustituto durante esta corrección.

**Resultado CI y paquete — v0.10.15-beta.1:** Actions run `50507357988` terminó success; 25 pruebas host, build Android64, verificación del paquete y upload pasaron. Artifact ID `17317991154`.

**Primera prueba física reportada por tester (2026-12-19):**
- Aeternus: 60 FPS estables.
- Grief: 60 FPS estables.
- Botones del menú y abrir/cerrar pausa: sin cierre/crash, según confirmación del tester.
- No se proporcionó el modelo del dispositivo; no extrapolar este resultado a todos los Android.

**Estado:** primera validación física exitosa para esas pruebas y ese tester. Faltan más dispositivos, sesiones largas y niveles variados. La versión v0.10.14-beta.1 sigue desaconsejada.


## 27. Perfil de Astral Divinity y presupuesto adaptativo de glow — v0.10.16-beta.1

**Investigación del nivel:**
- Astral Divinity corresponde al ID 58811846. Pointercrate indica 147.426 objetos y anota que una optimización previa redujo el conteo alrededor de 50%.
- Se ha descrito un cuello de botella de GPU por cientos de nubes transparentes superpuestas (overdraw), que puede ser más costoso en móviles que el simple número de objetos.
- El conteo y el overdraw no son equivalentes. Las mejoras de glow y partículas no eliminan el overdraw de esas nubes.

**Cambios:**
- Nuevo ajuste `astral-divinity-auto-ldm` (true por defecto). Detecta el ID 58811846 y activa, antes de inicializar el nivel, la ruta LDM nativa de GD; después habilita Extra LDM como el modo ULDM existente. El usuario puede desactivarlo si prefiere conservar calidad visual.
- Nuevo ajuste `glow-object-limit` (0–64, default 20). Amplía el selector fijo a un máximo de 64 candidatos y permite personalizar cuántos sprites glow se ocultan.
- Nuevo ajuste `adaptive-glow-budget` (true por defecto). Para niveles con al menos 100.000 objetos, duplica el límite elegido sin exceder 64.
- Solo se ocultan sprites glow. Se conservan GameObjects principales, colisiones, triggers y físicas; la visibilidad original se restaura al salir del nivel.
- El ajuste adaptativo usa el recuento de objetos cargados como señal de densidad, no como medición de overdraw ni de GPU.

**Validación:**
- Host tests nuevos cubren el ID Astral, la opción activada/desactivada, el límite 100.000, opt-out y cap 64.
- Mantener las pruebas de Android64, verificación de paquete y retest físico como estados separados.
- El perfil Astral aprovecha el ULDM nativo del nivel, pero no debe describirse como una solución completa al overdraw de sus fondos transparentes.


## 28. Port Windows x64, metadatos Geode y revisión de textos — v0.10.18-beta.1

**Problemas detectados en la rama render antes del cambio:**
- `mod.json` identificaba el mod como `Render TESTER`, aunque el repositorio lo presentaba como Render.
- `mod.json.gd` declaraba solo `android: 2.2091`; faltaba `win`, por lo que el paquete no declaraba soporte de Windows.
- `about.md` comenzaba con `v0.10.15-beta.1` mientras `mod.json` y `changelog.md` estaban en `v0.10.17-beta.1`.
- Los nombres de ajustes omitían tildes y el workflow exigía ASCII, impidiendo corregir el español con Unicode.
- `src/main.cpp` incluía JNI y `unistd.h` sin separar las cabeceras específicas de Android; el refresco de pantalla y la detección de hardware eran solo Android.

**Cambios de v0.10.18-beta.1:**
- Nombre visible unificado como `Render`; ID `damian.render` sin cambios para conservar las instalaciones y ajustes.
- Versión `v0.10.18-beta.1` y CMake `0.10.18`; documentación y manifiesto sincronizados.
- Manifiesto declara GD `2.2091` para Android y Windows.
- Los includes JNI y POSIX quedan dentro de `__ANDROID__`; Windows usa `GetSystemInfo`, `GlobalMemoryStatusEx`, `MonitorFromWindow` y `EnumDisplaySettingsW`.
- Detección de dispositivo renombrada a genérica; Windows informa CPU, RAM y refresco sin invocar Java/JNI.
- Los nombres y descripciones de ajustes se corrigieron en español, con tildes. El validador exige texto UTF-8 no vacío en lugar de ASCII.
- El workflow construye Android64 en Linux y Win64 en Windows, usa `combine: true` y combina ambas bibliotecas en un mismo `.geode`.

**Verificación pendiente:** CI debe compilar los dos targets, validar que el paquete combinado incluya `damian.render.android64.so` y `damian.render.dll`, y subir el artefacto. La compilación Windows no equivale a una prueba de juego. No declarar el port como probado ni publicado en el índice de Geode hasta completar verificación y pruebas reales.


## 29. Windows build correction — CMake target_link_libraries signature

- The first v0.10.18-beta.1 CI run passed validation and Android64 compilation, but Windows configuration failed before compiling source.
- Exact CMake diagnostic: target `damian.render` already used the plain `target_link_libraries` signature in Geode's `setup_geode_mod`; the added Windows dependency used keyword signature `PRIVATE`, which CMake rejects when mixed.
- Corrected the Windows User32 dependency to the plain signature: `target_link_libraries(${PROJECT_NAME} user32)`.
- Android ARM64 build had succeeded in the same run. Windows and combined package must be rebuilt before release.


## 30. Version display and Windows CI validation correction — v0.10.19-beta.1 (2026-12-19)

**Reported problem:** Geode/release information appeared to show older Render versions instead of the newest source version.

**Verified source path:**
- The in-game HUD builds its version label from `Mod::get()->getVersion().toVString()`; it does not hardcode an old release number.
- `mod.json`, CMake, README, About and Changelog are synchronized to `v0.10.19-beta.1`.
- CI now requires the first version heading in both About and Changelog to equal `mod.json.version`; checking only for a historical mention is insufficient.

**Root cause of the stale build:**
- Actions run `50524754639` failed in `Validate manifest, source and settings` before either platform build.
- Exact diagnostic: `Windows User32 link dependency is missing`.
- CMake used `target_link_libraries(${PROJECT_NAME} user32)`, while the validator still searched for the obsolete `PRIVATE user32` form. The validator blocked the new build.
- The validator now checks the plain-signature line and guards the dynamic HUD version source.

**Version bump and delivery boundary:**
- Source metadata is bumped to `v0.10.19-beta.1` and CMake base `0.10.19` so the combined Android/Windows package is distinct from the previously delivered Android-only `v0.10.18-beta.1` package.
- The new package is not ready until validation, host tests, both platform builds, combine and artifact inspection pass.
- Device and PC testing remain separate; do not mark either as physically tested without user confirmation.


## 31. CI follow-up — indentation in the User32 validation regex (2026-12-19)

Actions run `50525387392` reached the updated validator but stopped with `Windows User32 link dependency is missing or has an unexpected CMake signature`. The CMake line was correct and indented inside `if (WIN32)`; the new regex incorrectly required it to start at column zero. The pattern now allows leading/trailing spaces and tabs while still checking the plain CMake signature. The current source version remains `v0.10.19-beta.1`; no package was produced by the failed run. Re-run full CI and verify both platform binaries before delivery.


## 32. Windows x64 GLES build fix — v0.10.20-beta.1 (2026-12-19)

**Failure observed in Actions run `50525456605`:**
- Validation, PNG integrity, host tests and Android ARM64 all passed.
- Windows reached C++ compilation and failed in `src/renderer/RenderCapabilities.cpp` because the runner does not provide the Android GLES2 header `GLES2/gl2.h`.
- The Android artifact from that failed combined run is not a cross-platform package. No combine job ran.

**Correction:**
- Guard the GLES2 include and all GLES entry points with `__ANDROID__`.
- Provide a linkable empty desktop implementation of `queryCurrentGlesCapabilities()`; do not emulate or call GLES from the Windows target.
- The shared performance panel says `GL: diagnóstico GLES solo en Android` on desktop instead of retrying an unavailable GLES context forever.
- Compile `RenderCapabilities.cpp` in host tests and assert the desktop stub remains unavailable; CI validates that the GLES include and probing call remain Android-only.
- Bump the source to `v0.10.20-beta.1` / CMake `0.10.20` so the eventual combined package is distinguishable from the Android-only `v0.10.19-beta.1` build.

**Status:** source correction committed; full Android64 + Win64 build, combine, artifact inspection and PC runtime test remain separate gates. The native Geometry Dash renderer and RenderCore shadow-planning semantics are unchanged.


## 33. Draw Divide — corregir delta de simulación y artefactos al tocar (v0.10.21-beta.1)

**Reporte del tester (2026-12-19):** con Draw Divide activado aparece estática gris al tocar; la partida se acelera y el jugador cambia de posición.

**Causa raíz identificada en el hook:**
- El pacer leía `getActualDeltaTime()` aunque la ruta nativa de `CCDirector::drawScene` no se ejecuta en un ciclo omitido. Por tanto, ese valor no representa el intervalo entre llamadas omitidas.
- En cada ciclo omitido se llamaba `CCScheduler::update(getDeltaTime())` sin refrescar primero el reloj del Director. `getDeltaTime()` podía conservar el delta de la última llamada nativa y reutilizarlo varias veces, avanzando la simulación más tiempo del transcurrido.
- La protección anterior observaba `GJBaseGameLayer::handleButton`, pero no cubría por sí sola todas las rutas táctiles/teclado del Director.

**Corrección preparada en v0.10.21-beta.1:**
- El pacer recibe `frameMs / 1000`, medido con `steady_clock` entre entradas consecutivas al hook.
- Antes del scheduler, cada ciclo omitido ejecuta `CCDirector::calculateDeltaTime()` para avanzar el reloj interno una sola vez y usar el delta actual de ese ciclo.
- Se engancha `CCDirector::noteInput`; toda entrada fuerza el próximo dibujo nativo completo y rearma el pacer. El cooldown de gameplay se amplía a 250 ms.
- Se mantiene el gate de pausa, escena pendiente y transición; no se reintroduce el hook global `CCMenuItem` que coincidió con el SIGILL histórico.
- Draw Divide vuelve a quedar desactivado por defecto hasta el retest físico.
- Se agrega un caso host con intervalos de llamada variables y validación CI para exigir el reloj, el scheduler y la protección de input.

**Validación:** fuente preparada; host tests, compilaciones Android ARM64 + Windows x64, paquete combinado, auditoría del artefacto y retest físico siguen pendientes. No afirmar que la aceleración ni la estática ya estén resueltas en dispositivo antes de esa prueba.


### CI correction — Draw Divide v0.10.21-beta.1

Actions run `50531667830` pasó checkout pero falló en el paso de validación antes de ejecutar PNG tests o builds. La causa fue una comprobación del validador que exigía una secuencia literal de salto de línea alrededor de la llamada del pacer; el código C++ ya usaba `frameMs / 1000.0`. Se simplificó la regla para comprobar la expresión de argumentos sin depender del formato de líneas. El artefacto no se produjo y no se considera validada esta versión.


## 34. Suspensión fail-closed de Draw Divide — v0.10.22-beta.1

**Nuevo reporte del tester (2026-12-19):** al activar Draw Divide la vista se desplaza lateralmente y regresa; al abrir la pausa aparece estática gris.

**Decisión de seguridad:** suspender la omisión de dibujos por completo, no limitarse a dejar el ajuste predeterminado en false. Los ajustes de Geode pueden conservar el valor true de una versión anterior, por lo que cambiar solo el default no protege instalaciones ya actualizadas.

**Cambios:**
- `drawDivideMaySkip()` devuelve siempre false en esta versión, independientemente del estado del ajuste y de los demás indicadores.
- `refreshRuntimeSettings()` lee el ajuste para compatibilidad, avisa si el usuario lo tenía activado y fuerza `g_cachedDrawDivideEnabled = false`.
- Los ciclos siguen siempre la ruta original `CCDirector::drawScene()`; se elimina del hook toda la rama de omisión y actualización manual del scheduler.
- La opción aparece como suspendida en Geode y su descripción aclara que el valor guardado no puede reactivar la función.
- El test host reemplaza la expectativa de omisión permitida por una prueba que exige fail-closed incluso en gameplay estable. CI valida también que no vuelva la actualización manual del scheduler dentro del hook.

**Alcance honesto:** esto desactiva la ruta que causa las regresiones reportadas; no demuestra que la implementación de Draw Divide esté corregida. Su reactivación requiere un diseño distinto y pruebas físicas de cámara, posición/velocidad, controles, pausa y reanudación.


**CI follow-up for v0.10.22-beta.1:**
- Run 50534126123 stopped because the validator still found the manual scheduler code inside the old inactive branch. That branch has now been removed from `RenderDirector::drawScene`.
- Run 50534296970 stopped because the validator still required a monotonic pacer call in the Director hook, which contradicts the suspension. The guard now rejects an active pacer instead.
- Both runs stopped at source validation; no Android/Windows binaries or package were produced by them.

## 35. Planificador de sincronización independiente — v0.10.23-beta.1 (2026-12-19)

**Diseño:** `src/renderer/DisplaySyncPlanner.hpp` es código puro; recibe FPS medidos, Hz detectados, perfil y objetivo personalizado, y devuelve un plan de destino, divisor y alineación. No llama al Director, CCScheduler, renderer ni a objetos de gameplay.

**Detección:** Android consulta el refresco activo mediante JNI y Windows consulta el modo actual del monitor del juego. El rango admitido pasa a 30–1000 Hz. La consulta es de solo lectura: Render no cambia los Hz físicos del teléfono o monitor.

**Perfiles:** Auto elige una cadencia del tipo pantalla/divisor entero y baja el objetivo en divisores enteros si la medición queda por debajo del umbral durante dos muestras. Hz nativo usa el refresco detectado. Los perfiles fijos y Personalizado conservan el objetivo pedido, lo limitan al refresco real y marcan si la relación queda fraccionaria. Personalizado admite 20–1000 FPS.

**Confirmación:** `listenForSettingChanges` intercepta los cambios de perfil manual y de objetivo personalizado. El valor nuevo se revierte primero y solo se guarda si el usuario confirma en `createQuickPopup`; cancelar conserva el valor anterior. Los avisos aclaran que el planificador es diagnóstico, que no cambia los Hz físicos y que no se garantiza una futura ruta experimental sin errores.

**Límite:** Draw Divide continúa suspendido. `drawDivideMaySkip()` debe seguir devolviendo false; `RenderDirector::drawScene()` debe ejecutar `CCDirector::drawScene()` en todos los ciclos; no se permite avanzar el scheduler manualmente. El planificador no ejecuta ninguna ruta de simulación ni cambia la física del jugador.

**Pruebas host nuevas:** frecuencias 30, 48, 50, 60, 72, 75, 90, 120, 144, 165, 240, 360, 400, 480, 500, 540 y 1000 Hz; step-down adaptativo; modos fijos, límites y valores no alineados; valores y refrescos inválidos. Las pruebas no sustituyen el test físico en Xiaomi ni en Windows.


## 36. Draw Divide con replay de escena — v0.10.24-beta.1 (2026-12-19)

**Arquitectura:** se elimina la ruta que salía antes de la llamada nativa al Director. Cada entrada a RenderDirector::drawScene acaba llamando exactamente una vez a CCDirector::drawScene. El delta, el único update del CCScheduler, los cambios de escena, la visita de notificaciones, el contador del Director y la presentación permanecen dentro de la implementación de Geometry Dash.

**Replay visual:** un hook en CCNode::visit compara el nodo actual con g_drawDivideVisitRoot, que solo se establece alrededor de la llamada nativa. El hook tiene una comparación de puntero en los nodos normales y solo sustituye la visita del nodo raíz activo. En los ciclos intermedios, se visita un sprite opaco que muestra una copia RGBA del último frame completo.

**Captura:** después de la visita raíz nativa y antes de las notificaciones del Director, Render copia el viewport con glCopyTexSubImage2D. La textura usa las dimensiones físicas del viewport y el sprite se escala al tamaño lógico de la ventana, invierte Y para corresponder a la orientación del framebuffer y utiliza blend GL_ONE, GL_ZERO para que un canal alpha no válido no haga transparente la captura. Los bindings pasan por ccGLBindTexture2D para mantener la caché de estado Cocos sincronizada.

**Fail-open:** no se reproduce una captura durante pausa, cooldown de input, transición, scene grid, escena invisible, viewport cambiado, framebuffer fuera de pantalla, textura inválida o captura ausente. Tras un gap largo se invalida el nombre GL sin borrarlo en un contexto posiblemente nuevo. Un ajuste true de versiones anteriores se resetea; solo se recuerda una confirmación asociada a la versión exacta del mod.

**Métricas:** FPS cuenta visitas completas de escena; TPS cuenta las llamadas del bucle de gameplay. Cuando Draw Divide está activo, el gobernador de partículas compara contra el objetivo visual para no interpretar el límite de dibujo como una pérdida de capacidad del juego.

**Pruebas host:** se prueban warm-up, caché ausente, estado invisible, pausa, transición, input, grid, 240→45 FPS, 60→37.5 FPS, invalidación y límites. No pueden validar GL, el contexto EGL/WGL ni la presentación física. El toggle permanece apagado por defecto hasta que se pruebe en dispositivos reales.


- 2026-12-19: v0.10.24-beta.1 Draw Divide redesign prepared on branch render. The Director's native call, delta, scheduler, transitions and present remain active on every loop; only the root-scene visit may replay an opaque RGBA texture. Added EGL/WGL context identity checks, framebuffer and viewport validation, GL-copy error handling, version-specific user consent, a pure frame gate, and host regression tests. CMake explicitly links EGL on Android and user32/opengl32 on Windows. CI and physical tests pending; do not call this device-verified.


- 2026-12-19: Actions run 97 (50557413276, commit 1ed4c135de69531022def631ac169ef3b7fd8278) passed manifest/settings validation and PNG CRC/decompression checks. The host test suite failed only in testDrawDivideFrameGateReanchorsAfterInputAndHitch: after a long hitch the pacer correctly forces a full draw, then resumes cached replay once the target interval accumulates; the test incorrectly expected the very next loop to be another full draw. The test was corrected to assert the actual cadence. Android/Windows build jobs were skipped because host tests failed; no package was produced. Rerun pending.


- 2026-12-19: Actions run 98 (50557503432, commit 2d1c0898e2f592cd8a2cdf473318fb0ecc037493) passed metadata validation, PNG validation and all 40 host tests. Android ARM64 then failed compiling src/main.cpp because the new CCNode $modify hook lacked the required Geode modifier header. Added the exact include <Geode/modify/CCNode.hpp> and a static validator guard. Windows build was still active when Android failed; no combined package was produced. CI rerun pending.


## 37. Build/merge Android + Windows + iOS — v0.10.25-beta.1 (2026-12-20)

- Adds gd.ios: 2.2091 to mod metadata and builds Geode's official iOS target on macos-latest.
- The single merged package must contain damian.render.android64.so, damian.render.dll, and damian.render.ios.dylib; its embedded manifest must declare Android/Windows/iOS 2.2091.
- iOS compilation uses TargetConditionals.h and OpenGLES ES2 headers; Geode's iOS platform CMake injects OpenGLES/UIKit/Foundation/etc. and sets iOS deployment target 14.0.
- Draw Divide is explicitly disabled on iOS, including saved true settings copied from Android/Windows. Attempting to enable it restores false and shows a popup because current context ownership supports only EGL/WGL, not EAGL.
- Host tests remain platform-neutral and do not prove the iOS device runtime. The three platform builds and combined package must all succeed in a new Actions run. Physical iOS install/load/HUD/menu tests remain pending.


- 2026-12-20: Before commit, the iOS branch was hardened further: the CCNode cached-scene replay modifier and the versioned Draw Divide consent global are excluded at compile time on Apple/iOS. iOS profile/custom FPS preferences are retained without showing Android/Windows-only confirmation dialogs; the Draw Divide toggle itself is forced off and rejects attempts to enable it.


- 2026-12-20: v0.10.25-beta.2 removes the two iOS link failures observed in run 100. All five CCMenuItemLabel target factories now use an iOS-inline CCMenuItem factory with the label attached as a child and a scale-aware hitbox. The ShaderLayer modifier applies CCTexture2D filtering directly on Apple builds, while Android/Windows still use the original toggleAntiAlias method. The validator now enforces those platform guards. Run 101 pending.

## 38. Draw Divide — invalidación por geometría completa de pantalla (v0.10.26-beta.1)

- La caché anterior comparaba solo ancho y alto físicos. Un cambio de origen X/Y o tamaño lógico con dimensiones físicas constantes podía dejar reutilizable una captura con escala o encuadre antiguos.
- Nuevo helper puro `DrawDivideSnapshotGeometry.hpp`: valida origen X/Y, ancho/alto físicos y ancho/alto lógico. Los tamaños lógicos deben ser finitos y positivos; se permite 0.01 unidades de tolerancia para redondeo.
- `RenderDirector::drawScene` invalida la caché antes del gate si cambia cualquier componente. La captura vuelve a validar los datos antes de crear/copiar textura. El siguiente dibujo sigue la ruta nativa y renueva la captura.
- No se cambia Director/scheduler, delta, simulación, input ni presentación. El gate conserva su comportamiento fail-open.
- Dos tests host cubren desplazamiento del viewport, cambio de tamaño lógico/físico, valores inválidos y tolerancia.
- Versión `v0.10.26-beta.1`; 42 pruebas host. Draw Divide sigue desactivado por defecto, no disponible en iOS y pendiente de prueba visual en Android/Windows.

## 39. Alivio adaptativo de decoración — v0.10.27-beta.1 (2026-12-20)

- El presupuesto de glow adaptativo se activa desde 50.000 objetos cargados y duplica el límite configurado con tope de 64.
- Se añade alivio visual temporal al gobernador existente: ante un fotograma de al menos 250 ms o FPS por debajo del 60 % del objetivo, si `automatic-emergency-relief` y `reduce-object-glow` están activos y el límite de brillos es mayor que cero, Render restaura la selección previa y oculta hasta los 64 sprites de brillo más grandes.
- Tras ocho muestras estables (aprox. cuatro segundos), reconstruye la selección con el presupuesto normal del usuario. También revierte el alivio al desactivar el ajuste o salir del nivel.
- La selección solo modifica `m_glowSprite->setVisible`; no elimina `GameObject`, no toca la capa principal, hitboxes, triggers, colisiones, scheduler ni física.
- El LDM sigue usando el camino nativo de Geometry Dash para filtrar únicamente objetos marcados High Detail; los niveles Platformer siguen excluidos del ULDM automático.
- Se actualizan textos de ajustes, README, About y pruebas de instalación. Las pruebas host conservan 42 casos y CI valida el umbral y la ruta del gobernador.
- CI y pruebas físicas Android/Windows/iOS pendientes para esta versión; la compilación no equivale a validar el rendimiento real.


## 40. Investigación de optimización y perfilador bajo demanda — v0.10.28-beta.1 (2026-12-20)

- Investigación documentada en `RENDER_OPTIMIZATION_RESEARCH.md`: diagnóstico CPU/GPU, lotes/atlas/estado, overdraw, texturas, LOD/culling, partículas, shaders, resolución, threading y límites reales de los hooks Geode.
- `TopScoreSelector` pasa de inserción ordenada O(N·K) a min-heap fijo O(N log K); mantiene el top-K, empates en orden de entrada y sin asignaciones dinámicas por candidato. `applyObjectGlowReduction` ordena una vez los candidatos al finalizar la exploración.
- El análisis `m_batchNodes`, las muestras históricas y los cronómetros de `updateVisibility`, `processMoveActions` y `processRotationActions` solo se ejecutan con la gráfica abierta. Al cerrarla no se hacen las lecturas de reloj ni el recorrido de lotes; las rutinas originales de Geometry Dash y los contadores FPS/TPS/watchdog siguen activos.
- Al reabrir la gráfica, Render limpia el búfer de muestras y las métricas de fase/lotes para que no se presenten datos antiguos como recientes.
- Se añadió una prueba determinista de 5.000 candidatos contra `stable_sort` como referencia. Suite host: 43 casos; `validate_mod.py` comprueba el heap y la compuerta de diagnóstico.
- No se modifica el Director, scheduler, `CCSpriteBatchNode::draw`, jerarquía de escenas, orden Z, input, colisiones ni físicas. RenderCore sigue siendo solo diagnóstico sombra.
- Estado al crear esta revisión: CI, artefacto y pruebas A/B físicas pendientes. No declarar mejora de FPS hasta medir la misma escena con perfilador cerrado/abierto y confirmar en equipos reales.


## 41. Diagnóstico GPU asíncrono — v0.10.29-beta.1 (2026-12-20)

- Primera fase de la hoja de ruta: medición GPU opcional, sin alterar la ruta de dibujo nativa.
- RenderCapabilities detecta el token exacto GL_EXT_disjoint_timer_query. Android resuelve dinámicamente las funciones EXT con eglGetProcAddress; se exige la totalidad de funciones requeridas y GL_QUERY_COUNTER_BITS_EXT > 0.
- El medidor usa cuatro query objects fijos en rotación, solo con la gráfica abierta. Evita iniciar una consulta si otra de tiempo ya está activa. Consulta primero disponibilidad y lee después el resultado; descarta muestras ante GL_GPU_DISJOINT_EXT.
- Las consultas se crean, consultan y liberan desde CCDirector::drawScene, en el hilo/contexto EGL. Al cerrar/reiniciar la gráfica, la liberación queda pendiente para el siguiente ciclo; ante cambio de contexto no se borran nombres GL desde un contexto ajeno.
- La medición envuelve la llamada nativa CCDirector::drawScene; esa llamada sigue ejecutándose una vez. No se reemplaza el renderer, no se llama a glFinish, no se cambia estado GL, orden Z, shaders, scheduler, simulación, colisiones o físicas.
- La fila GPU muestra promedio y cantidad de consultas completadas; N/D significa que no hay muestras válidas o que la extensión/funciones no están disponibles. Esta primera implementación es Android-only; Windows/iOS muestran N/D.
- Se añade src/renderer/GpuTimeWindow.hpp y tres pruebas host; la suite pasa de 43 a 46 casos. CI valida los guards de extensión, lectura asíncrona y ausencia de glFinish.
- La compilación universal y la prueba física quedan pendientes. No declarar que el Xiaomi 11 Lite 5G NE admite la extensión hasta comprobar TQ ON en ese dispositivo.

## 42. Captura oculta y muestreo GPU por subregión — v0.10.30-beta.1 (2026-12-20)

- El perfilador separa el estado de captura del estado de UI. GRAFICA → INICIAR CAPTURA inicia una sesión; cerrar el panel, reanudar y volver a pausar conserva las últimas 48 muestras. El botón pasa a CAPTURA ACTIVA — DETENER.
- Las muestras se recogen solo durante gameplay con el panel oculto, por lo que no incluyen el coste gráfico de la propia interfaz.
- La medición GPU de escena completa se toma una vez cada ocho pasadas del Director. En las demás pasadas se rota el sondeo de un lote de sprites y se capturan una llamada elegible de partículas y una visita de ShaderLayer con consultas no anidadas.
- Los promedios B/P/SH son tiempos por llamada representativa; no son una partición exacta del frame ni se deben sumar. GPU S es la muestra de la escena completa.
- updateVisibility acumula promedio, pico y número de invocaciones por intervalo.
- La instrumentación no cuantifica overdraw por píxel; eso requiere herramientas externas del driver. El código no cambia orden Z, shaders, colisiones, simulación ni la ruta nativa de dibujo.
- Tres pruebas host nuevas validan promedio/pico, rechazo de valores inválidos y reinicio de ventana; total 49 casos.
- Pendiente de confirmar en el dispositivo: distribución de muestras por región y comparación GPU S con panel oculto frente a la captura previa con panel visible.


## 43. Medición GPU independiente por lote — v0.10.31-beta.1 (2026-12-20)
- CI del commit 6879725ed5b0440939813058e1a58484d7d53b8a completada: pipeline multiplataforma run 50715781538 y universal run 50715781550, ambos success. Artefactos 17401539442 (.geode multiplataforma) y 17402293211 (ZIP universal, seis builds). Prueba física del perfil por lote pendiente.

- La captura ya no mezcla todos los CCSpriteBatchNode::draw en una única ventana. Se mantienen ocho GpuTimeWindow independientes (B0–B7), cada una asociada al índice original de PlayLayer::m_batchNodes.
- captureGpuBatchNodes refresca una tabla fija de punteros una vez por intervalo de captura. Mantiene los huecos de índice para que el significado de B0/B1/... no cambie si un batch está vacío o no disponible.
- El Director elige de manera rotatoria un índice disponible por frame de sondeo; el hook compara el puntero del nodo y solo abre la query del índice objetivo. La llamada nativa se ejecuta exactamente una vez.
- El perfil por lote se recopila independientemente del ajuste renderer-shadow-analysis. El resumen muestra hasta ocho índices; no afirma cubrir lotes más allá del índice 7.
- Tres pruebas host nuevas validan rotación, límite de ocho e índices inválidos; suite total 52 casos.
- No se modifica orden Z, shaders, blend, jerarquía, colisiones, simulación ni llamadas nativas; esta fase es medición solamente.
- README, TESTING y la guía de investigación quedaron sincronizados con el perfil por lote en esta misma revisión.
- Pendiente de confirmación en dispositivo: probar v0.10.31-beta.1 y enviar una captura con B0–B2 u otros índices ya separados.


## 44. Desglose CPU de visibilidad — v0.10.32-beta.1 (2026-12-21)

- Añade `VisibilityBreakdown.hpp` con el cálculo puro de REST: max(0, total de PlayLayer::updateVisibility menos PRE/AREA/ENTER/PART), rechazando totales no finitos/no positivos y fases inválidas.
- `RenderPlayLayer::updateVisibility` activa un depth gate solo durante captura activa con el panel oculto; reinicia acumuladores al entrar en la llamada raíz, conserva el depth en llamadas anidadas y cronometra una sola llamada original.
- RenderBaseGameLayer cronometra preUpdateVisibility, processAreaEffects, updateEnterEffects y updateParticles solo si el depth gate está activo. Sin captura, cada hook llama directamente al original y retorna.
- `processAreaEffects` selecciona el tipo vector correcto por versión de juego: gd::vector en 2.2081, std::vector en 2.2091.
- El panel añade el renglón VIS: PRE, AREA, ENTER, PART y REST; cada valor es promedio ms/muestra de la ventana. El renglón no pretende atribuir REST a una función única.
- Se agregan tres pruebas host; suite total: 55 casos. `validate_mod.py` comprueba helper, tests y los cuatro hooks.
- Invariantes: no se cambia el resultado de culling, la lista de objetos visibles, los eventos de entrada/área, las partículas, orden Z, shaders, físicas, colisiones o draw nativo. Las mediciones de reloj ocurren solo mientras el usuario solicita captura.
- Estado: CI Geode5/2.2081 Android/Windows/iOS y Geode6/2.2091 Android/Windows/iOS más paquete `.geode` y ZIP universal pendientes para esta revisión. No entregar artefactos hasta verificar el run asociado al commit final y el contenido de ambos paquetes.

# RENDER — CONTINUITY AND WORK RULES

Last updated: 2026-12-21 (America/Bogota) — Android ARM64 + Windows x64 + iOS ARM64 build/merge candidate v0.10.32-beta.1

This file is the persistent project handoff. At the beginning of every Render task, read this file and then inspect the live repository. This file is context, not a substitute for checking the current branch, code, workflow, build logs, and artifacts.

> **AVISO OBLIGATORIO:** also read `RENDER_AUDIT_2026-12-18.md` before touching versions, assets, packaging, installation, or testing. A ZIP-valid archive can still contain a Geode-invalid version tag or a corrupt PNG chunk.

## 1. Repository and target environment

- Repository: https://github.com/d8496387-ux/Bone-Progress-Tracker
- Working branch: `render`
- Mod ID: `damian.render`
- Project: Render, an experimental performance/diagnostics mod for Geometry Dash Android and Windows x64
- Main test phone: Xiaomi 11 Lite 5G NE, 90 Hz
- Device ABI: Android ARM64 / `arm64-v8a`
- Geometry Dash Android: 2.2.1, build/version `2.2091`
- Geode installed on the phone: v6.1.0

## 2. Project objective and implementation boundaries

Render is intended to provide FPS/diagnostic overlays, particle controls, adaptive performance options, experimental ShaderLayer render-target scaling, device profiles, critical-lag relief, a performance graph, individual glow handling, and RenderCore analysis.

Do not overstate capabilities:
- RenderCore v0.10.2-beta.1 analyses contiguous batch candidates with captured parent/shader/camera/grid/transform/vertex-Z/Z/blend state, exact input-order preservation and host tests.
- It still does not replace Geometry Dash's native renderer and does not issue replacement draw calls. The native path remains authoritative.
- A feature may be described as implemented, compiled, or device-tested only when evidence supports that exact status.
- Never hardcode a release version in the HUD; read the loaded mod metadata with `Mod::get()->getVersion().toVString()`.
- Never claim a device test passed unless the user confirms it.

## 3. Compatibility values for the current target

For the current Geode 6.1.0 SDK build, use these exact values in `mod.json`:

```json
{
  "geode": "6.1.0",
  "gd": {
    "android": "2.2091",
    "win": "2.2091"
  },
  "id": "damian.render",
  "version": "v0.10.24-beta.1"
}
```

Important version-format note:
- For this repository's pinned Geode 6.1.0 build, keep `mod.json.geode` exactly `"6.1.0"` WITHOUT a leading `v`. The current Geode CMake check extracts the shortened version but retains a leading `v`, so `"v6.1.0"` compares as `"v6.1"` against SDK `"6.1"` and fails. This is confirmed by project Actions run `50210263945` and Geode source: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/cmake/GeodeFile.cmake.
- Distinguish the CMake build check from runtime parsing: Geode's `VersionInfo::parse` accepts an optional leading `v`. Do not generalize either behavior to another SDK without inspecting its source and actual build log.
- `mod.json.version` is a separate field. Geode only recognizes the tags `alpha`, `beta`, and `prerelease` (the parser also accepts alias `pr`), with an optional numeric suffix. `-test` is invalid. Source: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/src/utils/VersionInfo.cpp.

## 4. Version and feature history

- `v0.9.1`: earlier Render performance build.
- `v0.10.0-alpha.1`: introduced RenderCore batch-planning analysis.
- `v0.10.1-test.1`: pause-menu graph button placement attempt; package was built for Geode 6.0.0 in a previous run.
- `v0.10.1-test.2`: compatibility/metadata correction for Geode 6.1.0 and pause-button testing. Successfully built; its Android64 package was verified in Actions run `50212493568`.
- `v0.10.1-test.3`: the archive and Android64 ELF compiled and passed prior Actions checks, but its `-test.3` tag is rejected by Geode's VersionInfo parser. Do not treat it as an installable release. Original artifact: 100,925 bytes; SHA-256 `6fde61eafb31bcb7e1a7d361d606d965dca2d2327c196da972773ac082e7816f`.
- `v0.10.1-beta.3`: final source commit `9ad775251b74106e08a70d9f9892c6563ee6ca9d` built successfully in Actions run `50219674213` (validation, Android64 build, package verification and upload all passed; artifact `17191793438`). The user installed it and confirmed Geode now displays the correct version on the Xiaomi. This confirms version identification/installation only, not custom rendering or performance gains.
- `v0.10.2-beta.1`: state-aware shadow planner, theoretical merge-savings metric and 10 host unit cases. Source commit `27b53245aa77ab79a4b042c00fca198fbd7d04bf`; Actions run `50221084635` completed successfully, including host tests, Android64 build, internal package verification and artifact upload. Artifact ID `17193810591`; inner `.geode` 98,626 bytes; SHA-256 `5046e39fc3c7f5534d36e392820c702e33a5fcce24671a367ec611cf05f1a6cc`; ELF64 AArch64, SONAME correct, PNG/manifest/archive valid. New device test pending.

The pause-menu button in test.1/test.2 is intended to be added after native pause controls exist, scan their menu-item hitboxes, and choose an available space in the main pause layer. The user confirmed v0.10.1-beta.3 shows the correct version, but has not yet confirmed the pause button or the v0.10.2-beta.1 graph changes on-device.

## 5. Last known failed build (before the current continuity commit)

- Branch: `render`
- Head commit: `d6264558b86df54cf84b4ae1bd7f7565d9b2bcde`
- Workflow run: `50210263945`
- Result: FAILED
- Metadata validation step: passed
- Android64 build step: failed in CMake
- Packaging and artifact upload: skipped
- Exact failure: target mod Geode version `v6.1.0` did not match installed SDK `6.1.0`.
- No valid `v0.10.1-test.2` artifact was produced by that run.

This repository state was inspected before the continuity update. At that point, both `mod.json` and workflow checks still expected `v6.1.0`; the current commit changes both to `6.1.0`.

## 6. Mandatory workflow for every code/configuration edit

1. Fetch the live `render` branch head. Never assume a remembered commit is still current.
2. Read the exact files being changed, including relevant headers/source, `mod.json`, and build workflow.
3. Inspect related recent commits and failed/successful Actions runs when they affect the change.
4. Preserve existing functionality and keep the edit narrowly scoped to the requested fix.
4a. Before any package build, validate `mod.json.version` against Geode's actual VersionTag grammar; never accept an arbitrary suffix such as `-test` merely because it begins with `v`.
4b. Validate PNG CRCs and actual image decoding, compare every setting key with source references, and validate all defaults/ranges/lists.
4c. For RenderCore changes, run the host-only test executable before Android build. Treat reductions as theoretical until actual GL calls and on-device output are measured.
4d. Never hook/skip `CCSpriteBatchNode::draw` or activate a replacement pipeline until the renderer roadmap's state inventory, geometry capture, rollback, visual comparison and device gates pass.
5. Update this file in the SAME commit as every code, configuration, version, build-workflow, or release-process edit. Add a dated entry under “Change log” describing files changed, the reason, and build result (or mark it pending).
6. Commit changes to branch `render` only after checking the branch head again. Use an expected-head/CAS update; if the branch moved, re-read and reconcile rather than overwriting.
7. Wait for the complete GitHub Actions run triggered by the new commit. Check the final conclusion and every relevant step, including validation, Android64 build, package verification, and artifact upload.
8. If a build fails, inspect its actual log, record the cause here, make the minimal correction, update this file in the same commit, and run the build again.
9. Never reuse an artifact from a failed run or an older commit as though it came from the latest source.

## 7. Mandatory artifact verification and delivery

Only deliver a `.geode` when the latest commit's Actions run is fully successful and the artifact can be verified.

Required checks:
- Download the artifact belonging to the successful run and confirm its commit/run association.
- Extract the workflow artifact wrapper and locate the actual `damian.render.geode`.
- Test the inner `.geode` as an archive (all members readable).
- Validate `logo.png` dimensions, decode IDAT, and verify CRC on every PNG chunk (including PLTE); compare its bytes with the packaged copy. Never transcribe binary Base64 manually. The exact original logo SHA-256 is `1097bf603aa742a17d9bd6da325daa6f5d9510e97e646d082d5c71ee2ccde145`.
- Validate all setting IDs, types, defaults, ranges, and one-of values against the C++ code; check names are ASCII. CI must enforce this.
- Read the inner `mod.json` and confirm ID `damian.render`, exact intended Render version, Geode `6.1.0`, and Geometry Dash `2.2091` for Android and Windows.
- Extract the Android library and confirm ELF64 / AArch64 (`arm64-v8a`) and exact SONAME; verify the Windows DLL is present.
- Calculate SHA-256 and record package size/hash.
- Deliver the actual `.geode` file, not the outer Actions ZIP.
- If any check cannot be completed, say exactly what remains unverified and do not provide a download link.

Permanent user instruction: compile the newest code, wait for the entire build to finish, verify the real package, and only then send the `.geode`.

## 8. User testing and communication

After a verified delivery, ask the user to confirm the installed mod version in Geode and whether the in-game HUD shows the corresponding tester version. For the pause graph issue, request a screenshot of the pause menu if the button is still missing.

Do not ask the user to repeat environment details already recorded here. Keep explanations in Spanish unless the user changes language. Be direct, distinguish compile success from device testing, and never claim unconfirmed results.

## 9. Change log

- 2026-12-17: Added this continuity file. Corrected `mod.json` and both workflow Geode-version assertions from `v6.1.0` to `6.1.0`, based on the failure in run `50210263945` and the Geode v6.1.0 CMake check. The resulting `v0.10.1-test.2` Android64 package passed run `50212493568` and was verified.
- 2026-12-17: Prepared `v0.10.1-test.3`: bumped `mod.json`; changed the HUD to read Geode's loaded version through `Mod::get()->getVersion().toVString()`; synchronized README, about, changelog, testing, and build instructions; restricted the Render build workflow to branch `render`; and added a check that the numeric CMake base version matches the manifest version. Actions run `50214310440` completed successfully for this source commit. The inner package hash and size are recorded in the version history above; device testing remains pending.


## 10. RenderCore development state

- Last device-observed build: `v0.10.7-beta.1`; user screenshot confirms separated rows but the diagnostic text remains too small. Current candidate `v0.10.13-beta.1` protects Draw Divide from tap/pause/scene artifacts; top-20 glow, FPS/TPS and pause-filtered extrema remain active.
- v0.10.4: state-aware contiguous planner, camera eye/center/up signature, blocker diagnostics, read-only GLES inventory and host tests. The on-device test confirms `CA:0`; `Z:16` is now the visible barrier.
- Tests cover state equality, transform/program/parent/camera/grid barriers, signed Z, blend, six-texture boundary, preserved A-B-A order, invalid inputs, 64-bit totals, clear/reset, extension tokens, and equivalent/different/unknown camera states.
- The v0.10.4 screenshot reports `B:16 CORE:16 SAVE:0`, `CA:0` and `Z:16`; other blocker counters are zero. Render reports 81.2 FPS / 90 Hz and 12.0 ms for the captured frame, with a session peak of 1618.6 ms. GLES identifies OpenGL ES 3.2 / Adreno 642L. This confirms the new camera signature on-device, not a renderer backend or performance gain.
- Read `RENDER_CORE_ROADMAP.md` before future renderer edits.

## 10A. Mandatory audit record — 2026-12-18

Read `RENDER_AUDIT_2026-12-18.md` before packaging or reinstalling Render. Do not reuse Actions artifact `50218606732`: it compiled, but independent CRC validation rejected its PNG.

Hard stops for every future release:
- Reject `-test` and undocumented prerelease suffixes before building. Use the strict workflow regex; current candidate is `v0.10.24-beta.1`.
- Keep `mod.json.geode` exactly `6.1.0` without `v` for this pinned build. Runtime parser allowance does not override the CMake comparison.
- Validate every PNG chunk CRC and decode the logo; visual appearance alone does not detect a corrupt PLTE.
- Confirm all 26 setting IDs exactly match code, validate types/defaults/ranges/one-of, and keep the display names ASCII for the current game font.
- A user-edited or manually repacked `.geode` is not a CI release. Build from the exact source commit, verify the latest Actions artifact, then keep device testing as a separate unconfirmed state.
- Keep only one package with mod ID `damian.render`; Geode rejects duplicate IDs during queueing. Source: https://github.com/geode-sdk/geode/blob/3ec5843a9e313a697f15518189be01c3ad7d18d4/loader/src/loader/LoaderImpl.cpp.

## 11. Change log

- 2026-12-18: Audited user-supplied `damian.render.geode` (97,123 bytes; SHA-256 `4867ba6eab8248f0754ea35fe0e67435ffb092d7b4cd0ed5c3aaeb7ff88e57ac`). ZIP valid; manifest `v0.10.1-beta.3`, ID `damian.render`, `geode: v6.1.0`, GD `2.2091`, 20 settings. PNG 128×128; all chunk CRCs pass. Library is ELF64 AArch64 with SONAME `damian.render.android64.so`. Artifact is user-supplied, not tied to a source commit/Actions run and not device-tested. Its `geode: v6.1.0` is accepted by runtime VersionInfo parsing but fails this repository's pinned CMake target comparison; source keeps `6.1.0` without prefix. Root repository `logo.png` had invalid PLTE CRC and is replaced with the verified image from the package. Fourteen setting names normalized to ASCII; all 20 IDs match code and defaults/ranges/lists checked. Source version changed to `v0.10.1-beta.3`, workflow now rejects invalid tags. New Actions build and device test pending.

- 2026-12-18: Incorporated the supplied package audit into source: `mod.json` now uses `v0.10.1-beta.3` and keeps `geode: 6.1.0` without prefix; corrected root PNG from the audited package; changed 14 names to ASCII; added strict version-tag CI validation; updated README, BUILD, TESTING, about, changelog, and `RENDER_AUDIT_2026-12-18.md`. Commit `dfdfed7b0abc42a4255d11a23c072b438a80dbe9`; build status pending because no Actions run was returned for the direct Git ref update. Device test pending.


- 2026-12-18: Reaudited artifact from Actions run `50218606732` and found the source logo transfer had changed three bytes; PLTE and IDAT CRCs failed despite the successful build/package steps. Rejected that artifact. Restored the logo using byte-exact Base64 generated from the original user-uploaded package and expanded CI to validate source PNG chunk CRCs/IDAT, setting IDs and metadata, packaged-logo byte equality, and ELF SONAME. Corrective commit/build and physical device test pending.

- 2026-12-18: Reaudited Actions artifact `50218606732`: build/package steps completed, but independent inspection found PLTE/IDAT CRC failures caused by three altered logo bytes. Rejected the artifact. Restored exact 4,360-byte PNG from the user's original package (SHA-256 `1097bf603aa742a17d9bd6da325daa6f5d9510e97e646d082d5c71ee2ccde145`). Added CI checks for PNG CRC/decompression and package byte equality, settings/code parity and values, ASCII names, ELF AArch64 and SONAME. Corrected Python escape sequences; PNG validator dry-run passed. New Actions run and device test pending.

- 2026-12-18: Actions run `50219372420` detected invalid PLTE CRC in the previous source logo and stopped before compilation; that is the expected safety gate. Re-exported the visually preserved original logo as an optimized 32-color PNG (2,528 bytes; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`); checked 128×128 dimensions, IHDR/PLTE/tRNS/IDAT/IEND CRCs, and IDAT decompression before upload. This is not byte-identical to the user upload but is a verified re-encoding of its visual. New commit/build pending; never install artifacts from runs `50218606732`, `50219202462`, or `50219372420`.

- 2026-12-18: User confirmed v0.10.1-beta.3 now displays correctly in Geode on the Xiaomi. This confirms installed-version identification only. Began v0.10.2-beta.1: added state-aware planner, theoretical merge metric, 10 host tests and CI test gate; bumped manifest/CMake base to 0.10.2 and updated docs/roadmap/audit. Android Actions and new device tests pending.

- 2026-12-18: v0.10.2-beta.1 source commit `27b53245aa77ab79a4b042c00fca198fbd7d04bf` passed GitHub Actions run `50221084635` (host planner tests, Android64 build, Geode package verification and upload). Artifact `17193810591`; inner package 98,626 bytes; SHA-256 `5046e39fc3c7f5534d36e392820c702e33a5fcce24671a367ec611cf05f1a6cc`. Verified manifest `damian.render` / `v0.10.2-beta.1` / Geode `6.1.0` / GD `2.2091`, valid ZIP, valid 128×128 PNG CRC/decompression, 20 setting keys exactly match code, and ELF64 AArch64 with expected SONAME. User has not yet tested this new version physically.


## 12. Continuidad — RenderCore v0.10.3-beta.1 (2026-12-18)

**Capturas del usuario analizadas:**
- Una captura muestra Render `v0.10.2-beta.1`; la otra muestra la versión anterior `v0.10.1-beta.3`. No tratarlas como la misma compilación.
- Ambas muestran `B:16 CORE:16 SAVE:0`: en esas muestras no se encontró ninguna fusión potencial; no hay evidencia de reducción de draw calls.
- El perfilador de Render muestra cerca de 59–60 FPS y unos 15.6–16.4 ms en las muestras visibles. Los picos de sesión mostrados son aproximadamente 879.8 y 941.3 ms; `PEAK` es el máximo del intervalo de sesión, no el tiempo medio actual ni un diagnóstico de la causa.
- El texto de FPS superpuesto arriba usa `PLAY`, mientras que el HUD de Render usa `DISPLAY`; no comparar como si fueran el mismo contador o la misma fuente.
- Los datos confirman que el planner sombra necesita explicar los bloqueos, no que el backend propio ya optimice el nivel.

**Trabajo añadido para v0.10.3-beta.1:**
- `BatchPlanner` guarda exactamente un motivo principal por cada intento de unir un lote al rango previo: estado desconocido, padre, shader, cámara, grid, transformación, vertex Z, Z-order, mezcla o límite de seis texturas.
- El perfilador muestra una fila `BLOQ` con los contadores. Sirve para explicar por qué `SAVE` es cero; no representa llamadas GLES realmente evitadas.
- Se añade `RenderCapabilities.*`: consulta de solo lectura desde `CCDirector::drawScene` sobre el contexto GLES activo. Registra vendor, GPU, versión GLES/GLSL, límites de textura/unidades/atributos/varyings, precisión fragment highp y extensiones relevantes.
- La consulta se reintenta cada segundo mientras el contexto no esté disponible. No cambia estado GL, no usa `glGetError` y no envía geometría.
- Se añaden pruebas host de los bloqueos del planner y del reconocimiento exacto de extensiones.
- Roadmap: fase 2 de inventario GLES parcial implementada; captura de geometría y backend alternativo siguen pendientes.

**Reglas de seguridad y validación que siguen vigentes:**
- No interceptar ni saltar `CCSpriteBatchNode::draw`, ni sustituir el draw nativo.
- `SAVE` y los contadores `BLOQ` son datos del planificador sombra, no FPS ni draw calls reales.
- Leer este archivo y `RENDER_AUDIT_2026-12-18.md` antes de cada tarea; leer además `RENDER_CORE_ROADMAP.md` antes de tocar renderer.
- Mantener `mod.json.geode = "6.1.0"` sin prefijo, usar solo tags Geode admitidas, validar PNG/ajustes/ELF/SONAME y comprobar el artefacto interno tras el build completo.
- La captura muestra `v0.10.2-beta.1` en ejecución, pero no sustituye una confirmación explícita de prueba funcional de la nueva versión `v0.10.3-beta.1`.

**Resultado del commit `33b431726c2a3fd4ca741fd1c70123bfb00e3d1e`:** GitHub Actions run `50223908655` terminó con conclusión `success`. Todos los pasos pasaron: validación de metadatos, recursos y ajustes; 11 pruebas host; compilación Android64; verificación interna del paquete; subida del artefacto.

- Artifact: `17194027938`, `Render-v0.10.3-beta.1-Android64`; wrapper 102,090 bytes; digest SHA-256 `7ef2aa36102e19fbba8a6dd415c0d597e43a86ace5813a296bde63e139b8bb2b`.
- Paquete interno: `damian.render.geode`, 102,437 bytes; SHA-256 `d6c44ce906d0274ed971ee548e74717183e27007814b16f3071e0a39bd8fc495`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.3-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes, todos los nombres ASCII.
- ZIP interno íntegro; logo 128×128, PNG chunks y CRC válidos, IDAT descomprimible; logo SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64; SONAME `damian.render.android64.so`.
- Captura de geometría, backend alternativo y prueba física en el Xiaomi siguen pendientes. No afirmar todavía mejoras de FPS ni reemplazo del renderer nativo.

La auditoría independiente se hizo sobre el artefacto de la ejecución exacta ligada a ese commit.

## 13. Continuidad — firma de cámara refinada (v0.10.4-beta.1)

**Prueba física de v0.10.3-beta.1 aportada por el usuario:**
- La captura confirma que el HUD muestra TESTER v0.10.3-beta.1 y que el panel de Render está operativo.
- La fila del planner muestra B:16 CORE:16 SAVE:0; no hubo fusiones candidatas ni reducción medida de llamadas.
- En BLOQ, el único motivo no cero que se distingue es CA (cámara). Los demás motivos visibles son cero.
- La línea GLES identifica OpenGL ES 3.2 y GPU Adreno 642L. Esto prueba que el inventario se consulta dentro del juego en el Xiaomi; no prueba un backend de dibujo propio.
- El rendimiento visible ronda 54–56 FPS en esa captura. No inferir que Render aumentó FPS a partir de una sola medición.

**Hallazgo de código:** la versión anterior comparaba la dirección de CCCamera*. El header de Cocos en Geode declara que cada CCNode tiene su propio CCCamera y expone los vectores eye/center/up. Por tanto, la dirección del objeto no equivale al estado de cámara y puede producir un bloqueo falso cuando dos objetos distintos tienen los mismos parámetros. Referencias leídas: Geode loader/include/Geode/cocos/base_nodes/CCNode.h y Geode loader/include/Geode/cocos/CCCamera.h.

**Cambio de v0.10.4-beta.1:**
- Añade cameraState[9] y cameraStateKnown al estado del planner.
- Captura los nueve valores eye/center/up mediante getters de CCCamera y exige que sean finitos.
- Compara esos valores exactamente. Una cámara nula, estado no finito o diferencia de vectores sigue siendo un bloqueo CA.
- No elimina la barrera de cámara ni relaja otras comprobaciones. No cambia el orden de lotes ni el renderer nativo.
- Pruebas host: dos estados con mismos vectores se agrupan; diferentes vectores bloquean; cámara desconocida bloquea; grid sigue bloqueando.
- Roadmap: fase 1 de planificación refinada. Inventario GLES permanece como fase 2 parcial. Captura de geometría y backend alternativo siguen pendientes.

**Resultado del commit `db3db25dda1be1ac79043cb80c1573f17495ac2f`:** GitHub Actions run `50306701878` terminó con conclusión `success`. Pasaron validación de metadatos, auditoría de recursos y ajustes, pruebas host del planner, compilación Android64, verificación interna del paquete y subida.

- Artifact: `17231357096`, `Render-v0.10.4-beta.1-Android64`; wrapper ZIP 102,621 bytes; digest SHA-256 `fc4db5601bc3b1cdb68e9e52548c302c26c3bb34fe483c6ef576a0d2680cf840`.
- Paquete interno `damian.render.geode`: 103,001 bytes; SHA-256 `15b6f3360d25b434e6bf6a3bd1b0e52b565e23f98e399f4014d410cbb331b079`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.4-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes y nombres ASCII.
- ZIP interno íntegro; PNG 128×128 con CRC en todos los chunks e IDAT descomprimible; PNG SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64; SONAME `damian.render.android64.so`.
- La inspección independiente del artefacto descargado de esta ejecución coincide con los metadatos y recursos esperados. La prueba física de v0.10.4-beta.1 se confirmó posteriormente; resultado detallado en la sección 14.

La primera ejecución `50306545574` falló únicamente por el manifiesto serializado como cadena; no produjo artefacto y está registrada arriba. No reutilizar artefactos de ese intento.



- 2026-12-18: La primera ejecución de v0.10.4-beta.1, run `50306545574`, falló en `Validate mod metadata` antes de las pruebas host y el build. Causa exacta: `mod.json` se serializó accidentalmente como una cadena JSON en vez de un objeto; `jq` devolvió `Cannot index string with string "geode"`. No hubo compilación ni artefacto. Corrección: reconstruir `mod.json` como objeto JSON desde el manifiesto válido anterior y validar que la raíz sea un objeto antes de consultar sus campos. El siguiente commit corrigió el manifiesto y añadió una validación explícita del tipo de raíz JSON; el build exitoso posterior está registrado en la sección 13.


## 14. Continuidad — prueba de cámara superada; bloqueo por Z pendiente (v0.10.4-beta.1)

**Captura del usuario desde el Xiaomi 11 Lite 5G NE — 2026-12-18:**
- El HUD identifica la versión activa como TESTER v0.10.4-beta.1.
- La fila del planner muestra B:16 CORE:16 SAVE:0.
- Contadores de bloqueo visibles: U:0, P:0, SH:0, CA:0, G:0, T:0, VZ:0, Z:16, BL:0, TX6:0.
- Comparada con la captura de v0.10.3-beta.1, la barrera de cámara cae a cero. La firma basada en eye/center/up resolvió el falso bloqueo observado anteriormente en esta muestra.
- La barrera activa en la nueva muestra es Z-order. El planner no informa ahorros de lotes: B y CORE siguen en 16 y SAVE en cero.
- Render reporta 81.2 FPS / 90 Hz y 12.0 ms en el frame mostrado; PEAK de sesión 1618.6 ms. Son lecturas instantáneas/de sesión y no un benchmark controlado ni prueba de mejora atribuible al mod.
- GLES: OpenGL ES 3.2, GPU Adreno 642L.
- Esto confirma en dispositivo el comportamiento corregido de la firma de cámara y el diagnóstico de bloqueos. No confirma un backend propio ni draw calls reales reducidas.

**Interpretación del bloqueo Z:**
- El planner compara exactamente `getZOrder()` de lotes adyacentes. Cocos documenta que Z-order establece el orden de dibujo relativo entre hermanos y reorganiza la lista de hijos; no equivale a `vertexZ`.
- No eliminar ni relajar esta barrera por el solo hecho de que impida SAVE. Primero hay que caracterizar los valores Z de los 16 lotes, su jerarquía/parent, el orden de `m_batchNodes` y el comportamiento visual de los nodos hermanos.
- Próxima investigación: registrar, en modo diagnóstico de solo lectura, el índice de cada lote, parent, zOrder, vertexZ y orden de visita; comprobar si las diferencias se pueden conservar dentro de una secuencia de geometría combinada. Hasta entonces, mantener la barrera y el render nativo.

**Estado:** v0.10.4-beta.1 está compilada, verificada y probada en el Xiaomi. La captura confirma CA:0 y deja Z como siguiente limitación a investigar. No se ha implementado ni probado todavía un backend de dibujo alternativo.


## 15. Continuidad — traza diagnóstica Z-order (v0.10.5-beta.1)

**Objetivo:** investigar el bloqueo `Z:16` observado en la prueba del Xiaomi de v0.10.4-beta.1 sin relajar ni eliminar la barrera que protege el orden de dibujo.

**Cambios de código:**
- `RenderCore.hpp/.cpp` incorpora `BatchOrderTrace` y `BatchOrderDiagnostics`, con arrays fijos (sin heap allocation) y saturación de contadores.
- Al aceptar cada lote visible/utilizable de `m_batchNodes`, `main.cpp` añade índice original, zOrder, identidad de padre (reducida a ordinal de primera aparición) y vertexZ.
- Calcula lotes totales, Z distintos, transiciones Z adyacentes, transiciones de padre, padres únicos, vertexZ no cero/inválido, monotonicidad no decreciente y secuencia de hasta 16 entradas.
- El perfilador anexa la secuencia `índice:zOrder/Pgrupo` a la línea BLOQ y muestra cuántas entradas se omitieron si supera 16.
- La etiqueta y README aclaran que la secuencia es el orden de iteración de `m_batchNodes`, NO el orden de visita de Cocos ni el orden real de draw calls.
- Se añaden tres pruebas host: estadísticas de Z/padres/vertexZ con índices filtrados y NaN, truncamiento de secuencia y truncamiento de valores únicos sin perder los contadores globales.
- La barrera Z, la jerarquía nativa y la ruta de dibujo se conservan intactas.

**Resultado del commit `4239205da7c8f03555139c962d6bc58ae8277e83`:** GitHub Actions run `50326021748` terminó con conclusión `success`. Pasaron validación de metadatos, PNG/ajustes, 14 pruebas host, compilación Android64, verificación interna del paquete y subida.

- Artifact ID `17240256691`, nombre `Render-v0.10.5-beta.1-Android64`; wrapper 105,901 bytes; SHA-256 `c5659c14faed37763c84ceaf9ec4cf5ea70efad6a4562d64c4e4d7d1ed9c9a0f`.
- Paquete interno `damian.render.geode`: 106,483 bytes; SHA-256 `4f39b0bc8102c378fdd13e9ef13af154ffd615c79c087df2e06f1498d846c163`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.5-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes con nombres ASCII.
- ZIP interno íntegro; logo 128×128; CRC válidos en IHDR/PLTE/tRNS/IDAT/IEND e IDAT descomprimible; SHA-256 del PNG `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64, SONAME exacto `damian.render.android64.so`.
- La auditoría independiente del artefacto de esta ejecución pasó. La prueba física de v0.10.5-beta.1 en el Xiaomi sigue pendiente; la traza no supone fusión de draw calls ni mejora de FPS.


## 16. Continuidad — legibilidad de la traza en móvil (v0.10.6-beta.1)

**Observación de la captura de usuario (Xiaomi 11 Lite 5G NE):**
- v0.10.5-beta.1 muestra la traza, pero el resumen completo y las 16 entradas quedaron concatenados en un único renglón a escala 0.14 y no se leen con claridad.
- En la captura se distinguen las estadísticas habituales, aproximadamente 91.3 FPS / 90 Hz y 11.5 ms en el frame mostrado, pero no es un benchmark. No inferir mejora por Render.

**Cambio de presentación:**
- Aumenta el alto del panel del 72% al 82% de pantalla (respetando el margen).
- Separa el renglón de bloqueos, resumen Z, secuencia y GLES.
- Divide la secuencia en dos renglones, ocho entradas cada uno, con fuente más grande.
- Mantiene el mismo origen de datos y los mismos contadores; no cambia planner ni barrera Z.

**Resultado del commit de código `2336e4944d69827d3dd5a19a08c541f03bfdde52`:** Actions run `50337699742` terminó con `success`. Pasaron validación de metadatos, validación de PNG/ajustes, 14 pruebas host, Android64, verificación interna y subida.

- Artifact ID `17245905160`, `Render-v0.10.6-beta.1-Android64`; wrapper 107,184 bytes; SHA-256 `5f291f963ba2357214fee943a1950b73db05d80ece6f3015de5a4a4b94ca704c`.
- Inner `damian.render.geode`: 107,847 bytes; SHA-256 `71f090f612093bd0dda2d105b776712d2c33b05994760d3373425e8ba799a433`.
- Manifiesto: `damian.render`, `v0.10.6-beta.1`, Geode `6.1.0`, GD Android `2.2091`; 20 ajustes con nombres ASCII.
- ZIP interno íntegro; logo PNG 128×128, CRC válidos en todos los chunks, IDAT descomprimible, SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: ELF64 AArch64, SONAME exacto `damian.render.android64.so`.
- La inspección del artefacto descargado coincide con el manifiesto, la imagen y el binario esperados. La prueba física de v0.10.6-beta.1 en Xiaomi sigue pendiente.


## 17. Continuidad — segunda mejora de legibilidad móvil (v0.10.7-beta.1)

Observación de la captura de usuario de v0.10.6-beta.1:
- Las filas separadas se muestran correctamente, pero la tipografía de métricas, bloqueos y traza continúa demasiado pequeña en el Xiaomi.
- No se afirma caída de FPS causada por el panel ni una mejora de rendimiento por la revisión; la captura aporta una observación de legibilidad.

Cambios:
- Panel: 82% → 90% del alto disponible (mantiene márgenes).
- Encabezados de gráficos: escala 0.28 → 0.33.
- Métricas: primario 0.22 → 0.28; secundario 0.20 → 0.26; bloqueos 0.17 → 0.26; resumen Z 0.16 → 0.25; secuencia A/B 0.15 → 0.25; GLES 0.15 → 0.24.
- Rótulos acortados y agrupados, sin descartar contadores.
- Filas reubicadas y separadas: y=104,88,72,56,40,24,8.
- No cambia el cálculo, la secuencia capturada, el planner, la barrera Z ni el renderer nativo.

Resultado: v0.10.7-beta.1 (source commit `09f958999cba18a16164426c2b83924f9c4ca8de`) pasó Actions run `50340415713` y subió el artifact `17246363718`. La captura del usuario confirma que esa versión está activa y que las filas se muestran, pero la tipografía sigue demasiado pequeña; esta nueva corrección aborda ese bug en v0.10.8-beta.1.


## 18. Continuidad — autoajuste de legibilidad del perfilador (v0.10.8-beta.1)

**Bug observado:** la captura del Xiaomi con v0.10.7-beta.1 muestra las filas separadas, pero el texto continúa demasiado pequeño. Las escalas 0.24–0.28 siguen siendo insuficientes. Además, setString cambia el contenido de las etiquetas, pero el código no recalcula la escala después de que cambie el ancho de la cadena.

**Corrección:**
- Añade setPerformanceGraphLabel. Aplica el texto, obtiene el ancho sin escalar y limita la escala preferida al ancho interior del panel menos 28 unidades.
- Se recalcula la escala después de cada actualización de FPS, métricas, bloqueos, resumen Z, secuencia A/B y GLES.
- Escalas preferidas: primario 0.48; secundario/bloqueos/resumen/secuencia 0.46; GLES 0.42; rótulos de gráficos 0.42; cierre 0.42.
- Al crear cada etiqueta del perfilador se ejecuta el mismo ajuste, después de añadirla al panel para disponer del ancho del padre.
- El ajuste solo cambia la representación en pantalla: planner, secuencia, datos, barrera Z y renderer nativo sin cambios.
- Los textos largos pueden usar una escala efectiva menor para caber sin recortarse.

**Resultado:** v0.10.8-beta.1 (commit 73b579971f16dc7849b9e6ee232545ad4031281f) terminó con Actions run 50358094502, conclusión success: validación de metadatos, PNG/ajustes, 14 pruebas host, Android64, verificación del paquete y subida, todos completados.
- Artifact ID 17253804911, Render-v0.10.8-beta.1-Android64; wrapper 108,232 bytes; SHA-256 fef3ff9331b06f52f99feecaf35e42cde232c7083dea02fdc3eaaaa318bd3a71.
- Inner damian.render.geode: 108,759 bytes; SHA-256 28eb5e3c9dfdfdf8b0def6958115a3a38800313bbc1655298c4e124c43582f7f.
- Manifiesto interno: ID damian.render, v0.10.8-beta.1, Geode 6.1.0, GD Android 2.2091; 20 ajustes y todos sus nombres ASCII.
- ZIP interno íntegro. PNG 128×128 con CRC correctos en IHDR/PLTE/tRNS/IDAT/IEND e IDAT descomprimible; SHA-256 del logo 747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1.
- Biblioteca damian.render.android64.so: ELF64 AArch64, SONAME exacto.
- Prueba de instalación de esta build en el Xiaomi sigue pendiente.

## 19. Auditoría de nombres de versión, UTF-8 y ortografía — v0.10.8-beta.1

**Compatibilidad de versión:**
- mod.json.version = v0.10.8-beta.1; coincide con la gramática permitida por el workflow (alpha/beta/prerelease con sufijo numérico opcional).
- CMakeLists.txt = project(damian.render VERSION 0.10.8); coincide con la base numérica después de quitar v y el sufijo beta.
- mod.json.geode = 6.1.0 sin prefijo v; Geometry Dash = 2.2091.
- El HUD obtiene la versión desde Mod::get()->getVersion().toVString(); no hay una versión antigua escrita manualmente en las cadenas del código.
- Actions run 50358094502 terminó success: validación de versión, PNG/ajustes, 14 pruebas host, Android64, verificación interna y upload, todos correctos.

**Compatibilidad de nombres, tildes y opciones:**
- Los 20 nombres de ajustes son ASCII deliberadamente, para evitar glifos ausentes en el juego. Algunos omiten tildes por presentación (Maximo, Resolucion, Diagnostico, etc.); esto no afecta carga ni claves internas.
- Las descripciones de ajustes son JSON UTF-8 válido y pueden contener tildes; no hay caracteres de reemplazo U+FFFD.
- Los valores acentuados de las opciones (Automático, Estabilidad sin caídas, Máxima potencia) se conservan exactamente en mod.json y coinciden con las comparaciones de C++; no eliminarlos de un solo lado.
- Los 20 IDs de mod.json.settings coinciden con los 20 accesos getSettingValue del código. No hay claves huérfanas, dependencias enable-if rotas, defaults fuera de rango, opciones predeterminadas ausentes ni nombres duplicados.
- No se hallaron faltas de ortografía o codificación que impidan cargar el mod. Los acentos omitidos en nombres son una decisión visual, no una incompatibilidad.

**Artefacto auditado:** wrapper SHA-256 fef3ff9331b06f52f99feecaf35e42cde232c7083dea02fdc3eaaaa318bd3a71; paquete interno SHA-256 28eb5e3c9dfdfdf8b0def6958115a3a38800313bbc1655298c4e124c43582f7f. Device test pendiente.

## 20. Continuidad — redistribución visual del perfilador (v0.10.9-beta.1)

**Captura aportada por el usuario — 2026-12-18:**
- Render aparece abierto en pantalla horizontal y el contador FPS está activo.
- La línea larga de FPS/frame/objetos/peak pasa por la zona inferior de la gráfica de tiempo por frame; las gráficas y la zona de texto quedan visualmente demasiado próximas.
- Las cadenas extensas de diagnóstico se encogen para caber en una sola línea, por lo que los valores son difíciles de leer aunque el ajuste evite el recorte.
- La traza, contadores y GPU sí están presentes en la captura; no se deben eliminar al mejorar el diseño.

**Cambios de v0.10.9-beta.1:**
- Divide la lectura principal en tres filas: FPS/frame/objetos/pico; B/CORE/SAVE/Q/TEX/GLOW; y costes V/M/R con actividad de partículas.
- Acorta el texto de BLOQ, resumen Z, secuencia A/B y capacidades GLES conservando todos sus valores.
- Aumenta el panel a 92% del ancho y 94% del alto disponible.
- Ajusta las líneas base de las gráficas a height - 100 y height - 164, con altura máxima 30; los títulos quedan 22 unidades por encima del máximo de cada curva.
- Coloca las ocho filas de datos entre y=118 y y=6, con separación uniforme de 16 unidades.
- No modifica el muestreo, la planificación sombra, m_batchNodes, la barrera Z, las métricas recogidas ni el renderer nativo.

**Estado:** cambios fuente/documentación preparados; validación CI, build Android64, auditoría del .geode y prueba física quedan pendientes. No afirmar que el texto ya se vea correctamente en el Xiaomi hasta recibir otra captura.


**Cierre de v0.10.9-beta.1 — auditoría final del artefacto (2026-12-18):**
- Commit fuente: `78c080fa9be599f7f2a9892daf8c0ca92f87e116`.
- GitHub Actions run `50363044692`: `completed / success`. Pasaron metadata, PNG/ajustes, 14 pruebas host, build Android64, verificación del paquete y subida.
- Artifact ID `17257180897`, nombre `Render-v0.10.9-beta.1-Android64`; wrapper ZIP 108,756 bytes; SHA-256 `aac433029d3ee07cf09a4c6fddf226d768135b23a4203c5e2c8584d73617b599`.
- Paquete interno `damian.render.geode`: 109,227 bytes; SHA-256 `e3b4837f7fcb31f7c03a31f20ab7200b1861947e52bf1846b2705d2709657f3a`.
- Manifiesto interno: ID `damian.render`, versión `v0.10.9-beta.1`, Geode `6.1.0`, GD Android `2.2091`, 20 ajustes. Las 20 claves coinciden con las 20 lecturas C++.
- ZIP interno válido; logo PNG 128×128 (2,528 bytes), todos los CRC correctos e IDAT descomprimible; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: 369,984 bytes, ELF64 AArch64, SONAME `damian.render.android64.so`; SHA-256 `0e6873e5d441f80ac9a67a095cf6a7e079e508cb3998b59a64a1861386328f2a`.
- La revisión del paquete se hizo independientemente después de descargar el artefacto ligado al commit y al run indicados.
- La prueba física de v0.10.9-beta.1 en el Xiaomi sigue pendiente. No afirmar todavía que la legibilidad se haya validado en dispositivo.


## 21. Continuidad — inspector de extremos FPS (v0.10.10-beta.1)

**Solicitud del usuario:** añadir un botón que muestre información del punto de FPS mínimo y del punto de FPS máximo: FPS, cantidad de objetos y porcentaje del nivel, con una interfaz cómoda.

**Implementación:**
- PerformanceSample incorpora `levelPercent` junto a FPS, frame time y objectCount. Se registra con la misma muestra de 0.5 s mediante `PlayLayer::getCurrentPercent()`; los valores válidos se limitan a 0–100 y los ausentes permanecen como N/D.
- Nuevo botón EXTREMOS dentro del perfilador. Abre dos tarjetas comparativas con FPS MINIMO y FPS MAXIMO.
- Las tarjetas muestran FPS, OBJETOS, NIVEL y FRAME del mismo registro, calculando los extremos sobre el búfer circular de hasta 48 muestras (aprox. 24 s).
- La selección ignora FPS no finitos y conserva el primer punto en caso de empate. No copia el búfer ni asigna memoria dinámica; usa índices de la ventana circular.
- La misma entrada está disponible desde el perfilador abierto en gameplay o pausa. El botón X cierra la tarjeta y cerrar la gráfica limpia la tarjeta si permanece abierta.
- Se añade `PerformanceExtremes.hpp` y dos pruebas host para mínimos/máximos, empates, muestras vacías e infinitos/NaN.
- No se modifica la captura de FPS, el planificador sombra ni el renderer nativo.

**Resultado de CI y paquete:** commit fuente `fa6e4ef7909f7d5915b9d3fbd46d63d9a0fab6c7`; Actions run `50368195200` terminó `completed / success`. Las 16 pruebas host pasaron, Android64 se compiló, el paquete fue verificado y el artefacto se subió. Artifact ID `17258733576` (`Render-v0.10.10-beta.1-Android64`). Wrapper 113,060 bytes; SHA-256 `062b19f02db8b94db3fef81e6675c8b740da5e51a194323a89c45897b69763cb`. Paquete interno `damian.render.geode`: 113,827 bytes; SHA-256 `7857a1199b389ce75ffb6ef7b2d3b087a8c102292c947b81136f7f1674bfd7fc`. Manifiesto `damian.render` / `v0.10.10-beta.1` / Geode `6.1.0` / GD `2.2091`; 20 claves de ajustes coinciden con 20 claves únicas C++. PNG 128×128, todos los CRC correctos e IDAT descomprimible, SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`. Biblioteca AArch64: 378,656 bytes, SONAME `damian.render.android64.so`, SHA-256 `08e5c6221c2ec5f5867c2b0d21ee0d8ab3a206dffd80bf069009bc69ceb727f0`. La prueba física del botón en Xiaomi sigue pendiente; no afirmar que el diseño ya se probó en dispositivo.


**Revisión física posterior:** pendiente de captura del usuario con el botón EXTREMOS abierto. La compilación y auditoría del paquete no prueban por sí solas que la interfaz se vea correctamente en el Xiaomi.


## 22. Continuidad — excluir muestras de la pantalla de pausa (v0.10.11-beta.1)

**Captura del usuario — 2026-12-18:** la tarjeta de extremos de v0.10.10-beta.1 mostró FPS máximo de 93.1 y frame de 10.8 ms, y el usuario confirmó que ese punto fue tomado en pausa. La tarjeta estaba mezclando el rendimiento del nivel con el ritmo de dibujo del menú.

**Corrección:**
- La muestra `PerformanceSample` incorpora el indicador `paused`.
- `g_gameplayPaused` pasa a true en `RenderPauseLayer::onEnter` y vuelve a false en `onResume`, `onExit`, el inicio y el cierre del nivel.
- `recordPerformanceSample` guarda el estado con el mismo intervalo de 0.5 s que FPS, objetos, porcentaje y frame time.
- `findFpsExtremeIndices` recibe un predicado de elegibilidad, cuenta puntos finitos elegibles e ignora los pausados. Las tarjetas seleccionan solo `!sample.paused`.
- El título de las tarjetas ahora indica `SOLO JUEGO` y el número de muestras válidas. Si todas están pausadas/no hay muestras válidas, se muestra SIN MUESTRAS.
- La gráfica principal continúa mostrando FPS del juego y del menú; solo las tarjetas de extremos excluyen pausa.
- Se añaden dos pruebas host: un máximo pausado se ignora y una ventana totalmente pausada no produce extremos.
- No se modifica el intervalo de medición, el planner, el shader, el renderer nativo ni los valores de muestra históricos.

**Validación pendiente en este commit:** 18 pruebas host, Actions Android64, verificación ZIP/PNG/settings/ELF/SONAME, hashes del artefacto y nueva captura física del botón en Xiaomi.

**Entrada de change log:** 2026-12-18 — corregido el cálculo de extremos para no confundir los FPS de la pantalla de pausa con los de gameplay, a partir de la captura real del usuario. v0.10.11-beta.1.


## 23. Continuidad — Draw Divide Android y selección selectiva de 20 objetos (v0.10.12-beta.1)

**Solicitud:** integrar Draw Divide para Android y elegir 20 objetos para optimizar.

**Definición de objeto elegible:** hasta 20 GameObjects que ya tengan un glow sprite visible. Se priorizan por el área de su glow después de aplicar las transformaciones del nodo; empates conservan el orden de recorrido. Render oculta solo esos sprites de brillo. No elimina GameObjects ni cambia sprites principales, colisiones, triggers, físicas o draw calls del resto.

**Draw Divide Android:**
- Nuevo ajuste `draw-divide`, por defecto `false`. Requiere FPS bypass del juego por encima del refresco nativo para producir ciclos adicionales.
- Usa `readAndroidDisplayRefreshRate()` ya existente; si el Hz no es válido, o estamos en menú/editor/pausa, Render llama al director original sin dividir.
- El pacing acumula tiempo de pared entre entradas de `CCDirector::drawScene()` y dibuja una vez por intervalo de refresco. Reinicia fase al cambiar los Hz y falla abierto ante hitches grandes.
- En ciclos omitidos, si el director no está pausado, ejecuta `CCScheduler::update(getDeltaTime())`, procesa `getNextScene()/setNextScene()` y omite el visit/clear/swap completo. No llama `calculateDeltaTime_()`.
- FPS del perfilador representa los frames completos dibujados; TPS representa los ciclos del bucle de gameplay. El HUD muestra ambos.
- No altera RenderCore, el orden Z, shaders, buffers GLES o la ruta de dibujo nativa.

**Implementación de top-20:** `TopScoreSelector<Value,20>` usa una tabla fija sin heap. El score es área transformada del glow sprite; se guarda visibilidad original y se restaura al salir del nivel. Se añade el ajuste Draw Divide en mod.json (21 IDs totales; lecturas C++ sincronizadas).

**Pruebas host añadidas:** cuatro casos para top-20, empates/orden/score inválido, pacing a 90 Hz a partir de 240 llamadas/s y fallback ante hitches/Hz inválidos. El workflow compila los tests con C++20 y warnings tratados como error.

**Limitaciones de validación:** un build Android64 no confirma que el bypass del juego invoque drawScene con mayor frecuencia que el panel en todos los dispositivos. Draw Divide permanece desactivado por defecto hasta prueba física en el Xiaomi. Requiere comparar FPS visual vs TPS y revisar controles/física antes de recomendarlo.

**Resultado de CI y paquete — commit `c1710fae17812c17e72f28c0df4413c6f98bb943`:** Actions run `50382333016` terminó `completed / success`. Pasaron metadata, recursos/21 ajustes, 22 pruebas host, compilación Android64, verificación y subida.
- Artifact ID `17262784871`, nombre `Render-v0.10.12-beta.1-Android64`; wrapper 116,455 bytes; SHA-256 `491525d68a9f4be939988aee75164f6274d3db30265a4423da1b09259f7be41e`.
- Paquete interno `damian.render.geode`: 117,094 bytes; SHA-256 `5114bfdfe4c6702c5a9c52005f63bbd6a44d69a7525a5d9d2dbb078ea5594f20`.
- Manifiesto: `damian.render`, `v0.10.12-beta.1`, Geode `6.1.0`, GD Android `2.2091`, 21 settings. Las claves C++ y el manifiesto coinciden.
- Logo PNG 128×128, 2,528 bytes, CRC correctos e IDAT válido; SHA-256 `747624bc4ca1d248ff07f88d3126e7ca49a086daafd7760a4fb3b39ee26ec5c1`.
- Biblioteca `damian.render.android64.so`: 381,976 bytes, ELF64 AArch64, SONAME exacto; SHA-256 `27a25ae2118341bf749b2a382e50369ea0b281b7737e328094516c7aa345725e`.
- Prueba física del Draw Divide y de la selección top-20 en el Xiaomi todavía pendiente; la build no demuestra una mejora de rendimiento real.


**Ajuste de pacing tras CI inicial:** la primera ejecución host de v0.10.12 detectó que la tolerancia epsilon anterior podía marcar un dibujo cuando el acumulador todavía estaba por debajo del intervalo; como no se descontaba ese intervalo, repetía el dibujo. Se eliminó la tolerancia: el render ahora ocurre solo si el acumulador alcanzó el intervalo y entonces se conserva el residuo con `fmod`. El test simulado de 240 ciclos/s a 90 Hz acepta 89–91 renders. La ejecución final `50382333016` superó los 22 casos host, compilación y paquete Android64.


## 24. Continuidad — corregir estática visual al interactuar (v0.10.13-beta.1)

**Reporte:** estática visual tipo TV al tocar durante gameplay y al interactuar con el menú de pausa, con Draw Divide activado.

**Identificación por revisión del port:**
- v0.10.12 medía el pacing con el tiempo de pared local entre entradas al hook, en vez de sincronizarlo con CCDirector::getActualDeltaTime() como Draw Divide original.
- El estado de pausa se activaba en PauseLayer::onEnter, después del inicio de customSetup; tampoco existían hooks para la selección/activación de botones Cocos ni protección explícita para press/release de gameplay.
- Las interacciones cambian estados visuales mientras el director puede estar en fase de omisión. Esto encaja con la estática reportada, pero se considera causa probable hasta una prueba física repetible.

**Corrección:**
- Pacer sincronizado con getActualDeltaTime().
- Helper drawDivideMaySkip bloquea skipping si no hay gameplay estable, hay pausa, escena pendiente, cooldown o dibujo completo forzado.
- Pausa marcada antes de PauseLayer::customSetup y mantenida hasta onResume/onExit.
- GJBaseGameLayer::handleButton aplica cooldown de 80 ms después de press/release.
- CCMenuItem::selected/unselected aplica 80 ms y activate 250 ms de dibujo completo; apertura/salida del menú pausa utiliza 500 ms.
- Se conserva el ciclo original: CCScheduler::update() seguido por setNextScene() en loops omitidos; si se cambia de escena, el siguiente ciclo debe ejecutar un dibujo completo.
- La lógica de cooldown y pacing se reinicia al iniciar/cerrar el nivel.
- Nuevo test host para los estados de seguridad.

**Pendiente:** 23 pruebas host, compilación Android64, auditoría del paquete .geode y prueba física en Xiaomi. No marcar la estática como resuelta hasta confirmar gameplay, taps, menú de pausa, reanudar, reiniciar y salir.


**Corrección de build v0.10.13:** la primera CI pasó los 23 tests host, pero C++ Android falló porque Geode requiere un include explícito de modificación para cada clase de $modify. Se agregó <Geode/modify/CCMenuItem.hpp> para el nuevo hook RenderMenuItem. Repetir Android64 y validar otras firmas antes de entregar.


## 25. Continuidad — anclar el primer dibujo al rearmar Draw Divide (v0.10.14-beta.1)

**Motivo:** después de que un toque/pausa reinicia el pacer o cambia la frecuencia de pantalla, la primera llamada válida podía quedar por debajo del intervalo objetivo y omitirse. Aunque el cooldown ya hubiera pasado, el primer ciclo de vuelta a Draw Divide podía no presentar un frame nuevo.

**Mejora:**
- Cuando DrawDividePacer no tiene un Hz de referencia o detecta un cambio significativo (>= 0.1 Hz), fija el nuevo objetivo, limpia el acumulador y devuelve `true` inmediatamente.
- El primer ciclo de cada fase termina así en un dibujo nativo completo; la acumulación empieza en la siguiente iteración.
- Los resets usados por input, pausa, salida de pausa y fallback heredan la garantía sin añadir hooks ni trabajo por frame.
- Los valores delta/Hz NaN, infinitos, cero, negativos o fuera de 30–360 Hz continúan fallando de forma segura y fuerzan el dibujo nativo.
- Los hitches mantienen su dibujo inmediato y borran la fase pendiente.
- No se modifica el scheduler, setNextScene, lógica de físicas, renderer, ni el valor por defecto del ajuste (false).

**Pruebas añadidas:** un caso para primer dibujo/reset/cambio de 90 a 120 Hz y otro para NaN, infinito, cero, negativo y Hz fuera de rango. La suite pasa de 23 a 25 casos.

**Estado al crear este commit:** validación host, CI, compilación Android64, inspección del paquete y prueba física en Xiaomi pendientes. No afirmar que la estática esté resuelta en dispositivo hasta recibir confirmación.


### Primer intento de CI v0.10.14 — corrección de registro de pruebas

Actions run `50442050338` pasó metadatos y validación de PNG/21 ajustes, pero falló al compilar las pruebas host: los dos casos nuevos estaban definidos y el ejecutable no los invocaba desde `main()`; `-Werror=unused-function` detuvo el job. Se añadieron ambas llamadas al registro de casos. Android64 no se ejecutó en ese intento porque el job host falla antes.


## 26. Crash Android SIGILL en CCMenuItem::unselected — v0.10.15-beta.1

**Evidencia aportada por el usuario (2026-12-19):**
- Geode v6.1.0, Android 13 / arm64-v8a, GD 2.2091.
- Signal 4 / SIGILL, Faulty Lib `libcocos2dcpp.so`, Faulty Mod `<Unknown>`.
- PC: `libcocos2dcpp.so + 0xd654e8`, simbolizado como `cocos2d::CCMenuItem::unselected() + 0x0`.
- La pila incluye una dirección de trampoline/hook no simbolizada y `CCMenuItemSprite::unselected() + 0x10`.
- El código de v0.10.13–v0.10.14 añadía un hook global `RenderMenuItem : CCMenuItem` para selected/unselected/activate y llamaba al método original a través de la modificación Geode. La dirección y el método del crash coinciden con la ruta hooked `unselected()`.

**Diagnóstico:** evidencia fuerte de incompatibilidad/fallo en el hook global CCMenuItem, aunque la confirmación causal final necesita retest físico. La indicación `Faulty Mod: <Unknown>` no identifica ni exonera al hook.

**Corrección en v0.10.15-beta.1:**
- Retirar la clase completa `RenderMenuItem : CCMenuItem` y el include `Geode/modify/CCMenuItem.hpp`.
- Mantener PauseLayer marcado desde `customSetup()` y excluido de Draw Divide hasta `onResume/onExit`; no necesita hook por botón mientras la capa completa está excluida.
- Mantener `GJBaseGameLayer::handleButton` para press/release de gameplay.
- Agregar una comprobación CI que falla si vuelve a aparecer la declaración del hook global.
- No añadir otro hook global sustituto durante esta corrección.

**Resultado CI y paquete — v0.10.15-beta.1:** Actions run `50507357988` terminó success; 25 pruebas host, build Android64, verificación del paquete y upload pasaron. Artifact ID `17317991154`.

**Primera prueba física reportada por tester (2026-12-19):**
- Aeternus: 60 FPS estables.
- Grief: 60 FPS estables.
- Botones del menú y abrir/cerrar pausa: sin cierre/crash, según confirmación del tester.
- No se proporcionó el modelo del dispositivo; no extrapolar este resultado a todos los Android.

**Estado:** primera validación física exitosa para esas pruebas y ese tester. Faltan más dispositivos, sesiones largas y niveles variados. La versión v0.10.14-beta.1 sigue desaconsejada.


## 27. Perfil de Astral Divinity y presupuesto adaptativo de glow — v0.10.16-beta.1

**Investigación del nivel:**
- Astral Divinity corresponde al ID 58811846. Pointercrate indica 147.426 objetos y anota que una optimización previa redujo el conteo alrededor de 50%.
- Se ha descrito un cuello de botella de GPU por cientos de nubes transparentes superpuestas (overdraw), que puede ser más costoso en móviles que el simple número de objetos.
- El conteo y el overdraw no son equivalentes. Las mejoras de glow y partículas no eliminan el overdraw de esas nubes.

**Cambios:**
- Nuevo ajuste `astral-divinity-auto-ldm` (true por defecto). Detecta el ID 58811846 y activa, antes de inicializar el nivel, la ruta LDM nativa de GD; después habilita Extra LDM como el modo ULDM existente. El usuario puede desactivarlo si prefiere conservar calidad visual.
- Nuevo ajuste `glow-object-limit` (0–64, default 20). Amplía el selector fijo a un máximo de 64 candidatos y permite personalizar cuántos sprites glow se ocultan.
- Nuevo ajuste `adaptive-glow-budget` (true por defecto). Para niveles con al menos 100.000 objetos, duplica el límite elegido sin exceder 64.
- Solo se ocultan sprites glow. Se conservan GameObjects principales, colisiones, triggers y físicas; la visibilidad original se restaura al salir del nivel.
- El ajuste adaptativo usa el recuento de objetos cargados como señal de densidad, no como medición de overdraw ni de GPU.

**Validación:**
- Host tests nuevos cubren el ID Astral, la opción activada/desactivada, el límite 100.000, opt-out y cap 64.
- Mantener las pruebas de Android64, verificación de paquete y retest físico como estados separados.
- El perfil Astral aprovecha el ULDM nativo del nivel, pero no debe describirse como una solución completa al overdraw de sus fondos transparentes.


## 28. Port Windows x64, metadatos Geode y revisión de textos — v0.10.18-beta.1

**Problemas detectados en la rama render antes del cambio:**
- `mod.json` identificaba el mod como `Render TESTER`, aunque el repositorio lo presentaba como Render.
- `mod.json.gd` declaraba solo `android: 2.2091`; faltaba `win`, por lo que el paquete no declaraba soporte de Windows.
- `about.md` comenzaba con `v0.10.15-beta.1` mientras `mod.json` y `changelog.md` estaban en `v0.10.17-beta.1`.
- Los nombres de ajustes omitían tildes y el workflow exigía ASCII, impidiendo corregir el español con Unicode.
- `src/main.cpp` incluía JNI y `unistd.h` sin separar las cabeceras específicas de Android; el refresco de pantalla y la detección de hardware eran solo Android.

**Cambios de v0.10.18-beta.1:**
- Nombre visible unificado como `Render`; ID `damian.render` sin cambios para conservar las instalaciones y ajustes.
- Versión `v0.10.18-beta.1` y CMake `0.10.18`; documentación y manifiesto sincronizados.
- Manifiesto declara GD `2.2091` para Android y Windows.
- Los includes JNI y POSIX quedan dentro de `__ANDROID__`; Windows usa `GetSystemInfo`, `GlobalMemoryStatusEx`, `MonitorFromWindow` y `EnumDisplaySettingsW`.
- Detección de dispositivo renombrada a genérica; Windows informa CPU, RAM y refresco sin invocar Java/JNI.
- Los nombres y descripciones de ajustes se corrigieron en español, con tildes. El validador exige texto UTF-8 no vacío en lugar de ASCII.
- El workflow construye Android64 en Linux y Win64 en Windows, usa `combine: true` y combina ambas bibliotecas en un mismo `.geode`.

**Verificación pendiente:** CI debe compilar los dos targets, validar que el paquete combinado incluya `damian.render.android64.so` y `damian.render.dll`, y subir el artefacto. La compilación Windows no equivale a una prueba de juego. No declarar el port como probado ni publicado en el índice de Geode hasta completar verificación y pruebas reales.


## 29. Windows build correction — CMake target_link_libraries signature

- The first v0.10.18-beta.1 CI run passed validation and Android64 compilation, but Windows configuration failed before compiling source.
- Exact CMake diagnostic: target `damian.render` already used the plain `target_link_libraries` signature in Geode's `setup_geode_mod`; the added Windows dependency used keyword signature `PRIVATE`, which CMake rejects when mixed.
- Corrected the Windows User32 dependency to the plain signature: `target_link_libraries(${PROJECT_NAME} user32)`.
- Android ARM64 build had succeeded in the same run. Windows and combined package must be rebuilt before release.


## 30. Version display and Windows CI validation correction — v0.10.19-beta.1 (2026-12-19)

**Reported problem:** Geode/release information appeared to show older Render versions instead of the newest source version.

**Verified source path:**
- The in-game HUD builds its version label from `Mod::get()->getVersion().toVString()`; it does not hardcode an old release number.
- `mod.json`, CMake, README, About and Changelog are synchronized to `v0.10.19-beta.1`.
- CI now requires the first version heading in both About and Changelog to equal `mod.json.version`; checking only for a historical mention is insufficient.

**Root cause of the stale build:**
- Actions run `50524754639` failed in `Validate manifest, source and settings` before either platform build.
- Exact diagnostic: `Windows User32 link dependency is missing`.
- CMake used `target_link_libraries(${PROJECT_NAME} user32)`, while the validator still searched for the obsolete `PRIVATE user32` form. The validator blocked the new build.
- The validator now checks the plain-signature line and guards the dynamic HUD version source.

**Version bump and delivery boundary:**
- Source metadata is bumped to `v0.10.19-beta.1` and CMake base `0.10.19` so the combined Android/Windows package is distinct from the previously delivered Android-only `v0.10.18-beta.1` package.
- The new package is not ready until validation, host tests, both platform builds, combine and artifact inspection pass.
- Device and PC testing remain separate; do not mark either as physically tested without user confirmation.


## 31. CI follow-up — indentation in the User32 validation regex (2026-12-19)

Actions run `50525387392` reached the updated validator but stopped with `Windows User32 link dependency is missing or has an unexpected CMake signature`. The CMake line was correct and indented inside `if (WIN32)`; the new regex incorrectly required it to start at column zero. The pattern now allows leading/trailing spaces and tabs while still checking the plain CMake signature. The current source version remains `v0.10.19-beta.1`; no package was produced by the failed run. Re-run full CI and verify both platform binaries before delivery.


## 32. Windows x64 GLES build fix — v0.10.20-beta.1 (2026-12-19)

**Failure observed in Actions run `50525456605`:**
- Validation, PNG integrity, host tests and Android ARM64 all passed.
- Windows reached C++ compilation and failed in `src/renderer/RenderCapabilities.cpp` because the runner does not provide the Android GLES2 header `GLES2/gl2.h`.
- The Android artifact from that failed combined run is not a cross-platform package. No combine job ran.

**Correction:**
- Guard the GLES2 include and all GLES entry points with `__ANDROID__`.
- Provide a linkable empty desktop implementation of `queryCurrentGlesCapabilities()`; do not emulate or call GLES from the Windows target.
- The shared performance panel says `GL: diagnóstico GLES solo en Android` on desktop instead of retrying an unavailable GLES context forever.
- Compile `RenderCapabilities.cpp` in host tests and assert the desktop stub remains unavailable; CI validates that the GLES include and probing call remain Android-only.
- Bump the source to `v0.10.20-beta.1` / CMake `0.10.20` so the eventual combined package is distinguishable from the Android-only `v0.10.19-beta.1` build.

**Status:** source correction committed; full Android64 + Win64 build, combine, artifact inspection and PC runtime test remain separate gates. The native Geometry Dash renderer and RenderCore shadow-planning semantics are unchanged.


## 33. Draw Divide — corregir delta de simulación y artefactos al tocar (v0.10.21-beta.1)

**Reporte del tester (2026-12-19):** con Draw Divide activado aparece estática gris al tocar; la partida se acelera y el jugador cambia de posición.

**Causa raíz identificada en el hook:**
- El pacer leía `getActualDeltaTime()` aunque la ruta nativa de `CCDirector::drawScene` no se ejecuta en un ciclo omitido. Por tanto, ese valor no representa el intervalo entre llamadas omitidas.
- En cada ciclo omitido se llamaba `CCScheduler::update(getDeltaTime())` sin refrescar primero el reloj del Director. `getDeltaTime()` podía conservar el delta de la última llamada nativa y reutilizarlo varias veces, avanzando la simulación más tiempo del transcurrido.
- La protección anterior observaba `GJBaseGameLayer::handleButton`, pero no cubría por sí sola todas las rutas táctiles/teclado del Director.

**Corrección preparada en v0.10.21-beta.1:**
- El pacer recibe `frameMs / 1000`, medido con `steady_clock` entre entradas consecutivas al hook.
- Antes del scheduler, cada ciclo omitido ejecuta `CCDirector::calculateDeltaTime()` para avanzar el reloj interno una sola vez y usar el delta actual de ese ciclo.
- Se engancha `CCDirector::noteInput`; toda entrada fuerza el próximo dibujo nativo completo y rearma el pacer. El cooldown de gameplay se amplía a 250 ms.
- Se mantiene el gate de pausa, escena pendiente y transición; no se reintroduce el hook global `CCMenuItem` que coincidió con el SIGILL histórico.
- Draw Divide vuelve a quedar desactivado por defecto hasta el retest físico.
- Se agrega un caso host con intervalos de llamada variables y validación CI para exigir el reloj, el scheduler y la protección de input.

**Validación:** fuente preparada; host tests, compilaciones Android ARM64 + Windows x64, paquete combinado, auditoría del artefacto y retest físico siguen pendientes. No afirmar que la aceleración ni la estática ya estén resueltas en dispositivo antes de esa prueba.


### CI correction — Draw Divide v0.10.21-beta.1

Actions run `50531667830` pasó checkout pero falló en el paso de validación antes de ejecutar PNG tests o builds. La causa fue una comprobación del validador que exigía una secuencia literal de salto de línea alrededor de la llamada del pacer; el código C++ ya usaba `frameMs / 1000.0`. Se simplificó la regla para comprobar la expresión de argumentos sin depender del formato de líneas. El artefacto no se produjo y no se considera validada esta versión.


## 34. Suspensión fail-closed de Draw Divide — v0.10.22-beta.1

**Nuevo reporte del tester (2026-12-19):** al activar Draw Divide la vista se desplaza lateralmente y regresa; al abrir la pausa aparece estática gris.

**Decisión de seguridad:** suspender la omisión de dibujos por completo, no limitarse a dejar el ajuste predeterminado en false. Los ajustes de Geode pueden conservar el valor true de una versión anterior, por lo que cambiar solo el default no protege instalaciones ya actualizadas.

**Cambios:**
- `drawDivideMaySkip()` devuelve siempre false en esta versión, independientemente del estado del ajuste y de los demás indicadores.
- `refreshRuntimeSettings()` lee el ajuste para compatibilidad, avisa si el usuario lo tenía activado y fuerza `g_cachedDrawDivideEnabled = false`.
- Los ciclos siguen siempre la ruta original `CCDirector::drawScene()`; se elimina del hook toda la rama de omisión y actualización manual del scheduler.
- La opción aparece como suspendida en Geode y su descripción aclara que el valor guardado no puede reactivar la función.
- El test host reemplaza la expectativa de omisión permitida por una prueba que exige fail-closed incluso en gameplay estable. CI valida también que no vuelva la actualización manual del scheduler dentro del hook.

**Alcance honesto:** esto desactiva la ruta que causa las regresiones reportadas; no demuestra que la implementación de Draw Divide esté corregida. Su reactivación requiere un diseño distinto y pruebas físicas de cámara, posición/velocidad, controles, pausa y reanudación.


**CI follow-up for v0.10.22-beta.1:**
- Run 50534126123 stopped because the validator still found the manual scheduler code inside the old inactive branch. That branch has now been removed from `RenderDirector::drawScene`.
- Run 50534296970 stopped because the validator still required a monotonic pacer call in the Director hook, which contradicts the suspension. The guard now rejects an active pacer instead.
- Both runs stopped at source validation; no Android/Windows binaries or package were produced by them.

## 35. Planificador de sincronización independiente — v0.10.23-beta.1 (2026-12-19)

**Diseño:** `src/renderer/DisplaySyncPlanner.hpp` es código puro; recibe FPS medidos, Hz detectados, perfil y objetivo personalizado, y devuelve un plan de destino, divisor y alineación. No llama al Director, CCScheduler, renderer ni a objetos de gameplay.

**Detección:** Android consulta el refresco activo mediante JNI y Windows consulta el modo actual del monitor del juego. El rango admitido pasa a 30–1000 Hz. La consulta es de solo lectura: Render no cambia los Hz físicos del teléfono o monitor.

**Perfiles:** Auto elige una cadencia del tipo pantalla/divisor entero y baja el objetivo en divisores enteros si la medición queda por debajo del umbral durante dos muestras. Hz nativo usa el refresco detectado. Los perfiles fijos y Personalizado conservan el objetivo pedido, lo limitan al refresco real y marcan si la relación queda fraccionaria. Personalizado admite 20–1000 FPS.

**Confirmación:** `listenForSettingChanges` intercepta los cambios de perfil manual y de objetivo personalizado. El valor nuevo se revierte primero y solo se guarda si el usuario confirma en `createQuickPopup`; cancelar conserva el valor anterior. Los avisos aclaran que el planificador es diagnóstico, que no cambia los Hz físicos y que no se garantiza una futura ruta experimental sin errores.

**Límite:** Draw Divide continúa suspendido. `drawDivideMaySkip()` debe seguir devolviendo false; `RenderDirector::drawScene()` debe ejecutar `CCDirector::drawScene()` en todos los ciclos; no se permite avanzar el scheduler manualmente. El planificador no ejecuta ninguna ruta de simulación ni cambia la física del jugador.

**Pruebas host nuevas:** frecuencias 30, 48, 50, 60, 72, 75, 90, 120, 144, 165, 240, 360, 400, 480, 500, 540 y 1000 Hz; step-down adaptativo; modos fijos, límites y valores no alineados; valores y refrescos inválidos. Las pruebas no sustituyen el test físico en Xiaomi ni en Windows.


## 36. Draw Divide con replay de escena — v0.10.24-beta.1 (2026-12-19)

**Arquitectura:** se elimina la ruta que salía antes de la llamada nativa al Director. Cada entrada a RenderDirector::drawScene acaba llamando exactamente una vez a CCDirector::drawScene. El delta, el único update del CCScheduler, los cambios de escena, la visita de notificaciones, el contador del Director y la presentación permanecen dentro de la implementación de Geometry Dash.

**Replay visual:** un hook en CCNode::visit compara el nodo actual con g_drawDivideVisitRoot, que solo se establece alrededor de la llamada nativa. El hook tiene una comparación de puntero en los nodos normales y solo sustituye la visita del nodo raíz activo. En los ciclos intermedios, se visita un sprite opaco que muestra una copia RGBA del último frame completo.

**Captura:** después de la visita raíz nativa y antes de las notificaciones del Director, Render copia el viewport con glCopyTexSubImage2D. La textura usa las dimensiones físicas del viewport y el sprite se escala al tamaño lógico de la ventana, invierte Y para corresponder a la orientación del framebuffer y utiliza blend GL_ONE, GL_ZERO para que un canal alpha no válido no haga transparente la captura. Los bindings pasan por ccGLBindTexture2D para mantener la caché de estado Cocos sincronizada.

**Fail-open:** no se reproduce una captura durante pausa, cooldown de input, transición, scene grid, escena invisible, viewport cambiado, framebuffer fuera de pantalla, textura inválida o captura ausente. Tras un gap largo se invalida el nombre GL sin borrarlo en un contexto posiblemente nuevo. Un ajuste true de versiones anteriores se resetea; solo se recuerda una confirmación asociada a la versión exacta del mod.

**Métricas:** FPS cuenta visitas completas de escena; TPS cuenta las llamadas del bucle de gameplay. Cuando Draw Divide está activo, el gobernador de partículas compara contra el objetivo visual para no interpretar el límite de dibujo como una pérdida de capacidad del juego.

**Pruebas host:** se prueban warm-up, caché ausente, estado invisible, pausa, transición, input, grid, 240→45 FPS, 60→37.5 FPS, invalidación y límites. No pueden validar GL, el contexto EGL/WGL ni la presentación física. El toggle permanece apagado por defecto hasta que se pruebe en dispositivos reales.


- 2026-12-19: v0.10.24-beta.1 Draw Divide redesign prepared on branch render. The Director's native call, delta, scheduler, transitions and present remain active on every loop; only the root-scene visit may replay an opaque RGBA texture. Added EGL/WGL context identity checks, framebuffer and viewport validation, GL-copy error handling, version-specific user consent, a pure frame gate, and host regression tests. CMake explicitly links EGL on Android and user32/opengl32 on Windows. CI and physical tests pending; do not call this device-verified.


- 2026-12-19: Actions run 97 (50557413276, commit 1ed4c135de69531022def631ac169ef3b7fd8278) passed manifest/settings validation and PNG CRC/decompression checks. The host test suite failed only in testDrawDivideFrameGateReanchorsAfterInputAndHitch: after a long hitch the pacer correctly forces a full draw, then resumes cached replay once the target interval accumulates; the test incorrectly expected the very next loop to be another full draw. The test was corrected to assert the actual cadence. Android/Windows build jobs were skipped because host tests failed; no package was produced. Rerun pending.


- 2026-12-19: Actions run 98 (50557503432, commit 2d1c0898e2f592cd8a2cdf473318fb0ecc037493) passed metadata validation, PNG validation and all 40 host tests. Android ARM64 then failed compiling src/main.cpp because the new CCNode $modify hook lacked the required Geode modifier header. Added the exact include <Geode/modify/CCNode.hpp> and a static validator guard. Windows build was still active when Android failed; no combined package was produced. CI rerun pending.


## 37. Build/merge Android + Windows + iOS — v0.10.25-beta.1 (2026-12-20)

- Adds gd.ios: 2.2091 to mod metadata and builds Geode's official iOS target on macos-latest.
- The single merged package must contain damian.render.android64.so, damian.render.dll, and damian.render.ios.dylib; its embedded manifest must declare Android/Windows/iOS 2.2091.
- iOS compilation uses TargetConditionals.h and OpenGLES ES2 headers; Geode's iOS platform CMake injects OpenGLES/UIKit/Foundation/etc. and sets iOS deployment target 14.0.
- Draw Divide is explicitly disabled on iOS, including saved true settings copied from Android/Windows. Attempting to enable it restores false and shows a popup because current context ownership supports only EGL/WGL, not EAGL.
- Host tests remain platform-neutral and do not prove the iOS device runtime. The three platform builds and combined package must all succeed in a new Actions run. Physical iOS install/load/HUD/menu tests remain pending.


- 2026-12-20: Before commit, the iOS branch was hardened further: the CCNode cached-scene replay modifier and the versioned Draw Divide consent global are excluded at compile time on Apple/iOS. iOS profile/custom FPS preferences are retained without showing Android/Windows-only confirmation dialogs; the Draw Divide toggle itself is forced off and rejects attempts to enable it.


- 2026-12-20: v0.10.25-beta.2 removes the two iOS link failures observed in run 100. All five CCMenuItemLabel target factories now use an iOS-inline CCMenuItem factory with the label attached as a child and a scale-aware hitbox. The ShaderLayer modifier applies CCTexture2D filtering directly on Apple builds, while Android/Windows still use the original toggleAntiAlias method. The validator now enforces those platform guards. Run 101 pending.

## 38. Draw Divide — invalidación por geometría completa de pantalla (v0.10.26-beta.1)

- La caché anterior comparaba solo ancho y alto físicos. Un cambio de origen X/Y o tamaño lógico con dimensiones físicas constantes podía dejar reutilizable una captura con escala o encuadre antiguos.
- Nuevo helper puro `DrawDivideSnapshotGeometry.hpp`: valida origen X/Y, ancho/alto físicos y ancho/alto lógico. Los tamaños lógicos deben ser finitos y positivos; se permite 0.01 unidades de tolerancia para redondeo.
- `RenderDirector::drawScene` invalida la caché antes del gate si cambia cualquier componente. La captura vuelve a validar los datos antes de crear/copiar textura. El siguiente dibujo sigue la ruta nativa y renueva la captura.
- No se cambia Director/scheduler, delta, simulación, input ni presentación. El gate conserva su comportamiento fail-open.
- Dos tests host cubren desplazamiento del viewport, cambio de tamaño lógico/físico, valores inválidos y tolerancia.
- Versión `v0.10.26-beta.1`; 42 pruebas host. Draw Divide sigue desactivado por defecto, no disponible en iOS y pendiente de prueba visual en Android/Windows.

## 39. Alivio adaptativo de decoración — v0.10.27-beta.1 (2026-12-20)

- El presupuesto de glow adaptativo se activa desde 50.000 objetos cargados y duplica el límite configurado con tope de 64.
- Se añade alivio visual temporal al gobernador existente: ante un fotograma de al menos 250 ms o FPS por debajo del 60 % del objetivo, si `automatic-emergency-relief` y `reduce-object-glow` están activos y el límite de brillos es mayor que cero, Render restaura la selección previa y oculta hasta los 64 sprites de brillo más grandes.
- Tras ocho muestras estables (aprox. cuatro segundos), reconstruye la selección con el presupuesto normal del usuario. También revierte el alivio al desactivar el ajuste o salir del nivel.
- La selección solo modifica `m_glowSprite->setVisible`; no elimina `GameObject`, no toca la capa principal, hitboxes, triggers, colisiones, scheduler ni física.
- El LDM sigue usando el camino nativo de Geometry Dash para filtrar únicamente objetos marcados High Detail; los niveles Platformer siguen excluidos del ULDM automático.
- Se actualizan textos de ajustes, README, About y pruebas de instalación. Las pruebas host conservan 42 casos y CI valida el umbral y la ruta del gobernador.
- CI y pruebas físicas Android/Windows/iOS pendientes para esta versión; la compilación no equivale a validar el rendimiento real.


## 40. Investigación de optimización y perfilador bajo demanda — v0.10.28-beta.1 (2026-12-20)

- Investigación documentada en `RENDER_OPTIMIZATION_RESEARCH.md`: diagnóstico CPU/GPU, lotes/atlas/estado, overdraw, texturas, LOD/culling, partículas, shaders, resolución, threading y límites reales de los hooks Geode.
- `TopScoreSelector` pasa de inserción ordenada O(N·K) a min-heap fijo O(N log K); mantiene el top-K, empates en orden de entrada y sin asignaciones dinámicas por candidato. `applyObjectGlowReduction` ordena una vez los candidatos al finalizar la exploración.
- El análisis `m_batchNodes`, las muestras históricas y los cronómetros de `updateVisibility`, `processMoveActions` y `processRotationActions` solo se ejecutan con la gráfica abierta. Al cerrarla no se hacen las lecturas de reloj ni el recorrido de lotes; las rutinas originales de Geometry Dash y los contadores FPS/TPS/watchdog siguen activos.
- Al reabrir la gráfica, Render limpia el búfer de muestras y las métricas de fase/lotes para que no se presenten datos antiguos como recientes.
- Se añadió una prueba determinista de 5.000 candidatos contra `stable_sort` como referencia. Suite host: 43 casos; `validate_mod.py` comprueba el heap y la compuerta de diagnóstico.
- No se modifica el Director, scheduler, `CCSpriteBatchNode::draw`, jerarquía de escenas, orden Z, input, colisiones ni físicas. RenderCore sigue siendo solo diagnóstico sombra.
- Estado al crear esta revisión: CI, artefacto y pruebas A/B físicas pendientes. No declarar mejora de FPS hasta medir la misma escena con perfilador cerrado/abierto y confirmar en equipos reales.


## 41. Diagnóstico GPU asíncrono — v0.10.29-beta.1 (2026-12-20)

- Primera fase de la hoja de ruta: medición GPU opcional, sin alterar la ruta de dibujo nativa.
- RenderCapabilities detecta el token exacto GL_EXT_disjoint_timer_query. Android resuelve dinámicamente las funciones EXT con eglGetProcAddress; se exige la totalidad de funciones requeridas y GL_QUERY_COUNTER_BITS_EXT > 0.
- El medidor usa cuatro query objects fijos en rotación, solo con la gráfica abierta. Evita iniciar una consulta si otra de tiempo ya está activa. Consulta primero disponibilidad y lee después el resultado; descarta muestras ante GL_GPU_DISJOINT_EXT.
- Las consultas se crean, consultan y liberan desde CCDirector::drawScene, en el hilo/contexto EGL. Al cerrar/reiniciar la gráfica, la liberación queda pendiente para el siguiente ciclo; ante cambio de contexto no se borran nombres GL desde un contexto ajeno.
- La medición envuelve la llamada nativa CCDirector::drawScene; esa llamada sigue ejecutándose una vez. No se reemplaza el renderer, no se llama a glFinish, no se cambia estado GL, orden Z, shaders, scheduler, simulación, colisiones o físicas.
- La fila GPU muestra promedio y cantidad de consultas completadas; N/D significa que no hay muestras válidas o que la extensión/funciones no están disponibles. Esta primera implementación es Android-only; Windows/iOS muestran N/D.
- Se añade src/renderer/GpuTimeWindow.hpp y tres pruebas host; la suite pasa de 43 a 46 casos. CI valida los guards de extensión, lectura asíncrona y ausencia de glFinish.
- La compilación universal y la prueba física quedan pendientes. No declarar que el Xiaomi 11 Lite 5G NE admite la extensión hasta comprobar TQ ON en ese dispositivo.

## 42. Captura oculta y muestreo GPU por subregión — v0.10.30-beta.1 (2026-12-20)

- El perfilador separa el estado de captura del estado de UI. GRAFICA → INICIAR CAPTURA inicia una sesión; cerrar el panel, reanudar y volver a pausar conserva las últimas 48 muestras. El botón pasa a CAPTURA ACTIVA — DETENER.
- Las muestras se recogen solo durante gameplay con el panel oculto, por lo que no incluyen el coste gráfico de la propia interfaz.
- La medición GPU de escena completa se toma una vez cada ocho pasadas del Director. En las demás pasadas se rota el sondeo de un lote de sprites y se capturan una llamada elegible de partículas y una visita de ShaderLayer con consultas no anidadas.
- Los promedios B/P/SH son tiempos por llamada representativa; no son una partición exacta del frame ni se deben sumar. GPU S es la muestra de la escena completa.
- updateVisibility acumula promedio, pico y número de invocaciones por intervalo.
- La instrumentación no cuantifica overdraw por píxel; eso requiere herramientas externas del driver. El código no cambia orden Z, shaders, colisiones, simulación ni la ruta nativa de dibujo.
- Tres pruebas host nuevas validan promedio/pico, rechazo de valores inválidos y reinicio de ventana; total 49 casos.
- Pendiente de confirmar en el dispositivo: distribución de muestras por región y comparación GPU S con panel oculto frente a la captura previa con panel visible.


## 43. Medición GPU independiente por lote — v0.10.31-beta.1 (2026-12-20)
- CI del commit 6879725ed5b0440939813058e1a58484d7d53b8a completada: pipeline multiplataforma run 50715781538 y universal run 50715781550, ambos success. Artefactos 17401539442 (.geode multiplataforma) y 17402293211 (ZIP universal, seis builds). Prueba física del perfil por lote pendiente.

- La captura ya no mezcla todos los CCSpriteBatchNode::draw en una única ventana. Se mantienen ocho GpuTimeWindow independientes (B0–B7), cada una asociada al índice original de PlayLayer::m_batchNodes.
- captureGpuBatchNodes refresca una tabla fija de punteros una vez por intervalo de captura. Mantiene los huecos de índice para que el significado de B0/B1/... no cambie si un batch está vacío o no disponible.
- El Director elige de manera rotatoria un índice disponible por frame de sondeo; el hook compara el puntero del nodo y solo abre la query del índice objetivo. La llamada nativa se ejecuta exactamente una vez.
- El perfil por lote se recopila independientemente del ajuste renderer-shadow-analysis. El resumen muestra hasta ocho índices; no afirma cubrir lotes más allá del índice 7.
- Tres pruebas host nuevas validan rotación, límite de ocho e índices inválidos; suite total 52 casos.
- No se modifica orden Z, shaders, blend, jerarquía, colisiones, simulación ni llamadas nativas; esta fase es medición solamente.
- README, TESTING y la guía de investigación quedaron sincronizados con el perfil por lote en esta misma revisión.
- Pendiente de confirmación en dispositivo: probar v0.10.31-beta.1 y enviar una captura con B0–B2 u otros índices ya separados.



## 44. Diagnóstico de partículas y captura final — v0.10.35-beta.1 (2026-12-21)

- Hallazgo de v0.10.34: los contadores de culling se copiaban al historial cada 0,5 s; detener la sesión no forzaba el guardado del último intervalo. La última parte podía perderse.
- togglePerformanceCapture() guarda recordPerformanceSample() antes de desactivar la captura cuando quedan fotogramas del intervalo parcial. El historial conserva los fotogramas acumulados y el informe se puede consultar después de pausar.
- ParticleCullDiagnostics.hpp registra el motivo por intento: OFFSCREEN, BATCHED, EMPTY, STORAGE, BUDGET, SCENE, GRID, CAMERA, 3D-TRANSFORM, POSITION, FREE-ORIGIN, DIRECTOR, VIEWPORT, BOUNDS, VISIBLE-EARLY y VISIBLE-BOUNDS. La GRAFICA muestra el dominante, cantidad, total, fotogramas capturados y estado GPU.
- ParticleCullBounds::intersectsViewport() habilita una salida temprana: al tocar los bounds parciales el viewport ampliado, se deja de escanear y se conserva el draw nativo. El presupuesto consume solo partículas realmente inspeccionadas; el pre-chequeo sigue exigiendo capacidad para el peor caso.
- Dos pruebas host nuevas cubren salida temprana conservadora y atribución de motivos; suite total 64 casos.
- Se preservan CCParticleSystemQuad::update(dt), orden Z, shaders, estado global GL, scheduler, input, colisiones y físicas. No se toca CCSpriteBatchNode::draw ni se habilitan fusión de lotes, depth/stencil discard o uploads parciales.
- Culling sigue desactivado por defecto. El ahorro CPU por early-out no está cuantificado; el ahorro GPU neto e integridad visual necesitan A/B físico.
- Código, tests, validador, manifiesto, CMake y documentos incluidos en dos commits del mismo cambio. CI final pendiente.


## 45. Build, auditoría y entrega — v0.10.35-beta.1 (2026-12-21)

### Fuente y CI

- Final source/doc commit used for the binaries: 97df2e7165328be63bef74d6a8f1f7fb776a2c12.
- Final official Geode 6 / GD 2.2091 workflow: run 50885074001, conclusion success. Jobs validate, Android ARM64, Windows x64, iOS ARM64 and combine all success.
- Official CI artifact ID: 17474317297, name Render-v0.10.35-beta.1-Android64-Win64-iOS. Its outer wrapper was downloaded; the exact inner damian.render.geode was extracted without recompressing.
- Geode 5/6 universal matrix: run 50885073990; validation and the available platform builds succeeded (Geode5 Android/Windows/iOS; Geode6 Android/Windows). Geode6 iOS was still queued at universal matrix packaging time; the final universal archive therefore uses the already successful official Geode6 three-platform combined package from run 50885074001.

### Final artifacts built from verified CI outputs

- Universal ZIP: /mnt/data/Render-Universal-v0.10.35-beta.1.zip; 1,049,842 bytes; SHA-256 9ce7529afcca5eddf41a0563d1d1bb6a78de493c1c67f2ece9d162221440ec7b.
- Official Geode6 / GD 2.2091 multiplatform package: /mnt/data/Render-v0.10.35-beta.1-Geode6-2.2091-MultiPlatform.geode; 361,284 bytes; SHA-256 bafa2132b85cfb277cda7ed5249a47cc9ea37c003cd42c998e71ae2a1cae67f0.
- The universal ZIP contains three Geode5 / GD 2.2081 platform packages, a Geode6 / GD 2.2091 Android64 package, and the Geode6 official Android+Windows+iOS package. ZIP outer integrity and byte-for-byte embedded package checks passed.
- Internal Geode6 package audit: mod ID damian.render, version v0.10.35-beta.1, Geode 6.1.0, GD 2.2091 on Android/Windows/iOS; ELF64 AArch64 Android library, x86-64 Windows PE, ARM64 iOS Mach-O; logo PNG 128x128 with valid CRC and decompressible IDAT.
- Geode5 target packages were checked for v0.10.35-beta.1, Geode 5.11.2, GD 2.2081 on all three platforms and correct Android/Windows/iOS binary types.
- Host CI suite: 64 platform-neutral tests passed; manifest/settings and logo validation passed.

### Runtime status and next steps

- This is a successful compile/package audit, not physical device proof. No FPS increase is claimed.
- Culling remains opt-in and default OFF. The new early-out only stops CPU bounds scanning once a conservative accumulated bound touches the expanded viewport; it preserves the native draw and original particle update(dt).
- New in-game DEBUG row reports the dominant culling reason and count, total attempts, captured gameplay frames, and GPU query status. Stopping capture flushes the final partial sample.
- Next: install v0.10.35-beta.1, verify the HUD and GRAFICA row, then run identical active-gameplay A/B captures with culling OFF and ON. Compare GPU S, frame time and culling CPU cost; visually inspect particles during camera/zoom/portal/gravity changes. Keep culling OFF if a visible particle disappears or if CPU cost exceeds GPU savings.
- Next research path: use AGI system GPU counters or Qualcomm Snapdragon Profiler for Adreno/OpenGL ES evidence before choosing buffer, attachment, shader, or batch changes.


## 46. Investigación APA/Adreno y validez de GPU timers — 2026-12-21

- Nuevo camino prioritario: APA System Profiler es el perfilador de sistema recomendado por Google desde mayo de 2026. Requiere Android 12+, USB/ADB y validación del driver; el inventario de contadores se consulta directamente en el dispositivo. AGI queda como alternativa para System Profile si APA no valida o no ofrece contadores.
- Qualcomm confirma Snapdragon 778G = Adreno 642L y GLES 3.2. La API del juego es GLES, por eso APA Frame Profiler no es la vía principal: documenta Vulkan y exige ANGLE para OpenGL, además de centrar compatibilidad en Pixel 6+ y advertir posibles incompatibilidades en otros modelos.
- Qualcomm Snapdragon Profiler documenta Snapshot para aplicaciones OpenGL ES, pero su FAQ advierte que la captura depende de las actualizaciones del driver. El 778G supera el umbral de SoC publicado (Snapdragon 805+) y declara GLES 3.2; la compatibilidad real de Snapshot sigue sin probarse.
- Cautela nueva: el código actual de Google Filament conserva un workaround que desactiva timer queries en Adreno por observaciones históricas (marzo de 2020) en que podían devolver tiempo CPU en lugar de GPU. Esto NO prueba que el Adreno 642L actual tenga ese defecto; exige correlacionar GPU S y B1/B10 con APA counters o Snapdragon Snapshot antes de fiarse de sus valores absolutos.
- Contadores Adreno a seleccionar si aparecen: GPU % Utilization/Queue; Vertex Instructions/sec y Fragment Instructions/sec; Read Total/Write Total; Vertex Memory Read y Texture Memory Read; Avg Bytes/Vertex; % Vertex Fetch Stall, % Texture Fetch Stall y % Stalled on System Memory; Texture Memory Read BW y % Texture L1 Miss.
- El playbook nuevo explica requisitos, selección de counters, protocolo de 20–40 s, interpretación de carga fragment/vertex/memoria/CPU/thermal, compatibilidad del Frame Profiler y las limitaciones de Snapdragon Snapshot.
- No se implementa otro cambio de render. Mantener culling desactivado por defecto hasta A/B. La evidencia externa permitirá escoger una sola hipótesis.
- Siguiente cambio de bajo riesgo, solo después de la traza: enriquecer B0–B111 con metadatos de lectura única (quads/descendientes, atlas/textura y visibilidad) usando arrays fijos, sin modificar el orden ni las llamadas de dibujo.



## 47. Metadatos de trabajo por lote GPU — v0.10.36-beta.1 — 2026-12-21

- Implementación en `src/renderer/GpuBatchMetadata.hpp` y `src/main.cpp`: snapshot fijo para los 112 índices originales de `PlayLayer::m_batchNodes`.
- Campos capturados durante la captura explícita de GRAFICA: identidad del nodo, visibilidad, quads del atlas, capacidad del atlas, hijos directos, descendientes, nombre GL de la textura y dimensiones de textura en píxeles.
- La captura no enumera sprites individuales, no crea buffers dinámicos y no se ejecuta en cada llamada draw. Continúa siendo una medición bajo demanda/por intervalo de captura.
- La fila GPU de GRAFICA añade metadatos de los dos índices más calientes: `Q(quads/capacidad)`, `C(hijos)`, `D(descendientes)`, `T(ancho x alto)` y `V(visibilidad)`.
- La historia GPU se agrega solo entre muestras cuyo fingerprint observado coincide. Si cambia el nodo o cualquier campo del fingerprint, la ventana acumulada se descarta.
- Las consultas de timer son asíncronas: cuando un batch cambia, Render desvincula el puntero de su ventana del query pendiente y marca el slot para descartar su resultado una vez disponible. Ese slot no se reutiliza hasta que el driver informe la finalización. Así no se atribuye un resultado atrasado al contenido nuevo.
- El hook de `CCSpriteBatchNode::draw()` continúa invocando exactamente una vez el draw nativo. No se altera la secuencia, orden Z, shader, blending, simulación, colisiones ni física.
- APIs inspeccionadas en los SDK Geode 5.11.2 y 6.1.0: `getDescendants()`, `getChildrenCount()`, `getTotalQuads()`, `getCapacity()`, `getContentSizeInPixels()`; la compilación CI debe confirmar también su integración multiplataforma.
- Tres pruebas host nuevas cubren snapshots idénticos, cambios de identidad/carga y estado vacío; suite esperada: 67 casos.
- Commits de implementación: helper `e0a8b5c`; pruebas `17e8dce`; captura y UI `6e6c0de`; invalidación segura de queries atrasados `9fffc79`. La rama incluye además el bump de versión y los validadores/docs de este release.
- Release candidato: `v0.10.36-beta.1`, Geode 6.1.0 / GD 2.2091; universal incluye Geode 5.11.2 / GD 2.2081. No se afirma mejora de FPS: es instrumentación diagnóstica.
- Estado de validación: revisar ejecución CI del commit final; después inspeccionar artefactos oficiales. No declarar compilación válida ni entregar paquetes hasta que los jobs de build y packaging terminen correctamente.
- Siguiente fase: usar APA System Profiler en el Xiaomi, capturar gameplay con la GRAFICA oculta durante 20–40 s, anotar los B-index/metadata y correlacionarlos con GPU utilization, fragment/vertex instructions y memoria/stalls. Solo después elegir una hipótesis de optimización aislada.



## 48. Reducción del coste de análisis del culling de partículas — v0.10.37-beta.1 — 2026-12-21

### Hallazgo de investigación

- El culling anterior recalculaba, después de cada partícula, la transformación de las cuatro esquinas del AABB local acumulado para decidir si ya tocaba el viewport.
- Ese AABB es monótono: incluir nuevas partículas solo puede ampliarlo. Por eso basta con comprobar la primera partícula de inmediato y después comprobar cada cuatro partículas. Si el AABB intersecta en una sonda, seguirá intersectando al añadir más partículas.
- Para cada sonda, la transformación afín del AABB se puede calcular con centro y semiextensiones:
  - centro de mundo = origen + centroX·ejeX + centroY·ejeY;
  - semiextensión X = halfX·abs(ejeX.x) + halfY·abs(ejeY.x);
  - semiextensión Y = halfX·abs(ejeX.y) + halfY·abs(ejeY.y).
- La fórmula es equivalente a transformar las cuatro esquinas del AABB. Se añade un margen proporcional a la magnitud de los términos (32·epsilon), luego se expande un ULP hacia afuera con `std::nextafter`; cualquier overflow, valor no finito o entrada inválida falla abierto.

### Implementación

- `src/renderer/ParticleCull.hpp`: añade `shouldProbeParticleCullViewport`, con primera sonda en 1 y siguientes en 4, 8, 12, etc.; reemplaza cuatro esquinas y arrays temporales por center/extent affine AABB.
- `src/main.cpp`: llama a `intersectsViewport` solo en las sondas indicadas. El último AABB completo todavía se comprueba con `completelyOutside`.
- En una pasada completamente fuera de pantalla con 112 partículas dentro del presupuesto, las sondas intermedias son 29 (1 y múltiplos de 4 hasta 112), más una comprobación final. La versión anterior hacía 112 comprobaciones de intersección más la comprobación final. Esto es una reducción estructural de las transformaciones del AABB, no una medida de tiempo ni una garantía de FPS.
- Si aparece una partícula visible entre sondas, el culling puede escanear hasta tres partículas adicionales antes de detectar la intersección. No se descarta el sistema: el AABB acumulado la conserva y la siguiente sonda/final detecta el solapamiento.
- Sistemas cortos y valores no válidos mantienen el comportamiento fail-open; el draw nativo sigue siendo la única ruta de render.
- Cuatro pruebas host nuevas: cadencia de sonda, equivalencia con oráculo de cuatro esquinas para varias transformaciones afines, ausencia de falsos descartes con una partícula visible en cada índice y gran cancelación numérica. Suite esperada: 71 casos.
- Ajuste `cull-offscreen-particles` se mantiene opt-in y OFF por defecto. No se modifica `update(dt)`, `CCParticleSystemQuad::draw()`, orden Z, shaders, blending, scheduler, físicas ni colisiones.

### Investigación adicional y candidatos descartados

- `CCNode::visit` ya tiene salida temprana para nodos invisibles; duplicar esa prueba en el hook no ahorra trabajo de dibujo.
- `CCSpriteBatchNode::draw` en la implementación Cocos2d-x de referencia ya retorna si `getTotalQuads()==0`. Añadir otro skip para lotes vacíos duplicaría una optimización que ya existe.
- `CCSpriteBatchNode` ya agrupa los sprites de un atlas en una llamada de dibujo; no puede reducirse el número de draw calls sin cambiar agrupación/compatibilidad de recursos o construir otro renderer.
- Cocos ordena el render 2D transparente de atrás hacia delante para preservar alpha blending. La investigación no autoriza ordenar por textura, global front-to-back, depth/stencil ni cambiar secuencia Z.
- Polygon sprites, trimming del quad y cambios de precisión/compresión requieren cambiar assets, shaders o geometría dentro del atlas. No son cambios seguros para aplicar genéricamente a los objetos dinámicos del juego.
- Descarta ocultación por batch sin bounds globales probados: `CCSpriteBatchNode` agrupa sprites dispersos por textura y su propio content size no prueba el bounds combinado de todos los quads.
- Quitar attachments/FBO, alterar buffer streaming o tocar shader/precision queda condicionado a una traza externa que identifique ese trabajo. Aún no hay traza APA del teléfono.

### Estado y siguiente prueba

- Release candidato: `v0.10.37-beta.1`, Geode 6.1.0 / GD 2.2091; universal Geode 5.11.2 / GD 2.2081.
- Validar 70 tests, manifesto/recursos y seis builds del paquete universal. Auditar artefactos antes de entregar.
- En el Xiaomi: comparar culling OFF vs ON sobre el mismo nivel y tramo, primero con perfilador externo apagado. Luego, si se desea investigar el culling, comparar coste CPU de análisis, partículas examinadas, sistemas descartados y frame time. No mantener ON si el coste CPU supera el trabajo GPU omitido ni si aparece una diferencia visual.
- El siguiente cuello de botella debe elegirse con APA System Profiler / contadores Adreno, no por el tamaño de un batch aislado ni por GPU timer queries internos sin validar el driver.


## 49. Segunda revisión OpenGL ES/Cocos/Adreno — 2026-12-21

- Se contrastaron las ideas habituales de batching, mipmaps, buffer orphaning/multibuffering, textura dinámica, texture warm-up, shader cache/precision, framebuffer invalidation, depth/stencil, culling y overdraw con guías de Samsung, Android y Cocos.
- Cocos ya hace batching por CCTextureAtlas dentro de CCSpriteBatchNode, deja que CCNode::visit omita ramas invisibles y CCSpriteBatchNode::draw hace fast return para atlas sin quads en la implementación de referencia. Duplicar esos gates en el hook no ahorra trabajo.
- Samsung describe posibles stalls cuando se modifican buffers/texturas todavía usados por draws en vuelo. Render no posee el upload de buffers ni atlas de GD; inventar una ruta de buffer/texture streaming separada podría causar más sincronización o memoria.
- Mipmaps, shader precision, shader compile/warm-up y atlas layout corresponden al asset/shader pipeline del juego. No se modifican sin control de recursos y verificación visual entre drivers.
- La guía Samsung describe cambios de FBO como potencial causa de partial renders y attachment traffic, pero también recomienda invalidar attachments solo cuando el pass no vaya a necesitarlos. Render no conoce el grafo de passes ni todos los usos posteriores de color/depth/stencil, por eso no se aplica.
- El orden opaque/alpha-test/blended y el uso de depth early rejection dependen de garantías de cada pass. Geometry Dash mezcla efectos 2D y transparencia, así que no se toca orden Z ni GL state global.
- La búsqueda no identifica una segunda optimización genérica, demostrable y de bajo riesgo desde Geode. La nueva optimización implementada en v0.10.37 es la reducción de sondas del culling de partículas, con guard numérico conservador y suite host de 71 casos.
- Los únicos pasos posteriores de optimización de GPU quedan condicionados a captura APA/Adreno real que pruebe fragment/memory/buffer/attachment cost y a una visual equivalence check por cada cambio.


## 50. Coste acotado del perfilador GPU — v0.10.38-beta.1 — 2026-12-21

### Hallazgo concreto

- RenderSpriteBatchNode::draw recorría hasta 112 entradas de g_gpuBatchProfileNodes en cada llamada nativa de lote mientras la captura estaba activa, comparando identidad e índice para localizar el único lote seleccionado ese fotograma.
- En un frame con B llamadas de batch, esa búsqueda podía repetirse hasta B veces y comparar hasta 112 entradas por draw.
- Los muestreadores de partículas y ShaderLayer marcaban su tipo como muestreado solo si beginGpuRegionTimer tenía éxito. Cuando el pool no podía iniciar una query, los siguientes sistemas/visitas podían volver a consultar el estado del pool durante el mismo frame.

### Implementación acotada

- g_gpuBatchProbeNode resuelve una vez desde la matriz de metadatos el puntero asociado al índice rotatorio elegido para ese fotograma.
- El hook de lote compara this con ese puntero y ya no itera la matriz de 112 nodos. Si no es el lote elegido, sigue directamente al draw nativo.
- Las consultas de lote, partículas y ShaderLayer usan shouldAttemptGpuRegionProbe: solo se intenta una por categoría en frames de captura que no estén midiendo la escena completa.
- El indicador representa intento, no resultado. Si beginGpuRegionTimer falla por pool ocupado/no disponible, no se vuelve a intentar en cada draw del mismo tipo.
- El puntero temporal se limpia al terminar CCDirector::drawScene y al reiniciar la captura. La selección del índice y la rotación del perfil permanecen iguales.

### Qué queda intacto

- CCSpriteBatchNode::draw y CCParticleSystemQuad::draw siguen invocando el método base exactamente una vez cuando corresponda.
- No cambia el orden de m_batchNodes, Z, shaders, blend, texturas, scheduler, simulación de partículas, colisiones ni físicas.
- El cambio reduce trabajo de instrumentación durante captura. No se afirma un aumento de FPS en gameplay normal con GRAFICA cerrada.
- El culling de partículas permanece apagado por defecto; la medición del usuario indicó que su coste neto podía ser desfavorable, por lo que no se recomendará activarlo sin A/B que demuestre lo contrario.

### Validación exigida

- Nueva prueba host exhaustiva del gate booleano de captura/escena completa/intento previo; suite esperada: 72 casos.
- El validador impide que vuelva a entrar un bucle de búsqueda en el hook de lote y exige selección por puntero.
- Ejecutar ambos workflows y revisar los logs de host tests y validación antes de aceptar el código.
- A/B físico pendiente: gameplay sin GRAFICA/CAPTURA para rendimiento real; captura separada para verificar que el perfilador sigue rotando por los 112 índices y no pierde muestras de los tipos de query.

### Referencias

- Khronos, EXT_disjoint_timer_query: resultados asíncronos, consulta de disponibilidad antes de consumir el resultado y señal GPU_DISJOINT: https://github.com/KhronosGroup/WebGL/blob/main/extensions/EXT_disjoint_timer_query/extension.xml
- Android Performance Analyzer: el System Profiler mide CPU, GPU, memoria y energía: https://developer.android.com/android-performance-analyzer


## 51. Bypass de hooks de instrumentación inactivos — v0.10.39-beta.1 — 2026-12-21

### Hallazgos

- El hook global RenderDrawDivideSceneNode::visit se ejecuta en cada nodo Cocos visitado en Android/Windows, incluso con Draw Divide desactivado. En ese estado solo necesitaba reenviar la visita nativa, pero antes comparaba cada nodo con g_drawDivideVisitRoot y evaluaba condiciones de replay/captura que no podían activarse.
- RenderDirector::drawScene ensamblaba DrawDivideFrameContext y consultaba DrawDivideFrameGate en todos los frames aunque el ajuste estuviera apagado. Eso incluía isPaused, getGrid y typeinfo_cast de la escena.
- Los hooks GPU de batch, partículas y ShaderLayer evaluaban la ruta de medición durante frames normales aunque no hubiera captura, y llamaban al finalizador con false cuando no se había iniciado consulta.

### Implementación

- El hook CCNode retorna directamente a CCNode::visit si g_cachedDrawDivideEnabled es false.
- RenderDirector solo obtiene la escena pendiente, calcula estado de cooldown, valida snapshot y construye DrawDivideFrameContext cuando Draw Divide está habilitado.
- Los hooks de batch, partículas y ShaderLayer ponen primero el gate de captura/escena completa en la condición. En el camino normal no comparan el puntero del batch, no llaman shouldAttemptGpuRegionProbe y no ejecutan finishGpuRegionTimer(false).
- En los frames de escena completa el temporizador de escena sigue envolviendo la llamada nativa; los subhooks hacen únicamente el draw/visit base y no intentan consultas anidadas.

### Invariantes

- CCNode::visit, CCSpriteBatchNode::draw, CCParticleSystemQuad::draw y ShaderLayer::visit siguen llegando al método base exactamente una vez por la ruta normal.
- Draw Divide continúa opt-in, con confirmación versionada. Al desactivarlo, el listener restablece el gate y libera el snapshot; el bypass no necesita reiniciar el gate por cada nodo o frame.
- No se reordena Z, no se cambia el estado GLES, no se altera la simulación, no se modifica el dt, la física, input ni colisiones.
- Este cambio busca reducir el coste que Render añade cuando sus funciones experimentales de captura/replay están inactivas. No garantiza un número concreto de FPS sin A/B real.

### Validación

- Mantener los 72 tests host y ampliar el validador para exigir los bypasses de hooks inactivos.
- Ejecutar de nuevo ambos workflows: Android/Windows/iOS y el paquete universal Geode 5/6.
- Medición en el Xiaomi pendiente. Comparar gameplay con GRAFICA/CAPTURA cerradas, misma zona del nivel y mismo modo de energía.



## 52. Auditoría de seis propuestas de optimización — 2026-12-21

- Se auditó la lista de culling agresivo en PlayLayer::updateVisibility, eliminación de glow, limitación de partículas, unscheduleUpdate de objetos estáticos/labels, frame skipping de pulsos y removeUnusedTextures en PlayLayer::onExit.
- **No se cambió runtime ni versión.** Las propuestas no justifican un patch global seguro sin medir y probar: updateVisibility/preUpdateVisibility gestionan selección espacial/objetos activos además de visibilidad; reducir m_cameraWidth altera también el margen de fade y otros cálculos de cámara.
- ULDM ya utiliza el LDM nativo (High Detail del creador + Extra LDM) y el tratamiento de partículas de Render. No ocultar cada GameObjectType::Decoration: el tipo no prueba ausencia de grupos, pulsos, triggers, animación o efectos.
- Glow ya se reduce de forma selectiva: reduce-object-glow (predeterminado true), límite 20 por defecto/64 máximo, selección de sprites glow por área y restauración de visibilidad. No se bloquearán addGlow/customSetup ni se forzará m_hasNoGlow sin conocer todos sus usos.
- Partículas ya admiten cap (64 predeterminado, rango 8–512), intervalo (1–4) y disable-particles. cull-offscreen-particles sigue OFF por defecto debido al A/B negativo comunicado por el usuario.
- unscheduleUpdate solo elimina el callback update del nodo si fue programado; no demuestra que un LabelGameObject no sea dinámico. No desprogramar objetos por clase sin demostrar ausencia de contador, trigger y acciones.
- updatePulseEffects actualiza estados temporales de fade-in/hold/fade-out con dt. No hacer frame skipping global ni cambiar scheduler/dt por una supuesta mejora visual sin impacto perceptible.
- removeUnusedTextures elimina solo texturas con retain count 1 y se documenta su uso después de iniciar una escena nueva; PlayLayer::onExit es demasiado temprano para asumir que la escena previa liberó referencias. No purgar en cada salida.
- Orden aprobado: (1) medir subcostes de visibilidad existentes; (2) A/B de glow 0/20/64; (3) A/B de cap/intervalo partículas por separado; (4) instrumentar efectos si el perfil los identifica como coste; (5) estudiar static-update y texturas únicamente con prueba específica.
- No se afirma aumento de FPS sin A/B en el Xiaomi. Preservar Z, shaders, blending, input, dt, scheduler, física y colisiones.



## 53. Referentes de renderizado Geode — 2026-12-21

- Se investigaron Bismuth (IliasHDZ), Level Shaders Fix (ConfiG/cgytrus) y Better Visuals and FPS (imes), incluyendo TechnicalExplanation, manifests, README, código de hooks, shader y pipeline FBO.
- La investigación detallada se conserva en `RENDER_REFERENCE_MODS_RESEARCH.md`; no se copió código de terceros ni se cambió runtime.
- Bismuth es un renderer alternativo de objetos que hace preprocesado/buffers, group-combination transforms, variantes de blending, compute culling/color/transform y draw-indirect. La release inspeccionada es Windows/GD 2.2091, Geode 6.0.0 y OpenGL 4.3/WGL. Su licencia impide distribuir binarios de su programa modificados mediante IA. No portarlo ni redistribuirlo; solo estudiar arquitectura conceptual.
- Adreno 642L anuncia GLES 3.2; GLES 3.1 soporta compute shaders y draw-indirect simple, pero la multi-draw indirect de escritorio que usa Bismuth no forma parte del core GLES. Hace falta otro backend y verificar extensiones/entry points del driver real.
- Level Shaders Fix README atribuye carga excesiva a targets de 2608² / 1304² / 652² y los ajusta a resolución nativa. Su código maneja ShaderLayer RT, contentScaleFactor, pixelate y rotación; su manifest se mantiene en GD 2.206 / Geode 3.3.0.
- Render ya tiene `shader-rt-cap`, que sustituye solo el render target de ShaderLayer a 0.25–0.75 del tamaño original; no escala todo el gameplay. Siguiente paso: medir target original vs viewport y validar efectos antes de cambiarlo.
- Better Visuals usa FBO para capturar `GJBaseGameLayer::visit` y escalar el gameplay entero. 0.5× representa 25% del área de píxeles y 0.7× 49%; no implica el mismo factor de FPS. Solo beneficia el límite GPU de fill/fragment/bandwidth y añade FBO/upscale/GL-state work. Su manifest inspeccionado: v2.3.3, Geode 6.0.0-beta.3, GD 2.2091 multiplataforma; no hay LICENSE en el árbol revisado, así que no copiar su implementación sin comprobar derechos.
- Orden: (1) medir ShaderLayer RT/viewport y probar cap existente; (2) traza APA/Adreno para clasificar GPU vs CPU; (3) solo si GPU fill/memory domina, diseñar escalador global mínimo. No superponer FBO owners ni afirmar mejora sin A/B en el Xiaomi.


## 54. Diagnóstico de dimensiones ShaderLayer — v0.10.40-beta.1

- El primer paso de la investigación de referentes ya está instrumentado en runtime, sin cambiar la resolución por defecto.
- `shader-rt-debug` funciona también con `shader-rt-cap` apagado. En la primera visita de gameplay registra una instantánea por `CCRenderTexture*` original.
- La instantánea contiene tamaño del RT en píxeles y puntos; CCEGLView frame size físico; GL_VIEWPORT y framebuffer de entrada; win/visible size; content scale; `m_textureContentSize`, `m_targetTextureSize`, `m_screenSize`, `m_targetTextureSizeExtra`, `m_scaleFactor` y `m_antiAlias`.
- Al activar `shader-rt-cap`, el log captura el RT original antes de sustituirlo y la resolución obtenida después de la validación. También calcula porcentaje real del área retenida y reducida con las dimensiones efectivas del driver.
- Cada target se audita una vez; las llamadas GL/log no se ejecutan por frame. No se altera el target cuando el cap está apagado ni se modifica Z, shader, blending, filtro o simulación.
- El cap mantiene default OFF. Diagnóstico default ON, disponible sin depender del cap. Primer A/B pendiente del Xiaomi: (a) correr cap OFF para baseline; (b) activar cap a 0.50 para otra entrada al nivel; (c) comparar las dimensiones y validar efectos.
- Versión v0.10.40-beta.1; suite host esperada 72. Los logs físicos siguen siendo necesarios antes de cambiar escalas.


## 55. Correlación CPU/GPU por lote — v0.10.41-beta.1

- Se añadió `g_cpuBatchTimeWindows[112]` y almacenamiento CPU por muestra. Solo se mide el lote que el planificador de captura ya seleccionó para esa frame.
- El cronómetro rodea solo la llamada `CCSpriteBatchNode::draw()`; no se añaden llamadas de dibujo, recorridos ni asignaciones en el hook. El draw nativo sigue ocurriendo exactamente una vez.
- La duración CPU es tiempo de pared y puede incluir bloqueo/espera del driver. No denominarla CPU activa ni sumarla con GPU.
- El historial solo compara CPU/GPU de lotes cuando coinciden node identity, quads, capacidad de atlas, hijos/descendientes, textura/tamaño y visibilidad. Se descarta la ventana cuando cambia esa carga.
- La gráfica añade el mayor promedio de llamada como `CPUcall Bx` junto a `GPU HOT Bx`.
- Próximo paso físico: traza APA breve del mismo tramo con CPU scheduling/thread slices y GPU Queue 0/contadores disponibles; contrastar con captura interna Render. A/B FPS final con APA y GRAFICA cerradas.
- No modificar el pipeline ni activar el escalador global hasta probar límite GPU de fragmentos/memoria.


## 56. Perfilado por fases de SpriteBatchNode y TextureAtlas — 2026-12-21

Estado: investigación de referencia completada; instrumentación de subfases pendiente de validar y NO implementada en runtime. La versión de referencia sigue siendo v0.10.41-beta.1.

### Hallazgo de código y límites

- En una referencia Cocos2d-x 2.x de código abierto, `CCSpriteBatchNode::draw()` realiza `updateTransform()` sobre sus hijos y después llama a `CCTextureAtlas::drawQuads()`. El método `CCSprite::updateTransform()` recalcula geometría solo cuando el sprite está dirty y puede actualizar el quad del atlas.
- `CCTextureAtlas::isDirty()` informa si el array buffer del VBO necesita actualización; el atlas también expone `getTotalQuads()` y `drawQuads()`.
- Geode 6.1.0 declara públicamente `CCSprite::updateTransform()`, `CCSprite::getTextureAtlas()`, `CCSpriteBatchNode::getTextureAtlas()`, `CCTextureAtlas::isDirty()` y `CCTextureAtlas::drawQuads()`. Esto confirma la superficie del SDK, no el cuerpo binario exacto de Geometry Dash 2.2091.
- La referencia OpenGD 1.71 no es el runtime actual 2.2091. No se deben asumir idénticos el cuerpo de los métodos, la configuración VBO/VAO o el backend que usa el juego.

### Candidato de diagnóstico estrecho

Si una captura APA indica CPU activa alta y el `CPUcall Bx` identifica un lote persistentemente costoso, evaluar un hook opt-in y acotado a ese lote:
1. En la entrada de `CCSpriteBatchNode::draw()`, guardar el timestamp inicial y el atlas esperado del lote seleccionado.
2. En la llamada correspondiente a `CCTextureAtlas::drawQuads()`, registrar el tiempo de pared transcurrido hasta el atlas, `isDirty()` y `getTotalQuads()`; medir separadamente la duración de esa llamada nativa.
3. Conservar también el `CPUcall Bx` existente como duración completa de la llamada nativa.

Reglas: no hook por sprite, no segunda caminata de hijos, no asignaciones dinámicas, no llamadas GL adicionales, no upload manual, no draw extra y cada método nativo se ejecuta exactamente una vez. Los tiempos de pared pueden incluir espera del driver. `isDirty()` indica que el VBO requiere actualización según el API; no demuestra por sí solo cuántos bytes transfirió el driver ni que la transferencia sea el cuello de botella.

### Puertas antes de implementar

- Confirmar que el hook de `CCTextureAtlas::drawQuads()` se instala y se invoca en el camino real 2.2091.
- Verificar que el atlas medido coincide con el del lote elegido y que el hook solo contabiliza la muestra seleccionada.
- Compilar Android64 y validar que la llamada nativa ocurre una vez.
- Cuantificar el coste añadido de instrumentación y mantenerlo dentro de captura opt-in.
- Correlacionar con APA System Profiler antes de proponer una optimización.

No se cambia runtime, orden Z, blending, shader, geometría, VBO/FBO ni física en este paso.


## 57. Change log — investigación de subfases Cocos — 2026-12-21

- Actualizados: `RENDER_CONTINUITY.md`, `RENDER_OPTIMIZATION_RESEARCH.md` y `RENDER_CORE_ROADMAP.md`. Se sincronizó el encabezado de continuidad con v0.10.41-beta.1 y se documentó la separación investigada entre actualización de sprites y llamada al atlas.
- Motivo: concretar el siguiente punto de medición sin añadir hooks por sprite ni modificar el renderer antes de tener evidencia externa.
- Resultado: cambio solo documental; runtime sigue en v0.10.41-beta.1. No requiere nuevo paquete ni se generaron binarios. La implementación de subfases queda pendiente de traza APA y validación específica de GD 2.2091.


## 58. Optimización CPU experimental — saltar subárboles de sprites limpios — v0.10.42-beta.1

Motivo: Cocos2d-x 2.2.6 muestra que `CCSprite::updateTransform()` recalcula el quad solo cuando está dirty, pero termina llamando a `CCNode::updateTransform()`, que recorre recursivamente todos los hijos. Una rama cuyas transformaciones permanecen limpias todavía consume visitas/llamadas por frame.

Cambio opt-in:
- Se añade `skip-clean-sprite-subtrees`, OFF por defecto.
- Un estado auxiliar por CCSprite rastrea si él o algún descendiente necesita recorrido. Como `CCSprite::setDirty(bool)` es inline y Geode no ofrece una dirección hookeable, Render engancha los mutadores virtuales exportados (`setPosition`, rotación, escala, skew, vertexZ, ancla, visibilidad, rectángulo/textura) y `setDirtyRecursively(bool)`; cada cambio marca la cadena de ancestros hasta el batch.
- Se intercepta la recursión base `CCNode::updateTransform()` y se omite solo el recorrido de hijos de una rama batched confirmada limpia. `CCSprite::updateTransform()` siempre ejecuta su implementación nativa. Cuando `m_bRecursiveDirty` señala que toda la rama cambió, un guard de profundidad fuerza la recursión nativa completa y evita cualquier poda en descendientes. Al adjuntar un sprite, `setBatchNode()` solo reinicia el tracker porque Cocos puede llamarlo antes de asignar `parent`; el `addChild()` ya completado marca después la cadena del padre.
- La activación inicializa los descendientes de todos los batch nodes de PlayLayer; si se detecta un padre/descendiente desconocido, la opción se desactiva para el proceso y continúa el recorrido nativo.
- No se evita el draw del atlas ni se modifican vértices, índices, shaders, UV, color, Z, blending, VBO/FBO, partículas, física o colisiones. Todas las llamadas nativas de draw permanecen intactas.

Riesgo principal: un camino de mutación que omita el marcado virtual `setDirty(true)`, o una clase derivada con `updateTransform` que no delegue a CCSprite, podría invalidar el supuesto de rama limpia. Por eso la opción permanece experimental y OFF por defecto. La primera prueba debe revisar sprites animados, movimiento de grupos, triggers, visibilidad, color/alpha, portales, cámara, partículas y Platformer.

CI y pruebas host pendientes para el commit de esta versión. No se afirma ganancia de FPS hasta prueba A/B en Xiaomi.


### Ajuste de coste en modo desactivado

`setBatchNode()` no accede a `m_fields` cuando `skip-clean-sprite-subtrees=false`. La reserva del tracker queda diferida hasta el priming opt-in del PlayLayer; el modo normal no crea esos campos por cada sprite solo por entrar en un nivel.


## Change log — v0.10.43-beta.1

- Base fuente: commit padre `0987c27ef71ae3f4dd1a0363770dde6dad646f3a`; version elevada a `v0.10.43-beta.1`.
- Implementa `CleanBatchSpriteFastPath.hpp` y una salida temprana en `RenderTrackedSprite::updateTransform()`, solo para hojas batched con tracker limpio, no dirty, no recursive-dirty, sin hijos y fuera de priming/recorrido forzado. Sprite debug draw conserva la ruta nativa.
- La llamada `CCSpriteBatchNode::draw()` permanece exactamente una vez; no se reemplaza setup GL, blending, atlas ni drawQuads. Sin offsets privados.
- Nueve pruebas host nuevas; suite esperada: 85 casos. `tools/validate_mod.py` valida helper, guardas y default OFF.
- Actualizados README, about, changelog, BUILD, TESTING e investigaciones de optimizacion/referentes.
- Estado al crear el commit: compilacion Android ARM64, Windows x64, iOS y ZIP universal pendientes de Actions. No afirmar prueba de dispositivo ni ganancia FPS.


## Change log — v0.10.44-beta.1

- Padre: `3087dfc8035b3afb1183ac2781e5eff9b4337a0d`; version `v0.10.44-beta.1`.
- Añade perfiles fijos Draw Divide 90/120/240/360/480. Se conservan Auto, Hz nativo, 30/45/60 y Personalizado.
- Cada opción mapea a un enum explícito de `DisplaySyncPlanner`; el planner sigue aplicando `min(refreshHz, requestedTarget)`. Nunca supera los Hz físicos detectados.
- Dos pruebas host cubren compatibilidad de los cinco perfiles, alineación y recorte al refresco real. Suite esperada: 87 casos.
- FPS del HUD/Render es la frecuencia de dibujos completos de escena; TPS es el ciclo nativo de actualización. Draw Divide reduce el primero, no aumenta directamente el FPS mostrado ni modifica scheduler/física.
- Actualizados README, changelog, about, BUILD, TESTING y la investigación de sincronización.
- Validación/compilación CI para este commit pendientes; no entregar paquetes de otro commit como si fueran de esta versión.


### Corrección de validación durante v0.10.44-beta.1

- Commit inicial de perfiles: `349d70f4df781f48cfb863d764ee26f384121fc7`.
- La primera ejecución de Actions falló en `tools/validate_mod.py`: la comprobación de etiquetas de Draw Divide usó `main_source` antes de su asignación (NameError en la línea 67). No llegó a compilar ni empaquetar.
- Corrección mínima: la comprobación temprana usa `source`, el conjunto de archivos C++ ya cargado antes del bloque de validación. No cambia el runtime, manifest ni comportamiento.
- Commit correctivo y nuevas ejecuciones de Actions pendientes. No distribuir artefactos del commit fallido.


## Change log — v0.10.46-beta.1: perfilado PRE/AT de TextureAtlas

- Padre: `866486d8b10741a7c5e83d38a42112fc68d5e9a1`; versión `v0.10.46-beta.1`.
- Separa `PRE` desde el inicio de `CCSpriteBatchNode::draw()` hasta entrar a `CCTextureAtlas::drawQuads()`, y `AT` para la llamada nativa completa.
- Cuenta `isDirty()` antes del draw y conserva los conteos por lote B0–B111. Elige el atlas desde el snapshot del mismo batch.
- Descarta ventanas al cambiar identidad de lote/atlas o la carga. El hook invoca el draw nativo exactamente una vez, sin GL extra ni recorridos adicionales.
- Se excluye de iOS por ausencia de dirección en Geode 6.1.0 / GD 2.2091.
- `PRE` no es tiempo puro de transforms; `AT` puede contener upload/draw/espera; `isDirty()` no mide bytes. El hook añade overhead por llamada aun con captura inactiva.
- CI y A/B físico pendientes al crear el commit; no se atribuye ganancia FPS.



### Corrección de validación CI — v0.10.46-beta.1

- Primera ejecución del commit `75daf5a62f258fd4abb2c35e345867250ce435e7`: ambos workflows se detuvieron en validación antes de pruebas host y compilación.
- Causa exacta: `tools/validate_mod.py` exigía el antiguo `for (auto& window : g_cpuBatchTimeWindows) window.discard();`; la implementación usa ahora un bucle indexado que limpia las ventanas CPU del batch y las dos ventanas PRE/AT, además de los contadores dirty/probe.
- Corrección: adaptar la guarda al nuevo reset indexado y confirmar que también reinicia PRE/AT. No cambia código runtime ni la lógica del hook.
- Commit correctivo y nuevos Actions pendientes. No hay paquete `.geode` ni ZIP universal de v0.10.46-beta.1 hasta que ambas ejecuciones terminen correctamente.


## v0.10.47-beta.1 — optimización CPU activa en Máxima potencia

- El fast path ya presente para ramas batched limpias ahora se activa automáticamente con `performance-mode = Máxima potencia`; el ajuste manual sigue disponible en Estabilidad y permanece OFF por defecto.
- La política está aislada en `shouldEnableCleanSpriteSubtreeOptimization`; cuatro pruebas host cubren activación automática, manual, apagado normal y fail-open tras fallo.
- El tracker conserva priming y dirty propagation. Los frames recursivamente dirty fuerzan el recorrido completo; sprites o jerarquías desconocidos desactivan la poda y usan la ruta nativa.
- La optimización elimina trabajo CPU de recorrido/transform no-op en escenas estáticas; no reduce fill-rate ni overdraw. No modifica orden Z, shader, blend, atlas, física o colisiones.
- La versión 0.10.47-beta.1 debe compilar Android ARM64, Windows x64, iOS ARM64 y ZIP universal Geode 5/6 antes de entregar artefactos. La ganancia FPS real requiere A/B en dispositivo y no está cuantificada.

## v0.10.48-beta.1 — conjunto de optimizaciones activas en Máxima potencia

- El fast path de CCSprite ahora omite la llamada completa `CCSprite::updateTransform()` cuando el tracker confirma subárbol batched limpio. Guards: batch válido, no priming, no recorrido forzado, sprite no dirty, no recursive-dirty y tracker sano. El hook CCNode se conserva como fallback.
- Perfiles máximos automáticos: baja `ShaderLayer=0.30, partículas=16, intervalo=4`; media `0.42, 24, 3`; alta `0.58, 48, 3`. Los intervalos siguen acumulando dt; perfil Manual conserva valores configurados.
- ShaderLayer auto-cap solo en Máxima potencia + perfil automático. Si se activa manualmente, sigue disponible en Estabilidad. El renderer conserva verificación del tamaño, respaldo temporal del RT original y restauración/fault latch si falla.
- Glow: presupuesto base multiplicado por dos en Máxima potencia y por dos adicional si nivel >=50k y adaptive está activo; hard cap 64 y slider 0 sigue apagando el sistema. Solo oculta m_glowSprite; objeto principal/colisiones/triggers permanecen.
- No se culla geometry, no se reordena, no se toca Z, blending del juego, scheduler, simulación o colisiones. Sí se reduce la densidad visual de partículas/glow y resolución de ShaderLayer.
- Pruebas host suben a 93; la compilación de Android64/Win64/iOS y universal Geode5/6 de este commit debe aprobar antes de distribuir. La mejora FPS exige A/B real.

## v0.10.49-beta.1 — omitir despacho virtual por raíz en CCSpriteBatchNode (Android/Windows)

- La rutina está en el hook de batch y replica el orden stock: atlas/null/quad check, `CC_NODE_DRAW_SETUP()`, recorrer el array Cocos original en el mismo orden, ejecutar `CCNode::updateTransform()` virtual solo para hijos que no son subárboles limpios verificados, `ccGLBlendFunc(m_blendFunc.src, m_blendFunc.dst)`, un único `atlas->drawQuads()`.
- `RenderTrackedSprite::canSkipBatchRootUpdate` solo permite omitir raíz si el batch coincide, el tracker está sano/primed, no hay forced traversal, sprite dirty ni recursive dirty y el subárbol completo está limpio.
- Si array storage es desconocido/inválido, la rutina llama al método stock. Si el tracker falla, el ajuste se apaga y no se usa el loop. En iOS se compila y usa únicamente el método stock porque falta la dirección del binding `CCTextureAtlas::drawQuads()` en 2.2091.
- La fase de GL reproduce `CC_NODE_DRAW_SETUP()` y la llamada original de blend. No hay ordenación, cambios de quads ni draw adicional.
- 94 casos host cubren helper/subtree/política. Compilación final pendiente antes de entrega.


## v0.10.50-beta.1 — filtrado de quads colapsados por rangos nativos

- Solo Android/Windows, dentro de `drawWithCleanSubtreeFastPath`, cuando Máxima potencia está activa y el batch se encuentra en gameplay con tracker sano.
- Requiere shader actual idéntico por puntero a `CCShaderCache::programForKey(kCCShader_PositionTextureColor)`, atlas `isDirty()==false`, `m_pQuads` válido, textura, VBO de vértices e índices no nulos, sin grid ni ordenación manual pendiente.
- La prueba define un quad colapsado únicamente cuando sus cuatro posiciones XYZ son finitas y exactamente iguales. No usa culling de coordenadas de cámara ni intenta adivinar shaders custom.
- `BatchQuadRunFilter.hpp` produce rangos contiguos de quads no colapsados en orden ascendente. Requiere 256 quads, 32 ocultos y 25/40/55/70% de ocultos según 1–4 rangos. Si se supera el máximo de rangos, usa draw nativo.
- El atlas se escanea una vez por generación estable; caché directa de 256 entradas keyed por atlas/batch/textura/programa/total/capacity/contexto GL/puntero de quads/VBO/EBO. Se invalida cuando dirty, sorting/grid/GL storage cambia, al cambiar el modo o al entrar/salir de nivel. Si el contexto GL desaparece o cambia, el filtro se desactiva hasta el siguiente nivel.
- Los rangos se emiten usando `CCTextureAtlas::drawNumberOfQuads(count,start)` sobre los índices/EBO originales. No se editan quads, índices, UV, textura, orden, Z o blending. Una llamada por rango; máximo cuatro. Si ninguna geometría visible sobrevive, se omite el draw de atlas.
- Durante CAPTURA la optimización de rangos queda desactivada para que el hook de `drawQuads()` mida la ruta completa original.
- iOS conserva el draw stock porque el binding Geode 6.1.0 / GD 2.2091 mantiene `CCTextureAtlas` fuera de la lista de link para iOS pese a que el archivo de bindings expone direcciones aisladas; no asumir que están habilitadas en el SDK.
- Tests host: 98 casos, incluidos orden/rangos, ahorro mínimo y fail-open por fragmentación. Build Android/Windows/iOS y universal Geode5/6 pendientes. FPS real requiere A/B.



## v0.10.51-beta.1 — extensión del filtro de atlas (2026-12-22)

- Revisadas la rama `render` y las ejecuciones CI v0.10.50: Android/Windows compilaron, pero iOS no recibió runner macOS y el paquete universal quedó sin ensamblar. No se reutilizan artefactos incompletos.
- `BatchQuadRunFilter.hpp` reconoce quads cuyas cuatro posiciones XYZ finitas contienen como máximo dos valores distintos. Esto incluye ancho/alto cero y los cuatro vértices coincidentes; cualquier triángulo formado con esos puntos repite una posición y tiene área cero.
- El detector es suficiente, no completo: no intenta detectar toda colinealidad ni usa epsilon. Geometría con más posiciones distintas, datos no finitos y casos desconocidos fallan abierto.
- `main.cpp` integra el predicado dentro de los guards existentes: shader stock, atlas limpio, VBO/EBO/contexto válidos, sin grid/sorting, Máxima potencia, Android/Windows. iOS conserva el método nativo.
- Seis regresiones host nuevas; suite: 104 pruebas registradas. El validador exige helper, integración y pruebas.
- Versión sincronizada en `mod.json` y CMake: `v0.10.51-beta.1` / `0.10.51`.
- CI completa, paquete Geode6, ZIP universal Geode5/6 y A/B en Xiaomi pendientes. No entregar paquetes parciales ni afirmar FPS.



### CI regression correction — v0.10.51-beta.1

- El primer host run detectó que el predicado inicial rechazaba el caso válido de dos posiciones (sprite de alto cero) cuando TL=BL y TR=BR.
- Corrección: comprobar que cualquier par entre TL/BL/TR coincide y que BR coincide con uno de esos tres. Esto equivale a exigir como máximo dos posiciones distintas entre los cuatro vértices finitos.
- La prueba fallida queda como regresión obligatoria; el resultado final depende del nuevo CI. No se modificaron límites ni se amplió el clasificador a colinealidad aproximada.


### Predicado por conteo de posiciones — v0.10.51-beta.1

- La corrección reemplaza condiciones especiales por un conteo fijo de posiciones únicas en un array de cuatro puntos y un array de dos valores; sin heap allocation.
- Devuelve degenerado únicamente si hay una o dos posiciones XYZ finitas. Si aparece una tercera, conserva el quad; NaN/infinito también falla abierto.
- Las seis regresiones host ya cubren ancho/alto cero, tres vértices coincidentes, pares opuestos, geometría con tercera posición y datos no finitos. CI debe confirmar el resultado C++.


## v0.10.52-beta.1 — clasificación rápida de geometría degenerada

- Investigación: Bismuth explica que las mayores ganancias en niveles con muchos objetos pueden requerir mover transformaciones y culling a GPU, pero eso supone reescribir la ruta de renderizado, gestionar triggers/movimientos, colores, blending y orden. No es un parche pequeño ni seguro sobre el renderer nativo.
- La documentación de Cocos2d-x confirma que el atlas permite dibujar rangos por offset y que los VBO se marcan dirty al cambiar geometría; Render conserva esa vía ya implementada y su caché solo sobre atlas limpios.
- Implementación de esta versión: el clasificador CPU usa una posición ancla y una única alternativa; rechaza en cuanto encuentra una tercera posición distinta. Evita los arrays temporales y los bucles de conteo de la versión anterior.
- La condición geométrica no cambia: únicamente cuatro posiciones XYZ finitas con una o dos posiciones distintas pueden omitirse. Tres/cuatro posiciones distintas, NaN e infinito conservan el draw nativo.
- Dos pruebas host nuevas. Esta mejora reduce trabajo al reconstruir la caché del atlas; no debe presentarse como un aumento de FPS medido.
- No se copió ni adaptó código, shaders o binarios de Bismuth. Su repositorio incluye una restricción específica a distribuir binarios modificados mediante IA; Render mantiene implementación independiente.


## v0.10.53-beta.1 — compactación experimental de índices

- Se añade un toggle independiente, apagado por defecto, para filtrar quads colapsados aunque formen más de cuatro segmentos.
- La clasificación genera un stream compacto con los seis índices originales por quad superviviente; una sola llamada glDrawElements evita multiplicar las presentaciones GL por rangos.
- No se edita el array de índices ni el EBO nativo del atlas. El draw usa VBO de vértices original y puntero temporal a índices cliente, restaurando el EBO anterior.
- Requisitos: Android/Windows, atlas limpio, shader stock, sin grid/sorting, total 256–16383, al menos 32 ocultos y 25% de descarte. El resto ejecuta el draw anterior.
- CI y prueba visual/rendimiento en Adreno pendiente. No activar por defecto ni prometer FPS hasta tener A/B.


## v0.10.54-beta.1 — dirty-range VBO y culling espacial

- Dirty-range: la ruta experimental solo considera rangos escritos mediante CCTextureAtlas::updateQuad tras una sincronización completa conocida. getQuads() marca el atlas como raw-access y desactiva permanentemente el partial upload de ese atlas, porque el puntero puede retenerse; setQuads, insertar/eliminar/mover/resize/increaseTotal/fill y cambios de textura invalidan el seguimiento. Si identidad del atlas, puntero de quads, total, capacidad, VBO o contexto no coinciden, se usa el upload nativo completo.
- El upload parcial se ejecuta dentro del hook de drawQuads antes del draw nativo, con glBufferSubData sobre el VBO original y el offset/rango en bytes; preserva el EBO original. Límite: solo builds Android/Windows no-VAO/no-triangle-strip, gameplay activo, rango contiguo <=75% del total. Riesgo conocido: el driver puede sincronizar con draws previos que aún usan ese VBO, así que el beneficio real depende del dispositivo.
- Culling espacial: toma KM_GL_PROJECTION y KM_GL_MODELVIEW después de CC_NODE_DRAW_SETUP y del updateTransform de hijos; combina projection × modelview. Los quads solo se eliminan si sus cuatro puntos proyectados tienen w positivo/finito y su bounding XY queda completamente fuera de NDC con margen 0.02. El MVP se incluye en la clave de caché; al mover la cámara se recalcula. Casos dudosos conservan el draw.
- Nuevas opciones independientes, apagadas por defecto: experimental-partial-atlas-upload y experimental-screen-quad-culling. Total: 120 pruebas host. Compilación/visual A/B de v0.10.54 pendiente.
- Compute GPU aún no queda implementado en esta versión; requiere un contexto GL 4.3/GLES 3.1 real y una ruta de buffer/índices paralela compatible con los drivers disponibles.



## v0.10.54-beta.1 — compute GPU por quad (experimental)

- `GpuQuadCull.cpp` resuelve los entry points en runtime mediante `eglGetProcAddress` / `wglGetProcAddress`; no enlaza funciones GL 4.3/GLES 3.1 estáticamente. Comprueba versión real del contexto (ES >=3.1 o desktop >=4.3), set completo de funciones, contexto actual, shader stock, atlas limpio, 256–16383 quads, VBO/EBO presentes y compilación sin VAO/triangle-strip.
- Buffer SSBO de vértices: comparte el VBO original en solo lectura; SSBO de índices fuente: empaqueta tres uint32 por quad desde `m_pIndices`; SSBO/EBO de salida: tres uint32 por quad. Un invocation procesa un quad, proyecta sus cuatro vértices con la MVP del batch y rechaza solo si todo el bounding XY queda fuera del NDC con 2% de margen o ambos triángulos tienen área ~0. No finitos o w<=0 => conservar.
- Cada quad conserva su slot fijo: sobreviviente copia sus 6 índices originales; descartado escribe seis índices iguales al primer índice (dos triángulos degenerados). Esto mantiene el orden atlas/Z y no requiere prefix-sum, atomic append ni readback CPU. Compute dispatch es seguido por `GL_SHADER_STORAGE_BARRIER_BIT | GL_ELEMENT_ARRAY_BARRIER_BIT`; el stock shader se restaura antes de `glDrawElements`.
- El input/output SSBO se conserva en caché de 8 atlas y se invalida en mutaciones estructurales y cambio de contexto. Cualquier fallo de gating/compilación/almacenamiento => devuelve Unavailable para que el caller use el filtro CPU (o el draw original). iOS no usa compute GPU y mantiene rutas previas.
- Toggle independiente `experimental-gpu-quad-culling`, false por defecto; su activación también habilita el culling CPU screen-space como fallback. Tests host: 126, incluyendo los umbrales GLES3.1 / GL4.3, perfiles inferiores, falta de entry points, VAO y triangle-strip. Build de esta revisión pendiente.


## Experimental level analysis — Laggy Wave 2 (2026-12-22)

- Branch: `render-v0.10.57-object-analysis`, based on beta.2 commit `ae5c8284dd7786a43d6833f3064deaf65af5bddd`; production branch `render` is untouched.
- Adds `tools/analyze_gdlvl.py` and six unit tests in `tools/test_analyze_gdlvl.py`. The tool is read-only; it parses .gdlvl records, exact/semantic duplicates, ID/X/Y stacks, priority-ID property variants, groups and trigger targets.
- Findings are documented in `RENDER_LEVEL_ANALYSIS_2026-12-22.md`: 473,691 objects; 461,783 exact duplicate records; IDs 1/289/8/291 total 381,333 instances; 2,299 adjacent duplicate runs containing 5,297 records.
- Decision: do not delete, deduplicate, suppress, reorder, or merge GameObjects from record equality. Reuse can be considered only for immutable geometry templates while retaining each instance's transform, UV, color, alpha, Z and collision identity.
- Draw-call analysis must use actual runtime batch state and order, not object ID. No GL/runtime optimization is activated by this branch.
- The beta.2 Android crash-containment guards remain unchanged: stock CCTextureAtlas upload/draw and stock batch traversal remain in force. Do not re-enable suspended atlas hooks pending affected-device retest.
- v0.10.57-beta.1 añade diagnóstico de superposición exacta sobre quads nativos de atlas limpios, con presupuesto de 8.192 por muestra y ventana rotatoria. Agrupa solo geometría convexa y plana bit-exacta dentro del mismo batch/atlas. Alpha de textura, shader/blend, clipping y estabilidad siguen sin probar; safeHiddenQuads permanece en cero. No cambia visibilidad, GameObjects, colisiones, triggers ni física. La contención beta.2 sigue activa.

## 2026-12-22 — v0.10.57-beta.1 exact-overlap phase 1

- Added `src/renderer/ExactOverlapDiagnostics.hpp`, a host-testable exact-geometry grouper. It rejects non-finite, non-planar, degenerate and non-convex quads; canonicalizes cyclic/reversed vertex order; and matches only within the same native batch and atlas.
- Runtime inspects at most 8,192 quads from clean atlas storage during explicit performance capture, after native drawing. Larger workloads rotate their scan window and report skipped/remaining quads.
- Runtime leaves texture-alpha, shader/blend, clipping and dynamic-stability proof flags false. It reports geometric coincidences only; no quad can be skipped.
- Nine new host tests; total 145. CI/build result pending. No `.geode` or universal ZIP is deliverable until the exact commit passes full Actions and artifact verification.
- Preserves beta.2 containment: no CCTextureAtlas detours/tracking, custom atlas draw, partial uploads, clean batch fast path, or custom Move/Rotate activation. Production branch remains untouched.


### 2026-12-23 — botón de configuración en pausa (v0.10.61-beta.1)

- `src/main.cpp`: añade botón `RENDER` en PauseLayer, separado del botón de gráfica y ubicado mediante el detector de espacio libre; abre `geode::openSettingsPopup(Mod::get())`.
- `mod.json`, `about.md`, `changelog.md`: versionados y documentados.
- La captura compartida enumera extrapolación, resolución dinámica, límite de partículas, Auto Lite y presets de FPS; no identifica el mod ni expone su implementación. No se replican funciones no verificadas. Solicitar el nombre o el archivo `.geode` fuente para investigar algoritmos exactos.
- Build/CI y auditoría de artefactos: pendientes. No entregar paquete aún.


### 2026-12-23 — auditoría DavMod 6.2.2 y perfil 144 FPS

- Usuario aportó `after.dav.geode`, identificado por manifiesto como `after.dav` / DavMod 6.2.2 de DavStudio. El archivo incluye binarios, manifiesto, about y changelog; no incluye código fuente editable.
- Capacidades descritas por su documentación: Bismuth duplicate/decor culling, Draw Divide, resolución dinámica, culling de partículas, efectos FPS y VSync. Render ya tiene Draw Divide, ShaderLayer downscale, perfil adaptativo, culling de partículas, ULDM y optimización de glow.
- Se añade el perfil fijo 144 FPS al planificador de Draw Divide. El objetivo siempre se limita a los Hz físicos detectados; no desbloquea ni fuerza el refresco del dispositivo.
- La eliminación automática de duplicados de nivel y el thinning de decoración no se copian todavía: requieren conservar triggers/grupos/orden y demostrar equivalencia en niveles reales. No reactivar rutas de atlas suspendidas.
- Faltan fuente del mod original para una comparación línea a línea y pruebas A/B en dispositivo.


## 2026-12-23 — v0.10.63-beta.1 full-scene resolution

- Implemented an independent full-scene resolution path for Android/Windows: wraps only the active gameplay root scene visit in a validated Cocos render target and composites the resulting sprite to the native viewport.
- Enabled by setting `scene-resolution-enabled` or automatically in `Máxima potencia`. Initial scale 80% (about 64% pixel area); manual range 50–100%.
- Added platform-neutral `SceneResolutionController`: three sustained slow samples lower scale by 10 points; recovery raises by 5 after 120 calm samples; 12-sample cooldown; invalid timing is ignored.
- Maintains an active and spare render target to reduce render-target reallocations. Verifies current GL context identity, texture validity and framebuffer completeness. On failure it disables this path and returns to native root traversal.
- Does not mutate GameObject visibility, group-disabled flags, hitboxes, triggers, physics, scheduler, delta time, input or TPS. No gameplay objects are removed.
- Draw Divide and full-scene scaling compose in sequence: scaled scene is composited before Draw Divide captures the final screen image. Cached replay bypasses the scene target.
- Full-scene scaling may reduce sharpness. Requires device-side A/B and visual tests for Android Adreno/Mali, Windows WGL, camera, ShaderLayer nesting, pause transitions, resize/rotation and suspend/resume. Do not claim FPS gains until measured.


## v0.10.65-beta.1 — ampliar resolución global hasta 20 %

- Padre: `66cfd47b0984f08e3dd595172ec660137b05bee8`, rama experimental `render-v0.10.57-object-analysis`; rama estable `render` sin cambios.
- `scene-resolution-scale` pasa de 50–100 % a 20–100 %; el predeterminado sigue en 80 %.
- `SceneResolutionController` normaliza pedido y suelo a 20–100 %. La escena puede bajar en pasos de 10 puntos hasta el suelo adaptativo de 20 % después de presión sostenida.
- El objetivo conserva dimensiones mínimas de 1×1, valida contexto, textura y framebuffer y restaura el recorrido nativo ante fallos. No se altera scheduler, delta time, TPS, input, física, colisiones, triggers ni objetos.
- Actualizados `tools/validate_mod.py`, pruebas host y documentación. Prueba nueva: el control adaptativo alcanza 20 % y no lo atraviesa.
- Resultado de CI/paquetes: pendiente hasta que terminen los workflows del commit. FPS real pendiente de A/B físico; no atribuir ganancia cuantitativa.


### Corrección de validación CI — v0.10.65-beta.1

- La primera ejecución Android/Windows y universal se detuvo en `tools/validate_mod.py` antes de los tests y builds: dos guards aún exigían el texto de 195 pruebas después de agregar una regresión nueva.
- Corrección: ambos guards aceptan el total actualizado de 196 pruebas. No cambia el runtime ni las opciones.
- El workflow debe volver a ejecutar validación, pruebas host, Android ARM64, Windows x64 y empaquetado universal antes de entregar.


### Conservación de crash-containment en v0.10.65-beta.1

- La siguiente validación detectó que `CRASH_CONTAINMENT_BUILD` enumeraba hasta v0.10.64 y, al incrementar versión, la validación entraba en la rama que exige activar el fast path de subárboles limpios.
- v0.10.65 conserva deliberadamente los gates Android ya suspendidos: no reactivar transformaciones/atlas custom en esta actualización de resolución.
- La lista de versiones de contención ahora incluye v0.10.65. No cambia runtime; documenta el mismo estado de seguridad en el validador.
- CI de validación/build pendiente.
