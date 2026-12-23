from __future__ import annotations

import unittest

from optimize_level_render import OptimizerConfig, optimize_level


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


class RenderAdvancedOptimizerTests(unittest.TestCase):
    def test_default_mode_is_non_mutating(self) -> None:
        level = "kA2,0;" + obj(1, 10, 20, no_touch=True) + ";"
        changed, stats = optimize_level(level, OptimizerConfig())
        self.assertEqual(changed, level)
        self.assertEqual(stats.objects_before, stats.objects_after)

    def test_only_exact_no_touch_duplicates_are_removed(self) -> None:
        decoration = obj(1, 10, 20, no_touch=True, extra="6,0,32,1")
        hitbox = obj(1, 30, 40)
        level = f"kA2,0;{decoration};{decoration};{hitbox};{hitbox};"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.duplicates_removed, 1)
        self.assertEqual(changed.count(decoration), 1)
        self.assertEqual(changed.count(hitbox), 2)

    def test_micro_and_extreme_z_cleanup_needs_no_touch_and_no_groups(self) -> None:
        micro = obj(1, 1, 2, no_touch=True, extra="32,0.2")
        extreme = obj(2, 3, 4, no_touch=True, extra="24,5")
        hitbox_micro = obj(3, 5, 6, extra="32,0.1")
        grouped_micro = obj(4, 7, 8, no_touch=True, groups="42", extra="32,0.1")
        level = "kA2,0;" + ";".join((micro, extreme, hitbox_micro, grouped_micro)) + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.micro_details_removed, 1)
        self.assertEqual(stats.extreme_z_objects_removed, 1)
        self.assertIn(hitbox_micro, changed)
        self.assertIn(grouped_micro, changed)

    def test_visual_flags_are_limited_to_no_touch_decoration(self) -> None:
        decoration = obj(1, 10, 20, no_touch=True)
        gameplay = obj(2, 30, 40)
        changed, stats = optimize_level(
            f"kA2,0;{decoration};{gameplay};", OptimizerConfig(aggressive=True)
        )
        self.assertEqual((stats.glow_flags_set, stats.dont_fade_flags_set, stats.dont_enter_flags_set), (1, 1, 1))
        self.assertIn("96,1", changed)
        self.assertIn("64,1", changed)
        self.assertIn("67,1", changed)
        self.assertNotIn("121,1,96,1", gameplay)

    def test_move_group_unlinks_only_safe_members(self) -> None:
        trigger = obj(901, 500, 500, extra="51,42")
        members = [obj(1, i, 0, no_touch=True, groups="42") for i in range(151)]
        hitbox = obj(2, 999, 0, groups="42")
        level = "kA2,0;" + ";".join([trigger, *members, hitbox]) + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.move_triggers, 1)
        self.assertEqual(stats.group_memberships_removed, 151)
        self.assertIn("1,2,2,999,3,0,57,42", changed)

    def test_other_trigger_reference_protects_the_group(self) -> None:
        move = obj(901, 500, 500, extra="51,42")
        other = obj(1007, 600, 500, extra="51,42")
        decoration = obj(1, 20, 30, no_touch=True, groups="42")
        members = [obj(2, i, 0, groups="42") for i in range(151)]
        level = "kA2,0;" + ";".join([move, other, decoration, *members]) + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(stats.group_memberships_removed, 0)
        self.assertGreaterEqual(stats.groups_protected_by_other_triggers, 1)
        self.assertIn("57,42", changed)

    def test_ambiguous_records_are_preserved(self) -> None:
        malformed = "1,1,2,0,3,0,2,duplicate-key"
        level = "kA2,0;" + malformed + ";"
        changed, stats = optimize_level(level, OptimizerConfig(aggressive=True))
        self.assertEqual(changed, level)
        self.assertEqual(stats.undecodable_records_kept, 1)


if __name__ == "__main__":
    unittest.main()
