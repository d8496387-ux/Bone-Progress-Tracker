# Changelog

## 0.2.0 — Particle fast paths and HUD fix
- Fixed the HUD so it starts with a numeric FPS value and refreshes twice per second.
- Added a safe draw skip for particle systems with zero live particles.
- Added a configurable per-system particle pool cap (default: 128).
- Added the root `logo.png` asset used by Geode.
- Kept physics, input, collisions, progress, records, and save data untouched.

## 0.1.0 — Initial Render prototype
- Added an approximate in-level update-rate HUD.
- Kept gameplay and save data untouched.
