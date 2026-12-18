"""Tests für den Dressing-Rechenkern. Lauf (Engine-Python):
"C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -m unittest discover -s Tools/Dressing/tests
"""
import json
import math
import os
import sys
import unittest

HERE = os.path.dirname(__file__)
sys.path.insert(0, os.path.join(HERE, ".."))
sys.path.insert(0, os.path.join(HERE, "..", "..", "Terrain"))
import dress_core as dc  # noqa: E402


def _bay():
    with open(os.path.join(HERE, "..", "..", "Terrain", "graybox_L_Bay.json"), encoding="utf-8") as f:
        return json.load(f)


def _box(name, center, half, yaw=0.0):
    return dict(name=name, kind="keep", center=center, half=half, rot=(0.0, yaw, 0.0))


class PlanTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = _bay()
        cls.plan = dc.plan_map(cls.data, seed=1)

    def test_deterministic(self):
        self.assertEqual(self.plan, dc.plan_map(self.data, seed=1))

    def test_every_keep_box_has_a_decision(self):
        keep = {b["name"] for b in self.data["boxes"] if b["kind"] == "keep"}
        decided = set(self.plan["hide"]) | set(self.plan["remove"])
        self.assertEqual(keep, decided)

    def test_items_name_their_source(self):
        keep = {b["name"] for b in self.data["boxes"] if b["kind"] == "keep"}
        self.assertTrue(self.plan["items"])
        for it in self.plan["items"]:
            self.assertIn(it["source"], keep)
            self.assertIn(it["mesh"], dc.MESHES)


class PalmTest(unittest.TestCase):
    def test_palm_height_matches_box(self):
        b = _box("Palm_0", (0.0, 0.0, 500.0), (75.0, 75.0, 500.0))
        items = dc.plan_box(b, seed=1)
        self.assertEqual(len([i for i in items if i["mesh"].startswith("Palm")]), 1)
        palm = [i for i in items if i["mesh"].startswith("Palm")][0]
        h = dc.MESHES[palm["mesh"]]["size"][2] * palm["scale"][2]
        self.assertGreater(h, 1000.0 * 0.8)
        self.assertLess(h, 1000.0 * 1.25)
        self.assertEqual((palm["x"], palm["y"]), (0.0, 0.0))


class BandTest(unittest.TestCase):
    def test_band_stays_inside_box(self):
        b = _box("JungleEdge_A", (5500.0, -2350.0, 1100.0), (7650.0, 500.0, 1100.0), yaw=90.0)
        items = dc.plan_box(b, seed=3)
        palms = [i for i in items if i["mesh"].startswith("Palm")]
        self.assertGreater(len(palms), 40)
        for it in items:
            self.assertLessEqual(abs(it["x"] - 5500.0), 500.0 + 1.0)
            self.assertLessEqual(abs(it["y"] + 2350.0), 7650.0 + 1.0)


class GateTest(unittest.TestCase):
    def test_post_is_stacked_to_box_height(self):
        b = _box("Gate_ToJungle_PostL", (5150.0, 6600.0, 300.0), (75.0, 75.0, 300.0))
        items = dc.plan_box(b, seed=1)
        self.assertGreaterEqual(len(items), 4)
        tops = [it["z_rel"] + dc.MESHES[it["mesh"]]["size"][2] * it["scale"][2] for it in items]
        self.assertAlmostEqual(max(tops), 600.0, delta=60.0)


class RemoveTest(unittest.TestCase):
    def test_wreck_mast_and_crates_are_removed(self):
        plan = dc.plan_map(_bay(), seed=1)
        self.assertIn("Wreck_Mast", plan["remove"])
        self.assertIn("Wreck_Crate_0", plan["remove"])
        self.assertIn("Wreck_Hull", plan["hide"])


def _jungle():
    with open(os.path.join(HERE, "..", "..", "Terrain", "graybox_L_Jungle.json"), encoding="utf-8") as f:
        return json.load(f)


class JunglePlanTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = _jungle()
        cls.plan = dc.plan_map(cls.data, seed=1)

    def test_every_keep_box_has_a_decision(self):
        keep = {b["name"] for b in self.data["boxes"] if b["kind"] == "keep"}
        self.assertEqual(keep, set(self.plan["hide"]) | set(self.plan["remove"]))

    def test_every_keep_box_gets_meshes(self):
        dressed = {it["source"] for it in self.plan["items"]}
        keep = {b["name"] for b in self.data["boxes"] if b["kind"] == "keep"}
        self.assertEqual(keep, dressed)

    def test_only_thicket_goes_to_foliage(self):
        for it in self.plan["items"]:
            self.assertEqual(it.get("foliage", False), it["source"].startswith("Thicket"), it["source"])


class ThicketTest(unittest.TestCase):
    def test_thicket_is_dense_and_inside_box(self):
        b = _box("Thicket_5", (0.0, 7000.0, 900.0), (1000.0, 1000.0, 900.0))
        items = dc.plan_box(b, seed=1)
        palms = [i for i in items if i["mesh"].startswith("Palm")]
        self.assertGreaterEqual(len(palms), 3)
        self.assertGreaterEqual(len(items) - len(palms), 8)
        for it in items:
            self.assertTrue(it["foliage"])
            self.assertLessEqual(abs(it["x"]), 1000.0)
            self.assertLessEqual(abs(it["y"] - 7000.0), 1000.0)


class RuinTest(unittest.TestCase):
    def test_ruin_wall_is_broken_and_below_box_top(self):
        b = _box("Ruin_0", (16000.0, -3800.0, 250.0), (300.0, 100.0, 250.0), yaw=20.0)
        stones = [i for i in dc.plan_box(b, seed=1) if i["mesh"] == "Stone"]
        self.assertGreaterEqual(len(stones), 8)
        tops = [it["z_rel"] + dc.MESHES["Stone"]["size"][2] * it["scale"][2] for it in stones]
        self.assertLessEqual(max(tops), 500.0 + 1.0)
        self.assertGreater(max(tops), 300.0)
        # gebrochene Krone: nicht alle Säulen gleich hoch
        self.assertGreater(len({round(t) for t in tops}), 2)


class ViewRuinTest(unittest.TestCase):
    def test_platform_tiles_cover_top_relative_to_box(self):
        b = _box("ViewRuin_Platform", (19000.0, 11000.0, 150.0), (1000.0, 800.0, 150.0))
        items = dc.plan_box(b, seed=1)
        self.assertGreaterEqual(len(items), 40)
        for it in items:
            self.assertIn("z_src", it)
            top = it["z_src"] + dc.MESHES[it["mesh"]]["size"][2] * it["scale"][2]
            self.assertAlmostEqual(top, 150.0, delta=1.0)
            self.assertLessEqual(abs(it["x"] - 19000.0), 1000.0)

    def test_ramp_tiles_follow_pitch(self):
        b = dict(name="ViewRuin_Ramp", kind="keep", center=(0.0, 0.0, 100.0), half=(1000.0, 300.0, 50.0),
                 rot=(10.0, 0.0, 0.0))
        items = dc.plan_box(b, seed=1)
        for it in items:
            self.assertAlmostEqual(it["pitch"], 10.0)
        lo = min(items, key=lambda i: i["x"])
        hi = max(items, key=lambda i: i["x"])
        self.assertGreater(hi["z_src"], lo["z_src"] + 200.0)


if __name__ == "__main__":
    unittest.main()
