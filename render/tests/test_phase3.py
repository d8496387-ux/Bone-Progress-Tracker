from __future__ import annotations

import base64
import io
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from core.game_data import AREA_TRIGGER_IDS, EDIT_AREA_TRIGGER_IDS
from core.optimizer import OptimizationStats, OptimizerConfig, optimize_level
from main import load_config, print_optimization_report


def obj(oid, x, y, *, no_touch=False, groups="", extra=""):
    parts = ["1", str(oid), "2", str(x), "3", str(y)]
    if no_touch:
        parts += ["121", "1"]
    if groups:
        parts += ["57", groups]
    if extra:
        parts += extra.split(",")
    return ",".join(parts)


class Phase3ProfileTests(unittest.TestCase):
    def test_profiles_configure_phase3(self):
        config_file = Path(__file__).parents[1] / "config.json"
        safe = load_config(config_file, "safe", {})
        balanced = load_config(config_file, "balanced", {})
        ultra = load_config(config_file, "ultra_ldm", {})
        potato = load_config(config_file, "potato", {})
        self.assertFalse(safe.disable_blending_on_deco)
        self.assertTrue(balanced.remove_redundant_area_triggers)
        self.assertTrue(balanced.optimize_decorative_spawn_loops)
        self.assertTrue(ultra.disable_blending_on_deco)
        self.assertTrue(ultra.remove_long_decorative_text)
        self.assertTrue(ultra.disable_decorative_spawn_loops)
        self.assertTrue(potato.disable_blending_on_deco)
        self.assertTrue(potato.disable_decorative_spawn_loops)


