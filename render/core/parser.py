"""Safe XML-plist and Geometry Dash inner-level parser.

The parser keeps unknown plist keys, values, object properties and record
ordering intact. ElementTree understands abbreviated plist tags such as
<d>, <k>, <s>, <i>, <r>, <t/> and <f/>; empty booleans are not converted to
strings or dropped.
"""

from __future__ import annotations

import re
import xml.etree.ElementTree as ET
from dataclasses import dataclass
from pathlib import Path

from .crypto import decode_level_string, encode_level_string

LOCAL_LEVELS_KEY = "LLM_01"
LEVEL_KEY_RE = re.compile(r"^k_(\d+)$")
DOCTYPE_RE = re.compile(rb"<!DOCTYPE\s+plist\b[^>]*>", re.IGNORECASE)


class ParseError(ValueError):
    """Raised when a plist or level string has an unexpected structure."""


@dataclass
class PlistDocument:
    root: ET.Element
    had_xml_declaration: bool
    doctype: bytes | None = None

    @classmethod
    def from_bytes(cls, xml_data: bytes) -> "PlistDocument":
        if not xml_data:
            raise ParseError("El XML plist está vacío.")
        if len(xml_data) > 512 * 1024 * 1024:
            raise ParseError("El XML plist supera el límite de 512 MiB.")
        if re.search(rb"<!ENTITY\s", xml_data, re.IGNORECASE):
            raise ParseError("Se rechazó el plist: las declaraciones ENTITY no son necesarias y no se aceptan.")
        had_declaration = xml_data.lstrip().startswith(b"<?xml")
        doctype_match = DOCTYPE_RE.search(xml_data)
        doctype = doctype_match.group(0) if doctype_match else None
        try:
            # ElementTree does not fetch external DTDs. This parses the
            # document structure only and does not expand external entities.
            root = ET.fromstring(xml_data)
        except ET.ParseError as exc:
            raise ParseError(f"XML plist inválido: {exc}") from exc
        if root.tag != "plist":
            raise ParseError(f"Raíz plist inesperada: <{root.tag}>.")
        return cls(root=root, had_xml_declaration=had_declaration, doctype=doctype)

    def to_bytes(self) -> bytes:
        data = ET.tostring(
            self.root,
            encoding="utf-8",
            xml_declaration=self.had_xml_declaration,
            short_empty_elements=True,
        )
        if self.doctype:
            if data.startswith(b"<?xml"):
                declaration_end = data.find(b"?>")
                if declaration_end >= 0:
                    insertion = declaration_end + 2
                    data = data[:insertion] + b"\n" + self.doctype + data[insertion:]
            else:
                data = self.doctype + b"\n" + data
        return data

    def root_dict(self) -> ET.Element:
        for child in self.root:
            if child.tag in ("d", "dict"):
                return child
        raise ParseError("El plist no contiene un diccionario raíz.")

    def local_levels_dict(self) -> ET.Element:
        value = dict_get(self.root_dict(), LOCAL_LEVELS_KEY)
        if value is None or value.tag not in ("d", "dict"):
            raise ParseError(f"No se encontró {LOCAL_LEVELS_KEY} como diccionario.")
        return value

    def local_levels(self) -> list[tuple[int, str, ET.Element]]:
        entries: list[tuple[int, str, ET.Element]] = []
        for key, value in dict_items(self.local_levels_dict()):
            match = LEVEL_KEY_RE.fullmatch(key)
            if match and value.tag in ("d", "dict"):
                entries.append((int(match.group(1)), key, value))
        entries.sort(key=lambda item: item[0])
        if not entries:
            raise ParseError("No hay entradas k_N de niveles locales en LLM_01.")
        return entries

    def get_level(self, index: int | None = None, name: str | None = None) -> tuple[int, ET.Element]:
        entries = self.local_levels()
        if name is not None:
            matches = [item for item in entries if level_name(item[2]) == name]
            if not matches:
                raise ParseError(f"No existe un nivel con nombre exacto {name!r}.")
            selected = matches[-1]
        elif index is None:
            # k_N's greatest numeric suffix is a stable default. It is not
            # claimed to represent the last wall-clock edit.
            selected = entries[-1]
        else:
            matches = [item for item in entries if item[0] == index]
            if not matches:
                available = ", ".join(str(item[0]) for item in entries)
                raise ParseError(f"No existe k_{index}. Índices disponibles: {available}.")
            selected = matches[-1]
        return selected[0], selected[2]

    def get_level_string(self, level_dict: ET.Element) -> str:
        node = dict_get(level_dict, "k4")
        if node is None or node.tag not in ("s", "string") or not node.text:
            raise ParseError("El nivel seleccionado no contiene la cadena k4.")
        return decode_level_string(node.text)

    def set_level_string(self, level_dict: ET.Element, level_string: str) -> None:
        node = dict_get(level_dict, "k4")
        if node is None or node.tag not in ("s", "string"):
            raise ParseError("No se puede actualizar k4: su nodo no es <s>.")
        node.text = encode_level_string(level_string)


