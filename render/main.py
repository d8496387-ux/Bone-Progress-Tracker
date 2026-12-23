#!/usr/bin/env python3
"""Render CLI: profile-based Geometry Dash 2.2 local-level optimizer."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import stat
import sys
import tempfile
import time
from dataclasses import fields
from pathlib import Path

from core.crypto import CryptoError, decrypt_save, encrypt_save
from core.optimizer import OptimizerConfig, optimize_level
from core.parser import ParseError, PlistDocument, level_name

PROFILE_NAMES = ("safe", "balanced", "ultra_ldm", "potato")


def sha256(data: bytes) -> bytes:
    return hashlib.sha256(data).digest()


def backup_path_for(source: Path) -> Path:
    preferred = Path(str(source) + ".bak")
    if not preferred.exists():
        return preferred
    stamp = time.strftime("%Y%m%d-%H%M%S")
    candidate = Path(str(source) + f".bak.{stamp}")
    suffix = 1
    while candidate.exists():
        candidate = Path(str(source) + f".bak.{stamp}.{suffix}")
        suffix += 1
    return candidate


def create_verified_backup(source: Path, expected_hash: bytes) -> Path:
    backup = backup_path_for(source)
    shutil.copy2(source, backup)
    if sha256(source.read_bytes()) != expected_hash or sha256(backup.read_bytes()) != expected_hash:
        backup.unlink(missing_ok=True)
        raise OSError("La copia de seguridad no coincide con el archivo original.")
    return backup


def atomic_write(source: Path, payload: bytes, expected_hash: bytes) -> None:
    mode = stat.S_IMODE(source.stat().st_mode)
    fd, temporary_name = tempfile.mkstemp(prefix=f".{source.name}.", suffix=".tmp", dir=source.parent)
    temporary = Path(temporary_name)
    try:
        with os.fdopen(fd, "wb") as handle:
            handle.write(payload)
            handle.flush()
            os.fsync(handle.fileno())
        os.chmod(temporary, mode)
        verification = decrypt_save(temporary.read_bytes())
        PlistDocument.from_bytes(verification)
        if sha256(source.read_bytes()) != expected_hash:
            raise RuntimeError("CCLocalLevels.dat cambió durante el proceso. No se sobrescribió.")
        os.replace(temporary, source)
    except Exception:
        temporary.unlink(missing_ok=True)
        raise


def _default_config_path() -> Path:
    return Path(__file__).resolve().with_name("config.json")


def load_config(path: Path, requested_profile: str | None, cli_overrides: dict) -> OptimizerConfig:
    if not path.is_file():
        raise ValueError(f"No existe el archivo de configuración: {path}")
    try:
        raw = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"config.json no es válido: {exc}") from exc
    if not isinstance(raw, dict):
        raise ValueError("La raíz de config.json debe ser un objeto JSON.")

    default_profile = raw.get("default_profile", "balanced")
    profile = requested_profile or default_profile
    if profile not in PROFILE_NAMES:
        raise ValueError(f"Perfil desconocido {profile!r}. Usa uno de: {', '.join(PROFILE_NAMES)}.")

    profiles = raw.get("profiles", {})
    if not isinstance(profiles, dict) or not isinstance(profiles.get(profile, {}), dict):
        raise ValueError("La sección profiles del config.json debe contener objetos JSON por perfil.")

    allowed = {field.name for field in fields(OptimizerConfig)} - {"profile", "aggressive"}
    settings = dict(profiles.get(profile, {}))
    # Optional global overrides are useful for one-off machine-wide tuning.
    global_overrides = raw.get("overrides", {})
    if not isinstance(global_overrides, dict):
        raise ValueError("La sección overrides debe ser un objeto JSON.")
    settings.update(global_overrides)
    settings.update({key: value for key, value in cli_overrides.items() if value is not None})
    unknown = set(settings) - allowed
    if unknown:
        raise ValueError(f"Claves de configuración desconocidas: {', '.join(sorted(unknown))}")

    defaults = OptimizerConfig(profile=profile)
    values = {field.name: getattr(defaults, field.name) for field in fields(OptimizerConfig)}
    values.update(settings)
    values["profile"] = profile
    config = OptimizerConfig(**values)
    _validate_config(config)
    return config


def _validate_config(config: OptimizerConfig) -> None:
    if config.max_group_objects < 1:
        raise ValueError("max_group_objects debe ser mayor que cero.")
    if not 0 < config.min_deco_scale <= 10:
        raise ValueError("min_deco_scale debe estar entre 0 y 10.")
    if not 0 <= config.dedup_tolerance <= 100:
        raise ValueError("dedup_tolerance debe estar entre 0 y 100 píxeles.")
    if not 0 <= config.deco_density <= 1:
        raise ValueError("deco_density debe estar entre 0 y 1.")
    if config.extreme_z_min >= config.extreme_z_max:
        raise ValueError("extreme_z_min debe ser menor que extreme_z_max.")
    if config.world_y_min >= config.world_y_max:
        raise ValueError("world_y_min debe ser menor que world_y_max.")
    boolean_fields = ("deduplicate", "remove_shaders", "remove_particles", "disable_glow",
                      "set_dont_fade", "set_dont_enter", "remove_invisible", "remove_out_of_bounds",
                      "remove_redundant_triggers", "remove_micro_details", "remove_extreme_z_decorations",
                      "optimize_heavy_move_rotate_groups", "keep_custom_backgrounds", "potato_layout",
                      "remove_auto_particles")
    for name in boolean_fields:
        if not isinstance(getattr(config, name), bool):
            raise ValueError(f"{name} debe ser true o false en JSON.")


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="render",
        description="Optimiza niveles locales de Geometry Dash 2.2 con perfiles configurables.",
    )
    parser.add_argument("--input", type=Path, help="Ruta a CCLocalLevels.dat")
    parser.add_argument("--profile", choices=PROFILE_NAMES, help="Perfil: safe, balanced, ultra_ldm o potato.")
    parser.add_argument("--config", type=Path, default=_default_config_path(), help="Ruta a config.json.")
    parser.add_argument("--level-index", type=int, help="Número exacto de la entrada k_N.")
    parser.add_argument("--level-name", help="Nombre exacto del nivel que se optimizará.")
    parser.add_argument("--aggressive", action="store_true", help="Compatibilidad: fuerza el perfil balanced.")
    parser.add_argument("--dry-run", action="store_true", help="Muestra cambios sin escribir ni crear backup.")
    parser.add_argument("--list", action="store_true", help="Lista los niveles guardados y termina.")
    parser.add_argument("--list-profiles", action="store_true", help="Lista los perfiles disponibles y termina.")
    parser.add_argument("--json", action="store_true", help="Imprime estadísticas JSON.")
    parser.add_argument("--micro-scale", type=float, help="Sobrescribe min_deco_scale.")
    parser.add_argument("--heavy-group-threshold", type=int, help="Alias de max_group_objects.")
    parser.add_argument("--dedup-tolerance", type=float, help="Tolerancia de duplicados en píxeles.")
    parser.add_argument("--no-deduplicate", action="store_true", help="Desactiva la deduplicación.")
    return parser


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if args.list_profiles:
        print("\n".join(PROFILE_NAMES))
        return 0

    if args.input is None:
        parser.error("Debes indicar --input CCLocalLevels.dat.")
    source = args.input.expanduser().resolve()
    if not source.is_file():
        parser.error(f"No existe el archivo: {source}")
    if args.level_index is not None and args.level_index < 0:
        parser.error("--level-index no puede ser negativo.")
    if args.level_index is not None and args.level_name is not None:
        parser.error("Usa --level-index o --level-name, no ambos.")

    try:
        requested_profile = "balanced" if args.aggressive and args.profile is None else args.profile
        cli_overrides = {
            "min_deco_scale": args.micro_scale,
            "max_group_objects": args.heavy_group_threshold,
            "dedup_tolerance": args.dedup_tolerance,
            "deduplicate": False if args.no_deduplicate else None,
        }
        config = load_config(args.config.expanduser().resolve(), requested_profile, cli_overrides)
        original = source.read_bytes()
        original_hash = sha256(original)
        xml_data = decrypt_save(original)
        document = PlistDocument.from_bytes(xml_data)

        if args.list:
            for index, _key, level in document.local_levels():
                print(f"k_{index}: {level_name(level)}")
            return 0

        selected_index, selected_level = document.get_level(index=args.level_index, name=args.level_name)
        original_level = document.get_level_string(selected_level)
        optimized_level, stats = optimize_level(original_level, config)
        changed = optimized_level != original_level

        if changed:
            document.set_level_string(selected_level, optimized_level)
            updated_xml = document.to_bytes()
            check_document = PlistDocument.from_bytes(updated_xml)
            _, check_level = check_document.get_level(index=selected_index)
            if check_document.get_level_string(check_level) != optimized_level:
                raise RuntimeError("Falló la validación de ida y vuelta de k4.")
            packed = encrypt_save(updated_xml)
            if decrypt_save(packed) != updated_xml:
                raise RuntimeError("Falló la validación de ida y vuelta del archivo .dat.")
        else:
            packed = original

        report = {
            "archivo": str(source), "nivel": level_name(selected_level),
            "entrada": f"k_{selected_index}", "perfil": config.profile,
            **stats.to_dict(), "cambios": changed,
        }
        if args.json:
            print(json.dumps(report, ensure_ascii=False, indent=2))
        else:
            print(f"Nivel: {report['nivel']} ({report['entrada']}) | Perfil: {config.profile}")
            print(f"Objetos: {stats.objects_before:,} -> {stats.objects_after:,} | Eliminados: {stats.objects_removed:,}")
            print(f"Duplicados: {stats.duplicates_removed:,} | Micro: {stats.micro_details_removed:,} | Z: {stats.extreme_z_objects_removed:,}")
            print(f"Fuera de área: {stats.out_of_bounds_removed:,} | Invisibles: {stats.invisible_objects_removed:,} | Densidad: {stats.density_objects_removed:,}")
            print(f"Shaders: {stats.shader_triggers_removed:,} | Partículas: {stats.particle_objects_removed:,} | Triggers redundantes: {stats.redundant_triggers_removed:,}")
            print(f"Flags: Glow={stats.glow_flags_set}, Don't Fade={stats.dont_fade_flags_set}, Don't Enter={stats.dont_enter_flags_set}, No Effects={stats.no_effects_flags_set}")
            print(f"Move={stats.move_triggers}; Rotate={stats.rotate_triggers}; grupos pesados={stats.heavy_groups}; membresías retiradas={stats.group_memberships_removed}")

        if not changed:
            print("Sin cambios: no se creó backup y el archivo no fue escrito.")
            return 0
        if args.dry_run:
            print("DRY-RUN: no se escribió el archivo ni se creó backup.")
            return 0

        print("IMPORTANTE: cierra Geometry Dash antes de modificar su guardado.")
        backup = create_verified_backup(source, original_hash)
        atomic_write(source, packed, original_hash)
        print(f"Backup verificado: {backup}")
        print(f"Guardado actualizado: {source}")
        return 0
    except (OSError, CryptoError, ParseError, RuntimeError, ValueError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