class Phase3OptimizerTests(unittest.TestCase):
    def test_blending_only_changes_color_trigger_for_dense_safe_channel(self):
        color = obj(899, 0, 0, extra="23,10,17,1")
        decorations = [obj(500, x, 100, no_touch=True, extra="21,10") for x in (0, 5, 10, 15)]
        level = "kA2,0;" + ";".join([color, *decorations]) + ";"
        cfg = OptimizerConfig(profile="ultra_ldm", deduplicate=False,
            disable_blending_on_deco=True, blending_cluster_radius=15,
            blending_cluster_min_objects=4, remove_micro_details=False,
            remove_extreme_z_decorations=False, disable_glow=False,
            set_dont_fade=False, set_dont_enter=False, remove_auto_particles=False)
        result, stats = optimize_level(level, cfg)
        self.assertEqual(stats.blending_color_channels_disabled, 1)
        self.assertIn("17,0", result)
        self.assertIn("21,10", result)

    def test_blending_channel_shared_with_gameplay_is_kept(self):
        color = obj(899, 0, 0, extra="23,10,17,1")
        decorations = [obj(500, x, 100, no_touch=True, extra="21,10") for x in (0, 5, 10, 15)]
        gameplay = obj(1, 12, 100, extra="21,10")
        level = "kA2,0;" + ";".join([color, *decorations, gameplay]) + ";"
        cfg = OptimizerConfig(profile="ultra_ldm", deduplicate=False,
            disable_blending_on_deco=True, blending_cluster_radius=15,
            blending_cluster_min_objects=4, remove_micro_details=False,
            remove_extreme_z_decorations=False, disable_glow=False,
            set_dont_fade=False, set_dont_enter=False, remove_auto_particles=False)
        result, stats = optimize_level(level, cfg)
        self.assertEqual(stats.blending_color_channels_disabled, 0)
        self.assertIn("17,1", result)
        self.assertIn(gameplay, result)

    def test_area_trigger_dedup_only_on_purely_decorative_target(self):
        area = obj(3006, 100, 100, extra="51,42")
        decorations = [obj(500, x, 100, no_touch=True, groups="42") for x in (0, 5, 10, 15)]
        cfg = OptimizerConfig(profile="balanced", deduplicate=False,
            remove_redundant_area_triggers=True, remove_micro_details=False,
            remove_extreme_z_decorations=False, disable_glow=False,
            set_dont_fade=False, remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join([area, area, *decorations]) + ";", cfg)
        self.assertEqual(stats.area_triggers_removed, 1)
        self.assertEqual(result.count(area), 1)
        self.assertEqual(len(AREA_TRIGGER_IDS), 5)
        self.assertIn(3011, EDIT_AREA_TRIGGER_IDS)
        self.assertNotIn(3011, AREA_TRIGGER_IDS)

    def test_area_trigger_preserved_when_target_contains_hitbox(self):
        area = obj(3007, 100, 100, extra="51,42")
        decorations = [obj(500, x, 100, no_touch=True, groups="42") for x in (0, 5, 10, 15)]
        block = obj(1, 20, 100, groups="42")
        cfg = OptimizerConfig(profile="balanced", deduplicate=False,
            remove_redundant_area_triggers=True, remove_micro_details=False,
            remove_extreme_z_decorations=False, disable_glow=False,
            set_dont_fade=False, remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join([area, area, *decorations, block]) + ";", cfg)
        self.assertEqual(stats.area_triggers_removed, 0)
        self.assertEqual(result.count(area), 2)
        self.assertIn(block, result)

    def test_long_out_of_bounds_and_repeated_cascade_text_removed(self):
        long_text = base64.b64encode(b"THIS IS A LONG DECORATIVE TEXT OUTSIDE THE LEVEL AREA").decode("ascii")
        repeated = base64.b64encode(b"PIXEL").decode("ascii")
        outside = obj(914, 100, 4000, extra=f"31,{long_text}")
        cascade = [obj(914, x, 100, extra=f"31,{repeated}") for x in (0, 20, 40)]
        cfg = OptimizerConfig(profile="ultra_ldm", deduplicate=False,
            remove_long_decorative_text=True, text_min_chars=32,
            text_repeat_min_count=3, text_cascade_radius=120,
            world_y_min=-200, world_y_max=3000, disable_glow=False,
            set_dont_fade=False, set_dont_enter=False, remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join([outside, *cascade]) + ";", cfg)
        self.assertEqual(stats.text_objects_removed, 4)
        self.assertNotIn(outside, result)
        for item in cascade:
            self.assertNotIn(item, result)

    def test_grouped_text_is_preserved(self):
        payload = base64.b64encode(b"PIXEL").decode("ascii")
        text = obj(914, 10, 10, groups="42", extra=f"31,{payload}")
        cfg = OptimizerConfig(profile="ultra_ldm", deduplicate=False,
            remove_long_decorative_text=True, disable_glow=False,
            set_dont_fade=False, set_dont_enter=False, remove_auto_particles=False)
        result, stats = optimize_level(f"kA2,0;{text};", cfg)
        self.assertEqual(stats.text_objects_removed, 0)
        self.assertIn(text, result)

    def _spawn_pair(self, delays="0.02,0.02", multi=True):
        da, db = delays.split(",")
        flag = ",87,1" if multi else ""
        a = obj(1268, 0, 0, groups="50", extra=f"51,51,62,1,63,{da}{flag}")
        b = obj(1268, 100, 0, groups="51", extra=f"51,50,62,1,63,{db}{flag}")
        deco_a = obj(500, 10, 10, no_touch=True, groups="50")
        deco_b = obj(500, 110, 10, no_touch=True, groups="51")
        return a, b, deco_a, deco_b

    def test_balanced_increases_delay_in_proven_decorative_spawn_cycle(self):
        pair = self._spawn_pair()
        cfg = OptimizerConfig(profile="balanced", deduplicate=False,
            optimize_decorative_spawn_loops=True, disable_decorative_spawn_loops=False,
            spawn_loop_delay_multiplier=3, spawn_loop_min_delay=0.08,
            spawn_loop_max_original_delay=0.05, remove_micro_details=False,
            remove_extreme_z_decorations=False, disable_glow=False,
            set_dont_fade=False, set_dont_enter=False, remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join(pair) + ";", cfg)
        self.assertEqual(stats.spawn_loop_components_detected, 1)
        self.assertEqual(stats.spawn_loop_delays_increased, 2)
        self.assertAlmostEqual(stats.spawn_delay_seconds_added, 0.12, places=4)
        self.assertIn("63,0.08", result)
        self.assertEqual(result.count("1,1268"), 2)

    def test_ultra_ldm_disables_multi_trigger_in_decorative_cycle(self):
        pair = self._spawn_pair()
        cfg = OptimizerConfig(profile="ultra_ldm", deduplicate=False,
            optimize_decorative_spawn_loops=True, disable_decorative_spawn_loops=True,
            remove_micro_details=False, remove_extreme_z_decorations=False,
            disable_glow=False, set_dont_fade=False, set_dont_enter=False,
            remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join(pair) + ";", cfg)
        self.assertEqual(stats.spawn_loop_multi_trigger_disabled, 2)
        self.assertEqual(result.count("1,1268"), 2)
        self.assertEqual(result.count("87,0"), 2)

    def test_spawn_cycle_with_hitbox_is_not_changed(self):
        spawn_a, spawn_b, deco_a, _ = self._spawn_pair()
        block = obj(1, 110, 10, groups="51")
        cfg = OptimizerConfig(profile="ultra_ldm", deduplicate=False,
            optimize_decorative_spawn_loops=True, disable_decorative_spawn_loops=True,
            remove_micro_details=False, remove_extreme_z_decorations=False,
            disable_glow=False, set_dont_fade=False, set_dont_enter=False,
            remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join([spawn_a, spawn_b, deco_a, block]) + ";", cfg)
        self.assertEqual(stats.spawn_loop_components_detected, 0)
        self.assertEqual(stats.spawn_loop_multi_trigger_disabled, 0)
        self.assertIn(spawn_a, result)
        self.assertIn(spawn_b, result)
        self.assertIn(block, result)

    def test_negative_spawn_delay_is_not_rewritten(self):
        pair = self._spawn_pair("-0.02,-0.02")
        cfg = OptimizerConfig(profile="balanced", deduplicate=False,
            optimize_decorative_spawn_loops=True, disable_decorative_spawn_loops=False,
            remove_micro_details=False, remove_extreme_z_decorations=False,
            disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join(pair) + ";", cfg)
        self.assertEqual(stats.spawn_loop_delays_increased, 0)
        self.assertIn("63,-0.02", result)

    def test_spawn_cycle_without_multi_trigger_is_not_repeated(self):
        pair = self._spawn_pair(multi=False)
        cfg = OptimizerConfig(profile="balanced", deduplicate=False,
            optimize_decorative_spawn_loops=True, disable_decorative_spawn_loops=False,
            remove_micro_details=False, remove_extreme_z_decorations=False,
            disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        result, stats = optimize_level("kA2,0;" + ";".join(pair) + ";", cfg)
        self.assertEqual(stats.spawn_loop_components_detected, 0)
        self.assertEqual(stats.spawn_loop_delays_increased, 0)
        self.assertIn("63,0.02", result)

    def test_report_shows_exact_object_reduction_and_avoids_fake_fps(self):
        stats = OptimizationStats(objects_before=100, objects_after=90,
            duplicates_removed=4, micro_details_removed=3, glow_flags_set=7,
            shader_triggers_removed=1, particle_objects_removed=2)
        output = io.StringIO()
        with redirect_stdout(output):
            print_optimization_report(stats)
        report = output.getvalue()
        self.assertIn("Duplicados eliminados", report)
        self.assertIn("Micro-decoración eliminada", report)
        self.assertIn("Objetos: 100 -> 90 | reducción neta: 10 (10.00%)", report)
        self.assertIn("no equivalen a una medición de CPU/GPU o FPS", report)


if __name__ == "__main__":
    unittest.main()
