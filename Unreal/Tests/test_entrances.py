"""Apartment street choices and mesh sockets in the live city bake."""
import hashlib
import struct
import unittest
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import entrances
import world


class ApartmentStreets(unittest.TestCase):
    def plan(self, sites, edits=None, reverse=False):
        nodes = struct.pack('<4f', 0, 0, 200, 0)
        edges = struct.pack('<3I', int(reverse), int(not reverse), 1)
        plans = bytearray([0, 4, 2, 3] * sum(s[-1] <= 16 for s in sites))
        report = entrances.street_sides(sites, plans, {'lots': edits or {}}, (['Road'], nodes, edges))
        self.assertEqual(plans[1::4], bytes([4]*(len(plans)//4)))
        return plans[::4], report

    def test_independent_sides_and_rotation(self):
        sites = [(2, -1, 0, 1, 2, 1, 5), (4, -1, 90, 1, 2, 1, 6), (6, -1, 180, 1, 2, 1, 7),
                 (2, 1, 180, 1, 2, 1, 5), (4, 1, 0, 1, 2, 1, 19)]
        flags, rows = self.plan(sites)
        self.assertEqual([r['turn'] for r in rows], [0, 1, 2, 0])
        self.assertEqual([r['use'] for r in rows], ['residential']*3+['mixed'])
        self.assertTrue(all(flags[:3]))
        self.assertEqual(flags[3], 0)
        self.assertNotEqual(rows[0]['entrance'], rows[1]['entrance'])
        self.assertEqual(self.plan(sites[::-1], reverse=True), (flags[::-1], rows))
        key = hashlib.blake2b(struct.pack('<3f', *sites[3][:3])+b'buildings', digest_size=8).hexdigest()
        flags, rows = self.plan(sites, {key: {'entrance': 'stair'}})
        self.assertEqual(flags[3] >> 3, 5)
        self.assertEqual(rows[-1]['reason'], 'lot override')
        with self.assertRaisesRegex(ValueError, 'not beside'):
            self.plan(sites, {key: {'entrance': 'stair', 'street': 'Elsewhere'}})

    def test_beyond_road_endpoint(self):
        # Collinear with the link but more than 35 m beyond its end.
        lots = [(21, 0, 0, 1, 2, 1, 5), (23, 0, 0, 1, 2, 1, 6)]
        flags, rows = self.plan(lots)
        self.assertEqual([r['use'] for r in rows], ['district', 'district'])
        self.assertEqual(flags[0], 0)
        self.assertGreater(flags[1], 0)
        self.assertEqual(self.plan(lots + [(40, 0, 0, 1, 2, 1, 19)]), (flags, rows))

    def test_clearance(self):
        meshes = list(entrances.modules())
        self.assertEqual([k for k, _, _ in meshes], list(range(484, 498)))
        for slot, _, mesh in meshes[:12]:
            xyz, normals, colours, uv, _, indices, _, _ = mesh
            self.assertEqual(len(xyz), len(normals))
            self.assertEqual(len(xyz), len(colours)*3)
            self.assertEqual(len(uv), len(colours)*2)
            self.assertLess(len(indices)//12, 1200)
            for x, y, z in struct.iter_unpack('<3f', xyz):
                self.assertLessEqual(max(abs(x), abs(z)), 7.5001, slot)
                self.assertTrue(0 <= y <= 3.6501, slot)
                if z < -6.35 and y < 2.91:
                    centre = 4.05 if (slot-entrances.FIRST) % 4 == 0 else 0
                    self.assertGreaterEqual(abs(x-centre), 2.699, slot)

    def test_lot_validation(self):
        lot = world.SITE.pack(1, 2, 3, 1, 2, 1, 6)
        key = hashlib.blake2b(lot[:12]+b'buildings', digest_size=8).hexdigest()
        rule = dict(seed=1, buildings=['suburb_1'], height=[1, 1], keep={}, apartmentStreets=True,
                    lots={key: {'entrance': 'unknown'}})
        with self.assertRaisesRegex(ValueError, 'apartment entrance'):
            world.generate('Banasree', rule, lot, [(1, 1, 1)]*17)
