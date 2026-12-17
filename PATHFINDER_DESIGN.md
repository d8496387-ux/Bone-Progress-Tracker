# Pathfinder — Geometry Dash 2.2 architecture

## Goal
Replace Bone Progress Tracker with Pathfinder for Geometry Dash 2.2091 / Geode 6 / Android64.

## Important technical boundary
The upstream LozanoTH/pathfinder project is a useful algorithm reference, but its bundled gd-sim explicitly documents full physics support only through GD 1.7, partial support through 1.9, and no 2.2 triggers/objects. Its solver must not be presented as compatible with 2.2. The upstream repository's MIT license is retained in attribution when code is reused.

## Architecture for a 2.2-capable solver
1. Level extraction: obtain the decoded level string and normalize object data without changing the live level.
2. Object model: represent 2.2 solids, slopes, hazards, portals, pads, orbs, gravity, speed, gamemode, dual, platformer and relevant trigger state.
3. Deterministic simulation: model player state, collision geometry, input timing, speed/gravity transitions and trigger effects at the game's simulation tick.
4. Search: explore candidate input sequences with bounded beam search / stochastic recovery, ranking safe progress and retaining checkpoints.
5. Validation: replay candidate inputs in an isolated simulation and compare checkpoints against the live game's physics where possible.
6. Replay storage: local macro files indexed by level ID, level hash, GD version, physics profile and source.
7. Online catalog: opt-in upload/download API; validate metadata and file size before accepting a macro.
8. Playback: initially disabled until the simulation and replay semantics are verified for 2.2. A later playback feature must run in an explicitly marked practice/test session and must never call completion/stat-saving paths.

## Safety / integrity invariants
- Never modify level completion, attempts, stars, demons, records, leaderboards or save data to fake a result.
- Never run playback in a normal completion attempt.
- A simulation result is only a candidate route, not proof of an in-game completion.
- Unknown 2.2 objects or triggers cause the solver to mark the level unsupported rather than guess.

## Milestones
- M0: rename project and metadata; keep the working Android64 build.
- M1: add data structures and parser coverage tests for 2.2 objects.
- M2: implement deterministic player physics and collision tests.
- M3: implement bounded route search and local macro catalog.
- M4: add online catalog with version/hash compatibility.
- M5: add isolated practice playback only after validation.
