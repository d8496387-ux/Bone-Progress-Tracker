"""Profile-driven, conservative Geometry Dash 2.2 level optimization."""
from __future__ import annotations

import math
from collections import Counter, defaultdict
from dataclasses import asdict, dataclass

from .game_data import (
    ALPHA_TRIGGER_IDS, COLOR_TRIGGER_IDS,
    GAMEPLAY_ESSENTIAL_IDS, KNOWN_HITBOX_OBJECT_IDS, MOVE_TRIGGER_IDS, PARTICLE_CREATOR_IDS,
    PARTICLE_OBJECT_IDS, PULSE_TRIGGER_IDS, ROTATE_TRIGGER_IDS,
    SHADER_TRIGGER_IDS,
)
from .parser import LevelObject

TRIGGER_OR_INTERACTION_KEYS = {
    "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17",
    "28", "29", "30", "35", "45", "46", "47", "48", "49", "50", "51",
    "52", "56", "58", "59", "60", "62", "63", "65", "66", "68", "69",
    "70", "71", "72", "73", "75", "76", "77", "78", "79", "80",
    "81", "82", "84", "85", "86", "87", "88", "89", "90", "91",
    "92", "93", "94", "95", "97", "98", "99", "100", "101", "102",
    "104", "105", "106", "107", "108", "110", "111", "112", "113",
    "114", "117", "120",
}

@dataclass
class OptimizerConfig:
    profile: str = "legacy"
    aggressive: bool = False
    deduplicate: bool = True
    max_group_objects: int = 150
    min_deco_scale: float = 0.35
    dedup_tolerance: float = 0.5
    remove_shaders: bool = False
    remove_particles: bool = False
    disable_glow: bool = True
    set_dont_fade: bool = True
    set_dont_enter: bool = True
    remove_invisible: bool = True
    remove_out_of_bounds: bool = True
    remove_redundant_triggers: bool = True
    remove_micro_details: bool = True
    remove_extreme_z_decorations: bool = True
    optimize_heavy_move_rotate_groups: bool = True
    keep_custom_backgrounds: bool = True
    deco_density: float = 1.0
    potato_layout: bool = False
    remove_auto_particles: bool = False
    extreme_z_min: int = -3
    extreme_z_max: int = 5
    world_y_min: float = -200.0
    world_y_max: float = 3000.0

@dataclass
class OptimizationStats:
    objects_before: int = 0
    objects_after: int = 0
    duplicates_removed: int = 0
    micro_details_removed: int = 0
    extreme_z_objects_removed: int = 0
    out_of_bounds_removed: int = 0
    invisible_objects_removed: int = 0
    shader_triggers_removed: int = 0
    particle_objects_removed: int = 0
    redundant_triggers_removed: int = 0
    density_objects_removed: int = 0
    potato_decorations_removed: int = 0
    glow_flags_set: int = 0
    dont_fade_flags_set: int = 0
    dont_enter_flags_set: int = 0
    no_effects_flags_set: int = 0
    move_triggers: int = 0
    rotate_triggers: int = 0
    heavy_groups: int = 0
    group_memberships_removed: int = 0
    groups_protected_by_other_triggers: int = 0
    undecodable_records_kept: int = 0

    @property
    def objects_removed(self) -> int:
        return sum((self.duplicates_removed, self.micro_details_removed,
                    self.extreme_z_objects_removed, self.out_of_bounds_removed,
                    self.invisible_objects_removed, self.shader_triggers_removed,
                    self.particle_objects_removed, self.redundant_triggers_removed,
                    self.density_objects_removed, self.potato_decorations_removed))

    def to_dict(self) -> dict[str, int]:
        return asdict(self) | {"objects_removed": self.objects_removed}


def _int(obj: LevelObject, key: str) -> int | None:
    try: return int(obj.get(key)) if obj.get(key) is not None else None
    except (TypeError, ValueError): return None


def _float(obj: LevelObject, key: str) -> float | None:
    try:
        value = float(obj.get(key)) if obj.get(key) is not None else None
        return value if value is not None and math.isfinite(value) else None
    except (TypeError, ValueError): return None


def _object_id(obj: LevelObject) -> int | None:
    return _int(obj, "1")


def _is_no_touch(obj: LevelObject) -> bool:
    return obj.get("121") == "1"


def _has_animation_or_parent_role(obj: LevelObject) -> bool:
    return any(obj.get(key) is not None for key in ("34", "76", "97", "106", "107", "108"))


def _is_safe_decoration(obj: LevelObject) -> bool:
    oid = _object_id(obj)
    if oid is None or oid in GAMEPLAY_ESSENTIAL_IDS or oid in KNOWN_HITBOX_OBJECT_IDS:
        return False
    if oid in (COLOR_TRIGGER_IDS | ALPHA_TRIGGER_IDS | PULSE_TRIGGER_IDS |
               MOVE_TRIGGER_IDS | ROTATE_TRIGGER_IDS | PARTICLE_CREATOR_IDS | SHADER_TRIGGER_IDS):
        return False
    if not _is_no_touch(obj) or _has_animation_or_parent_role(obj):
        return False
    if any(obj.get(key) is not None for key in TRIGGER_OR_INTERACTION_KEYS):
        return False
    return True


