"""The market treatment is local to reviewed links and the existing shop sockets."""
import hashlib
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import market
import world


class Market(unittest.TestCase):
    def bake(self, sites, edits=None, road=0, reverse=False):
        nodes = struct.pack('<6f', 0, 0, 120, 0, 240, 0)
        edges = struct.pack('<6I', int(reverse), int(not reverse), road, 1, 2, road)
        plans = bytearray([1, 2, 3, 4]*len(sites))
        rule = dict(marketLinks=[[0, 0, 120, 0]], lots=edits or {})
        report = market.plan(sites, plans, rule, ([''], nodes, edges))
        for i in range(0, len(plans), 4):
            self.assertEqual([plans[i] & 7, *plans[i+1:i+4]], [1, 2, 3, 4])
        return plans[::4], report

    def test_link_side_and_priority(self):
        sites = [(x, z, yaw, 1, 2, 1, 3) for x, z, yaw in
                 [(2,-1,0), (4,-1,0), (2,1,180), (4,1,0), (12,-1,0)]]
        flags, rows = self.bake(sites)
        self.assertEqual([r['frontage'] for r in rows], ['shutter', 'fold', 'fold'])
        self.assertEqual(list(flags), [105, 113, 113, 1, 1])
        self.assertEqual(self.bake(sites[::-1], reverse=True), (flags[::-1], rows))
        key = hashlib.blake2b(world.SITE.pack(*sites[0])[:12]+b'buildings', digest_size=8).hexdigest()
        flags, rows = self.bake(sites, {key: {'market': 'corner'}}, 3)
        self.assertEqual(list(flags), [129, 121, 121, 1, 1])
        self.assertEqual(rows[0]['reason'], 'lot override')
        with self.assertRaisesRegex(ValueError, 'eligible market face'):
            self.bake(sites[1:], {key: {'market': 'corner'}})

    def test_signs(self):
        for model in range(1, 5):
            xyz, _, _, uv, _, _, _, _ = market.signs(model)
            for x, y, z in struct.iter_unpack('<3f', xyz):
                self.assertLessEqual(max(abs(x), abs(z)), 7.501)
                self.assertTrue(.9 <= y <= 3.6)
            printed = [(u,v) for u,v in struct.iter_unpack('<2f', uv) if u >= 0]
            self.assertEqual(len(printed), 24)
            self.assertTrue(all(.863 < v < .934 for _,v in printed))
            self.assertTrue(all(u < .685 for u,_ in printed[:12]))
            self.assertTrue(all(u > .685 for u,_ in printed[12:]))

    def test_mesh_sockets(self):
        meshes = list(market.modules())
        self.assertEqual([m[0] for m in meshes], list(range(624, 630)))
        for slot, name, raw in meshes:
            xyz, normals, colours, uv, _, indices, _, _ = raw
            self.assertEqual(len(xyz), len(normals))
            self.assertEqual(len(xyz), len(colours)*3)
            self.assertEqual(len(uv), len(colours)*2)
            self.assertLess(len(indices)//12, 2400)
            self.assertLess(max(i for i, in struct.iter_unpack('<I', indices)), len(xyz)//12)
            for x, y, z in struct.iter_unpack('<3f', xyz):
                self.assertLessEqual(max(abs(x), abs(z)), 7.501, name)
                self.assertTrue(0 <= y <= (3.601 if slot < 628 else 3.201), name)
                if slot < 628 and y < 2.17 and z < -7.4:
                    for seller in (-4.2, 3.75):
                        self.assertGreater(abs(x-seller), .55, name)
            for u, v in struct.iter_unpack('<2f', uv):
                if u >= 0:
                    self.assertTrue(0 <= v <= 1 and u <= 1)
