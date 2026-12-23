from __future__ import annotations

import base64
import tempfile
import unittest
import zlib
import xml.etree.ElementTree as ET
from pathlib import Path

from core.crypto import CryptoError, decode_level_string, decrypt_save, encrypt_save, xor_bytes
from core.optimizer import OptimizerConfig, optimize_level
from core.parser import LevelObject, PlistDocument, object_dict_to_record, parse_object_record


def make_plist(level_string: str) -> bytes:
    root = ET.Element("plist", {"version": "1.0"})
    outer = ET.SubElement(root, "d")
    ET.SubElement(outer, "k").text = "LLM_01"
    levels = ET.SubElement(outer, "d")
    ET.SubElement(levels, "k").text = "k_7"
    level = ET.SubElement(levels, "d")
    ET.SubElement(level, "k").text = "k2"
    ET.SubElement(level, "s").text = "Synthetic"
    ET.SubElement(level, "k").text = "k4"
    from core.crypto import encode_level_string
    ET.SubElement(level, "s").text = encode_level_string(level_string)
    ET.SubElement(level, "k").text = "k48"
    ET.SubElement(level, "i").text = "4"
    return ET.tostring(root, encoding="utf-8", xml_declaration=True)


def obj(object_id: int, x: int, y: int, *, no_touch: bool = False,
        extra: str = "", groups: str = "") -> str:
    fields = ["1", str(object_id), "2", str(x), "3", str(y)]
    if no_touch:
        fields += ["121", "1"]
    if groups:
        fields += ["57", groups]
    if extra:
        fields += extra.split(",")
    return ",".join(fields)


class CryptoTests(unittest.TestCase):
    def test_save_round_trip(self) -> None:
        xml_data = make_plist("kA2,0;" + obj(1, 0, 0) + ";")
        self.assertEqual(decrypt_save(encrypt_save(xml_data)), xml_data)

    def test_inner_level_round_trip_and_plist_booleans(self) -> None:
        level = "kA2,0;" + obj(500, 10, 20, no_touch=True) + ";"
        xml_data = make_plist(level)
        document = PlistDocument.from_bytes(xml_data)
        _, entry = document.get_level(index=7)
        self.assertEqual(document.get_level_string(entry), level)
        serialized = document.to_bytes()
        self.assertIn(b"<k>LLM_01</k>", serialized)

    def test_malformed_save_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            decrypt_save(b"not-a-save")

    def test_inner_level_accepts_zlib_and_raw_deflate(self) -> None:
        level = "kA2,0;1,1,2,0,3,0;"
        zlib_payload = zlib.compress(level.encode("utf-8"))
        self.assertEqual(decode_level_string(base64.urlsafe_b64encode(zlib_payload).decode()), level)
        compressor = zlib.compressobj(wbits=-zlib.MAX_WBITS)
        raw_payload = compressor.compress(level.encode("utf-8")) + compressor.flush()
        self.assertEqual(decode_level_string(base64.urlsafe_b64encode(raw_payload).decode()), level)

    def test_save_decoder_accepts_zlib_container(self) -> None:
        xml_data = make_plist("kA2,0;1,1,2,0,3,0;")
        packed = xor_bytes(base64.urlsafe_b64encode(zlib.compress(xml_data)))
        self.assertEqual(decrypt_save(packed), xml_data)

    def test_decompression_limit_aborts_expansion(self) -> None:
        import core.crypto as crypto
        old_limit = crypto.MAX_DECOMPRESSED_BYTES
        try:
            crypto.MAX_DECOMPRESSED_BYTES = 128
            compressed = zlib.compress(b"A" * 1024)
            encoded = base64.urlsafe_b64encode(compressed).decode()
            with self.assertRaises(CryptoError):
                decode_level_string(encoded)
        finally:
            crypto.MAX_DECOMPRESSED_BYTES = old_limit


