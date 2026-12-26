"""Guard tree collision, crown shading and wind anchors on exported meshes."""
from collections import Counter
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
        # Models 17 and 18 supply footprints for all seven planted species.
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

    def test_closed_crowns_and_free_tips(self):
        for name in ('RainTree', 'Palm', *SPECIES):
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
                    edges = Counter()
                    for a,b,c in struct.iter_unpack('<3I', mesh[5]):
                        if 80 in (tags[a], tags[b], tags[c]):
                            self.assertTrue(tags[a] == tags[b] == tags[c])
                            for i,j in ((a,b),(b,c),(c,a)):
                                edges[min(i,j),max(i,j)] += 1
                    # Feather palms have only fronds. All other crowns keep
                    # closed volumes at every distance, even without cutouts.
                    self.assertEqual(bool(edges), name not in ('Palm', 'Coconut'))
                    self.assertTrue(all(count == 2 for count in edges.values()))


if __name__ == '__main__':
    unittest.main()
