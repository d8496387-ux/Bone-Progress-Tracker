from __future__ import annotations

import hashlib
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

import optimize_gd_save as optimizer


def make_level_xml(name: str, level_text: str) -> bytes:
    root = ET.Element("plist", {"version": "1.0", "gjver": "2.0"})
    outer = ET.SubElement(root, "d")
    ET.SubElement(outer, "k").text = "LLM_01"
    levels = ET.SubElement(outer, "d")
    ET.SubElement(levels, "k").text = "_isArr"
    ET.SubElement(levels, "t")
    ET.SubElement(levels, "k").text = "k_12"
    level = ET.SubElement(levels, "d")
    ET.SubElement(level, "k").text = "kCEK"
    ET.SubElement(level, "i").text = "4"
    ET.SubElement(level, "k").text = "k2"
    ET.SubElement(level, "s").text = name
    ET.SubElement(level, "k").text = "k4"
    ET.SubElement(level, "s").text = optimizer.encode_level_data(level_text)
    ET.SubElement(level, "k").text = "k48"
    ET.SubElement(level, "i").text = str(
        sum(1 for record in level_text.split(";") if optimizer._is_object_record(record))
    )
    return ET.tostring(root, encoding="utf-8", xml_declaration=True)


def get_level_text(xml_data: bytes, key: str = "k_12") -> str:
    root = ET.fromstring(xml_data)
    levels = optimizer._get_local_levels(root)
    for entry_key, level in optimizer._dict_pairs(levels):
        if entry_key == key:
            node = optimizer._find_value(level, "k4")
            if node is None or not node.text:
                raise AssertionError("missing k4")
            return optimizer.decode_level_data(node.text)
    raise AssertionError(f"Missing {key}")


def object_ids(level_text: str) -> list[int]:
    result = []
    for record in level_text.split(";"):
        if optimizer._is_object_record(record):
            parts = record.split(",")
            result.append(int(parts[parts.index("1") + 1]))
    return result


class SaveCodecTests(unittest.TestCase):
    def test_save_envelope_round_trip(self) -> None:
        xml_data = make_level_xml("Codec", "kA2,0;1,1,2,0,3,0;")
        self.assertEqual(optimizer.decode_save_file(optimizer.encode_save_file(xml_data)), xml_data)

    def test_level_payload_round_trip(self) -> None:
        text = "kA2,0;1,1,2,0,3,0,96,1;"
        self.assertEqual(optimizer.decode_level_data(optimizer.encode_level_data(text)), text)


class LevelOptimizationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.level_text = (
            "kA2,0;"
            "1,1,2,10,3,20,96,0;"
            "1,2065,2,30,3,40;"
            "1,901,2,50,3,60;"
            "1,1007,2,70,3,80;"
            "1,1006,2,90,3,100;"
            "1,1268,2,110,3,120;"
        )
        self.xml_data = make_level_xml("Latest", self.level_text)

    def test_only_custom_particle_object_removed_and_triggers_survive(self) -> None:
        changed, stats = optimizer.optimize_xml(self.xml_data)
        ids = object_ids(get_level_text(changed))
        self.assertEqual(ids, [1, 901, 1007, 1006, 1268])
        self.assertEqual(stats.custom_particles_removed, 1)
        for trigger_id in (901, 1007, 1006, 1268):
            self.assertIn(trigger_id, ids)

    def test_no_glow_is_applied_without_touching_z_order(self) -> None:
        changed, stats = optimizer.optimize_xml(self.xml_data)
        result = get_level_text(changed)
        object_record = next(rec for rec in result.split(";") if rec.startswith("1,1,"))
        props = object_record.split(",")
        self.assertEqual(props[props.index("96") + 1], "1")
        self.assertEqual(stats.glow_flags_enabled, 1)
        self.assertEqual(stats.glow_flags_added, 4)

    def test_object_count_metadata_is_updated(self) -> None:
        changed, _ = optimizer.optimize_xml(self.xml_data)
        root = ET.fromstring(changed)
        levels = optimizer._get_local_levels(root)
        level = next(v for k, v in optimizer._dict_pairs(levels) if k == "k_12")
        count = optimizer._find_value(level, "k48")
        self.assertIsNotNone(count)
        self.assertEqual(count.text, "5")

    def test_explicit_index_means_actual_k_number(self) -> None:
        root = ET.fromstring(self.xml_data)
        levels = optimizer._get_local_levels(root)
        entry = optimizer._dict_pairs(levels)[-1][1]
        for child in list(levels):
            levels.remove(child)
        ET.SubElement(levels, "k").text = "_isArr"
        ET.SubElement(levels, "t")
        ET.SubElement(levels, "k").text = "k_2"
        levels.append(entry)
        later = ET.fromstring(ET.tostring(entry))
        _find = optimizer._find_value
        later_name, later_data = _find(later, "k2"), _find(later, "k4")
        self.assertIsNotNone(later_name)
        self.assertIsNotNone(later_data)
        later_name.text = "Later"
        later_data.text = optimizer.encode_level_data("kA2,1;1,2065,2,0,3,0;")
        ET.SubElement(levels, "k").text = "k_12"
        levels.append(later)
        xml_two = ET.tostring(root, encoding="utf-8", xml_declaration=True)
        changed, stats = optimizer.optimize_xml(xml_two, level_index=2)
        self.assertEqual(stats.level_name, "Latest")
        self.assertNotIn("1,2065,", get_level_text(changed, "k_2"))
        self.assertIn("1,2065,", get_level_text(changed, "k_12"))

    def test_invalid_level_index_is_rejected(self) -> None:
        with self.assertRaises(optimizer.SaveFormatError):
            optimizer.optimize_xml(self.xml_data, level_index=12345)

    def test_keep_flags_preserve_particles_and_glow_property(self) -> None:
        changed, stats = optimizer.optimize_xml(
            self.xml_data, disable_glow=False, remove_custom_particles=False
        )
        self.assertEqual(changed, self.xml_data)
        self.assertEqual(stats.custom_particles_removed, 0)
        self.assertEqual(stats.glow_flags_added, 0)


class BackupTests(unittest.TestCase):
    def test_backup_and_atomic_replace_preserve_a_valid_save(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "CCLocalLevels.dat"
            original_xml = make_level_xml("Backup", "kA2,0;1,1,2,0,3,0;")
            original_data = optimizer.encode_save_file(original_xml)
            path.write_bytes(original_data)
            digest = hashlib.sha256(original_data).digest()
            backup = optimizer.create_backup(path, expected_hash=digest)
            self.assertEqual(backup.read_bytes(), original_data)
            updated_xml, _ = optimizer.optimize_xml(original_xml)
            updated_data = optimizer.encode_save_file(updated_xml)
            optimizer.atomic_replace(
                path, updated_data, expected_original_hash=digest, expected_xml=updated_xml
            )
            self.assertEqual(optimizer.decode_save_file(path.read_bytes()), updated_xml)
            self.assertEqual(backup.read_bytes(), original_data)

    def test_atomic_replace_refuses_concurrent_save_changes(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "CCLocalLevels.dat"
            original = optimizer.encode_save_file(make_level_xml("A", "kA2,0;"))
            path.write_bytes(original)
            expected = hashlib.sha256(original).digest()
            path.write_bytes(original + b"changed")
            with self.assertRaises(optimizer.SaveFormatError):
                optimizer.atomic_replace(
                    path, original, expected_original_hash=expected, expected_xml=None
                )
            self.assertEqual(path.read_bytes(), original + b"changed")


if __name__ == "__main__":
    unittest.main()
