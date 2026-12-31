"""Exercise the baker and native reader against edited copies of the real sources."""
import csv
import json
import os
from pathlib import Path
import random
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import world
from bake import appearance, bake, digest, FABRICS, TRIM
from palette import paint, repaint
import buildings
from streetscape import CONCRETE, GRILLE
from models import SPECIES, STREET, food_props, glb, shop_props, street_lods, street_modules, traffic_parts


class BakeTest(unittest.TestCase):
    def test_palette(self):
        # Only the matching painted surface changes. Glass and unrelated paint survive.
        colours = bytearray.fromhex('32758af5 32758ac9 123456f5')
        repaint(colours, {0x32758a: paint.Lagoon}, finish=245)
        self.assertEqual(colours, paint.Lagoon.to_bytes(3, 'big') + bytes.fromhex('f5 32758ac9 123456f5'))
        fabrics, trims = set(), set()
        for seed in range(1024):
            _, cloth, a, trim, b = struct.unpack('<i3sB3sB', appearance(seed, 30))
            self.assertEqual((a, b), (255, 255))
            fabrics.add(int.from_bytes(cloth, 'big'))
            trims.add(int.from_bytes(trim, 'big'))
        self.assertEqual(fabrics, set(FABRICS))
        self.assertEqual(trims, set(TRIM))
        self.assertIn(paint.Hibiscus, fabrics)

    def test_workshop(self):
        folder = ROOT / 'Data/Art/Blender'
        for name in ('Palm', 'RainTree', *SPECIES):
            levels = [glb(folder / f'{name}{i}.glb', workshop=True) for i in range(3)]
            triangles = [len(a[5])//12 for a in levels]
            self.assertTrue(triangles[0] > triangles[1] > triangles[2])
            self.assertLess(triangles[2], 500)
            for mesh in levels:
                self.assertTrue(all(u < -1 for u, v in struct.iter_unpack('<2f', mesh[3])))
                # Every foliage triangle must stay in the correct half of
                # the opacity atlas. Only leaves use the reserved U interval.
                leaves = []
                for tag,(u,v) in zip(mesh[2][3::4],struct.iter_unpack('<2f',mesh[3])):
                    leaves.append(tag == 79)
                    self.assertEqual(tag == 79, u < -2.5)
                    if tag == 79:
                        if u >= -4:
                            self.assertIn(name, ('RainTree','Mahogany','Palm','Coconut'))
                            self.assertLessEqual(u, -3)
                            self.assertTrue(.5 <= v <= 1 if name in ('RainTree','Mahogany') else 0 <= v <= .5)
                        else:
                            self.assertTrue(-6 <= u <= -5 and 0 <= v <= 1)
                            tile = int(u >= -5.5)+2*int(v < .5)
                            # The mahogany's climber uses the mango tile.
                            allowed = dict(Mango=[0], Mahogany=[0], Banyan=[0], Bakul=[0],
                                           MastTree=[1], FanPalm=[2], Krishnachura=[0,3])
                            self.assertIn(tile, allowed[name])
                self.assertTrue(any(leaves) and not all(leaves))
                for a,b,c in struct.iter_unpack('<3I',mesh[5]):
                    self.assertTrue(leaves[a] == leaves[b] == leaves[c])
        atlas = (ROOT/'Data/Art/Canopy.tga').read_bytes()
        self.assertEqual(struct.unpack_from('<HHB',atlas,12), (2048,1024,32))
        alpha = atlas[21::4]
        self.assertEqual(len(alpha),2048*1024)
        for column in range(4):
            for row in range(2):
                start = column*512+row*512*2048
                pixels = b''.join(alpha[i:i+512] for i in range(start,start+512*2048,2048))
                self.assertEqual(set(pixels), {0,255})
        table = glb(folder / 'TeaTable.glb', workshop=True)
        heights = [y for x,y,z in struct.iter_unpack('<3f', table[0])]
        self.assertEqual(min(heights), 0)
        self.assertAlmostEqual(max(heights), .83, delta=.001)
        for i in range(2):
            body = glb(folder / f'Vendor{i}.glb', workshop=True, person=True)
            self.assertEqual(len(body[4]), len(body[7]))
            self.assertEqual(len(body[7])//8, len(body[0])//12)
            joints = set()
            for row in struct.iter_unpack('<4H', body[7]):
                self.assertAlmostEqual(sum(w & 2047 for w in row), 2047, delta=2)
                joints.update(w >> 11 for w in row if w & 2047)
            self.assertEqual(joints, set(range(16)))

    def test_shop_props(self):
        props = list(shop_props(ROOT / 'Data/Art/PolyHaven'))
        self.assertEqual([(model, name) for model, name, _ in props],
                         [(923, 'chair'), (924, 'crate'), (925, 'cup'), (926, 'teapot'),
                          (927, 'apple'), (928, 'lemon'), (929, 'lime'),
                          (930, 'succulent'), (931, 'planter'), (932, 'foliage'),
                          (933, 'settee'), (934, 'sofa'), (935, 'bench'),
                          (936, 'jug'), (937, 'brass'), (938, 'porcelain')])
        for model, name, arrays in props:
            with self.subTest(name=name):
                xyz, normals, tint, uv, _, faces, image, _ = arrays
                count = len(xyz) // 12
                self.assertEqual([len(normals), len(tint), len(uv)], [count*12, count*4, count*8])
                self.assertTrue(all(i < count for i, in struct.iter_unpack('<I', faces)))
                low = min(y for _, y, _ in struct.iter_unpack('<3f', xyz))
                if name == 'foliage':
                    self.assertTrue(.2 < low < .34)  # rooted inside the companion pot
                else:
                    self.assertAlmostEqual(low, 0, delta=.001)
                painted = model in (923, 925, 926, 933, 934, 935)
                self.assertEqual(bool(image), not painted)
                self.assertTrue(all(0 <= v <= 1 and (u == -2 if painted else 0 <= u <= 1)
                                    for u, v in struct.iter_unpack('<2f', uv)))
                if name in ('cup', 'teapot'):
                    # The saucer balances on the palm. Turning the cup 90° brings
                    # the handle on +Z to the clerk's fingers on the right.
                    x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                    bounds = (.074, .071, -.074, .080) if name == 'cup' else (.083, .164, -.139, .129)
                    for actual, expected in zip((max(x), max(y), min(z), max(z)), bounds):
                        self.assertAlmostEqual(actual, expected, delta=.001)
                    self.assertIn(paint.Hibiscus.to_bytes(3, 'big') + bytes([245]), tint)
                    self.assertIn(paint.Mango.to_bytes(3, 'big') + bytes([75]), tint)

    def test_servings(self):
        servings = list(food_props(ROOT / 'Data/Art/Blender'))
        self.assertEqual([slot for slot, _, _ in servings], [*range(560, 580), 955])
        for slot, name, mesh in servings:
            with self.subTest(name=name):
                xyz, _, tint, uv, _, faces, image, _ = mesh
                x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                self.assertEqual(min(y), 0)
                self.assertFalse(image)
                self.assertTrue(all(u == -2 for u, v in struct.iter_unpack('<2f', uv)))
                self.assertTrue(set(tint[3::4]) <= {75, 245, 255})
                self.assertLess(len(faces)//12, 4000)
                if slot == 955:  # Same handoff and clearance as the original parcel.
                    self.assertAlmostEqual(max(x)-min(x), .25, delta=.001)
                    self.assertAlmostEqual(max(z)-min(z), .18, delta=.001)
                    self.assertAlmostEqual(max(y), .102, delta=.002)
                elif 576 <= slot <= 578:  # Separate packs on the stove or counter.
                    self.assertLessEqual(max(map(abs, x)), .091)
                    self.assertLessEqual(max(map(abs, z)), .071)
                else:
                    # Two places per table, room for drinks at the sides.
                    radius = max((a*a+b*b)**.5 for a,b in zip(x,z))
                    self.assertLess(radius, .063 if slot in (574, 575) else .18)
                    self.assertGreater(radius, .05 if slot in (574, 575) else .14)

    def test_traffic_meshes(self):
        meshes = {slot: mesh for slot, _, mesh in traffic_parts(ROOT / 'Data')}
        sizes = {37: (.390, .365, .850), 38: (.393, .330, .880), 39: (.407, .436, .940),
                 40: (.410, .391, .893), 41: (.430, .496, 1.02), 42: (.384, .323, .797),
                 43: (.174, .402, .452)}
        for model in (21, *range(30, 44)):
            with self.subTest(model=model):
                base = 650 + 2*((30 if 30 <= model <= 35 else model)-21)
                parts = [meshes[i] for i in (600+model, base, base+1)]
                if 30 <= model <= 35:
                    parts.extend([meshes[907], meshes[908]])
                if model == 38:
                    self.assertIn(paint.Lagoon.to_bytes(3, 'big') + bytes([245]), parts[0][2])
                # The single distant draw must contain the same imported surfaces.
                whole = meshes[model]
                for k in range(4):
                    self.assertEqual(whole[k], b''.join(part[k] for part in parts))
                self.assertEqual(len(whole[5]), sum(len(part[5]) for part in parts))
                xyz, normals, colours, uv, _, indices, image, _ = whole
                count = len(xyz) // 12
                self.assertEqual([len(normals), len(colours), len(uv)], [12*count, 4*count, 8*count])
                self.assertTrue(all(i < count for i, in struct.iter_unpack('<I', indices)))
                self.assertTrue(all(abs(sum(v*v for v in n) - 1) < .001
                                    for n in struct.iter_unpack('<3f', normals)))
                # Avoid sampling across the atlas boundary on unprinted trim.
                printed = [u >= 0 for u, v in struct.iter_unpack('<2f', uv)]
                self.assertTrue(all(printed[a] == printed[b] == printed[c]
                                    for a, b, c in struct.iter_unpack('<3I', indices)))
                self.assertEqual(bool(image), model == 30)
                if model != 21:
                    self.assertTrue({0, 75, 201, 244, 245}.issubset(colours[3::4]))
                    self.assertTrue(any(t == 0 and b > 160 and z > 0 for (_, _, z), (_, _, b, t) in
                                        zip(struct.iter_unpack('<3f', xyz), struct.iter_unpack('4B', colours))))
                if 30 <= model <= 42:
                    self.assertIn(247, colours[3::4])  # upholstery
                    self.assertTrue(all((colours[4*a+3]==201) == (colours[4*b+3]==201) ==
                                        (colours[4*c+3]==201) for a,b,c in struct.iter_unpack('<3I', indices)))
                if model in sizes:
                    for axis, size in zip(zip(*struct.iter_unpack('<3f', xyz)), sizes[model]):
                        self.assertAlmostEqual(max(axis) - min(axis), size)
                for axle in parts[1:3]:
                    _, y, z = zip(*struct.iter_unpack('<3f', axle[0]))
                    self.assertAlmostEqual(min(y), 0)
                    self.assertAlmostEqual(max(y), max(z)-min(z), delta=.0001)

    def test_river_panel_and_mirrors(self):
        meshes = {slot: mesh for slot, _, mesh in traffic_parts(ROOT / 'Data')}
        # The paintings differ behind the seat. Both axles stay identical.
        def bounds(slot):
            return [(min(a), max(a)) for a in zip(*struct.iter_unpack('<3f', meshes[slot][0]))]
        self.assertNotEqual(meshes[621][2], meshes[622][2])
        lotus, river = bounds(621), bounds(622)
        self.assertEqual(lotus[:2], river[:2])
        self.assertEqual(lotus[2][1], river[2][1])
        self.assertLessEqual(lotus[2][0], river[2][0])  # thinner raised paint
        for k in range(4):
            self.assertEqual(meshes[623][k], b''.join(meshes[i][k] for i in (622,650,651)))
        for slot in range(630,644):
            xyz, _, colors, _, _, faces, *_ = meshes[slot]
            mirrors = [(x,y,z) for (x,y,z),tag in zip(struct.iter_unpack('<3f', xyz), colors[3::4])
                       if tag == 246]
            with self.subTest(slot=slot):
                for side in (-1,1):
                    self.assertTrue(any(x*side > .06 and y > .20 for x,y,z in mirrors))
                for tri in struct.iter_unpack('<3I', faces):
                    self.assertEqual(len({colors[i*4+3] for i in tri}), 1)

    def test_launch(self):
        xyz, normals, colours, uv, _, indices, _, _ = glb(ROOT/'Data/Art/Blender/Launch.glb', workshop=True)
        for axis, (lo, hi) in zip(zip(*struct.iter_unpack('<3f', xyz)), ((-21,21), (-1.15,15.62), (-5,5))):
            self.assertAlmostEqual(min(axis), lo, places=5)
            self.assertAlmostEqual(max(axis), hi, places=5)
        self.assertTrue({0,75,201,245}.issubset(colours[3::4]))
        self.assertTrue(all(u < -1 for u,v in struct.iter_unpack('<2f', uv)))
        self.assertEqual(len(normals), len(xyz))
        self.assertLess(len(indices)//12, 8000)

    def test_transit_meshes(self):
        meshes = {}
        for slot, _, arrays in traffic_parts(ROOT / 'Data'):
            self.assertNotIn(slot, meshes)
            meshes[slot] = arrays
        for slot, side in ((907,-1), (908,1)):
            panel = meshes[slot]
            x,y,z = zip(*struct.iter_unpack('<3f', panel[0]))
            self.assertGreaterEqual(min(side*v for v in x), .248)
            self.assertLess(min(y), .110)
            self.assertGreater(max(y), .540)
            self.assertLess(min(z), .115)
            self.assertGreater(max(z), .325)
            self.assertLess(max(z)-.224, .115)  # clear of the entry when slid aft
            self.assertIn(201, panel[2][3::4])
        for slot in (44,45,46):
            # Mounts use eye height. Bound the per-rider cost of a full bus.
            xyz, _, _, _, _, indices, _, _ = meshes[slot]
            _, y, _ = zip(*struct.iter_unpack('<3f',xyz))
            self.assertTrue(-.16 < min(y) < -.10 and .02 < max(y) < .05)
            self.assertLess(len(indices)//12, 3200)
        # The open rickshaw shows a complete seated passenger down to
        # the tread. Bus riders retain the cheaper waist-up mesh.
        rider = meshes[49]
        self.assertTrue(rider[0].startswith(meshes[46][0]))
        self.assertAlmostEqual(.444 + min(y for _,y,_ in struct.iter_unpack('<3f', rider[0])), .166)
        self.assertLess(len(rider[5])//12, 3200)
        for slot in (621, *range(630, 637), 650, 651, 668, 669, 680, 681):
            with self.subTest(slot=slot):
                xyz, normals, tint, uv, _, indices, _, _ = meshes[slot]
                count = len(xyz) // 12
                self.assertEqual(len(normals), len(xyz))
                self.assertEqual(len(tint), count*4)
                self.assertIn(len(uv), (0, count*8))
                self.assertTrue(all(i < count for i, in struct.iter_unpack('<I', indices)))
                if slot == 621:
                    self.assertTrue({75, 244, 245}.issubset(tint[3::4]))
                    self.assertGreater(max(z for _, _, z in struct.iter_unpack('<3f', xyz)), .42)
                if 630 <= slot <= 636:
                    self.assertTrue({0, 75, 201}.issubset(tint[3::4]))
                if 630 <= slot <= 635:
                    self.assertTrue({16, 17}.issubset(tint[3::4]))  # route signs
        for slot, radius, hub in ((650, .103, -.201), (651, .103, .322),
                                  (668, .105, -.491), (669, .105, .506),
                                  (680, .071, -.170), (681, .071, .216)):
            _, y, z = zip(*struct.iter_unpack('<3f', meshes[slot][0]))
            self.assertAlmostEqual(min(y), 0)
            self.assertAlmostEqual(max(y), 2*radius)
            self.assertAlmostEqual((min(z)+max(z))/2, hub)

    def test_atmosphere(self):
        import atmosphere
        parts = list(atmosphere.modules())
        self.assertEqual([slot for slot, _, _ in parts], list(range(479, 484)))
        for slot, name, mesh in parts:
            with self.subTest(name=name):
                xyz, normals, tint, uv, _, faces, _, _ = mesh
                points = list(struct.iter_unpack('<3f', xyz))
                self.assertEqual(len(normals), len(xyz))
                self.assertEqual(len(tint), 4*len(points))
                self.assertEqual(len(uv), 8*len(points))
                self.assertTrue(all(u == -2 for u, v in struct.iter_unpack('<2f', uv)))
                for a, b, c in struct.iter_unpack('<3I', faces):
                    self.assertEqual(len({points[a], points[b], points[c]}), 3)
                x, y, z = zip(*points)
                if slot in (479, 480, 482):
                    self.assertAlmostEqual(min(y), 0)
                if slot == 482:
                    self.assertLess(max(y)*1.025, .418)  # underside of the seat
                    self.assertLess(max(map(abs, x)), .72)
                if slot == 480:
                    self.assertLess(max(map(abs, z)), .19)

    def test_street_life(self):
        import streetlife
        parts = list(streetlife.modules())
        self.assertEqual([slot for slot, _, _ in parts], list(range(472, 479)))
        for slot, name, mesh in parts:
            with self.subTest(name=name):
                xyz, normals, tint, uv, _, faces, _, _ = mesh
                x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                self.assertEqual((len(normals), len(tint), len(uv)), (len(x)*12, len(x)*4, len(x)*8))
                self.assertTrue(all(i < len(x) for i, in struct.iter_unpack('<I', faces)))
                self.assertTrue(all(u == -2 for u, v in struct.iter_unpack('<2f', uv)))
                self.assertTrue(all(abs(v) < 1 for v in x+y+z))
                if slot in (475, 476):
                    self.assertAlmostEqual(min(y), 0)
                if slot == 477:
                    self.assertLess(min(y), -.7)
                    self.assertGreater(max(y), .1)

    def test_skyline(self):
        import skyline
        parts = list(skyline.modules())
        self.assertEqual([slot for slot, _, _ in parts], list(range(460, 472)))
        for slot, name, mesh in parts:
            with self.subTest(name=name):
                xyz, normals, tint, uv, _, faces, _, _ = mesh
                x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                self.assertEqual((len(normals), len(tint), len(uv)), (len(x)*12, len(x)*4, len(x)*8))
                self.assertTrue(all(i < len(x) for i, in struct.iter_unpack('<I', faces)))
                self.assertTrue(all(u == -2 for u, v in struct.iter_unpack('<2f', uv)))
                if slot in (460, 461, 463, 466, 468):
                    self.assertAlmostEqual(max(z)-min(z), 1, delta=.001)
                if slot in (464, 465):
                    self.assertLess(max(x)-min(x), .61)  # opposing track centres
                    self.assertLess(max(z)-min(z), 2.09)
                    self.assertAlmostEqual(min(y), 0, delta=.001)

    def test_mosque_roofs(self):
        from skyline import mosque_roofs
        plans = bytearray([0, 2, 48, 3, 0, 40, 6, 2, 0, 3, 19, 4, 0, 3, 19, 1])
        sites = [(0, 0, 0, 2, 3, 2, 17)] + [(x, 0, 0, 2, 3, 2, 1) for x in (-2, -1, -.5, 8)]
        pins = [dict(x=-1, z=0, category='Mosque'), dict(x=8, z=0, category='School')]
        original = plans.copy()
        mosque_roofs(pins, sites, plans, 1)
        original[2] |= 64
        self.assertEqual(plans, original)

    def test_streetscape(self):
        from streetscape import additions
        modules = street_modules(ROOT/'Data/Art/Blender')
        # Interchanging the trade print must only change the atlas coordinates.
        from streetscape import StreetKit
        signs = []
        for cell in (0, 15):
            sign = StreetKit()
            sign.module(modules['TradeSign'], print_index=cell)
            signs.append(sign.arrays())
        self.assertEqual(signs[0][:3], signs[1][:3])
        self.assertEqual(signs[0][5], signs[1][5])
        for i, sign in enumerate(signs):
            print_uv = [(u, v) for u, v in struct.iter_unpack('<2f', sign[3]) if u >= 0]
            self.assertEqual(len(print_uv), 4)
            self.assertTrue(all(.75*i < t < .75*i+.25 for pair in print_uv for t in pair))
        assets = list(additions(b'paint', modules))
        self.assertEqual([m for m, _, _ in assets], [*range(960, 991), 552, 553, 554, 556, 557, 558, 559, *range(611, 621)])
        self.assertEqual([a[6] for _, _, a in assets if a[6]], [b'paint'])
        for model, name, arrays in assets:
            with self.subTest(name=name):
                xyz, normals, tint, uv, _, faces, _, _ = arrays
                count = len(xyz) // 12
                self.assertEqual([len(normals), len(tint), len(uv)], [count*12, count*4, count*8])
                self.assertTrue(all(i < count for i, in struct.iter_unpack('<I', faces)))
                self.assertTrue(all(abs(sum(v*v for v in n)-1) < .001
                                    for n in struct.iter_unpack('<3f', normals)))
                if model in (982, 985, 986, 987, 988, 556, 557, 558, 559):
                    _, y, z = zip(*struct.iter_unpack('<3f', xyz))
                    self.assertLess(abs(min(y)), .01)
                    self.assertLess((max(z)-min(z))*.18, .241)
                    if model in (982, 987, 988):
                        self.assertIn(77, tint[3::4])
                if model == 552:
                    x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                    self.assertEqual((min(x), max(x), min(z), max(z)), (-.5, .5, -.5, .5))
                    self.assertGreaterEqual(len({round(h, 2) for h in y if h > .6}), 3)
                if model == 553:
                    # Navigation.cpp uses the same linear rise from -Z to +Z.
                    for (x, y, z), (_, up, _) in zip(struct.iter_unpack('<3f', xyz), struct.iter_unpack('<3f', normals)):
                        if up > 0:
                            self.assertAlmostEqual(y, z+.5)
                if model == 554:
                    x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                    self.assertGreater(min(y)*.18, .48)
                    self.assertLess(max(map(abs, x))*.18, .12)
                    self.assertLess(max(z)*.18, .25)
                if model == 990:
                    self.assertGreater(len(xyz), len(modules['Lines'][0]))
                    _, y, z = zip(*struct.iter_unpack('<3f', xyz))
                    self.assertEqual((min(z), max(z)), (-3, 3))
                    self.assertGreater(min(y)*.18, .8)
                if model == 983:
                    # The plinth starts at the deck. Include the inlet pipe
                    # when checking clearance on the narrowest setback roof.
                    x, y, z = zip(*struct.iter_unpack('<3f', xyz))
                    self.assertEqual(min(y), 0)
                    self.assertLessEqual(max(y), 3.4)
                    self.assertLessEqual(max(map(abs,x+z)), 1.34)
                if 960 <= model < 980:
                    limit = 7.61 if 972 <= model <= 975 else 7.51
                    self.assertTrue(all(abs(x) <= limit for x, y, z in struct.iter_unpack('<3f', xyz)))
        places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
        config = json.loads((ROOT / 'Data/City/world.json').read_text())
        rules = world.settings(config, places)
        names = ['Old Dhaka', 'Gulshan', 'Mirpur', 'Dhanmondi']
        self.assertEqual([rules[k]['profile'] for k in names], ['old', 'gulshan', 'mirpur', 'dhanmondi'])
        parcel = world.SITE.pack(11, 14, 32, 2, 4, 2, 3)
        for name in names:
            rule = rules[name]
            sizes = [(1, 2, 1)] * 21
            base = world.generate(name, dict(rule, footprint=[1, 1]), parcel, sizes)
            actual = world.generate(name, rule, parcel, sizes)
            for i, (before, after) in enumerate(zip(world.SITE.unpack(base), world.SITE.unpack(actual))):
                if i in (3, 5):
                    self.assertTrue(1.2 <= after < before)
                else:
                    self.assertEqual(before, after)
        for invalid in ([], [0, 1], [1, 1.01], [True, 1]):
            with self.assertRaises(ValueError):
                world.validate(dict(footprint=invalid), 'invalid')

    def test_frontage_width(self):
        config = json.loads((ROOT / 'Data/City/world.json').read_text())
        places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
        rule = world.settings(config, places)['Old Dhaka']
        sizes = [(1, 2, 1)] * len(world.MODELS)
        for model in (3, 17):
            parcel = world.SITE.pack(11, 14, 32, 2, 4, 2, model)
            rows = []
            original = world.generate('Test', dict(rule, lots={}), parcel, sizes, rows)
            lot = rows[0][0]
            def scaled(value):
                return world.generate('Test', dict(rule, lots={lot: {'widthScale': value}}), parcel, sizes)
            if model == 3:
                before = world.SITE.unpack(original)
                after = world.SITE.unpack(scaled(.62))
                self.assertAlmostEqual(after[3], before[3] * .62, places=6)
                self.assertEqual(after[:3] + after[4:], before[:3] + before[4:])
                self.assertEqual(scaled(1), original)
            for invalid in [.59, 1.01, True] + ([.62] if model == 17 else []):
                with self.assertRaises(ValueError):
                    scaled(invalid)

    def test_washing_clearance(self):
        from streetscape import StreetKit, IRON
        for variant in range(4):
            line = StreetKit()
            line.washing(3.42, random.Random(29+variant))
            # Only the two mounting arms go back through the gallery.
            cloth = [(y,z) for (_,y,z),(rgb,) in zip(struct.iter_unpack('<3f',line.xyz),
                     struct.iter_unpack('3sx',line.colours)) if int.from_bytes(rgb,'big') != IRON]
            self.assertGreater(min(y for y,z in cloth), 4)
            self.assertLess(max(z for y,z in cloth), -1.41)

    def test_building_kit(self):
        def load(name):
            mesh = glb(ROOT/'Data/Art/Blender'/(name+'.glb'), workshop=True)
            buildings.classify_joinery(mesh[2])
            return mesh

        def bounds(mesh):
            xyz, normals, colors, uv, _, indices, _, _ = mesh
            n = len(xyz)//12
            self.assertEqual([len(normals), len(colors), len(uv)], [12*n, 4*n, 8*n])
            self.assertTrue(all(abs(sum(v*v for v in normal)-1) < .001
                                for normal in struct.iter_unpack('<3f', normals)))
            self.assertTrue(indices and all(i < n for i, in struct.iter_unpack('<I', indices)))
            return [(min(axis), max(axis)) for axis in zip(*struct.iter_unpack('<3f', xyz))]

        for name in STREET[:16]:
            base = load('Base_'+name)
            x, y, z = bounds(base)
            self.assertEqual(x, (-7.5,7.5))
            self.assertEqual(y[0], 0)
            style = name.split('_')[0]
            height = 5.45 if style == 'mill' else buildings.GROUND[style][1]
            self.assertAlmostEqual(y[1], height, places=5)
            self.assertEqual(z[1], 7.5)
            # Preserve each sign's full print band, including the two
            # independent shops on Old Dhaka façades, at every distance.
            old = style == 'old'
            bands = [(.003,.681),(.687,.997)] if old else [(.003,.997)]
            bottom,top = (.865,.932) if old else (.753,.903)
            for level in range(3):
                mesh = buildings.assemble({name:base}, [(name,0,0,0,1)], level)
                self.assertIn(CONCRETE, mesh[2][3::4])
                # Verify the anchors for Exterior.ush on both returns and
                # on the raised entry. A changed kit needs matching wear.
                vertices = list(zip(struct.iter_unpack('<3f',mesh[0]), mesh[2][3::4]))
                if level < 2:
                    for side in (-1, 1):
                        pipe = [z for (x,y,z),tag in vertices if tag == GRILLE and side*x > 7.28 and z > 5]
                        self.assertAlmostEqual((min(pipe)+max(pipe))/2, 5.87, places=4)
                step = [(x,z) for (x,y,z),tag in vertices
                        if tag == CONCRETE and abs(y-.22) < .001 and z < -6]
                self.assertTrue(any(x < -7 for x,z in step) and any(x > 7 for x,z in step))
                uv = list(struct.iter_unpack('<2f',mesh[3]))
                signs = [(round(u,4),round(v,4)) for u,v in uv if v > .75]
                for left,right in bands:
                    us,vs = zip(*[(u,v) for u,v in signs if left <= u <= right])
                    self.assertEqual((min(us),max(us),min(vs),max(vs)), (left,right,bottom,top))
                for tri in struct.iter_unpack('<3I',mesh[5]):
                    if any(uv[i][1] > .75 for i in tri):
                        self.assertTrue(any(all(left <= round(uv[i][0],4) <= right and
                                                bottom <= round(uv[i][1],4) <= top for i in tri)
                                            for left,right in bands))
        meshes = {i: mesh for i,_,mesh in buildings.modules(load)}
        self.assertEqual(len(meshes), 141 + 18 + 6)
        for variant, tag in ((40, 76), (41, 78)):
            shapes = set()
            for floor in range(3):
                rows = [meshes[buildings.row_id(variant, level, floor)] for level in range(3)]
                self.assertGreater(len(rows[0][5]), len(rows[1][5]))
                self.assertGreater(len(rows[1][5]), len(rows[2][5]))
                shapes.add(bytes(rows[0][0]))
                for mesh in rows:
                    y = bounds(mesh)[1]
                    self.assertAlmostEqual(y[0], 0)
                    self.assertAlmostEqual(y[1], 3.2, places=5)
                    self.assertIn(tag, mesh[2][3::4])
            self.assertEqual(len(shapes), 3)
        for variant in (40, 41, buildings.PLANTED):
            near, far = [meshes[buildings.roof_detail(variant, level)] for level in (0, 2)]
            self.assertGreater(len(near[5]), len(far[5]))
            for mesh in near, far:
                x, y, z = bounds(mesh)
                self.assertEqual(y[0], 0)
                self.assertLessEqual(max(map(abs, x+z)), 7.57 if variant == 40 else 7.17)
                if variant != 40:
                    # Preserve the stair head and its front door on the right.
                    for a, b, c in struct.iter_unpack('<3f', mesh[0]):
                        self.assertFalse(-.08 < a < 5.78 and -1.4 < c < 5.42)
        for variant in range(40):
            rows = [meshes[start+variant] for start in buildings.ROWS]
            self.assertGreater(len(rows[0][5]), len(rows[1][5]))
            self.assertGreater(len(rows[1][5]), len(rows[2][5]))
            family = list(buildings.FAMILIES)[variant//4]
            wall, trim = buildings.FINISHES[family][variant % 2]
            for level, mesh in enumerate(rows):
                swatches = {int.from_bytes(c, 'big') for c, in struct.iter_unpack('3sx', mesh[2])}
                self.assertIn(wall, swatches)
                if level < 2:  # The farthest view drops decorative trim.
                    self.assertIn(trim, swatches)
                # Every bay has a complete, stable set of window corners.
                panes = {}
                for tag, (u, v) in zip(mesh[2][3::4], struct.iter_unpack('<2f', mesh[3])):
                    if tag == 78 and u <= -3:
                        panes.setdefault(int(v), set()).add((u, v-int(v)))
                self.assertEqual(len(panes), len(list(buildings.course(
                    list(buildings.FAMILIES)[variant//4], variant%4)))-1)
                if level == 0:
                    original_panes = panes
                    self.assertIn(GRILLE, mesh[2][3::4])
                else:
                    self.assertEqual(panes, original_panes)
                self.assertIn(CONCRETE, mesh[2][3::4])
                for corners in panes.values():
                    self.assertEqual(corners, {(x, y) for x in (-4, -3) for y in (.0625, .9375)})
                x, y, z = bounds(mesh)
                self.assertAlmostEqual(y[0], 0)
                self.assertAlmostEqual(y[1], 3.2, places=5)
                self.assertIn(78, mesh[2][3::4])
                self.assertTrue(x[0] <= -7.5 and x[1] >= 7.5 and z[0] <= -7.5 and z[1] >= 7.5)
            if variant%2:
                self.assertNotEqual(rows[0][2], meshes[720+variant][2])
        for i in range(10):
            for start in buildings.ROOFS:
                self.assertEqual(bounds(meshes[start+i])[1][0], 0)

    def test_building_plans(self):
        city = ROOT/'Data/City'
        rules = world.settings(json.loads((city/'world.json').read_text()),
                               json.loads((city/'places.json').read_text())['places'])
        self.assertEqual(len({tuple(buildings.district(k,v).values()) for k,v in rules.items()}), 150)
        sites = [(i,2,3,1.8,5,1.7,1) for i in range(50)]
        for name,rule in rules.items():
            recipes = buildings.plans(name, rule, sites)
            self.assertEqual(len(recipes), 4*len(sites))
            self.assertEqual(buildings.plans(name,rule,sites[1:]), recipes[4:])
            self.assertNotEqual(buildings.plans(name,dict(rule,seed=42),sites), recipes)
            self.assertGreater(len(set(recipes[1::4])), 1)
            self.assertTrue(all(0 < n <= 32 for n in recipes[3::4]))
        for bad in (['Works'], ['Garden',42], 'Fin', ['Arcade','Anything']):
            with self.assertRaises(ValueError):
                world.validate({'architecture':bad}, 'example')

    def test_neighbourhood_blocks(self):
        city = ROOT/'Data/City'
        rules = world.settings(json.loads((city/'world.json').read_text()),
                               json.loads((city/'places.json').read_text())['places'])
        # Compare nearby facade pairs with the same parcels spread across
        # independent blocks. Keep individual roofs and floor counts.
        for name, expected in [('Banasree', 'Courtyard'), ('Old Dhaka', 'Gallery'),
                               ('Gulshan', 'Fin'), ('Hatirjheel', 'Wharf')]:
            rule = dict(rules[name], facadeMix={})
            self.assertEqual(buildings.district(name, rule)['primary'], expected)
            def pairs(gap):
                sites = [(i*24+dx, 2, 3, 1.8, 5, 1.7, 1) for i in range(500) for dx in (0, gap)]
                rows = buildings.plans(name, rule, sites)[1::4]
                return sum(a//4 == b//4 for a,b in zip(rows[::2], rows[1::2]))
            self.assertGreater(pairs(2), pairs(12)+25)

    def test_lot_facades(self):
        sizes = [(1, 3, 1)] * 21
        parcels = b''.join(world.SITE.pack(i, 2, 3, 1, 3, 1, model)
                           for i, model in enumerate((5, 17, 6, 7, 5)))
        rows = []
        rule = dict(seed=7, profile='suburb', height=[1, 1], keep={}, palms=0, buildings=['suburb_0'])
        base = world.generate('A', rule, parcels, sizes, rows)
        edits = {rows[i][0]: dict(facade=style)
                 for i, style in ((0, 'weathered'), (2, 'construction'), (3, 'garden'))}
        pinned = dict(rule, lots=edits)
        self.assertEqual(world.generate('A', pinned, parcels, sizes), base)
        def plans(settings):
            return list(struct.iter_unpack('4B', buildings.plans('A', settings, world.SITE.iter_unpack(base))))
        original, changed = plans(rule), plans(pinned)
        self.assertEqual(changed[0][1], 41)
        self.assertEqual(changed[1][1:3], (40, 6))
        self.assertGreaterEqual(changed[2][1], buildings.PLANTED)
        self.assertEqual(buildings.row_id(changed[2][1], 0), buildings.ROWS[0]+20+original[2][1]%4)
        self.assertEqual(changed[2][2] & 15, list(buildings.FAMILIES).index('Garden'))
        self.assertEqual(changed[3], original[3])
        for i, style in ((1, 'garden'), (2, 'typo')):
            with self.assertRaisesRegex(ValueError, 'building facade'):
                world.generate('A', dict(rule, lots={rows[i][0]: dict(facade=style)}), parcels, sizes)

    def test_facade_mix(self):
        for bad in ([], {'typo': .5}, {'garden': True}, {'construction': -.1},
                    {'garden': .4, 'weathered': .61}, {'weathered': float('nan')}):
            with self.assertRaisesRegex(ValueError, 'facadeMix'):
                world.validate({'facadeMix': bad}, 'A')
        config = dict(seed=7, profiles={'suburb': dict(buildings=['suburb_0'], facadeMix={'garden': 1})},
                      districts={'B': dict(facadeMix={})})
        rules = world.settings(config, [dict(name=n, kind='district', style='suburb') for n in 'AB'])
        self.assertEqual(rules['A']['facadeMix'], {'garden': 1})
        self.assertEqual(rules['B']['facadeMix'], {})
        # Test every shop ID with one, three and seven upper floors.
        sites = [(16*f+model, 2, 3, 1.8, .195*(6+3.22*f), 1.7, model)
                 for f in (1, 3, 7) for model in range(1, 17)]
        rule = rules['B']
        original = buildings.plans('B', rule, sites)
        for facade in buildings.FACADES:
            settings = dict(rule, facadeMix={facade: 1})
            plans = buildings.plans('B', settings, sites)
            self.assertEqual(plans[3::4], original[3::4])
            self.assertEqual(plans[4:], buildings.plans('B', settings, sites[1:]))
            for i, site in enumerate(sites):
                model = site[-1]
                home = model <= 7 or 11 <= model <= 13
                _, row, crown, floors = plans[i*4:i*4+4]
                if facade == 'construction' and (model in (2, 3, 4, 7, 11, 12, 13) and floors == 1
                                                  or not home and floors <= 3):
                    self.assertEqual((row, crown), (40, 6))
                elif facade == 'weathered' and home and floors <= 6:
                    self.assertEqual((row, crown & 15), (41, 1))
                elif facade == 'garden' and home and floors >= 2:
                    self.assertEqual((row, crown & 15), (buildings.PLANTED+original[i*4+1]%4, 5))
                else:
                    self.assertEqual(plans[i*4:i*4+4], original[i*4:i*4+4])
            if facade == 'garden':
                self.assertEqual(buildings.facade_counts(plans),
                                 dict(standard=28, garden=20, weathered=0, construction=0))

    def test_facade_override(self):
        sizes = [(1, 3, 1)] * 21
        parcels = b''.join(world.SITE.pack(x, 2, 3, 1, 3, 1, 5) for x in range(3))
        rows = []
        rule = dict(seed=7, profile='suburb', height=[1, 1], keep={}, palms=0, buildings=['suburb_0'])
        sites = world.generate('A', rule, parcels, sizes, rows)
        edits = {rows[0][0]: {'facade': 'standard'}, rows[1][0]: {'facade': 'construction'}}
        settings = dict(rule, facadeMix={'weathered': 1}, lots=edits)
        self.assertEqual(world.generate('A', settings, parcels, sizes), sites)
        plans = buildings.plans('A', settings, world.SITE.iter_unpack(sites))
        self.assertEqual(plans[:4], buildings.plans('A', rule, world.SITE.iter_unpack(sites))[:4])
        self.assertEqual(list(plans[5::4]), [40, 41])

    def test_street_lods(self):
        # Small trim at a UV seam belongs to the main wall. Two isolated
        # details of different widths should disappear one level at a time.
        points = [(0, 0, 0), (10, 0, 0), (0, 10, 0),
                  (6, 1, 1), (6.3, 1, 1), (6, 1.3, 1),
                  (0, 0, 0), (.1, .2, 0), (.1, .3, 0),
                  (3, 2, 2), (4, 2, 2), (3, 3, 2)]
        xyz = b''.join(struct.pack('<3f', *p) for p in points)
        colors = bytes(range(48))
        uv = bytes(range(96))
        full = (xyz, xyz, colors, uv, b'', struct.pack('<12I', *range(12)), b'atlas', b'')
        levels = dict(street_lods(full))
        self.assertEqual(set(levels), {1, 2})
        for level, count in ((1, 9), (2, 6)):
            lod = levels[level]
            for i, stride in enumerate((12, 12, 4, 8)):
                self.assertEqual(lod[i], full[i][:3*stride] + full[i][6*stride:(count+3)*stride])
            self.assertEqual(lod[5], struct.pack(f'<{count}I', *range(count)))
            self.assertFalse(lod[6])
        self.assertEqual(list(street_lods(levels[2])), [])

    def test_free_placements(self):
        places = [{'kind': 'district', 'name': 'A', 'style': 'old'}]
        config = {'seed': 12, 'profiles': {'old': {'buildings': ['old_0']}}, 'districts': {}}
        sizes = world.model_dimensions([(1, 2, 3)] * 21)

        def place(items, spawns=()):
            config['districts']['A'] = {'placements': items}
            rule = world.settings(config, places)['A']
            return world.placed_sites('A', rule, sizes, spawns)

        items = [dict(model=m, x=0, z=-10) for m in world.MODELS]
        self.assertEqual([s[-1] for s in world.SITE.iter_unpack(place(items))], list(range(1, 23)))
        item = dict(model='old_0', x=100, z=250, yaw=90, width=20, depth=5, height=30)
        with self.assertRaisesRegex(ValueError, 'blocks a spawn'):
            place([item], [(100, 258)])
        place([item], [(108, 250)])
        for invalid in (None, {}, [None], [{'model': 'tree'}], [dict(item, model='unknown')],
                        [dict(item, z=float('nan'))], [dict(item, x=20000)], [dict(item, yaw=True)],
                        [dict(item, width=0)], [dict(item, model='rickshaw')], [dict(item, extra=1)]):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                place(invalid)

    def test_district_bake(self):
        with tempfile.TemporaryDirectory() as tmp:
            project = Path(tmp)
            city = project / 'Data/City'
            shutil.copytree(ROOT / 'Data', project / 'Data', ignore=shutil.ignore_patterns('Media'))
            archive = project / 'Content/Runtime/Dhaka.dhk'
            cache = project / 'Intermediate/Dhaka'
            config = city / 'world.json'
            original = config.read_bytes()
            rules = json.loads(original)
            rules['districts'] = {}
            config.write_text(json.dumps(rules))
            report = cache / 'districts.json'
            self.assertTrue(bake(project))
            initial = digest(archive)
            before = json.loads(report.read_bytes())
            self.assertEqual(len(before), 150)
            self.assertEqual(sum(v['lots'] for v in before.values()), 506515)
            self.assertTrue(all(v['lots'] for v in before.values()))

            def stamps():
                return {p.name: p.stat().st_mtime_ns for p in cache.glob('*.bin')}

            cached = stamps()
            self.assertFalse(bake(project, inspect='Banani'))
            self.assertEqual(digest(archive), initial)
            self.assertNotIn('/*WORLD_DATA*/', (cache / 'editor.html').read_text())
            with (cache / 'lots.csv').open() as f:
                lots = list(csv.DictReader(f))
            self.assertEqual(len(lots), before['Banani']['lots'])
            building = next(row for row in lots if row['group'] == 'buildings')
            lot = building['lot']
            edit = {'buildings': ['mill_0'], 'height': [1, 1], 'keep': {'trees': 0},
                    'lots': {lot: {'model': 'office_0', 'height': 1.3}}}
            rules['districts']['Banani'] = edit
            config.write_text(json.dumps(rules))
            self.assertTrue(bake(project))
            after = json.loads(report.read_bytes())
            self.assertEqual([d for d in before if before[d] != after[d]], ['Banani'])
            self.assertEqual(after['Banani']['sites'], sum(r['group'] != 'trees' for r in lots))
            changed = stamps()
            self.assertEqual([k for k in cached if cached[k] != changed[k]], ['district-2.bin'])
            data = (cache / 'district-2.bin').read_bytes()[64:]
            models = [s[-1] for s in world.SITE.iter_unpack(data)]
            self.assertEqual(models.count(8), 1)
            self.assertEqual(models.count(14), sum(r['group'] == 'buildings' for r in lots) - 1)
            # Free placements survive thinning, preserve generated records and
            # can be edited again without relying on a generated lot ID.
            edit['placements'] = [dict(model='tree', x=750.5, z=1100, yaw=-30, width=12, height=18, depth=10)]
            config.write_text(json.dumps(rules))
            self.assertTrue(bake(project))
            placed = json.loads(report.read_bytes())
            self.assertEqual([d for d in after if after[d] != placed[d]], ['Banani'])
            self.assertEqual(placed['Banani']['placements'], 1)
            self.assertEqual(placed['Banani']['sites'], after['Banani']['sites'] + 1)
            addition = world.SITE.pack(750.5*.08, 1100*.08, -30, 12*.08, 18*.08, 10*.08, 17)
            self.assertEqual((cache / 'district-2.bin').read_bytes()[64:], data + addition)
            self.assertFalse(bake(project, inspect='Banani'))
            self.assertIn('"placements":[{"model":"tree","x":750.5', (cache / 'editor.html').read_text())
            after = placed
            edited = digest(archive)
            self.assertNotEqual(edited, initial)
            # A build with no cache must match an incremental build byte-for-byte.
            cache.rename(project / 'prior-cache')
            self.assertTrue(bake(project))
            self.assertEqual(edited, digest(archive))
            self.assertEqual(after, json.loads(report.read_bytes()))
            for invalid in ({'placements': [{'model': 'bad'}]}, {'lots': {'bad': {}}}, {'keep': {'trees': -1}}, {'height': [2, 1]},
                            {'lots': {lot: {'model': 'tree'}}}, {'profile': 'unknown'}):
                rules['districts']['Banani'] = invalid
                config.write_text(json.dumps(rules))
                with self.assertRaises(ValueError):
                    bake(project)
                self.assertEqual(edited, digest(archive))
                self.assertEqual(after, json.loads(report.read_bytes()))
            (cache / 'district-0.bin').write_bytes(b'truncated')
            rules['districts'] = {}
            config.write_text(json.dumps(rules))
            self.assertTrue(bake(project))
            self.assertEqual(initial, digest(archive))
            self.assertEqual(before, json.loads(report.read_bytes()))

    def test_source_edits(self):
        with tempfile.TemporaryDirectory() as tmp:
            project = Path(tmp)
            city = project / 'Data/City'
            shutil.copytree(ROOT / 'Data/City', city)
            shutil.copytree(ROOT / 'Data/Art', project / 'Data/Art')
            archive = project / 'Content/Runtime/Dhaka.dhk'
            self.assertTrue(bake(project))
            initial = digest(archive)
            modified = archive.stat().st_mtime_ns
            self.assertFalse(bake(project))
            self.assertEqual(archive.stat().st_mtime_ns, modified)

            def edit(path, data):
                # Same size and timestamps as before. Only content hashes can detect this edit.
                stat = path.stat()
                self.assertEqual(len(data), stat.st_size)
                path.write_bytes(data)
                os.utime(path, ns=(stat.st_atime_ns, stat.st_mtime_ns))

            catalog = city / 'catalog.json'
            edit(catalog, catalog.read_bytes().replace(b'Milk tea', b'Test tea', 1))
            self.assertTrue(bake(project))
            changed = digest(archive)
            self.assertNotEqual(initial, changed)

            stock = city / 'stock.json'
            original = stock.read_bytes()
            stock.write_bytes(original.replace(b'milk-tea', b'missing-item'))
            with self.assertRaisesRegex(ValueError, 'catalog ids'):
                bake(project)
            self.assertEqual(changed, digest(archive))
            stock.write_bytes(original.replace(b'milk-tea', b'water'))
            self.assertTrue(bake(project))
            self.assertNotEqual(changed, digest(archive))

            model = project / 'Data/Art/Blender/Base_old_1.glb'
            glb = bytearray(model.read_bytes())
            size, = struct.unpack_from('<I', glb, 12)
            doc = json.loads(glb[20:20+size])
            index = doc['meshes'][0]['primitives'][0]['attributes']['POSITION']
            a = doc['accessors'][index]
            offset = doc['bufferViews'][a['bufferView']].get('byteOffset', 0) + a.get('byteOffset', 0)
            struct.pack_into('<f', glb, 28 + size + offset, -9.25)
            edit(model, glb)
            self.assertTrue(bake(project))
            good = digest(archive)
            self.assertNotEqual(changed, good)

            # Verify the game sees the changed fields, not merely different compressed bytes.
            src = ROOT / 'Source/DhakaLife'
            probe = project / 'probe'
            modules = ('Simulation', 'City', 'Culture', 'Infrastructure', 'Streetscape', 'Skyline', 'Navigation', 'Traffic', 'Commutes',
                       'Population', 'Commerce', 'Household', 'Residents', 'Social', 'Weather')
            sources = [src / (name + '.cpp') for name in modules]
            subprocess.run(['clang++', '-std=c++20', '-I', src, *sources, '-x', 'c++', '-', '-lz',
                            '-o', probe], check=True, input=b"""
#include "Simulation.h"
#include <cassert>
int main(int argc, char** argv) {
    Dhaka::City city;
    Dhaka::vector<Dhaka::Citizen> residents;
    city.loadData(argv[1], residents);
    assert(city.catalog.at(0).name == "Test tea");
    assert(city.stores[1][1].name == "CHA GHOR");
    assert(city.catalog.at(city.stores[1][1].stock.at(0)).id == "water");
    assert(city.meshes.at(2).verts.at(0).X == -9.25f);
    assert(city.meshes.at(50).weights.size() > 0);
}
""")
            subprocess.run([probe, archive], check=True)
            model.write_bytes(b'invalid')
            with self.assertRaisesRegex(ValueError, 'old_1.glb'):
                bake(project)
            self.assertEqual(digest(archive), good)
            model.write_bytes(glb)
            archive.write_bytes(b'truncated')
            self.assertTrue(bake(project))
            self.assertEqual(digest(archive), good)


if __name__ == '__main__':
    unittest.main()
