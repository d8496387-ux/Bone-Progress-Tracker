from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from core.game_data import SHADER_TRIGGER_IDS
from core.optimizer import OptimizerConfig, optimize_level
from main import load_config


def obj(object_id: int, x: float, y: float, *, no_touch: bool = False,
        groups: str = "", extra: str = "") -> str:
    values = ["1", str(object_id), "2", str(x), "3", str(y)]
    if no_touch:
        values += ["121", "1"]
    if groups:
        values += ["57", groups]
    if extra:
        values += extra.split(",")
    return ",".join(values)


class ConfigProfileTests(unittest.TestCase):
    def test_all_profiles_load_from_config(self):
        config_path = Path(__file__).parents[1] / "config.json"
        for profile in ("safe", "balanced", "ultra_ldm", "potato"):
            config = load_config(config_path, profile, {})
            self.assertEqual(config.profile, profile)
        self.assertEqual(load_config(config_path, "balanced", {}).max_group_objects, 100)

    def test_custom_overrides_and_validation(self):
        config_path = Path(__file__).parents[1] / "config.json"
        config = load_config(config_path, "balanced", {"dedup_tolerance": 1.25, "max_group_objects": 80})
        self.assertEqual(config.dedup_tolerance, 1.25)
        self.assertEqual(config.max_group_objects, 80)
        with self.assertRaises(ValueError):
            load_config(config_path, "balanced", {"deco_density": 1.5})


