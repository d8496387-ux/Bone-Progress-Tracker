"""Profile-driven, conservative Geometry Dash 2.2 level optimization.

The optimizer only edits behavior when its safety checks can prove that the
affected objects are non-interactive decoration. Unknown triggers, unknown
properties, gameplay objects, shared logic groups and ambiguous references are
preserved. This is a save-file optimizer, not a measured GPU/CPU benchmark.
"""
from __future__ import annotations

import base64
import binascii
import math
from collections import Counter, defaultdict, deque
from dataclasses import asdict, dataclass

from .game_data import (
    ALPHA_TRIGGER_IDS,
    AREA_TRIGGER_IDS,
    COLOR_TRIGGER_IDS,
    DECORATIVE_TRIGGER_IDS,
    EDIT_AREA_TRIGGER_IDS,
    GAMEPLAY_ESSENTIAL_IDS,
    KNOWN_HITBOX_OBJECT_IDS,
    MOVE_TRIGGER_IDS,
    PARTICLE_CREATOR_IDS,
    PARTICLE_OBJECT_IDS,
    PULSE_TRIGGER_IDS,
    ROTATE_TRIGGER_IDS,
    SHADER_TRIGGER_IDS,
    SPAWN_TRIGGER_IDS,
    TEXT_OBJECT_IDS,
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
    disable_blending_on_deco: bool = False
    blending_cluster_radius: float = 15.0
    blending_cluster_min_objects: int = 4
    remove_redundant_area_triggers: bool = False
    remove_long_decorative_text: bool = False
    text_min_chars: int = 32
    text_repeat_min_count: int = 3
    text_cascade_radius: float = 120.0
    optimize_decorative_spawn_loops: bool = False
    disable_decorative_spawn_loops: bool = False
    spawn_loop_delay_multiplier: float = 3.0
    spawn_loop_min_delay: float = 0.08
    spawn_loop_max_original_delay: float = 0.05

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
    blending_clusters_detected: int = 0
    blending_color_channels_disabled: int = 0
    area_triggers_seen: int = 0
    area_triggers_removed: int = 0
    area_triggers_with_decorative_targets: int = 0
    text_objects_removed: int = 0
    spawn_loop_components_detected: int = 0
    spawn_loop_multi_trigger_disabled: int = 0
    spawn_loop_delays_increased: int = 0
    spawn_delay_seconds_added: float = 0.0

    @property
    def objects_removed(self) -> int:
        return sum((
            self.duplicates_removed, self.micro_details_removed,
            self.extreme_z_objects_removed, self.out_of_bounds_removed,
            self.invisible_objects_removed, self.shader_triggers_removed,
            self.particle_objects_removed, self.redundant_triggers_removed,
            self.density_objects_removed, self.potato_decorations_removed,
            self.area_triggers_removed, self.text_objects_removed,
        ))

    @property
    def object_reduction_percent(self) -> float:
        if self.objects_before <= 0:
            return 0.0
        return max(0.0, (self.objects_before - self.objects_after) * 100.0 / self.objects_before)

    def to_dict(self) -> dict[str, int | float]:
        return asdict(self) | {
            "objects_removed": self.objects_removed,
            "object_reduction_percent": round(self.object_reduction_percent, 2),
        }


def _int(obj: LevelObject, key: str) -> int | None:
    try:
        return int(obj.get(key)) if obj.get(key) is not None else None
    except (TypeError, ValueError):
        return None


def _float(obj: LevelObject, key: str) -> float | None:
    try:
        value = float(obj.get(key)) if obj.get(key) is not None else None
        return value if value is not None and math.isfinite(value) else None
    except (TypeError, ValueError):
        return None


def _object_id(obj: LevelObject) -> int | None:
    return _int(obj, "1")


def _all_group_ids(obj: LevelObject) -> list[int]:
    """Return group-array (57) and single-group (33) memberships."""
    result = set(obj.group_ids())
    single = _int(obj, "33")
    if single is not None and single > 0:
        result.add(single)
    return sorted(result)


def _set_group_ids_preserving_shape(obj: LevelObject, remove_ids: set[int]) -> int:
    """Remove memberships from both GD group properties without dropping others."""
    removed = 0
    array_groups = obj.group_ids()
    if array_groups:
        remaining = [group for group in array_groups if group not in remove_ids]
        removed += len(array_groups) - len(remaining)
        if remaining != array_groups:
            obj.set_group_ids(remaining)
    single = _int(obj, "33")
    if single in remove_ids:
        obj.remove("33")
        removed += 1
    return removed


def _is_no_touch(obj: LevelObject) -> bool:
    return obj.get("121") == "1"


def _has_animation_or_parent_role(obj: LevelObject) -> bool:
    return any(obj.get(key) is not None for key in ("34", "76", "97", "106", "107", "108"))


ALL_TRIGGER_IDS = frozenset().union(
    COLOR_TRIGGER_IDS, ALPHA_TRIGGER_IDS, PULSE_TRIGGER_IDS,
    MOVE_TRIGGER_IDS, ROTATE_TRIGGER_IDS, SPAWN_TRIGGER_IDS,
    AREA_TRIGGER_IDS, EDIT_AREA_TRIGGER_IDS, PARTICLE_CREATOR_IDS,
    SHADER_TRIGGER_IDS,
)


def _is_safe_decoration(obj: LevelObject) -> bool:
    oid = _object_id(obj)
    if oid is None or oid in GAMEPLAY_ESSENTIAL_IDS or oid in KNOWN_HITBOX_OBJECT_IDS:
        return False
    if oid in ALL_TRIGGER_IDS:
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
    """Return indexes to drop; compare identical safe metadata in pixel space."""
    removed: set[int] = set()
    buckets: dict[tuple[tuple[str, str], ...], list[tuple[int, float, float]]] = defaultdict(list)
    for index, obj in enumerate(objects):
        if not _is_safe_decoration(obj) or _all_group_ids(obj):
            continue
        pos = _position(obj)
        if pos is None:
            continue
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
        counts.update(_all_group_ids(obj))
        oid = _object_id(obj)
        target, secondary = _int(obj, "51"), _int(obj, "71")
        if oid in MOVE_TRIGGER_IDS:
            stats.move_triggers += 1
            if target and target > 0:
                transform_targets.add(target)
        elif oid in ROTATE_TRIGGER_IDS:
            stats.rotate_triggers += 1
            if target and target > 0:
                transform_targets.add(target)
            if secondary and secondary > 0:
                centers.add(secondary)
        elif target and target > 0:
            conflicts.add(target)
        linked = _int(obj, "108")
        if linked and linked > 0:
            conflicts.add(linked)
        if secondary and secondary > 0 and oid not in ROTATE_TRIGGER_IDS:
            conflicts.add(secondary)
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
            if group is None or x is None or opacity is None:
                continue
            if obj.get("11") == "1" or obj.get("62") == "1":
                continue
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
        if any(opacity > 0 for _, _, opacity in entries[1:]):
            continue
        invisible.add(group)
    return invisible


def _trigger_dedupe_key(obj: LevelObject):
    oid = _object_id(obj)
    x = _float(obj, "2")
    if x is None or obj.get("11") == "1" or obj.get("62") == "1" or obj.get("87") == "1":
        return None
    duration = _float(obj, "10")
    if duration not in (None, 0.0):
        return None
    if oid in COLOR_TRIGGER_IDS:
        channel = obj.get("23") or obj.get("21") or obj.get("19")
    elif oid in ALPHA_TRIGGER_IDS:
        channel = obj.get("51")
    elif oid in PULSE_TRIGGER_IDS:
        channel = obj.get("50") or obj.get("51")
    else:
        return None
    if not channel:
        return None
    payload = tuple(sorted((k, v) for k, v in obj.pairs if k not in {"2", "3", "19", "21", "23", "50", "51"}))
    return (oid, x, channel, payload)


def _is_purely_decorative_group(group_id: int, objects: list[LevelObject], visiting: set[int] | None = None) -> bool:
    """Prove every object/trigger in a group only affects No-Touch decoration.

    This is iterative rather than recursive because valid levels can contain
    long chains of Spawn/Area setups with thousands of group IDs.
    """
    if group_id <= 0:
        return False
    pending = [group_id]
    visited = set() if visiting is None else set(visiting)
    while pending:
        current = pending.pop()
        if current <= 0 or current in visited:
            continue
        visited.add(current)
        members = [obj for obj in objects if current in _all_group_ids(obj)]
        if not members:
            return False
        for member in members:
            oid = _object_id(member)
            if _is_safe_decoration(member):
                continue
            if oid not in DECORATIVE_TRIGGER_IDS:
                return False
            # Target Group ID. Unknown effect payloads are retained; the
            # known visual trigger must point only at another proven deco group.
            target = _int(member, "51")
            if target and target != current:
                pending.append(target)
            # Secondary Group ID is documented for Rotate's center/follow
            # group. Do not guess that property 71 is the Area center field.
            secondary = _int(member, "71")
            if secondary and oid in ROTATE_TRIGGER_IDS and secondary != current:
                pending.append(secondary)
    return True


def _area_trigger_removals(objects: list[LevelObject], stats: OptimizationStats) -> set[int]:
    """Remove only byte-equivalent redundant Area triggers with deco-only targets."""
    stats.area_triggers_seen = sum(_object_id(obj) in AREA_TRIGGER_IDS for obj in objects)
    if not stats.area_triggers_seen:
        return set()
    last_by_signature: dict[tuple, int] = {}
    removed: set[int] = set()
    for index, obj in enumerate(objects):
        if _object_id(obj) not in AREA_TRIGGER_IDS:
            continue
        target = _int(obj, "51")
        if target is None or not _is_purely_decorative_group(target, objects):
            continue
        stats.area_triggers_with_decorative_targets += 1
        # Preserve every field including XY, target, center, duration, effect
        # settings and unknown 2.2 keys. Distinct effects are never collapsed.
        signature = tuple(sorted(obj.pairs))
        if signature in last_by_signature:
            removed.add(last_by_signature[signature])
        last_by_signature[signature] = index
    stats.area_triggers_removed = len(removed)
    return removed


def _object_color_channels(obj: LevelObject) -> set[int]:
    legacy = _int(obj, "19")
    if legacy is not None and legacy > 0:
        return {legacy}
    channels = set()
    for key in ("21", "22"):
        channel = _int(obj, key)
        if channel is not None and channel > 0:
            channels.add(channel)
    return channels


def _blending_color_trigger_indexes(objects: list[LevelObject], config: OptimizerConfig, stats: OptimizationStats) -> set[int]:
    """Disable Color-trigger blending only for dense, all-decoration channel clusters."""
    if not config.disable_blending_on_deco:
        return set()
    radius = config.blending_cluster_radius
    minimum = config.blending_cluster_min_objects
    if radius <= 0 or minimum < 4:
        return set()

    safe_indexes = [i for i, obj in enumerate(objects) if _is_safe_decoration(obj) and _position(obj) is not None]
    if len(safe_indexes) < minimum:
        return set()
    cell_size = radius
    grid: dict[tuple[int, int], list[int]] = defaultdict(list)
    for index in safe_indexes:
        x, y = _position(objects[index])  # type: ignore[misc]
        grid[(math.floor(x / cell_size), math.floor(y / cell_size))].append(index)

    users_by_channel: dict[int, set[int]] = defaultdict(set)
    for index, obj in enumerate(objects):
        for channel in _object_color_channels(obj):
            users_by_channel[channel].add(index)

    dense_users_by_channel: dict[int, set[int]] = defaultdict(set)
    dense_cluster_signatures: set[frozenset[int]] = set()
    for index in safe_indexes:
        x, y = _position(objects[index])  # type: ignore[misc]
        gx, gy = math.floor(x / cell_size), math.floor(y / cell_size)
        nearby: set[int] = set()
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                for candidate in grid.get((gx + dx, gy + dy), ()):
                    px, py = _position(objects[candidate])  # type: ignore[misc]
                    if math.hypot(px - x, py - y) <= radius:
                        nearby.add(candidate)
        if len(nearby) < minimum:
            continue
        channels_in_neighborhood: Counter[int] = Counter()
        for candidate in nearby:
            for channel in _object_color_channels(objects[candidate]):
                channels_in_neighborhood[channel] += 1
        qualifying_channels = {channel for channel, count in channels_in_neighborhood.items() if count >= minimum}
        if qualifying_channels:
            dense_cluster_signatures.add(frozenset(nearby))
            for candidate in nearby:
                for channel in (_object_color_channels(objects[candidate]) & qualifying_channels):
                    dense_users_by_channel[channel].add(candidate)

    stats.blending_clusters_detected = len(dense_cluster_signatures)
    color_triggers_by_channel: dict[int, list[tuple[int, LevelObject]]] = defaultdict(list)
    for index, obj in enumerate(objects):
        if _object_id(obj) in COLOR_TRIGGER_IDS:
            channel = _int(obj, "23")
            if channel is not None and channel > 0:
                color_triggers_by_channel[channel].append((index, obj))

    to_disable: set[int] = set()
    disabled_channels: set[int] = set()
    for channel, uses in users_by_channel.items():
        if len(uses) < minimum or not uses.issubset(dense_users_by_channel.get(channel, set())):
            continue
        # Every object using the channel must be explicitly safe decoration.
        if not all(_is_safe_decoration(objects[index]) for index in uses):
            continue
        definitions = color_triggers_by_channel.get(channel, [])
        if not definitions or not all(trigger.get("17") == "1" for _, trigger in definitions):
            continue
        # A Color trigger with touch/spawn activation can change later; changing
        # all definitions would alter unrelated gameplay timing, so skip it.
        if any(trigger.get("11") == "1" or trigger.get("62") == "1" for _, trigger in definitions):
            continue
        to_disable.update(index for index, _ in definitions)
        disabled_channels.add(channel)
    stats.blending_color_channels_disabled = len(disabled_channels)
    return to_disable


def _decode_text_payload(obj: LevelObject) -> str | None:
    raw = obj.get("31")
    if not raw:
        return None
    try:
        encoded = raw.encode("ascii")
        encoded += b"=" * ((-len(encoded)) % 4)
        decoded = base64.b64decode(encoded, altchars=b"-_", validate=True)
        return decoded.decode("utf-8")
    except (UnicodeEncodeError, UnicodeDecodeError, binascii.Error, ValueError):
        return None


def _text_object_removals(objects: list[LevelObject], config: OptimizerConfig) -> set[int]:
    """Remove only ungrouped, non-interactive long/out-of-bounds or cascade text."""
    if not config.remove_long_decorative_text:
        return set()
    decoded: dict[int, str] = {}
    for index, obj in enumerate(objects):
        if _object_id(obj) not in TEXT_OBJECT_IDS:
            continue
        if _all_group_ids(obj) or obj.get("11") == "1" or obj.get("62") == "1":
            continue
        text = _decode_text_payload(obj)
        if text is not None:
            decoded[index] = text

    removed: set[int] = set()
    by_text: dict[str, list[int]] = defaultdict(list)
    for index, text in decoded.items():
        obj = objects[index]
        pos = _position(obj)
        if len(text.strip()) >= config.text_min_chars and pos is not None:
            if pos[1] < config.world_y_min or pos[1] > config.world_y_max:
                removed.add(index)
        by_text[text].append(index)

    radius = max(0.0, config.text_cascade_radius)
    minimum = max(3, config.text_repeat_min_count)
    if radius > 0:
        for same_text_indexes in by_text.values():
            if len(same_text_indexes) < minimum:
                continue
            positions = {i: _position(objects[i]) for i in same_text_indexes}
            for index in same_text_indexes:
                pos = positions[index]
                if pos is None:
                    continue
                nearby = 0
                for other_index in same_text_indexes:
                    other = positions[other_index]
                    if other is not None and math.hypot(other[0] - pos[0], other[1] - pos[1]) <= radius:
                        nearby += 1
                if nearby >= minimum:
                    removed.add(index)
    return removed


def _strongly_connected_components(graph: dict[int, set[int]]) -> list[set[int]]:
    """Iterative Kosaraju SCC, safe for graphs with thousands of group IDs."""
    nodes = set(graph)
    reverse: dict[int, set[int]] = defaultdict(set)
    for source, targets in graph.items():
        nodes.update(targets)
        for target in targets:
            reverse[target].add(source)

    visited: set[int] = set()
    finish_order: list[int] = []
    for root in nodes:
        if root in visited:
            continue
        visited.add(root)
        stack: list[tuple[int, object]] = [(root, iter(graph.get(root, set())))]
        while stack:
            node, neighbors = stack[-1]
            try:
                neighbor = next(neighbors)  # type: ignore[arg-type]
            except StopIteration:
                finish_order.append(node)
                stack.pop()
                continue
            if neighbor not in visited:
                visited.add(neighbor)
                stack.append((neighbor, iter(graph.get(neighbor, set()))))

    visited.clear()
    components: list[set[int]] = []
    for root in reversed(finish_order):
        if root in visited:
            continue
        component: set[int] = set()
        pending = [root]
        visited.add(root)
        while pending:
            node = pending.pop()
            component.add(node)
            for neighbor in reverse.get(node, set()):
                if neighbor not in visited:
                    visited.add(neighbor)
                    pending.append(neighbor)
        components.append(component)
    return components


def _decorative_spawn_loop_actions(
    objects: list[LevelObject], config: OptimizerConfig, stats: OptimizationStats,
) -> tuple[dict[int, float], set[int]]:
    """Return delay updates and Multi-Trigger flags for proven decorative loops.

    Spawn triggers (1268) are essential level logic and are never deleted here.
    Ultra-LDM disables their Multi-Trigger flag (87), preserving the first
    activation while preventing the Spawn cycle from repeating indefinitely.
    """
    if not config.optimize_decorative_spawn_loops:
        return {}, set()

    edges_by_source: dict[int, set[int]] = defaultdict(set)
    edge_to_trigger: dict[tuple[int, int], set[int]] = defaultdict(set)
    spawn_data: dict[int, tuple[list[int], int]] = {}
    for index, obj in enumerate(objects):
        if _object_id(obj) not in SPAWN_TRIGGER_IDS or obj.get("62") != "1":
            continue
        target = _int(obj, "51")
        sources = _all_group_ids(obj)
        if target is None or target <= 0 or not sources:
            continue
        spawn_data[index] = (sources, target)
        for source in sources:
            edges_by_source[source].add(target)
            edge_to_trigger[(source, target)].add(index)

    if not edges_by_source:
        return {}, set()

    cyclic_components: list[set[int]] = []
    component_trigger_indexes: dict[frozenset[int], set[int]] = {}
    for component in _strongly_connected_components(edges_by_source):
        cyclic = len(component) > 1 or any(node in edges_by_source.get(node, set()) for node in component)
        if not cyclic or not all(_is_purely_decorative_group(group, objects) for group in component):
            continue
        internal_triggers: set[int] = set()
        for (source, target), trigger_indexes in edge_to_trigger.items():
            if source in component and target in component:
                for trigger_index in trigger_indexes:
                    sources, actual_target = spawn_data[trigger_index]
                    if actual_target == target and set(sources).issubset(component):
                        internal_triggers.add(trigger_index)
        # GD triggers are one-shot unless Multi-Trigger is enabled. A graph
        # cycle without Multi-Trigger on every Spawn node is not an infinite loop.
        if not internal_triggers or not all(objects[i].get("87") == "1" for i in internal_triggers):
            continue
        cyclic_components.append(component)
        component_trigger_indexes[frozenset(component)] = internal_triggers

    stats.spawn_loop_components_detected = len(cyclic_components)
    delay_updates: dict[int, float] = {}
    multi_trigger_disable_indexes: set[int] = set()
    for component in cyclic_components:
        trigger_indexes = component_trigger_indexes[frozenset(component)]
        if config.disable_decorative_spawn_loops:
            multi_trigger_disable_indexes.update(trigger_indexes)
            continue
        for trigger_index in trigger_indexes:
            trigger = objects[trigger_index]
            parsed_delay = _float(trigger, "63")
            # Negative delays are valid GD timing offsets; don't rewrite them.
            if parsed_delay is not None and parsed_delay < 0:
                continue
            current = parsed_delay if parsed_delay is not None else 0.0
            if current > config.spawn_loop_max_original_delay:
                continue
            if current < config.spawn_loop_min_delay:
                new_delay = config.spawn_loop_min_delay
            else:
                new_delay = current * config.spawn_loop_delay_multiplier
            if new_delay > current:
                delay_updates[trigger_index] = round(new_delay, 4)
    stats.spawn_loop_multi_trigger_disabled = len(multi_trigger_disable_indexes)
    stats.spawn_loop_delays_increased = len(delay_updates)
    stats.spawn_delay_seconds_added = round(sum(
        delay_updates[index] - (_float(objects[index], "63") or 0.0)
        for index in delay_updates
    ), 4)
    return delay_updates, multi_trigger_disable_indexes


def optimize_level(level_string: str, config: OptimizerConfig) -> tuple[str, OptimizationStats]:
    stats = OptimizationStats()
    records = level_string.split(";")
    slots = [LevelObject.parse(record) for record in records]
    objects = [obj for obj in slots if obj is not None]
    stats.objects_before = len(objects)
    stats.undecodable_records_kept = sum(bool(record) and obj is None for record, obj in zip(records, slots))
    safe_transform_groups, _heavy_groups = _group_usage(objects, stats, config.max_group_objects)
    if config.profile == "legacy" and not config.aggressive:
        stats.objects_after = stats.objects_before
        return level_string, stats

    invisible_groups = _initially_invisible_groups(objects) if config.remove_invisible else set()

    # Pass A: precompute all candidates from the original, unmodified object set.
    redundant_trigger_indexes: set[int] = set()
    last_trigger_index: dict[tuple, int] = {}
    if config.remove_redundant_triggers:
        for index, obj in enumerate(slots):
            if obj is None:
                continue
            key = _trigger_dedupe_key(obj)
            if key is not None:
                if key in last_trigger_index:
                    redundant_trigger_indexes.add(last_trigger_index[key])
                last_trigger_index[key] = index

    object_to_record = [index for index, obj in enumerate(slots) if obj is not None]
    duplicate_indexes, _ = _deduplicate(objects, config.dedup_tolerance) if config.deduplicate else (set(), 0)
    duplicate_record_indexes = {object_to_record[index] for index in duplicate_indexes}

    area_remove_objects_indexes = _area_trigger_removals(objects, stats) if config.remove_redundant_area_triggers else set()
    area_remove_record_indexes = {object_to_record[index] for index in area_remove_objects_indexes}

    text_remove_objects_indexes = _text_object_removals(objects, config)
    text_remove_record_indexes = {object_to_record[index] for index in text_remove_objects_indexes}

    spawn_delay_updates, spawn_multi_disable_objects_indexes = _decorative_spawn_loop_actions(objects, config, stats)
    spawn_multi_disable_record_indexes = {object_to_record[index] for index in spawn_multi_disable_objects_indexes}
    spawn_delay_updates_by_record = {object_to_record[index]: delay for index, delay in spawn_delay_updates.items()}

    blending_trigger_objects_indexes = _blending_color_trigger_indexes(objects, config, stats)
    blending_trigger_record_indexes = {object_to_record[index] for index in blending_trigger_objects_indexes}

    # Pass B: serialize, omitting only explicitly proven-safe candidates.
    output: list[str] = []
    density_credit = 0.0
    for record_index, (record, obj) in enumerate(zip(records, slots)):
        if obj is None:
            output.append(record)
            continue
        oid = _object_id(obj)
        safe = _is_safe_decoration(obj)

        if record_index in duplicate_record_indexes:
            stats.duplicates_removed += 1
            continue
        if record_index in redundant_trigger_indexes:
            stats.redundant_triggers_removed += 1
            continue
        if record_index in area_remove_record_indexes:
            stats.area_triggers_removed += 0  # already counted during candidate analysis
            continue
        if record_index in text_remove_record_indexes:
            stats.text_objects_removed += 1
            continue
        if record_index in spawn_multi_disable_record_indexes:
            obj.set("87", "0")
        if config.remove_shaders and oid in SHADER_TRIGGER_IDS:
            stats.shader_triggers_removed += 1
            continue
        if config.remove_particles and oid in (PARTICLE_OBJECT_IDS | PARTICLE_CREATOR_IDS):
            stats.particle_objects_removed += 1
            continue

        # Only Color-trigger property 17 is its Blending checkbox. It is not
        # written onto arbitrary decoration records.
        if record_index in blending_trigger_record_indexes:
            if obj.set("17", "0"):
                pass

        if record_index in spawn_delay_updates_by_record:
            new_delay = spawn_delay_updates_by_record[record_index]
            obj.set("63", f"{new_delay:.4f}".rstrip("0").rstrip("."))

        group_ids = _all_group_ids(obj)
        if safe and config.remove_invisible and group_ids and len(group_ids) == 1 and group_ids[0] in invisible_groups:
            stats.invisible_objects_removed += 1
            continue
        if safe and config.remove_out_of_bounds and not group_ids:
            pos = _position(obj)
            if pos and (pos[1] < config.world_y_min or pos[1] > config.world_y_max):
                stats.out_of_bounds_removed += 1
                continue

        if safe and config.potato_layout:
            stats.potato_decorations_removed += 1
            continue

        if safe and not group_ids:
            scale = _float(obj, "32")
            z_layer = _int(obj, "24")
            if config.remove_micro_details and scale is not None and scale < config.min_deco_scale:
                stats.micro_details_removed += 1
                continue
            if config.remove_extreme_z_decorations and z_layer is not None and (
                z_layer <= config.extreme_z_min or z_layer >= config.extreme_z_max
            ):
                is_background_layer = z_layer <= config.extreme_z_min
                if not (config.keep_custom_backgrounds and is_background_layer):
                    stats.extreme_z_objects_removed += 1
                    continue

        is_preserved_background = (
            config.keep_custom_backgrounds
            and _int(obj, "24") is not None
            and _int(obj, "24") <= config.extreme_z_min
        )
        if safe and config.deco_density < 1.0 and not group_ids and not is_preserved_background:
            density_credit += config.deco_density
            if density_credit < 1.0:
                stats.density_objects_removed += 1
                continue
            density_credit -= 1.0

        if safe:
            if config.disable_glow and obj.set("96", "1"):
                stats.glow_flags_set += 1
            if config.set_dont_fade and obj.set("64", "1"):
                stats.dont_fade_flags_set += 1
            if config.set_dont_enter and obj.set("67", "1"):
                stats.dont_enter_flags_set += 1
            if config.remove_auto_particles and obj.set("116", "1"):
                stats.no_effects_flags_set += 1

        if config.optimize_heavy_move_rotate_groups and safe_transform_groups and safe and group_ids:
            removable = [group for group in group_ids if group in safe_transform_groups]
            if removable:
                removed_count = _set_group_ids_preserving_shape(obj, set(removable))
                stats.group_memberships_removed += removed_count

        output.append(obj.to_record())

    stats.objects_after = sum(LevelObject.parse(item) is not None for item in output)
    return ";".join(output), stats
