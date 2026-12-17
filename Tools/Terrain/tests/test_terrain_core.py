"""Tests für den Gelände-Rechenkern. Lauf (Engine-Python, kein unreal nötig):
"C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -m unittest discover -s Tools/Terrain/tests -v
"""
import math
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import terrain_core as tc  # noqa: E402


def box(name, center, half, rot=(0.0, 0.0, 0.0), kind=None):
    return dict(name=name, kind=kind or tc.classify(name), center=center, half=half, rot=rot)


def flat_grid(nx, ny, h=0.0, kind="ground"):
    return dict(origin=(0.0, 0.0), cell=100, nx=nx, ny=ny, h=[h] * (nx * ny), kind=[kind] * (nx * ny), locked=set(), arena=set())


class ClassifyTest(unittest.TestCase):
    def test_classify(self):
        self.assertEqual(tc.classify("EliteLedge_Rim3"), "wall")
        self.assertEqual(tc.classify("EliteLedge2"), "ground")
        self.assertEqual(tc.classify("Ledge_Ramp"), "path")
        self.assertEqual(tc.classify("Bound_Sea"), "bound")
        self.assertEqual(tc.classify("ShallowWater"), "sea")
        self.assertEqual(tc.classify("Thicket12"), "keep")
        with self.assertRaises(ValueError):
            tc.classify("Foo")


class TopZTest(unittest.TestCase):
    def test_top_z_flat(self):
        b = box("Beach", (0.0, 0.0, 0.0), (500.0, 500.0, 50.0))
        self.assertAlmostEqual(tc.top_z(b, 100.0, -200.0), 50.0, places=3)
        self.assertIsNone(tc.top_z(b, 600.0, 0.0))

    def test_top_z_pitched(self):
        b = box("Ramp", (0.0, 0.0, 0.0), (500.0, 100.0, 50.0), rot=(20.0, 0.0, 0.0))
        self.assertAlmostEqual(tc.top_z(b, 0.0, 0.0), 50.0 / math.cos(math.radians(20.0)), delta=1.0)
        rise = tc.top_z(b, 200.0, 0.0) - tc.top_z(b, 100.0, 0.0)
        self.assertAlmostEqual(rise, 100.0 * math.tan(math.radians(20.0)), delta=1.0)

    def test_top_z_yawed(self):
        b = box("Beach", (0.0, 0.0, 0.0), (500.0, 50.0, 50.0), rot=(0.0, 90.0, 0.0))
        self.assertIsNotNone(tc.top_z(b, 0.0, 400.0))
        self.assertIsNone(tc.top_z(b, 400.0, 0.0))


