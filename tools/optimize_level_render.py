#!/usr/bin/env python3
"""Advanced, conservative Geometry Dash 2.2 local-level optimizer for Render.

This is an offline companion tool, not code executed by the Geode runtime.
It reuses Render's existing save codec (tools/optimize_gd_save.py).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import sys
import xml.etree.ElementTree as ET
from collections import Counter
from dataclasses import asdict, dataclass
from pathlib import Path

import optimize_gd_save as save_codec

MOVE_TRIGGER_ID = 901
ROTATE_TRIGGER_ID = 1346
SPECIAL_IDS = {1006, 1007, 1268, 2065}
INTERACTION_KEYS = {
    "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17",
    "28", "29", "30", "35", "45", "46", "47", "48", "49", "50", "51",
    "52", "56", "58", "59", "60", "62", "63", "65", "66", "68", "69",
    "70", "71", "72", "73", "75", "76", "77", "78", "79", "80",
    "81", "82", "84", "85", "86", "87", "88", "89", "90", "91",
    "92", "93", "94", "95", "97", "98", "99", "100", "101", "102",
    "104", "105", "106", "107", "108", "110", "111", "112", "113",
    "114", "116", "117", "120",
}
DOCTYPE_RE = re.compile(rb"<!DOCTYPE\s+plist\b[^>]*>", re.IGNORECASE)


@dataclass
class LevelObject:
    pairs: list[tuple[str, str]]

    @classmethod
    def parse(cls, record: str) -> LevelObject | None:
        fields = record.split(",")
        if len(fields) < 6 or len(fields) % 2:
            return None
        keys = fields[0::2]
        if any(not key.isdigit() for key in keys) or not {"1", "2", "3"}.issubset(keys):
            return None
        if len(set(keys)) != len(keys):
            return None
        return cls([(fields[i], fields[i + 1]) for i in range(0, len(fields), 2)])

    def get(self, key: str) -> str | None:
        return next((v for k, v in self.pairs if k == key), None)

    def set(self, key: str, value: str) -> bool:
        for index, (current, old) in enumerate(self.pairs):
            if current == key:
                if old == value:
                    return False
                self.pairs[index] = (current, value)
                return True
        self.pairs.append((key, value))
        return True

    def groups(self) -> list[int]:
        raw = self.get("57")
        if not raw:
            return []
        try:
            return [int(part) for part in raw.split(".") if part]
        except ValueError:
            return []

    def set_groups(self, values: list[int]) -> bool:
        if not values:
            old = len(self.pairs)
            self.pairs = [(k, v) for k, v in self.pairs if k != "57"]
            return old != len(self.pairs)
        return self.set("57", ".".join(str(v) for v in values))

    def record(self) -> str:
        return ",".join(value for pair in self.pairs for value in pair)


@dataclass
class OptimizerConfig:
    aggressive: bool = False
    deduplicate: bool = True
    micro_scale_threshold: float = 0.35
    extreme_z_min: int = -3
    extreme_z_max: int = 5
    heavy_group_threshold: int = 150
    optimize_heavy_move_rotate_groups: bool = True


@dataclass
class OptimizationStats:
    objects_before: int = 0
    objects_after: int = 0
    duplicates_removed: int = 0
    micro_details_removed: int = 0
    extreme_z_objects_removed: int = 0
    glow_flags_set: int = 0
    dont_fade_flags_set: int = 0
    dont_enter_flags_set: int = 0
    move_triggers: int = 0
    rotate_triggers: int = 0
    heavy_groups: int = 0
    group_memberships_removed: int = 0
    groups_protected_by_other_triggers: int = 0
    undecodable_records_kept: int = 0

    @property
    def objects_removed(self) -> int:
        return self.duplicates_removed + self.micro_details_removed + self.extreme_z_objects_removed

    def to_dict(self) -> dict[str, int]:
        return asdict(self) | {"objects_removed": self.objects_removed}


def _integer(value: str | None) -> int | None:
    try:
        return int(value) if value is not None else None
    except ValueError:
        return None


def _number(value: str | None) -> float | None:
    try:
        result = float(value) if value is not None else None
        return result if result is not None and math.isfinite(result) else None
    except ValueError:
        return None


def _safe_decoration(obj: LevelObject) -> bool:
    object_id = _integer(obj.get("1"))
    if object_id is None or object_id in {MOVE_TRIGGER_ID, ROTATE_TRIGGER_ID} | SPECIAL_IDS:
        return False
    if obj.get("121") != "1":
        return False
    if obj.get("34") == "1" or any(obj.get(k) is not None for k in ("108", "76", "106", "107")):
        return False
    return not any(obj.get(key) is not None for key in INTERACTION_KEYS)


def _trigger_groups(objects: list[LevelObject], stats: OptimizationStats):
    counts: Counter[int] = Counter()
    move_rotate_targets: set[int] = set()
    other_targets: set[int] = set()
    center_groups: set[int] = set()
    for obj in objects:
        counts.update(set(obj.groups()))
        object_id = _integer(obj.get("1"))
        target = _integer(obj.get("51"))
        secondary = _integer(obj.get("71"))
        if object_id == MOVE_TRIGGER_ID:
            stats.move_triggers += 1
            if target and target > 0:
                move_rotate_targets.add(target)
        elif object_id == ROTATE_TRIGGER_ID:
            stats.rotate_triggers += 1
            if target and target > 0:
                move_rotate_targets.add(target)
            if secondary and secondary > 0:
                center_groups.add(secondary)
        else:
            if target and target > 0:
                other_targets.add(target)
            if secondary and secondary > 0:
                other_targets.add(secondary)
        linked = _integer(obj.get("108"))
        if linked and linked > 0:
            other_targets.add(linked)
    heavy = {group for group, count in counts.items() if count > 150}
    return move_rotate_targets, other_targets, center_groups, counts, heavy


def optimize_level(level_string: str, config: OptimizerConfig) -> tuple[str, OptimizationStats]:
    stats = OptimizationStats()
    records = level_string.split(";")
    parsed = [LevelObject.parse(record) for record in records]
    objects = [obj for obj in parsed if obj is not None]
    stats.objects_before = len(objects)
    stats.undecodable_records_kept = sum(
        bool(record) and record.split(",", 1)[0].isdigit() and obj is None
        for record, obj in zip(records, parsed)
    )

    transform, conflicts, centers, group_counts, _ = _trigger_groups(objects, stats)
    heavy = {group for group, size in group_counts.items() if size > config.heavy_group_threshold}
    safe_groups = (transform & heavy) - conflicts - centers
    stats.heavy_groups = len(heavy)
    stats.groups_protected_by_other_triggers = len((transform & heavy) - safe_groups)

    output: list[str] = []
    seen: set[tuple[tuple[str, str], ...]] = set()
    for record, obj in zip(records, parsed):
        if obj is None:
            output.append(record)
            continue
        safe = _safe_decoration(obj)
        if config.aggressive and config.deduplicate and safe:
            signature = tuple(sorted(obj.pairs))
            if signature in seen:
                stats.duplicates_removed += 1
                continue
            seen.add(signature)

        if config.aggressive and safe and not obj.groups():
            scale = _number(obj.get("32"))
            z_layer = _integer(obj.get("24"))
            if scale is not None and scale < config.micro_scale_threshold:
                stats.micro_details_removed += 1
                continue
            if z_layer is not None and (z_layer <= config.extreme_z_min or z_layer >= config.extreme_z_max):
                stats.extreme_z_objects_removed += 1
                continue

        if config.aggressive and safe:
            stats.glow_flags_set += int(obj.set("96", "1"))
            stats.dont_fade_flags_set += int(obj.set("64", "1"))
            stats.dont_enter_flags_set += int(obj.set("67", "1"))

        if config.aggressive and config.optimize_heavy_move_rotate_groups and safe_groups and safe:
            memberships = obj.groups()
            removable = [group for group in memberships if group in safe_groups]
            if removable:
                remaining = [group for group in memberships if group not in safe_groups]
                if obj.set_groups(remaining):
                    stats.group_memberships_removed += len(removable)
        output.append(obj.record())

    stats.objects_after = sum(LevelObject.parse(record) is not None for record in output)
    return ";".join(output), stats


def _set_object_count(level: ET.Element, count: int) -> None:
    node = save_codec._find_value(level, "k48")
    if node is not None and node.tag in ("i", "integer", "s", "string"):
        node.text = str(count)


def _serialize_plist(xml_data: bytes, root: ET.Element) -> bytes:
    had_declaration = xml_data.lstrip().startswith(b"<?xml")
    doctype = DOCTYPE_RE.search(xml_data)
    encoded = ET.tostring(root, encoding="utf-8", xml_declaration=had_declaration, short_empty_elements=True)
    if doctype:
        match = re.search(rb"<\?xml[^?]*\?>", encoded)
        if match:
            pos = match.end()
            encoded = encoded[:pos] + b"\n" + doctype.group(0) + encoded[pos:]
        else:
            encoded = doctype.group(0) + b"\n" + encoded
    return encoded


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Optimización avanzada y conservadora de niveles locales de GD 2.2.")
    parser.add_argument("--input", required=True, type=Path, help="Ruta a CCLocalLevels.dat")
    parser.add_argument("--level-index", type=int, help="Sufijo numérico exacto de k_N.")
    parser.add_argument("--level-name", help="Nombre exacto del nivel.")
    parser.add_argument("--aggressive", action="store_true", help="Activa limpieza de decoración explícitamente No Touch.")
    parser.add_argument("--dry-run", action="store_true", help="Calcula cambios sin escribir.")
    parser.add_argument("--list", action="store_true", help="Lista los niveles locales.")
    parser.add_argument("--json", action="store_true", help="Imprime estadísticas JSON.")
    parser.add_argument("--micro-scale", type=float, default=0.35)
    parser.add_argument("--heavy-group-threshold", type=int, default=150)
    parser.add_argument("--no-deduplicate", action="store_true")
    parser.add_argument("--no-group-unlink", action="store_true")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    source = args.input.expanduser().resolve()
    if not source.is_file():
        parser.error(f"No existe el archivo: {source}")
    if args.level_index is not None and args.level_index < 0:
        parser.error("--level-index no puede ser negativo.")
    if args.level_index is not None and args.level_name is not None:
        parser.error("Usa --level-index o --level-name, no ambos.")
    if not 0 < args.micro_scale < 1 or args.heavy_group_threshold < 1:
        parser.error("Los umbrales deben ser positivos; micro-scale debe estar entre 0 y 1.")

    try:
        raw = source.read_bytes()
        original_hash = hashlib.sha256(raw).digest()
        xml_data = save_codec.decode_save_file(raw)
        if args.list:
            for index, name in save_codec.list_local_levels(xml_data):
                print(f"k_{index}: {name}")
            return 0

        root = ET.fromstring(xml_data)
        levels = save_codec._get_local_levels(root)
        entries = save_codec._local_level_entries(levels)
        if args.level_name is not None:
            matches = [entry for entry in entries if save_codec._level_name(entry[2]) == args.level_name]
            if not matches:
                raise save_codec.SaveFormatError(f"No existe un nivel llamado {args.level_name!r}.")
            selected = matches[-1]
        elif args.level_index is not None:
            matches = [entry for entry in entries if entry[0] == args.level_index]
            if not matches:
                raise save_codec.SaveFormatError(f"No existe la entrada k_{args.level_index}.")
            selected = matches[-1]
        else:
            selected = entries[-1]

        level_index, _key, level = selected
        data_node = save_codec._find_value(level, "k4")
        if data_node is None or data_node.tag not in ("s", "string") or not data_node.text:
            raise save_codec.SaveFormatError("El nivel seleccionado no contiene k4.")
        original_level = save_codec.decode_level_data(data_node.text.strip())
        config = OptimizerConfig(
            aggressive=args.aggressive,
            deduplicate=not args.no_deduplicate,
            micro_scale_threshold=args.micro_scale,
            heavy_group_threshold=args.heavy_group_threshold,
            optimize_heavy_move_rotate_groups=not args.no_group_unlink,
        )
        optimized_level, stats = optimize_level(original_level, config)
        changed = optimized_level != original_level

        if args.json:
            report = {"nivel": save_codec._level_name(level), "entrada": f"k_{level_index}", **stats.to_dict(),
                      "modo_agresivo": bool(args.aggressive), "cambios": changed}
            print(json.dumps(report, ensure_ascii=False, indent=2))
        else:
            print(f"Nivel: {save_codec._level_name(level)} (k_{level_index})")
            print(f"Objetos antes: {stats.objects_before:,} -> Después: {stats.objects_after:,}")
            print(f"Duplicados: {stats.duplicates_removed:,}; microdetalles: {stats.micro_details_removed:,}; Z extrema: {stats.extreme_z_objects_removed:,}")
            print(f"Flags visuales: Glow={stats.glow_flags_set}, Don't Fade={stats.dont_fade_flags_set}, Don't Enter={stats.dont_enter_flags_set}")
            print(f"Move={stats.move_triggers}; Rotate={stats.rotate_triggers}; grupos pesados={stats.heavy_groups}; membresías retiradas={stats.group_memberships_removed}; grupos protegidos={stats.groups_protected_by_other_triggers}")

        if not changed:
            print("Sin cambios: el archivo no se modificó.")
            return 0
        if args.dry_run:
            print("DRY-RUN: no se escribió el archivo ni se creó backup.")
            return 0

        data_node.text = save_codec.encode_level_data(optimized_level)
        if stats.objects_removed:
            _set_object_count(level, stats.objects_after)
        updated_xml = _serialize_plist(xml_data, root)
        verify_root = ET.fromstring(updated_xml)
        verify_levels = save_codec._local_level_entries(save_codec._get_local_levels(verify_root))
        verify_level = next((item[2] for item in verify_levels if item[0] == level_index), None)
        verify_data = save_codec._find_value(verify_level, "k4") if verify_level is not None else None
        if verify_data is None or save_codec.decode_level_data(verify_data.text or "") != optimized_level:
            raise save_codec.SaveFormatError("Falló la validación de k4 tras serializar el plist.")
        packed = save_codec.encode_save_file(updated_xml)
        if save_codec.decode_save_file(packed) != updated_xml:
            raise save_codec.SaveFormatError("Falló la validación de ida y vuelta del .dat.")

        print("IMPORTANTE: cierra Geometry Dash antes de modificar el guardado.")
        backup = save_codec.create_backup(source, original_hash)
        save_codec.atomic_replace(source, packed, expected_original_hash=original_hash, expected_xml=updated_xml)
        print(f"Backup verificado: {backup}")
        print(f"Guardado actualizado: {source}")
        return 0
    except (OSError, ValueError, ET.ParseError, save_codec.SaveFormatError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