def _position(obj: LevelObject) -> tuple[float, float] | None:
    x, y = _float(obj, "2"), _float(obj, "3")
    return (x, y) if x is not None and y is not None else None


def _dedupe_signature(obj: LevelObject) -> tuple[tuple[str, str], ...]:
    return tuple(sorted((key, value) for key, value in obj.pairs if key not in {"2", "3"}))


def _deduplicate(objects: list[LevelObject], tolerance: float) -> tuple[set[int], int]:
    """Return indexes to drop; compare same metadata within Euclidean pixel tolerance."""
    removed: set[int] = set()
    buckets: dict[tuple[tuple[str, str], ...], list[tuple[int, float, float]]] = defaultdict(list)
    cell = max(tolerance, 1e-9)
    for index, obj in enumerate(objects):
        if not _is_safe_decoration(obj) or obj.group_ids():
            continue
        pos = _position(obj)
        if pos is None: continue
        signature = _dedupe_signature(obj)
        x, y = pos
        candidates = buckets[signature]
        if tolerance == 0:
            duplicate = any(px == x and py == y for _, px, py in candidates)
        else:
            duplicate = any(math.hypot(px - x, py - y) <= tolerance for _, px, py in candidates)
        if duplicate:
            removed.add(index)
        else:
            candidates.append((index, x, y))
    return removed, len(removed)


def _group_usage(objects: list[LevelObject], stats: OptimizationStats, threshold: int):
    counts: Counter[int] = Counter()
    transform_targets: set[int] = set()
    conflicts: set[int] = set()
    centers: set[int] = set()
    for obj in objects:
        counts.update(set(obj.group_ids()))
        oid = _object_id(obj)
        target, secondary = _int(obj, "51"), _int(obj, "71")
        if oid in MOVE_TRIGGER_IDS:
            stats.move_triggers += 1
            if target and target > 0: transform_targets.add(target)
        elif oid in ROTATE_TRIGGER_IDS:
            stats.rotate_triggers += 1
            if target and target > 0: transform_targets.add(target)
            if secondary and secondary > 0: centers.add(secondary)
        elif target and target > 0:
            conflicts.add(target)
        linked = _int(obj, "108")
        if linked and linked > 0: conflicts.add(linked)
        if secondary and secondary > 0 and oid not in ROTATE_TRIGGER_IDS: conflicts.add(secondary)
    heavy = {group for group, count in counts.items() if count > threshold}
    safe = (transform_targets & heavy) - conflicts - centers
    stats.heavy_groups = len(heavy)
    stats.groups_protected_by_other_triggers = len((transform_targets & heavy) - safe)
    return safe, heavy


def _initially_invisible_groups(objects: list[LevelObject]) -> set[int]:
    """Find permanently hidden groups, excluding groups used by other triggers."""
    actions: dict[int, list[tuple[float, int, float]]] = defaultdict(list)
    conflicting_targets: set[int] = set()
    for order, obj in enumerate(objects):
        oid = _object_id(obj)
        target = _int(obj, "51")
        if oid in ALPHA_TRIGGER_IDS:
            group, x, opacity = target, _float(obj, "2"), _float(obj, "35")
            if group is None or x is None or opacity is None: continue
            if obj.get("11") == "1" or obj.get("62") == "1": continue
            actions[group].append((x, order, opacity))
        elif target is not None and target > 0:
            conflicting_targets.add(target)
    invisible = set()
    for group, entries in actions.items():
        if group in conflicting_targets:
            continue
        entries.sort(key=lambda item: (item[0], item[1]))
        if not entries or entries[0][0] > 0 or entries[0][2] > 0:
            continue
        # A later positive alpha action means the group is not permanently invisible.
        if any(opacity > 0 for _, _, opacity in entries[1:]):
            continue
        invisible.add(group)
    return invisible


def _trigger_dedupe_key(obj: LevelObject):
    oid = _object_id(obj)
    x = _float(obj, "2")
    if x is None or obj.get("11") == "1" or obj.get("62") == "1" or obj.get("87") == "1":
        return None
    # Only instantaneous effects; timed transitions can overlap and are not redundant.
    duration = _float(obj, "10")
    if duration not in (None, 0.0): return None
    if oid in COLOR_TRIGGER_IDS:
        channel = obj.get("23") or obj.get("21") or obj.get("19")
    elif oid in ALPHA_TRIGGER_IDS:
        channel = obj.get("51")
    elif oid in PULSE_TRIGGER_IDS:
        channel = obj.get("50") or obj.get("51")
    else:
        return None
    if not channel: return None
    # Only collapse truly identical effect payloads at the same X and channel.
    # Keep Y out of the key because trigger activation is ordered along X.
    payload = tuple(sorted((k, v) for k, v in obj.pairs if k not in {"2", "3", "19", "21", "23", "50", "51"}))
    return (oid, x, channel, payload)


