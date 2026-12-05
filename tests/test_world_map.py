"""Checks the generated gameplay world (tools/build_world.py): map shape, VRAM and palette
budget, walkable points of interest, and that the committed res/maps files are up to date."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))

try:
    import build_world as bw  # noqa: E402
except ImportError as e:  # Pillow missing: the generator cannot run
    raise unittest.SkipTest(f"build_world needs Pillow: {e}")


class WorldMap(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.world = bw.build()  # also validates object ground and POI reachability

    def test_map_is_32x32_with_deep_sea_border(self):
        t = self.world["terrain"]
        self.assertEqual((len(t), len(t[0])), (bw.H, bw.W))
        for i in range(bw.W):
            self.assertEqual({t[0][i], t[bw.H - 1][i], t[i][0], t[i][bw.W - 1]}, {"~"})

    def test_fits_vram_and_palette_budget(self):
        w = self.world
        self.assertLessEqual(len(w["tiles"]), bw.MAX_TILES)
        self.assertLessEqual(bw.tile_base() + len(w["tiles"]), 256)
        for _, attrs, _ in w["quads"]:
            for a in attrs:
                self.assertIn(a - bw.BG_FIRST_PALETTE, range(bw.MAX_PALETTES))

    def test_spawn_is_not_solid_and_deep_water_is(self):
        flags, t = self.world["flags"], self.world["terrain"]
        sx, sy = bw.POI["spawn"]
        self.assertEqual(flags[sy][sx] & bw.F_SOLID, 0)
        self.assertTrue(all(flags[y][x] & bw.F_SOLID for y in range(bw.H) for x in range(bw.W) if t[y][x] == "~"))

    def test_generated_files_are_current(self):
        for path, text in bw.render_outputs(self.world).items():
            self.assertEqual(path.read_text(), text, f"{path.name} is stale: run python tools/build_world.py")


if __name__ == "__main__":
    unittest.main()