class GridTest(unittest.TestCase):
    def test_grid_resolution(self):
        g = tc.make_grid([box("Beach", (0.0, 0.0, 0.0), (3000.0, 1200.0, 50.0))], [], margin_cm=1000)
        self.assertEqual((g["nx"] - 1) % 63, 0)
        self.assertEqual((g["ny"] - 1) % 63, 0)
        self.assertLessEqual(g["origin"][0], -4000.0)
        self.assertGreaterEqual(g["origin"][0] + (g["nx"] - 1) * 100, 4000.0)

    def test_rasterize_kinds(self):
        boxes = [box("Beach", (0.0, 0.0, -50.0), (2000.0, 2000.0, 50.0)),
                 box("Cliff_Left", (0.0, 1500.0, 500.0), (2000.0, 200.0, 500.0)),
                 box("ArenaFloor", (-1000.0, -1000.0, -50.0), (300.0, 300.0, 50.0))]
        g = tc.make_grid(boxes, [], margin_cm=500)
        tc.rasterize(g, boxes)
        i = tc.index_at(g, 0.0, 0.0)
        self.assertEqual(g["kind"][i], "ground")
        self.assertAlmostEqual(g["h"][i], 0.0, places=3)
        j = tc.index_at(g, 0.0, 1500.0)
        self.assertEqual(g["kind"][j], "wall")
        self.assertAlmostEqual(g["h"][j], 1000.0, places=3)
        self.assertIn(tc.index_at(g, -1000.0, -1000.0), g["arena"])
        self.assertIn(tc.index_at(g, -1000.0, -1000.0), g["locked"])
        self.assertEqual(g["kind"][tc.index_at(g, 2400.0, 0.0)], "outside")

    def test_bound_does_not_raise_terrain(self):
        # Grenzen sind nur unsichtbare Wände: Boden darunter bleibt Boden
        boxes = [box("Beach", (0.0, 0.0, -50.0), (2000.0, 2000.0, 50.0)),
                 box("Bound_Sea", (0.0, 0.0, 1500.0), (2000.0, 150.0, 1500.0))]
        g = tc.make_grid(boxes, [], margin_cm=500)
        tc.rasterize(g, boxes)
        i = tc.index_at(g, 0.0, 0.0)
        self.assertEqual(g["kind"][i], "ground")
        self.assertAlmostEqual(g["h"][i], 0.0, places=3)

    def test_fill_outside(self):
        g = flat_grid(64, 1, h=500.0)
        for i in range(10, 64):
            g["kind"][i] = "outside"
            g["h"][i] = 0.0
        tc.fill_outside(g, edge_z=-300.0, falloff_cm=2000)
        self.assertAlmostEqual(g["h"][10], 500.0, delta=60.0)
        self.assertAlmostEqual(g["h"][63], -300.0, delta=1.0)
        self.assertTrue(all(g["h"][i] >= g["h"][i + 1] - 1e-6 for i in range(10, 63)))

    def test_fill_outside_by_kind(self):
        # links Meer, rechts Wand: Außen am Meer fällt ab, Außen an der Wand steigt zum Hügel
        g = flat_grid(127, 1, h=0.0, kind="outside")
        g["kind"][40], g["h"][40] = "sea", -60.0
        g["kind"][86], g["h"][86] = "wall", 800.0
        tc.fill_outside(g, edge_z=1500.0, falloff_cm=2000, edge_by_kind={"sea": -430.0})
        self.assertAlmostEqual(g["h"][0], -430.0, delta=1.0)
        self.assertAlmostEqual(g["h"][126], 1500.0, delta=1.0)


class SmoothTest(unittest.TestCase):
    def test_step_stays_steep(self):
        g = flat_grid(20, 5)
        for y in range(5):
            for x in range(10, 20):
                g["h"][y * 20 + x] = 200.0
        tc.smooth(g, [])
        self.assertGreater(tc.slope_deg(g, 2 * 20 + 10), 55.0)

    def test_ramp_smooths(self):
        g = flat_grid(30, 5)
        for y in range(5):
            for x in range(30):
                g["h"][y * 30 + x] = max(0.0, min(200.0, (x - 10) * 20.0))
        tc.smooth(g, [])
        row = [g["h"][2 * 30 + x] for x in range(30)]
        self.assertTrue(all(row[x] <= row[x + 1] + 1e-6 for x in range(29)))
        self.assertTrue(all(tc.slope_deg(g, 2 * 30 + x) < 15.0 for x in range(1, 29)))

    def test_locks_flat(self):
        g = flat_grid(40, 40)
        tc.add_noise(g, [], seed=3)
        before = list(g["h"])
        locks = [(2000.0, 2000.0, 400.0)]
        tc.smooth(g, locks)
        tc.add_noise(g, locks, seed=7)
        for i in tc.lock_cells(g, locks):
            self.assertEqual(g["h"][i], before[i])

    def test_wall_untouched(self):
        g = flat_grid(20, 20)
        for i in range(20 * 20):
            if i % 20 >= 15:
                g["kind"][i] = "wall"
                g["h"][i] = 800.0
        tc.smooth(g, [])
        walls = [i for i in range(400) if g["kind"][i] == "wall"]
        self.assertTrue(all(g["h"][i] == 800.0 for i in walls))
        tc.add_noise(g, [], seed=1)
        self.assertTrue(all(800.0 <= g["h"][i] <= 1100.0 for i in walls))

    def test_noise_deterministic(self):
        a, b = flat_grid(30, 30), flat_grid(30, 30)
        tc.add_noise(a, [], seed=5)
        tc.add_noise(b, [], seed=5)
        self.assertEqual(a["h"], b["h"])
        self.assertTrue(any(abs(v) > 1.0 for v in a["h"]))
        self.assertTrue(all(abs(v) <= 30.0 + 1e-6 for v in a["h"]))

    def test_path_no_noise(self):
        g = flat_grid(30, 30, kind="path")
        tc.add_noise(g, [], seed=5)
        self.assertTrue(all(v == 0.0 for v in g["h"]))


