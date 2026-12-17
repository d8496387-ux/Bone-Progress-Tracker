# Render v0.7.1-test.1 — Tester checklist

**Target:** Geometry Dash Android 2.2.1 (2.2091), Geode v6.0.0, ARM64.

## Included test
Only primary decorative GameObjects fully behind the left edge of the visible game viewport are skipped during drawing. A 64-unit safety margin is kept. Geometry Dash's native visibility pass always runs first.

## Not included
No particle culling, trigger optimization, gameplay-object culling, secondary-decoration culling, physics changes, collision changes, hitbox changes, input changes, node visibility mutation, or scheduler pausing.

## Test procedure
- Run the same segment of Peaceful with the option off, then on.
- Keep the phone at the same refresh-rate setting for both runs.
- Compare the FPS counter and watch for visual changes.
- Verify objects ahead of the player remain visible.
- Verify an object that re-enters the viewport is drawn again.
- Check that triggers and gameplay remain unchanged.
- Repeat a short run after restarting the level.

## Report
Include device model, Android version, GD/Geode versions, level/segment, FPS with the option off/on, and any visual or stability regressions.

The culling option is off by default. Disable it immediately if anything unexpected appears. This is a tester build, not a promise of a 90 FPS result.
