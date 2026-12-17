# Render — Geometry Dash Android

![Render cover](assets/render-cover.svg)

**Render** is an experimental Geode mod for Geometry Dash 2.2 on Android ARM64.

## First milestone · v0.1.0

- Approximate in-level update-rate counter.
- Optional particle-pool cap (default: 128 particles per system).
- Optional particle hiding for A/B testing.
- No hooks for input, player physics, collisions, completion, records, or save data.

## Goal

The first performance target is to investigate whether a **10 FPS improvement** is possible on demanding levels. This is a target, not a guaranteed result. Gains depend on the phone, level, refresh rate, FPS cap, and active effects.

## How to test

1. Open a demanding level and note the FPS counter with Render's particle cap enabled.
2. Repeat the same section with Limit particles disabled.
3. Optionally test Hide all particles as a separate, aggressive comparison.
4. Compare the same level and section. Do not compare different levels or different device settings.

The HUD reports an approximate game-update rate. It is not a GPU timer and should not be treated as a laboratory benchmark.

## Compatibility

- Geometry Dash Android: 2.2091
- Geode: 6.0.0
- Target: Android64 / ARM64

## Safety and scope

Render does not change the game's FPS cap, display refresh rate, device thermal controls, CPU/GPU clock speeds, physics, input handling, collisions, level progress, completion records, stars, demons, or save data. It does not promise a fixed FPS gain.

## Build

GitHub Actions builds the Android64 .geode package when code is pushed to the render or main branch, or when the workflow is started manually.
