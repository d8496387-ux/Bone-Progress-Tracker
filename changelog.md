# Changelog

## 0.5.0 — Display refresh detection and adaptive particle governor
- Added Android display refresh-rate detection through the Geode launcher Cocos surface.
- Extended the HUD to show measured FPS and detected display Hz.
- Added an opt-in adaptive particle governor with hysteresis: reduce particle simulation to every 2 frames after sustained under-target FPS, then restore normal timing after stable FPS.
- Kept the adaptive feature disabled by default; it never forces FPS above the device's active refresh rate.
- Updated documentation to distinguish engine FPS from panel presentation.

## 0.4.0 — Android shader render-target downscaling
- Added reduced internal ShaderLayer render target for Android64.
- Added render-target validation, temporary backup and fail-safe disable.
- Preserved the FPS counter and particle optimizations.

## 0.3.0 — Particle performance controls
- Added configurable particle pool cap and update interval.
- Added optional particle-disable mode.

## 0.2.0 — Particle fast paths and HUD fix
- Fixed the HUD so it starts with a numeric FPS value and refreshes twice per second.
- Added a safe draw skip for particle systems with zero live particles.
- Added a configurable per-system particle pool cap (default: 128).
- Added the root `logo.png` asset used by Geode.

## 0.1.0 — Initial Render prototype
- Added an approximate in-level update-rate HUD.
- Kept gameplay and save data untouched.
