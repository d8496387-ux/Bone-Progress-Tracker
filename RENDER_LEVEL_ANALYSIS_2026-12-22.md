# Laggy Wave 2 — level object analysis (2026-12-22)

## Scope

Input: `Laggy Wave 2.gdlvl`. The analyzer decodes the saved level container, parses object key/value records and reports repeated records, same-ID coordinate stacks, per-ID property variation, group membership and trigger target references. It is strictly read-only.

## Global counts

- Objects: **473,691**
- Unique object IDs: **49**
- Unique X/Y positions across all IDs: **5,916**
- Unique exact serialized object records: **11,908**
- Exact repeated records: **461,783 (97.486%)**
- Objects in repeated same-ID/X/Y groups: **473,684**
- Consecutive identical runs: **2,299**, containing **5,297** records; longest run: **78**
- The four priority IDs contribute **381,333 objects (about 80.5%)**.

## Priority IDs

| ID | Object | Instances | Unique exact records | Unique X/Y | Maximum at one ID/X/Y |
|---:|---|---:|---:|---:|---:|
| 1 | Black Gradient Square | 238,027 | 6,020 | 3,010 | 158 |
| 289 | Cornerless Grid Patterned Slope | 66,044 | 1,662 | 830 | 158 |
| 8 | Black Gradient Spike | 49,375 | 1,218 | 609 | 158 |
| 291 | Cornerless Grid Patterned Wide Slope | 27,887 | 670 | 333 | 158 |

Properties show why ID equality is insufficient for collapsing instances. Flip flags, rotations, editor layers, color-channel assignments and group metadata vary or are omitted across records. The serialized scale fields 32/128/129 are absent for these four IDs in this level; the game applies its normal defaults.

## Groups and triggers

| ID | Trigger | Count | Property 51 target groups |
|---:|---|---:|---|
| 899 | Color Trigger | 79 | no target serialized |
| 901 | Move Trigger | 0 | — |
| 1006 | Pulse Trigger | 0 | — |
| 1007 | Alpha Trigger | 82 | group 4 × 79; groups 1, 2 and 32 × 1 each |
| 1049 | Toggle Trigger | 1 | group 7 × 1 |

There are 470,684 group-3 memberships (property 57), including 379,279 among the priority IDs. No property-51 trigger target in this file points to group 3. Group 7 has no memberships despite the Toggle Trigger targeting it. The Color Trigger target-color property 23 is not serialized in the 79 records, so its effective target cannot be inferred from this file alone.

## Optimization conclusions

1. The level repeats object records heavily, but most identical instances are not adjacent in the serialized list. Only 2,299 consecutive runs contain 5,297 objects. A streaming "merge adjacent duplicates" optimization would therefore affect a small fraction and cannot be assumed safe.
2. Exact equality of records does not prove that two GameObjects may be removed or combined. Separate instances still participate in scene traversal, alpha blending, depth/Z ordering, groups, triggers, visibility and collision processing.
3. Geometry can only be reused at the immutable-template level (for example, shared sprite/UV or local quad topology) while retaining each instance's own transform, UV mapping, color, alpha, Z and gameplay identity. Geometry atlas slots and per-instance transformed vertices must not be conflated.
4. Draw-call reductions must be investigated by actual native batch (texture/atlas, blend state, shader, parent/grid state and visit/Z order), not by object ID. This level file does not reveal the runtime number of batches or actual GPU overdraw.
5. No renderer path is changed in this tooling step. The beta.2 containment build keeps stock atlas upload/draw and stock batch traversal while the Android crash retest remains unresolved.

## Reproducible tool

```sh
python3 tools/analyze_gdlvl.py "Laggy Wave 2.gdlvl" --output /tmp/level-report.md
python3 tools/analyze_gdlvl.py "Laggy Wave 2.gdlvl" --format json --output /tmp/level-report.json
python3 -m unittest discover -s tools -p 'test_analyze_gdlvl.py' -v
```

The analyzer never edits a level. Tests cover container decoding, required properties, exact and semantic duplicates, and the distinction between group membership and trigger target references.
