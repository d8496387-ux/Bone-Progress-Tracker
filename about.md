# Render

Render is an experimental performance-focused Geode mod for Geometry Dash Android.

## Current features

- Approximate in-level update-rate HUD.
- Optional maximum particle-pool size per effect.
- Optional particle draw suppression for controlled comparisons.

## What Render does not do

Render does not overclock a phone, change Android thermal controls, unlock a higher refresh rate, or force Geometry Dash to exceed its own FPS cap. It does not modify physics, input, hitboxes, completion state, progress, records, or saved data.

The initial goal is to measure whether conservative rendering changes can improve frame rate by up to 10 FPS on effect-heavy levels. That result must be measured on real devices; it is not guaranteed.

## Requirements

- Geometry Dash Android 2.2091
- Geode 6.0.0
- Android ARM64

## Development status

v0.1.0 is an initial test build. The FPS HUD is an approximate game-update-rate measurement, not a GPU frame-time benchmark. The particle cap is applied when a particle system is created, so re-enter the level after changing it.