def optimize_level(level_string: str, config: OptimizerConfig) -> tuple[str, OptimizationStats]:
    stats = OptimizationStats()
    records = level_string.split(";")
    slots = [LevelObject.parse(record) for record in records]
    objects = [obj for obj in slots if obj is not None]
    stats.objects_before = len(objects)
    stats.undecodable_records_kept = sum(bool(record) and obj is None for record, obj in zip(records, slots))
    safe_transform_groups, heavy_groups = _group_usage(objects, stats, config.max_group_objects)
    if config.profile == "legacy" and not config.aggressive:
        stats.objects_after = stats.objects_before
        return level_string, stats
    invisible_groups = _initially_invisible_groups(objects) if config.remove_invisible else set()

    # Identify redundant triggers; only byte-equivalent effect payloads are collapsed.
    last_trigger_index: dict[tuple, int] = {}
    redundant_trigger_indexes: set[int] = set()
    if config.remove_redundant_triggers:
        for idx, obj in enumerate(slots):
            if obj is None: continue
            key = _trigger_dedupe_key(obj)
            if key is not None:
                if key in last_trigger_index:
                    redundant_trigger_indexes.add(last_trigger_index[key])
                last_trigger_index[key] = idx

    duplicate_indexes, _ = _deduplicate(objects, config.dedup_tolerance) if config.deduplicate else (set(), 0)
    # Map compact object indexes back to source record indexes.
    object_to_record = [idx for idx, obj in enumerate(slots) if obj is not None]
    duplicate_record_indexes = {object_to_record[idx] for idx in duplicate_indexes}

    output: list[str] = []
    density_credit = 0.0
    for idx, (record, obj) in enumerate(zip(records, slots)):
        if obj is None:
            output.append(record)
            continue
        oid = _object_id(obj)
        safe = _is_safe_decoration(obj)

        if idx in duplicate_record_indexes:
            stats.duplicates_removed += 1
            continue
        if idx in redundant_trigger_indexes:
            stats.redundant_triggers_removed += 1
            continue
        if config.remove_shaders and oid in SHADER_TRIGGER_IDS:
            stats.shader_triggers_removed += 1
            continue
        if config.remove_particles and oid in PARTICLE_OBJECT_IDS:
            stats.particle_objects_removed += 1
            continue
        if config.remove_particles and oid in PARTICLE_CREATOR_IDS:
            stats.particle_objects_removed += 1
            continue

        groups = obj.group_ids()
        # A group member is removable as invisible only when it has no other
        # group references and is explicitly No Touch decoration.
        if safe and config.remove_invisible and groups and len(groups) == 1 and groups[0] in invisible_groups:
            stats.invisible_objects_removed += 1
            continue
        # Static alpha=0 objects are only considered when explicitly No Touch.
        if safe and config.remove_out_of_bounds and not groups:
            pos = _position(obj)
            if pos and (pos[1] < config.world_y_min or pos[1] > config.world_y_max):
                stats.out_of_bounds_removed += 1
                continue

        if safe and config.potato_layout:
            stats.potato_decorations_removed += 1
            continue

        if safe and not groups:
            scale = _float(obj, "32")
            z_layer = _int(obj, "24")
            if config.remove_micro_details and scale is not None and scale < config.min_deco_scale:
                stats.micro_details_removed += 1
                continue
            if config.remove_extreme_z_decorations and z_layer is not None and (z_layer <= config.extreme_z_min or z_layer >= config.extreme_z_max):
                is_background_layer = z_layer is not None and z_layer <= config.extreme_z_min
                if not (config.keep_custom_backgrounds and is_background_layer):
                    stats.extreme_z_objects_removed += 1
                    continue

        is_preserved_background = (config.keep_custom_backgrounds and _int(obj, "24") is not None
                                   and _int(obj, "24") <= config.extreme_z_min)
        if safe and config.deco_density < 1.0 and not groups and not is_preserved_background:
            # Deterministic accumulator gives the requested fractional density.
            density_credit += config.deco_density
            if density_credit < 1.0:
                stats.density_objects_removed += 1
                continue
            density_credit -= 1.0

        if safe:
            if config.disable_glow and obj.set("96", "1"): stats.glow_flags_set += 1
            if config.set_dont_fade and obj.set("64", "1"): stats.dont_fade_flags_set += 1
            if config.set_dont_enter and obj.set("67", "1"): stats.dont_enter_flags_set += 1
            # Property 116 is No Effects. Property 97 is Custom Rotation Speed,
            # not a particle/no-effects switch; do not overwrite it.
            if config.remove_auto_particles and obj.set("116", "1"):
                stats.no_effects_flags_set += 1

        if config.optimize_heavy_move_rotate_groups and safe_transform_groups and safe and groups:
            removable = [group for group in groups if group in safe_transform_groups]
            if removable:
                remaining = [group for group in groups if group not in safe_transform_groups]
                if obj.set_group_ids(remaining):
                    stats.group_memberships_removed += len(removable)

        output.append(obj.to_record())

    stats.objects_after = sum(LevelObject.parse(item) is not None for item in output)
    return ";".join(output), stats