class WeightsTest(unittest.TestCase):
    def test_weights_sum(self):
        g = flat_grid(20, 20, h=100.0)
        for i in range(20):
            g["kind"][i], g["h"][i] = "sea", 60.0  # Uferzeile im Wasser
        g["kind"][399] = "wall"
        g["h"][399] = 900.0
        g["kind"][200] = "path"
        w = tc.paint_weights(g, "bay", water_z=10.0, seed=1)
        self.assertEqual(set(w), set(tc.LAYERS))
        for i in range(400):
            self.assertEqual(sum(w[l][i] for l in tc.LAYERS), 255)
        self.assertGreater(w["WetSand"][0], 0)
        self.assertEqual(w["Rock"][399], 255)
        self.assertEqual(w["Path"][200], 255)
        self.assertGreater(w["Path"][201], 0)

    def test_wet_sand_only_near_water(self):
        # Strand liegt knapp über dem Wasser; nass nur als Streifen an der Wasserlinie
        g = flat_grid(40, 3, h=0.0)
        for y in range(3):
            g["kind"][y * 40], g["h"][y * 40] = "sea", -60.0
        w = tc.paint_weights(g, "bay", water_z=-30.0, seed=1)
        self.assertEqual(w["WetSand"][40 + 3], 255)
        self.assertEqual(w["Sand"][40 + 20], 255)

    def test_weights_biomes(self):
        g = flat_grid(20, 20)
        g["arena"] = {0}
        self.assertEqual(tc.paint_weights(g, "jungle", None, 1)["Grass"][0], 255)
        self.assertGreater(sum(tc.paint_weights(g, "jungle", None, 1)["ForestFloor"]), 0)
        m = tc.paint_weights(g, "mountain", None, 1)
        self.assertGreater(sum(m["Rock"]), sum(m["Path"]))
        self.assertGreater(sum(m["Path"]), 0)


class LowWallTest(unittest.TestCase):
    def test_low_walls(self):
        boxes = [box("Terrace", (0.0, 0.0, -50.0), (2000.0, 2000.0, 50.0)),
                 box("Rim_1_L", (0.0, 500.0, 100.0), (1000.0, 100.0, 100.0)),
                 box("Massif_L", (0.0, -1000.0, 1000.0), (1000.0, 200.0, 1000.0))]
        g = tc.make_grid(boxes, [], margin_cm=500)
        tc.rasterize(g, boxes)
        self.assertEqual(tc.low_walls(g, boxes), ["Rim_1_L"])


def _load(map_name):
    import json
    p = os.path.join(os.path.dirname(__file__), "..", "graybox_%s.json" % map_name)
    with open(p, encoding="utf-8") as f:
        return json.load(f)


