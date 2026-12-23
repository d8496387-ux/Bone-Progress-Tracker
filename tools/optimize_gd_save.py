#!/usr/bin/env python3
"""Conservative Geometry Dash 2.2 CCLocalLevels.dat optimizer.

Windows/Linux save codec: XOR 0x0B, URL-safe Base64, gzip/zlib/deflate.
Edits one local level: property 96 (Disable Glow) is set to 1 and Custom
Particles objects (ID 2065) are removed unless --keep-custom-particles is used.
No other object IDs, coordinates, groups, or gameplay triggers are removed.
"""

from __future__ import annotations

import argparse
import base64
import gzip
import hashlib
import os
import re
import shutil
import stat
import sys
import tempfile
import time
import xml.etree.ElementTree as ET
import zlib
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable

XOR_KEY = 0x0B
LEVELS_KEY = "LLM_01"
LEVEL_DATA_KEY = "k4"
LEVEL_NAME_KEY = "k2"
OBJECT_ID_PROPERTY = "1"
DISABLE_GLOW_PROPERTY = "96"
CUSTOM_PARTICLES_OBJECT_ID = 2065
LEVEL_ENTRY_RE = re.compile(r"^k_(\d+)$")


class SaveFormatError(RuntimeError):
    pass


@dataclass
class OptimizationStats:
    level_name: str
    level_index: int
    objects_seen: int = 0
    glow_flags_added: int = 0
    glow_flags_enabled: int = 0
    custom_particles_removed: int = 0


def xor_bytes(data: bytes, key: int = XOR_KEY) -> bytes:
    return bytes(byte ^ key for byte in data)


def _urlsafe_b64decode(data: bytes) -> bytes:
    compact = b"".join(data.split())
    compact += b"=" * ((-len(compact)) % 4)
    try:
        return base64.b64decode(compact, altchars=b"-_", validate=True)
    except Exception as exc:
        raise SaveFormatError("Base64 URL-safe inválido después de XOR.") from exc


def _inflate_candidates(data: bytes) -> Iterable[tuple[str, bytes]]:
    decoders = (
        ("gzip", gzip.decompress),
        ("zlib-autodetect", lambda b: zlib.decompress(b, zlib.MAX_WBITS | 32)),
        ("zlib", lambda b: zlib.decompress(b, zlib.MAX_WBITS)),
        ("raw-deflate", lambda b: zlib.decompress(b, -zlib.MAX_WBITS)),
    )
    for name, decoder in decoders:
        try:
            yield name, decoder(data)
        except (OSError, EOFError, zlib.error, ValueError):
            pass
    if len(data) > 10:
        try:
            yield "gzip-header-stripped-raw-deflate", zlib.decompress(data[10:], -zlib.MAX_WBITS)
        except (OSError, EOFError, zlib.error, ValueError):
            pass


def decode_save_file(raw: bytes) -> bytes:
    if not raw:
        raise SaveFormatError("El archivo está vacío.")
    compressed = _urlsafe_b64decode(xor_bytes(raw))
    for _name, decoded in _inflate_candidates(compressed):
        if b"<plist" not in decoded[:256].lower() and b"<?xml" not in decoded[:256].lower():
            continue
        try:
            ET.fromstring(decoded)
            return decoded
        except ET.ParseError:
            continue
    raise SaveFormatError(
        "Guardado no reconocido. Se admite Windows/Linux XOR-11 + Base64 + gzip/zlib. "
        "macOS utiliza otro formato."
    )


def encode_save_file(xml_data: bytes) -> bytes:
    zipped = gzip.compress(xml_data, compresslevel=9, mtime=0)
    return xor_bytes(base64.urlsafe_b64encode(zipped))