def dict_items(dictionary: ET.Element) -> list[tuple[str, ET.Element]]:
    """Return ordered key/value pairs from abbreviated or standard plist dicts."""
    children = list(dictionary)
    if len(children) % 2:
        raise ParseError(f"Diccionario <{dictionary.tag}> con número impar de nodos.")
    result: list[tuple[str, ET.Element]] = []
    for offset in range(0, len(children), 2):
        key_node, value_node = children[offset], children[offset + 1]
        if key_node.tag not in ("k", "key"):
            raise ParseError(f"Se esperaba <k> en <{dictionary.tag}> y apareció <{key_node.tag}>.")
        result.append((key_node.text or "", value_node))
    return result


def dict_get(dictionary: ET.Element, key: str) -> ET.Element | None:
    for item_key, value_node in dict_items(dictionary):
        if item_key == key:
            return value_node
    return None


def dict_set(dictionary: ET.Element, key: str, value: ET.Element) -> None:
    """Replace an existing plist value or append a new key/value pair."""
    children = list(dictionary)
    for offset in range(0, len(children), 2):
        if (children[offset].text or "") == key:
            dictionary.remove(children[offset + 1])
            dictionary.insert(offset + 1, value)
            return
    key_node = ET.Element("k")
    key_node.text = key
    dictionary.extend((key_node, value))


def level_name(level_dict: ET.Element) -> str:
    node = dict_get(level_dict, "k2")
    return (node.text or "").strip() if node is not None else "(sin nombre)"


@dataclass
class LevelObject:
    """An object record, retaining ordered key/value pairs and unknown fields."""
    pairs: list[tuple[str, str]]

    @classmethod
    def parse(cls, record: str) -> "LevelObject | None":
        fields = record.split(",")
        if len(fields) < 6 or len(fields) % 2:
            return None
        keys = fields[0::2]
        if any(not key.isdigit() for key in keys):
            return None
        if not {"1", "2", "3"}.issubset(keys):
            return None
        # Duplicate property keys are ambiguous; keep such a record opaque.
        if len(set(keys)) != len(keys):
            return None
        return cls([(fields[pos], fields[pos + 1]) for pos in range(0, len(fields), 2)])

    @classmethod
    def from_dict(cls, properties: dict[str, str]) -> "LevelObject":
        if not {"1", "2", "3"}.issubset(properties):
            raise ParseError("Un objeto GD necesita las propiedades 1 (ID), 2 (X) y 3 (Y).")
        return cls([(str(key), str(value)) for key, value in properties.items()])

    @property
    def properties(self) -> dict[str, str]:
        return dict(self.pairs)

    def get(self, key: str, default: str | None = None) -> str | None:
        for property_key, value in self.pairs:
            if property_key == key:
                return value
        return default

    def set(self, key: str, value: str) -> bool:
        """Set a property; return True when the serialized data changes."""
        value = str(value)
        for index, (property_key, old_value) in enumerate(self.pairs):
            if property_key == key:
                if old_value == value:
                    return False
                self.pairs[index] = (property_key, value)
                return True
        self.pairs.append((str(key), value))
        return True

    def remove(self, key: str) -> bool:
        old_length = len(self.pairs)
        self.pairs = [(k, v) for k, v in self.pairs if k != key]
        return len(self.pairs) != old_length

    def to_dict(self) -> dict[str, str]:
        return self.properties

    def to_record(self) -> str:
        return ",".join(value for pair in self.pairs for value in pair)

    def group_ids(self) -> list[int]:
        raw = self.get("57")
        if not raw:
            return []
        try:
            return [int(part) for part in raw.split(".") if part]
        except ValueError:
            return []

    def set_group_ids(self, group_ids: list[int]) -> bool:
        if not group_ids:
            return self.remove("57")
        return self.set("57", ".".join(str(group_id) for group_id in group_ids))


def parse_object_record(record: str) -> dict[str, str] | None:
    """Convert one numeric object record to a key/value dictionary."""
    parsed = LevelObject.parse(record)
    return parsed.to_dict() if parsed is not None else None


def object_dict_to_record(properties: dict[str, str]) -> str:
    """Convert an object dictionary back to a GD comma-separated record."""
    return LevelObject.from_dict(properties).to_record()


def count_object_records(level_string: str) -> int:
    return sum(LevelObject.parse(record) is not None for record in level_string.split(";"))