def _edge_outside_heights(grid):
    nx, ny = grid["nx"], grid["ny"]
    return [grid["h"][i] for i in range(nx * ny)
            if (i % nx in (0, nx - 1) or i // nx in (0, ny - 1)) and grid["kind"][i] == "outside"]


class HillTest(unittest.TestCase):
    def test_hill_covers_bound_tops(self):
        # Dschungel hat keine wall-Boxen, nur 30 m hohe Bound_-Boxen: der Außenring muss darüber liegen.
        grid, _, _ = tc.generate(_load("L_Jungle"), seed=1)
        self.assertGreaterEqual(min(_edge_outside_heights(grid)), 3000.0 + tc.HILL_ABOVE_WALLS_CM - 160.0)


class FrameTest(unittest.TestCase):
    """Ein vorhandenes Landscape gibt den Rahmen vor, damit Layout-Änderungen kein Neuanlegen erzwingen."""

    @classmethod
    def setUpClass(cls):
        cls.data = _load("L_Bay")
        cls.base, _, _ = tc.generate(cls.data, seed=1)

    def test_frame_is_kept(self):
        ox, oy = self.base["origin"]
        frame = dict(origin=(ox - 1000.0, oy - 1000.0), nx=self.base["nx"] + 63, ny=self.base["ny"] + 63)
        grid, weights, _ = tc.generate(self.data, seed=1, frame=frame)
        self.assertEqual(grid["origin"], frame["origin"])
        self.assertEqual((grid["nx"], grid["ny"]), (frame["nx"], frame["ny"]))
        self.assertEqual(len(weights["Sand"]), frame["nx"] * frame["ny"])
        for a in self.data["anchors"]:
            if a["ground_offset"] is not None:
                self.assertAlmostEqual(tc.sample_height(grid, a["x"], a["y"]), a["z"] - a["ground_offset"], delta=2.0, msg=a["name"])

    def test_frame_too_small_raises(self):
        ox, oy = self.base["origin"]
        frame = dict(origin=(ox + 20000.0, oy), nx=self.base["nx"], ny=self.base["ny"])
        with self.assertRaises(ValueError):
            tc.generate(self.data, seed=1, frame=frame)


class SeaShapeTest(unittest.TestCase):
    def test_depth_profile(self):
        # Land in Spalte 0, Meer ab Spalte 1; Wasserspiegel 0.
        g = flat_grid(40, 3, h=-30.0, kind="sea")
        for y in range(3):
            g["kind"][y * 40] = "ground"
            g["h"][y * 40] = 10.0
        tc.shape_sea(g, water_z=0.0)
        depth = lambda x: -g["h"][40 + x]
        self.assertLess(depth(1), 15.0)
        self.assertAlmostEqual(depth(1 + int(tc.WADE_CM // 100)), tc.WADE_DEPTH_CM, delta=1.0)
        self.assertGreater(depth(30), 350.0)
        self.assertTrue(all(depth(x) <= depth(x + 1) for x in range(1, 39)))


class GenerateTest(unittest.TestCase):
    """Gesamtlauf auf der echten Graybox der Bucht."""

    @classmethod
    def setUpClass(cls):
        import json
        p = os.path.join(os.path.dirname(__file__), "..", "graybox_L_Bay.json")
        with open(p, encoding="utf-8") as f:
            cls.data = json.load(f)
        cls.grid, cls.weights, cls.low = tc.generate(cls.data, seed=1)

    def test_anchors_on_graybox_height(self):
        for a in self.data["anchors"]:
            if a["ground_offset"] is None:
                continue
            h = tc.sample_height(self.grid, a["x"], a["y"])
            self.assertAlmostEqual(h, a["z"] - a["ground_offset"], delta=2.0, msg=a["name"])

    def test_shape(self):
        g = self.grid
        self.assertEqual((g["nx"] - 1) % 63, 0)
        self.assertEqual(len(self.weights["Sand"]), g["nx"] * g["ny"])
        self.assertIn("ground", g["kind"])
        self.assertIn("wall", g["kind"])

    def test_beach_slopes_into_water(self):
        # Strand läuft ohne Sandinseln ins Wasser: am Ufer knapp über Wasser, landeinwärts steigend.
        for y in (-3000.0, 0.0, 3000.0):
            hs = [tc.sample_height(self.grid, x, y) for x in range(-4000, -3300, 100)]
            self.assertLess(hs[0], self.data["water_z"] + 15.0, msg=y)
            self.assertTrue(all(a <= b + 5.0 for a, b in zip(hs, hs[1:])), msg=(y, [round(h) for h in hs]))  # Rippel < 5 cm, keine Sandinseln

    def test_sea_wall_at_wading_limit(self):
        wall = [b for b in self.data["boxes"] if b["name"] == "Bound_Sea"][0]
        x0, _, x1, _ = tc._xy_bounds(wall)
        inner = tc.sample_height(self.grid, x1, 0.0)
        outer = tc.sample_height(self.grid, x0 - 200.0, 0.0)
        self.assertLessEqual(self.data["water_z"] - inner, tc.WADE_DEPTH_CM + 5.0)
        self.assertGreater(self.data["water_z"] - outer, tc.WADE_DEPTH_CM + 20.0)

    def test_sea_side_is_low(self):
        sea = [i for i, k in enumerate(self.grid["kind"]) if k == "sea"]
        self.assertTrue(sea)
        self.assertTrue(all(self.grid["h"][i] < self.data["water_z"] for i in sea))


if __name__ == "__main__":
    unittest.main()