def decode_level_data(encoded: str) -> str:
    try:
        raw = _urlsafe_b64decode(encoded.encode("ascii"))
    except UnicodeEncodeError as exc:
        raise SaveFormatError("k4 no contiene Base64 ASCII válido.") from exc
    for _name, decoded in _inflate_candidates(raw):
        try:
            return decoded.decode("utf-8")
        except UnicodeDecodeError:
            continue
    raise SaveFormatError("No se pudo descomprimir la cadena k4 del nivel.")


def encode_level_data(level_text: str) -> str:
    zipped = gzip.compress(level_text.encode("utf-8"), compresslevel=9, mtime=0)
    return base64.urlsafe_b64encode(zipped).decode("ascii")


def _dict_pairs(element: ET.Element) -> list[tuple[str, ET.Element]]:
    children = list(element)
    if len(children) % 2:
        raise SaveFormatError(f"Diccionario plist incompleto: <{element.tag}>.")
    pairs = []
    for pos in range(0, len(children), 2):
        key_node, value_node = children[pos], children[pos + 1]
        if key_node.tag not in ("k", "key"):
            raise SaveFormatError(f"Se esperaba <k> en <{element.tag}>.")
        pairs.append((key_node.text or "", value_node))
    return pairs


def _find_value(dictionary: ET.Element, key: str) -> ET.Element | None:
    for item_key, value in _dict_pairs(dictionary):
        if item_key == key:
            return value
    return None


def _get_local_levels(root: ET.Element) -> ET.Element:
    root_dict = root if root.tag in ("d", "dict") else next(
        (child for child in root if child.tag in ("d", "dict")), None
    )
    if root_dict is None:
        raise SaveFormatError("El plist no contiene un diccionario raíz.")
    levels = _find_value(root_dict, LEVELS_KEY)
    if levels is None or levels.tag not in ("d", "dict"):
        raise SaveFormatError("No se encontró LLM_01.")
    return levels


def _local_level_entries(levels: ET.Element) -> list[tuple[int, str, ET.Element]]:
    result = []
    for key, value in _dict_pairs(levels):
        match = LEVEL_ENTRY_RE.fullmatch(key)
        if match and value.tag in ("d", "dict"):
            result.append((int(match.group(1)), key, value))
    result.sort(key=lambda row: row[0])
    if not result:
        raise SaveFormatError("No hay niveles k_N dentro de LLM_01.")
    return result


def _level_name(level: ET.Element) -> str:
    node = _find_value(level, LEVEL_NAME_KEY)
    return (node.text or "").strip() if node is not None else "(sin nombre)"


def _is_object_record(record: str) -> bool:
    fields = record.split(",")
    if len(fields) < 6 or len(fields) % 2:
        return False
    keys = fields[0::2]
    return all(key.isdigit() for key in keys) and {"1", "2", "3"}.issubset(keys)


def _set_property(fields: list[str], prop: str, value: str) -> tuple[bool, bool]:
    found = changed = False
    for pos in range(0, len(fields), 2):
        if fields[pos] == prop:
            found = True
            if fields[pos + 1] != value:
                fields[pos + 1] = value
                changed = True
    if not found:
        fields.extend((prop, value))
        return True, True
    return False, changed


def optimize_level_string(
    level_text: str, *, disable_glow: bool = True, remove_custom_particles: bool = True
) -> tuple[str, int, int, int, int]:
    output = []
    seen = added = enabled = removed = 0
    for record in level_text.split(";"):
        if not record:
            output.append(record)
            continue
        fields = record.split(",")
        if not _is_object_record(record):
            output.append(record)
            continue
        props = {fields[i]: fields[i + 1] for i in range(0, len(fields), 2)}
        try:
            object_id = int(props[OBJECT_ID_PROPERTY])
        except (KeyError, ValueError):
            output.append(record)
            continue
        seen += 1
        if remove_custom_particles and object_id == CUSTOM_PARTICLES_OBJECT_ID:
            removed += 1
            continue
        if disable_glow:
            was_added, was_changed = _set_property(fields, DISABLE_GLOW_PROPERTY, "1")
            added += int(was_added)
            enabled += int(was_changed and not was_added)
        output.append(",".join(fields))
    return ";".join(output), seen, added, enabled, removed


