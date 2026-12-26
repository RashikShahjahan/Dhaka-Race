"""Check the seating clearances after editing the G7 workshop in Blender."""
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from models import glb


class FurnitureTest(unittest.TestCase):
    @staticmethod
    def points(name):
        mesh = glb(ROOT/'Data/Art/Blender'/f'{name}.glb', workshop=True)
        return list(struct.iter_unpack('<3f', mesh[0]))

    def test_waiting_room_aisles(self):
        # After rotating to face the aisle, local X runs along the long
        # dimension of the collision island. Keep a player's radius free.
        for name, along, across in (('Sofa', .94, .94), ('TravelBench', 1, 1), ('Settee', 1.28, 1.22)):
            with self.subTest(name=name):
                x, y, z = zip(*self.points(name))
                self.assertAlmostEqual(min(y), 0, delta=.001)
                self.assertLess(max(map(abs, x))*along + .32, 1.7)
                self.assertLess(max(map(abs, z))*across + .32, 1.02)
                # The tall back faces the wall, leaving an open seat in front.
                self.assertGreater(min(c for _,b,c in zip(x,y,z) if b*across > .82), 0)

    def test_cafe_pair(self):
        chair = self.points('CafeChair')
        table = self.points('TeaTable')
        radius = max((x*x+z*z)**.5 for x,_,z in table)
        self.assertAlmostEqual(radius, .66, delta=.001)
        self.assertAlmostEqual(max(y for _,y,_ in table), .83, delta=.001)
        # Compare to the 1.01 m seat anchor and the vertically scaled Sit pose.
        self.assertGreater(1.01 + min(z for _,_,z in chair), radius)
        self.assertLess(1.01 + max(z for _,_,z in chair) + .32, 1.7)
        cushion = max(y for _,y,z in chair if z < 0)
        self.assertAlmostEqual(1.12*cushion, .51, delta=.002)
        self.assertGreater(min(z for _,y,z in chair if y*1.12 > .65), .17)


if __name__ == '__main__':
    unittest.main()
