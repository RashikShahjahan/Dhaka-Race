"""Guard tree collision, crown shading and wind anchors on exported meshes."""
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from models import SPECIES, glb


class CanopyTest(unittest.TestCase):
    def test_trunk_footprints(self):
        # City::loadData measures the bottom 8% against the full crown.
        # Models 17 and 18 supply footprints for all planted species.
        for name, expected in (
            ('RainTree', (-.04715417, .05462302, .03564686, .05351444)),
            ('Palm', (-.08314308, .02604797, .01824487, .03003965)),
        ):
            mesh = glb(ROOT/'Data/Art/Blender'/f'{name}0.glb', workshop=True)
            points = list(struct.iter_unpack('<3f', mesh[0]))
            top = max(y for x,y,z in points)
            self.assertEqual(min(y for x,y,z in points), 0)
            footprint = []
            for axis in (0, 2):
                values = [v[axis] for v in points]
                base = [v[axis] for v in points if v[1] <= .08*top]
                span = max(values)-min(values)
                footprint.extend(((max(base)+min(base)-max(values)-min(values))/(2*span),
                                  (max(base)-min(base))/(2*span)))
            for actual, target in zip(footprint, expected):
                self.assertAlmostEqual(actual, target, delta=1e-6, msg=name)

    def test_open_crowns_and_free_tips(self):
        for name in ('RainTree', 'Palm', *SPECIES):
            levels = []
            for level in range(3):
                with self.subTest(name=name, level=level):
                    mesh = glb(ROOT/'Data/Art/Blender'/f'{name}{level}.glb', workshop=True)
                    tags = mesh[2][3::4]
                    # Exterior.py bends horizontal fronds along U and every
                    # other spray along V. Both ends stay inside the tile.
                    tips = []
                    for tag,(u,v) in zip(tags, struct.iter_unpack('<2f', mesh[3])):
                        if tag == 79:
                            tips.append(u+4 if u >= -4 and v < .5 else (2*v)%1)
                    self.assertTrue(0 < min(tips) < .04 and .96 < max(tips) < 1)
                    self.assertNotIn(80, tags, 'solid crown')
                    positions = struct.iter_unpack('<3f', mesh[0])
                    coords = struct.iter_unpack('<2f', mesh[3])
                    # Test exported card corners, including atlas orientation.
                    # Folds and fine twigs can disappear. No far leaf can move.
                    levels.append({point+uv for point,uv,tag in zip(positions,coords,tags) if tag == 79})
            for level in (0,1):
                with self.subTest(name=name, level=level):
                    self.assertGreater(len(levels[2]), 100)
                    self.assertEqual(len(levels[2] - levels[level]), 0)

    def test_verge_and_fallen_flowers(self):
        def vertices(name):
            mesh = glb(ROOT/'Data/Art/Blender'/f'{name}.glb', workshop=True)
            return list(zip(struct.iter_unpack('<3f',mesh[0]),struct.iter_unpack('<2f',mesh[3]),mesh[2][3::4]))
        grass = vertices('Verge')
        flowering = vertices('Petals')
        self.assertEqual(grass, [v for v in flowering if v[2] == 81])
        self.assertEqual({tag for _,_,tag in flowering}, {79,81})
        self.assertTrue(any(y == 0 for (_,y,_),_,_ in grass))
        for (x,y,z),(u,v),tag in flowering:
            if tag == 81:
                self.assertTrue(0 <= y <= .42 and x*x+z*z < .9**2 and u == -2)
            else:
                self.assertTrue(0 < y < .05 and -5.5 < u < -5 and 0 < v < .5)


if __name__ == '__main__':
    unittest.main()