def _update_object_count(level: ET.Element, count: int) -> None:
    node = _find_value(level, "k48")
    if node is not None and node.tag in ("i", "integer", "s", "string"):
        node.text = str(count)


def optimize_xml(
    xml_data: bytes,
    *,
    level_index: int | None = None,
    level_name: str | None = None,
    disable_glow: bool = True,
    remove_custom_particles: bool = True,
) -> tuple[bytes, OptimizationStats]:
    try:
        root = ET.fromstring(xml_data)
    except ET.ParseError as exc:
        raise SaveFormatError(f"XML plist inválido: {exc}") from exc

    entries = _local_level_entries(_get_local_levels(root))
    if level_name is not None:
        matches = [row for row in entries if _level_name(row[2]) == level_name]
        if not matches:
            raise SaveFormatError(f"No existe un nivel llamado {level_name!r}.")
        selected = matches[-1]
    elif level_index is None:
        selected = entries[-1]
    else:
        matches = [row for row in entries if row[0] == level_index]
        if not matches:
            available = ", ".join(str(row[0]) for row in entries)
            raise SaveFormatError(f"No existe k_{level_index}. Disponibles: {available}.")
        selected = matches[-1]

    numeric_index, _key, level = selected
    data_node = _find_value(level, LEVEL_DATA_KEY)
    if data_node is None or data_node.tag not in ("s", "string") or not data_node.text:
        raise SaveFormatError("El nivel seleccionado no contiene k4.")
    original_text = decode_level_data(data_node.text.strip())
    changed_text, seen, added, enabled, removed = optimize_level_string(
        original_text,
        disable_glow=disable_glow,
        remove_custom_particles=remove_custom_particles,
    )
    stats = OptimizationStats(
        level_name=_level_name(level),
        level_index=numeric_index,
        objects_seen=seen,
        glow_flags_added=added,
        glow_flags_enabled=enabled,
        custom_particles_removed=removed,
    )
    if changed_text == original_text:
        return xml_data, stats

    data_node.text = encode_level_data(changed_text)
    if removed:
        _update_object_count(
            level,
            sum(1 for item in changed_text.split(";") if _is_object_record(item)),
        )
    rewritten = ET.tostring(root, encoding="utf-8", xml_declaration=True, short_empty_elements=True)

    # Validate the selected k4 again after plist serialization.
    check_root = ET.fromstring(rewritten)
    check_entries = _local_level_entries(_get_local_levels(check_root))
    check_level = next((row[2] for row in check_entries if row[0] == numeric_index), None)
    check_data = _find_value(check_level, LEVEL_DATA_KEY) if check_level is not None else None
    if check_data is None or not check_data.text or decode_level_data(check_data.text.strip()) != changed_text:
        raise SaveFormatError("Falló la validación de ida y vuelta del nivel modificado.")
    return rewritten, stats


def list_local_levels(xml_data: bytes) -> list[tuple[int, str]]:
    root = ET.fromstring(xml_data)
    return [
        (index, _level_name(level))
        for index, _key, level in _local_level_entries(_get_local_levels(root))
    ]


def _sha256_file(path: Path) -> bytes:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.digest()


def create_backup(path: Path, expected_hash: bytes) -> Path:
    backup = Path(str(path) + ".bak")
    if backup.exists():
        timestamp = time.strftime("%Y%m%d-%H%M%S")
        backup = Path(str(path) + f".bak.{timestamp}")
        suffix = 1
        while backup.exists():
            backup = Path(str(path) + f".bak.{timestamp}.{suffix}")
            suffix += 1
    shutil.copy2(path, backup)
    if _sha256_file(path) != expected_hash or _sha256_file(backup) != expected_hash:
        backup.unlink(missing_ok=True)
        raise OSError("La copia .bak no coincide con el guardado original.")
    return backup


