"""Check the baked signs, including the earlier Blender atlas coordinates."""
import json
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'Data/Art'
sys.path.insert(0, str(ROOT))
from models import street_modules
from shopfronts import atlas_uv, shops, FIRST_SHOP, FIRST_COUNTER
from streetscape import SHUTTER, additions


class ShopfrontTest(unittest.TestCase):
    def test_pavement_stock_and_notices(self):
        # Windows also serve as freestanding solid kiosks. Changing their
        # bounds can displace neighbouring sites, even in a distant district.
        for model, trade, arrays in shops(ART / 'Trades.json'):
            with self.subTest(trade=trade):
                for name, cell in [('books', 8), ('print', 9), ('flowers', 10),
                                   ('coaching', 11), ('pharmacy', 31)]:
                    if trade == name:
                        self.assertIn(cell, self.prints(arrays))
                if trade in ('tong', 'juice', 'cycle'):
                    size = (3.55, 3.365, 1.452855)
                elif trade in ('fruit', 'dairy', 'bakery'):
                    size = (3.52, 3.365, 1.42)
                elif trade in ('grocery', 'hardware', 'paint'):
                    size = (3.53, 3.365, 1.34)
                else:
                    continue
                points = list(struct.iter_unpack('<3f', arrays[0]))
                for axis, span in zip(zip(*points), size):
                    self.assertAlmostEqual(max(axis)-min(axis), span, delta=.0001)
                # Stock is visible below the sill, clear of the hatch.
                side = 1 if (model-FIRST_SHOP) % 2 else -1
                stock = [side*x for x,y,z in points if z < -.43 and y < .88]
                self.assertTrue(stock)
                self.assertTrue(all(-1.63 < x < .63 for x in stock))

    def prints(self, arrays):
        xyz, normals, colours, uv, _, indices, _, _ = atlas_uv(arrays)
        n = len(xyz) // 12
        self.assertEqual((len(normals), len(colours), len(uv)), (12*n, 4*n, 8*n))
        self.assertTrue(all(abs(sum(a*a for a in v)-1) < .001 for v in struct.iter_unpack('<3f', normals)))
        cells = []
        for tag, (u, v) in zip(colours[3::4], struct.iter_unpack('<ff', uv)):
            self.assertEqual(u >= 0, tag == 77)
            if u >= 0:
                self.assertTrue(0 < u < 1 and 0 < v < 1)
                cells.append(int(u*4) + 4*int(v*16))
            else:
                cells.append(-1)
        for tri in struct.iter_unpack('<3I', indices):
            self.assertEqual(len({cells[i] for i in tri}), 1)
        return {c for c in cells if c >= 0}

    def test_counter_depth_lighting_and_blades(self):
        # The solid pads and collision pivots depend on the full extremes,
        # including the tin supports. Require the G41 bounds on all axes.
        sizes = {'tong': (1.775,.6228804,.51), 'cycle': (1.775,.6228804,.44),
                 'pharmacy': (1.765,.51,.47), 'sari': (1.76,.59,.55),
                 'spices': (1.775,.6228804,.60)}
        lights = set()
        for model, trade, arrays in shops(ART / 'Trades.json'):
            if trade not in sizes:
                continue
            with self.subTest(trade=trade):
                width, roof, depth = sizes[trade]
                points = list(struct.iter_unpack('<3f', arrays[0]))
                for axis, limits in zip(zip(*points), [(-width,width),(.075,3.44),(-roof,.83)]):
                    for a,b in zip((min(axis), max(axis)),limits):
                        self.assertAlmostEqual(a,b,places=5)
                # Inner reveal next to the hatch, independent of the roof.
                self.assertAlmostEqual(min(z for x,y,z in points if .624 < abs(x) < .736
                                           and y > 2.44 and y < 2.45), -depth, places=5)
                lamps = {bytes(arrays[2][4*i:4*i+3]) for i, tag in enumerate(arrays[2][3::4])
                         if tag in (0,203)}
                self.assertTrue(lamps)
                lights.add(frozenset(lamps))
                # The two blade faces need opposite Z directions for
                # increasing U. Otherwise one reads backwards down the lane.
                uv = list(struct.iter_unpack('<ff', atlas_uv(arrays)[3]))
                faces = set()
                for i,(u,v) in enumerate(uv):
                    if u < 0 or int(u*4)+4*int(v*16) != model-FIRST_SHOP+32:
                        continue
                    nx,_,_ = struct.unpack_from('<3f', arrays[1], i*12)
                    if abs(nx) > .99:
                        faces.add(int(nx))
                        x,_,z = points[i]
                        self.assertGreater(x*nx - (1.69 if x*nx > 0 else -1.69), 0)
                        self.assertEqual(u*4%1 > .5, nx*(z+(.245 if trade == 'pharmacy' else .29)) > 0)
                self.assertEqual(faces, {-1,1} if trade in ('cycle','pharmacy','sari') else set())
        self.assertEqual(len(lights), 5)

    def test_original_cells(self):
        png = (ART / 'Shopfronts.png').read_bytes()
        self.assertEqual(struct.unpack_from('>II', png, 16), (2048, 3072))
        displayed = set()
        for _, name, arrays in additions(b'paint', street_modules(ART / 'Blender')):
            with self.subTest(name=name):
                cells = self.prints(arrays)
                self.assertTrue(all(c < 16 for c in cells))
                displayed.update(cells)
        self.assertTrue({0, 1, 5, 8, 9, 10, 11, 12, 13, 14, 15} <= displayed)

    def test_shop_displays(self):
        trades = ART / 'Trades.json'
        titles = {title for _, title, _, _ in json.loads(trades.read_text())}
        self.assertEqual(len(titles), 32)
        self.assertTrue(all(any('অ' <= letter <= 'হ' for letter in title) for title in titles))
        shapes = set()
        counters = set()
        for model, name, arrays in shops(trades):
            with self.subTest(name=name):
                cells = self.prints(arrays)
                points = list(struct.iter_unpack('<3f', arrays[0]))
                # Sheet and folded lips share a single square. The bottom
                # corners follow the pull, including both counter inserts.
                sheet = [(x,y,u,v) for (x,y,z),tag,(u,v) in zip(
                    points, arrays[2][3::4], struct.iter_unpack('<ff', arrays[3])) if tag == SHUTTER]
                self.assertTrue(sheet)
                sides = {x > 0 for x,y,u,v in sheet}
                self.assertEqual(len(sides), 1 if model < FIRST_COUNTER else 2)
                for side in sides:
                    panel = [(x,y,u,v) for x,y,u,v in sheet if (x > 0) == side]
                    xs,ys,us,vs = zip(*panel)
                    for value, expected in zip((min(us),max(us),min(vs),max(vs)), (-4,-3,0,1)):
                        self.assertAlmostEqual(value, expected, places=5)
                    for x,y,u,v in panel:
                        self.assertAlmostEqual(u+4, (x-min(xs))/(max(xs)-min(xs)), places=5)
                        self.assertAlmostEqual(v, (y-min(ys))/(max(ys)-min(ys)), places=5)
                if model < FIRST_COUNTER:
                    self.assertEqual({c for c in cells if c >= 32}, {32 + model - FIRST_SHOP})
                    self.assertTrue({30, 31} & cells)
                    self.assertTrue(all(abs(x) < 1.78 and 0 <= y < 3.5 and z >= -.63 for x, y, z in points))
                    shapes.add(bytes(arrays[0]))
                else:
                    first = 16 + 2*(model - FIRST_COUNTER)
                    self.assertEqual({c for c in cells if c >= 16}, {first, first+1})
                    # Keep the doorway, sign band and the ceramic props clear.
                    self.assertTrue(all(3.3 < abs(x) < 6.7 and .25 < y < 2.2 for x, y, z in points))
                    counters.add(model)
        self.assertEqual(len(shapes), 32)
        self.assertEqual(counters, set(range(FIRST_COUNTER, FIRST_COUNTER+7)))


if __name__ == '__main__':
    unittest.main()
