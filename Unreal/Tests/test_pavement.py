"""Preserve pavement placement and the atlas prints across street kit exports."""
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from models import glb, street_modules
from streetscape import additions


class PavementTest(unittest.TestCase):
    def test_loads_stay_inside_original_bounds(self):
        modules = street_modules(ROOT/'Data/Art/Blender')
        for _, name, arrays in additions(b'', modules):
            if name not in ('Builders', 'FruitCart'):
                continue
            with self.subTest(name=name):
                original = modules[name][0]
                self.assertTrue(arrays[0].startswith(original))
                self.assertGreater(len(arrays[0]), len(original))
                def bounds(xyz):
                    return [(min(axis), max(axis)) for axis in zip(*struct.iter_unpack('<3f', xyz))]
                self.assertEqual(bounds(arrays[0]), bounds(original))

    def test_district_fittings(self):
        modules = street_modules(ROOT/'Data/Art/Blender')
        assets = {model: arrays for model, _, arrays in additions(b'', modules)}
        # G15 pavement fitting depends on the entire bounding box. Flowers
        # and metalwork must not move the posts or obstruct a walking lane.
        for model, limits in ((558, (2.35, 1.57, .52)), (559, (2.29, 1.29, .26))):
            axes = zip(*struct.iter_unpack('<3f', assets[model][0]))
            for axis, lo, hi in zip(axes, (-limits[0], 0, -limits[2]), limits):
                self.assertAlmostEqual(min(axis), lo, places=5)
                self.assertAlmostEqual(max(axis), hi, places=5)
        for model in range(611, 621):
            with self.subTest(model=model):
                xyz, _, paint, uv, _, tris, _, _ = assets[model]
                x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                self.assertLessEqual(max(map(abs, x)), 2.25)
                self.assertGreaterEqual(min(y), -.021)
                self.assertLessEqual(max(y), 2.51)
                self.assertGreater(min(z), -1.14)
                self.assertTrue(-.001 <= max(z) <= .031)
                self.assertLessEqual(len(tris)//12, 320)
                self.assertEqual(set(struct.iter_unpack('<2f', uv)), {(-2., 0.)})
                self.assertNotEqual(paint, assets[model + (1 if model % 2 else -1)][2])

    def test_street_kit(self):
        # City::dressStreets uses the exported bounds to accept or reject a
        # location. Check both ends so an off-centre origin cannot slip through.
        for name, footprint, prints in (
            ('Builders', (-1.2, 1.18, -.447, .452), [5]),
            ('Bicycle', (-.915, .915, -.305766, .309488), []),
            ('BenchPot', (-.97, 1.78, -.366502, .420659), []),
            ('FruitCart', (-1.165911, 1.32, -.545, .778436), [1]),
            ('NoticeBin', (-.91, .97, -.273223, .273223), [8, 9, 9, 10, 10, 11]),
            ('Pole', (-.88, .88, -.441619, .441619), [11, 11]),
        ):
            with self.subTest(name=name):
                mesh = glb(ROOT/'Data/Art/Blender'/f'{name}.glb', workshop=True)
                x, _, z = zip(*struct.iter_unpack('<3f', mesh[0]))
                for actual, expected in zip((min(x), max(x), min(z), max(z)), footprint):
                    self.assertAlmostEqual(actual, expected, delta=1e-6)
                cells = []
                for finish, (u, v) in zip(mesh[2][3::4], struct.iter_unpack('<2f', mesh[3])):
                    self.assertEqual(u >= 0, finish == 77)
                    if finish == 77:
                        cells.append(int(4*u) + 4*int(4*v))
                self.assertEqual(sorted(cells), sorted(prints*4))


if __name__ == '__main__':
    unittest.main()