def atomic_replace(
    path: Path,
    data: bytes,
    *,
    expected_original_hash: bytes | None = None,
    expected_xml: bytes | None = None,
) -> None:
    mode = stat.S_IMODE(path.stat().st_mode)
    fd, temp_name = tempfile.mkstemp(prefix=f".{path.name}.", suffix=".tmp", dir=path.parent)
    temp = Path(temp_name)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.chmod(temp, mode)
        decoded = decode_save_file(temp.read_bytes())
        if decoded != expected_xml:
            raise SaveFormatError("El archivo temporal no pasó la validación XML.")
        if expected_original_hash is not None and _sha256_file(path) != expected_original_hash:
            raise SaveFormatError(
                "El guardado cambió mientras se procesaba. No se sobrescribió; "
                "cierra Geometry Dash y vuelve a intentarlo."
            )
        os.replace(temp, path)
    except Exception:
        temp.unlink(missing_ok=True)
        raise


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Activa Disable Glow y elimina Custom Particles (ID 2065) de un nivel local."
    )
    parser.add_argument("save", type=Path, help="Ruta a CCLocalLevels.dat")
    parser.add_argument(
        "--index", type=int, default=None,
        help="Número exacto de la clave k_N; por defecto se elige la clave numérica más alta.",
    )
    parser.add_argument("--name", help="Selecciona el nivel por nombre exacto.")
    parser.add_argument("--list", action="store_true", help="Lista niveles; no modifica el archivo.")
    parser.add_argument("--dry-run", action="store_true", help="Muestra cambios sin escribir.")
    parser.add_argument(
        "--keep-custom-particles", action="store_true",
        help="Conserva los objetos 2065; solo aplica No Glow.",
    )
    parser.add_argument(
        "--keep-glow", action="store_true",
        help="No modifica la propiedad 96; solo elimina objetos 2065.",
    )
    args = parser.parse_args()
    path = args.save.expanduser().resolve()
    if not path.is_file():
        print(f"ERROR: no existe el archivo: {path}", file=sys.stderr)
        return 2

    try:
        raw = path.read_bytes()
        original_hash = hashlib.sha256(raw).digest()
        xml_data = decode_save_file(raw)
        if args.list:
            for index, name in list_local_levels(xml_data):
                print(f"[{index}] {name}")
            return 0

        changed_xml, stats = optimize_xml(
            xml_data,
            level_index=args.index,
            level_name=args.name,
            disable_glow=not args.keep_glow,
            remove_custom_particles=not args.keep_custom_particles,
        )
        print(f"Nivel: {stats.level_name} (k_{stats.level_index})")
        print(f"Objetos reconocidos: {stats.objects_seen}")
        print(f"Propiedad 96 añadida: {stats.glow_flags_added}")
        print(f"Propiedad 96 activada: {stats.glow_flags_enabled}")
        print(f"Objetos 2065 eliminados: {stats.custom_particles_removed}")

        if changed_xml == xml_data:
            print("Sin cambios; el archivo original no se ha tocado.")
            return 0
        if args.dry_run:
            print("DRY-RUN: no se escribió el archivo ni se creó copia de seguridad.")
            return 0

        encoded = encode_save_file(changed_xml)
        if decode_save_file(encoded) != changed_xml:
            raise SaveFormatError("Falló la validación del guardado completo.")

        print("AVISO: cierra Geometry Dash antes de modificar sus archivos de guardado.")
        backup = create_backup(path, original_hash)
        atomic_replace(path, encoded, expected_original_hash=original_hash, expected_xml=changed_xml)
        print(f"Copia de seguridad: {backup}")
        print(f"Guardado optimizado: {path}")
        print("No se tocaron otros IDs, coordenadas, grupos ni triggers.")
        return 0
    except (SaveFormatError, OSError, ET.ParseError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
