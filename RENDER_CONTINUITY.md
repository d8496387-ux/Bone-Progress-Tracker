# RENDER — CONTINUITY AND WORK RULES

Last updated: 2026-12-17 (America/Bogota)

This file is the persistent project handoff. At the beginning of every Render task, read this file and then inspect the live repository. This file is context, not a substitute for checking the current branch, code, workflow, build logs, and artifacts.

## 1. Repository and target environment

- Repository: https://github.com/d8496387-ux/Bone-Progress-Tracker
- Working branch: `render`
- Mod ID: `damian.render`
- Project: Render, an experimental performance/diagnostics mod for Geometry Dash Android
- Main test phone: Xiaomi 11 Lite 5G NE, 90 Hz
- Device ABI: Android ARM64 / `arm64-v8a`
- Geometry Dash Android: 2.2.1, build/version `2.2091`
- Geode installed on the phone: v6.1.0

## 2. Project objective and implementation boundaries

Render is intended to provide FPS/diagnostic overlays, particle controls, adaptive performance options, experimental ShaderLayer render-target scaling, device profiles, critical-lag relief, a performance graph, individual glow handling, and RenderCore analysis.

Do not overstate capabilities:
- RenderCore currently analyses candidate GLES 2.0 batch groupings while preserving order/blend/depth constraints.
- It does not yet replace Geometry Dash's native renderer and does not currently issue a replacement draw pipeline.
- A feature may be described as implemented, compiled, or device-tested only when evidence supports that exact status.
- Never hardcode a release version in the HUD; read the loaded mod metadata with `Mod::get()->getVersion().toVString()`.
- Never claim a device test passed unless the user confirms it.

## 3. Compatibility values for the current target

For the current Geode 6.1.0 SDK build, use these exact values in `mod.json`:

```json
{
  "geode": "6.1.0",
  "gd": {
    "android": "2.2091"
  },
  "id": "damian.render",
  "version": "v0.10.1-test.3"
}
```

Important version-format note:
- Do not blindly copy the leading-`v` format from older examples.
- The recorded Geode 6.1.0 build failed with target `v6.1.0` and installed SDK `6.1.0`.
- The CMake version check in the Geode v6.1.0 source compares the shortened numeric versions and does not remove the leading `v` from the target string. For this pinned SDK, the metadata and workflow checks must therefore use `6.1.0` without the prefix.
- Re-check the source and actual build log if the SDK target version changes in the future; do not generalize this format rule to every Geode release without verification.

## 4. Version and feature history

- `v0.9.1`: earlier Render performance build.
- `v0.10.0-alpha.1`: introduced RenderCore batch-planning analysis.
- `v0.10.1-test.1`: pause-menu graph button placement attempt; package was built for Geode 6.0.0 in a previous run.
- `v0.10.1-test.2`: compatibility/metadata correction for Geode 6.1.0 and pause-button testing. Successfully built; its Android64 package was verified in Actions run `50212493568`.
- `v0.10.1-test.3`: synchronizes the manifest, HUD, documentation, and build checks. Source commit `02cef050f7c4fba5f73b0c457f7b236320488f28` built successfully in Actions run `50214310440`; all steps, including package verification and upload, passed. The inner `.geode` was verified (100,925 bytes; SHA-256 `6fde61eafb31bcb7e1a7d361d606d965dca2d2327c196da972773ac082e7816f`). Device testing remains pending.

The pause-menu button in test.1/test.2 is intended to be added after native pause controls exist, scan their menu-item hitboxes, and choose an available space in the main pause layer. The user has not yet confirmed that the button is visible or works on-device.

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
- Read the inner `mod.json` and confirm ID `damian.render`, exact intended Render version, Geode `6.1.0`, and Geometry Dash Android `2.2091`.
- Extract the native library and confirm ELF64 / AArch64 (`arm64-v8a`).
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