class AdvancedPassTests(unittest.TestCase):
    def test_tolerance_dedup_only_removes_safe_decorations(self):
        a = obj(500, 100, 100, no_touch=True, extra="32,1")
        b = obj(500, 100.3, 100.3, no_touch=True, extra="32,1")
        solid = obj(1, 100, 100, extra="32,1")
        level = f"kA2,0;{a};{b};{solid};"
        config = OptimizerConfig(profile="balanced", deduplicate=True, dedup_tolerance=0.5,
                                 remove_micro_details=False, remove_extreme_z_decorations=False,
                                 disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        optimized, stats = optimize_level(level, config)
        self.assertEqual(stats.duplicates_removed, 1)
        self.assertEqual(optimized.count(solid), 1)
        self.assertIn(a, optimized)

    def test_correct_shader_trigger_ids_are_removed(self):
        shader = [obj(shader_id, 200, 100) for shader_id in sorted(SHADER_TRIGGER_IDS)]
        gameplay = obj(901, 300, 100, extra="51,22")
        level = "kA2,0;" + ";".join(shader + [gameplay]) + ";"
        config = OptimizerConfig(profile="ultra_ldm", remove_shaders=True, remove_particles=False,
                                 remove_redundant_triggers=False, disable_glow=False,
                                 set_dont_fade=False, set_dont_enter=False, remove_auto_particles=False)
        optimized, stats = optimize_level(level, config)
        self.assertEqual(stats.shader_triggers_removed, len(SHADER_TRIGGER_IDS))
        self.assertIn(gameplay, optimized)
        self.assertFalse(any(f"1,{shader_id}," in optimized for shader_id in SHADER_TRIGGER_IDS))

    def test_custom_particle_emitter_removed_not_arbitrary_2xxx_objects(self):
        particle = obj(2065, 10, 10)
        art = obj(2070, 20, 20)
        config = OptimizerConfig(profile="ultra_ldm", remove_particles=True, remove_shaders=False,
                                 disable_glow=False, set_dont_fade=False, set_dont_enter=False,
                                 remove_auto_particles=False)
        optimized, stats = optimize_level(f"kA2,0;{particle};{art};", config)
        self.assertEqual(stats.particle_objects_removed, 1)
        self.assertNotIn(particle, optimized)
        self.assertIn(art, optimized)

    def test_no_effects_uses_property_116_not_rotation_speed_97(self):
        deco = obj(500, 10, 20, no_touch=True)
        rotating = obj(2, 30, 40, no_touch=True, extra="97,12")
        config = OptimizerConfig(profile="balanced", deduplicate=False, remove_micro_details=False,
                                 remove_extreme_z_decorations=False, disable_glow=False,
                                 set_dont_fade=False, remove_auto_particles=True)
        optimized, _ = optimize_level(f"kA2,0;{deco};{rotating};", config)
        self.assertIn("116,1", optimized)
        self.assertIn("97,12", optimized)
        self.assertNotIn("97,12,116,1", optimized)

    def test_invisible_alpha_group_removes_only_no_touch_member(self):
        alpha = obj(1007, 0, 0, extra="10,0,35,0,51,44")
        hidden_deco = obj(500, 100, 20, no_touch=True, groups="44")
        gameplay = obj(1, 110, 20, groups="44")
        config = OptimizerConfig(profile="safe", deduplicate=False, remove_invisible=True,
                                 disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        optimized, stats = optimize_level(f"kA2,0;{alpha};{hidden_deco};{gameplay};", config)
        self.assertEqual(stats.invisible_objects_removed, 1)
        self.assertNotIn(hidden_deco, optimized)
        self.assertIn(gameplay, optimized)

    def test_invisible_group_with_move_trigger_is_preserved(self):
        alpha = obj(1007, 0, 0, extra="10,0,35,0,51,44")
        move = obj(901, 5, 0, extra="51,44")
        hidden_deco = obj(500, 100, 20, no_touch=True, groups="44")
        config = OptimizerConfig(profile="safe", deduplicate=False, remove_invisible=True,
                                 disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        optimized, stats = optimize_level(f"kA2,0;{alpha};{move};{hidden_deco};", config)
        self.assertEqual(stats.invisible_objects_removed, 0)
        self.assertIn(hidden_deco, optimized)

    def test_out_of_bounds_only_removes_static_no_touch_objects(self):
        outside = obj(500, 50, -250, no_touch=True)
        grouped = obj(500, 50, 3500, no_touch=True, groups="5")
        solid = obj(1, 60, 3500)
        config = OptimizerConfig(profile="balanced", deduplicate=False, remove_out_of_bounds=True,
                                 remove_micro_details=False, remove_extreme_z_decorations=False,
                                 disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        optimized, stats = optimize_level(f"kA2,0;{outside};{grouped};{solid};", config)
        self.assertEqual(stats.out_of_bounds_removed, 1)
        self.assertNotIn(outside, optimized)
        self.assertIn(grouped, optimized)
        self.assertIn(solid, optimized)

    def test_redundant_instant_triggers_keep_last_exact_effect(self):
        first = obj(899, 100, 0, extra="7,255,8,0,9,0,10,0,23,3")
        second = obj(899, 100, 15, extra="7,255,8,0,9,0,10,0,23,3")
        config = OptimizerConfig(profile="balanced", deduplicate=False, remove_redundant_triggers=True,
                                 disable_glow=False, set_dont_fade=False, remove_auto_particles=False)
        optimized, stats = optimize_level(f"kA2,0;{first};{second};", config)
        self.assertEqual(stats.redundant_triggers_removed, 1)
        self.assertNotIn(first, optimized)
        self.assertIn(second, optimized)

    def test_ultra_ldm_keeps_half_of_static_decor_deterministically(self):
        decorations = [obj(500, i * 10, 100, no_touch=True, extra="32,1") for i in range(10)]
        config = OptimizerConfig(profile="ultra_ldm", deduplicate=False, deco_density=0.5,
                                 remove_micro_details=False, remove_extreme_z_decorations=False,
                                 disable_glow=False, set_dont_fade=False, set_dont_enter=False,
                                 remove_auto_particles=False)
        first, stats = optimize_level("kA2,0;" + ";".join(decorations) + ";", config)
        second, _ = optimize_level("kA2,0;" + ";".join(decorations) + ";", config)
        self.assertEqual(first, second)
        self.assertEqual(stats.density_objects_removed, 5)

    def test_potato_removes_no_touch_decor_but_keeps_hitbox_and_portals(self):
        decor = obj(500, 10, 20, no_touch=True)
        block = obj(1, 30, 40)
        portal = obj(12, 50, 60, no_touch=True)
        config = OptimizerConfig(profile="potato", potato_layout=True, deduplicate=False,
                                 remove_shaders=False, remove_particles=False,
                                 disable_glow=False, set_dont_fade=False, set_dont_enter=False,
                                 remove_auto_particles=False)
        optimized, stats = optimize_level(f"kA2,0;{decor};{block};{portal};", config)
        self.assertEqual(stats.potato_decorations_removed, 1)
        self.assertNotIn(decor, optimized)
        self.assertIn(block, optimized)
        self.assertIn(portal, optimized)


if __name__ == "__main__":
    unittest.main()