class ParserTests(unittest.TestCase):
    def test_object_dict_round_trip(self) -> None:
        record = obj(500, 20, 30, no_touch=True, extra="6,90,32,0.8")
        properties = parse_object_record(record)
        self.assertIsNotNone(properties)
        self.assertEqual(object_dict_to_record(properties), record)

    def test_entity_declarations_are_rejected(self) -> None:
        source = b'<?xml version="1.0"?><!DOCTYPE plist [<!ENTITY x "boom">]><plist version="1.0"><d/></plist>'
        with self.assertRaises(ValueError):
            PlistDocument.from_bytes(source)

    def test_unknown_and_empty_plist_nodes_survive(self) -> None:
        source = b'<?xml version="1.0"?><plist version="1.0"><d><k>emptyTrue</k><t/><k>emptyFalse</k><f/></d></plist>'
        document = PlistDocument.from_bytes(source)
        emitted = document.to_bytes()
        root = ET.fromstring(emitted)
        mapping = root[0]
        self.assertEqual(mapping[1].tag, "t")
        self.assertEqual(mapping[3].tag, "f")


class OptimizerTests(unittest.TestCase):
    def test_normal_mode_is_read_only(self) -> None:
        level = "kA2,0;" + obj(500, 0, 0, no_touch=True) + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=False))
        self.assertEqual(changed, level)
        self.assertEqual(stats.objects_before, stats.objects_after)

    def test_deduplicates_only_exact_no_touch_objects(self) -> None:
        decoration = obj(500, 10, 20, no_touch=True, extra="6,0,32,1")
        hitbox_object = obj(1, 30, 40, no_touch=False)
        level = f"kA2,0;{decoration};{decoration};{hitbox_object};{hitbox_object};"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.duplicates_removed, 1)
        self.assertEqual(stats.objects_before, 4)
        self.assertEqual(stats.objects_after, 3)
        self.assertEqual(changed.count(decoration), 1)
        self.assertEqual(changed.count(hitbox_object), 2)

    def test_removes_micro_and_extreme_z_only_when_no_touch_and_ungrouped(self) -> None:
        micro = obj(500, 10, 20, no_touch=True, extra="32,0.2")
        extreme = obj(2, 30, 40, no_touch=True, extra="24,5")
        hitbox_micro = obj(3, 50, 60, extra="32,0.1")
        grouped_micro = obj(4, 70, 80, no_touch=True, groups="42", extra="32,0.1")
        level = f"kA2,0;{micro};{extreme};{hitbox_micro};{grouped_micro};"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.micro_details_removed, 1)
        self.assertEqual(stats.extreme_z_objects_removed, 1)
        self.assertIn(hitbox_micro, changed)
        self.assertIn(grouped_micro, changed)

    def test_visual_flags_only_added_to_no_touch_decorations(self) -> None:
        decoration = obj(500, 10, 20, no_touch=True)
        gameplay = obj(2, 30, 40)
        changed, stats = optimize_level(
            f"kA2,0;{decoration};{gameplay};", OptimizerConfig(aggressive=True)
        )
        self.assertEqual(stats.glow_flags_set, 1)
        self.assertEqual(stats.dont_fade_flags_set, 1)
        self.assertEqual(stats.dont_enter_flags_set, 1)
        self.assertIn("96,1", changed)
        self.assertIn("64,1", changed)
        self.assertIn("67,1", changed)
        self.assertEqual(changed.count("96,1"), 1)

    def test_heavy_move_group_unlinks_no_touch_decor_only(self) -> None:
        # One Move trigger targets group 42. Add 150+ members so it qualifies.
        trigger = obj(901, 500, 500, extra="51,42")
        members = [obj(500, i, 0, no_touch=True, groups="42") for i in range(151)]
        hitbox_member = obj(2, 999, 0, groups="42")
        level = "kA2,0;" + ";".join([trigger, *members, hitbox_member]) + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.move_triggers, 1)
        self.assertEqual(stats.heavy_groups, 1)
        self.assertEqual(stats.group_memberships_removed, 151)
        self.assertIn("1,2,2,999,3,0,57,42", changed)

    def test_group_protected_when_another_trigger_targets_it(self) -> None:
        move = obj(901, 500, 500, extra="51,42")
        other_trigger = obj(1007, 600, 500, extra="51,42")
        decoration = obj(500, 20, 30, no_touch=True, groups="42")
        filler = [obj(2, i, 0, groups="42") for i in range(151)]
        level = "kA2,0;" + ";".join([move, other_trigger, decoration, *filler]) + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.group_memberships_removed, 0)
        self.assertGreaterEqual(stats.groups_protected_by_other_triggers, 1)
        self.assertIn("57,42", changed)


if __name__ == "__main__":
    unittest.main()
