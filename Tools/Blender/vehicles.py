"""Optional Blender authoring helpers for the rickshaw library."""
from math import cos, sin, pi, hypot
import struct
from streetscape import StreetKit

# Alpha is M_Dhaka's surface finish selector.
METAL, LAMP = (0xb5c2c8, 75), (0xffeed0, 0)
BLACK, TYRE, INSET = 0x172027, (0x22252a, 244), 0x0e1418
WINDSCREEN = (0x355064, 201)
MIRROR = (0xaed5de, 246)


class Body(StreetKit):
    def panel(self, points, finish):
        start = len(self.colours)
        super().panel(points, finish)
        if finish == WINDSCREEN:
            for i, point in enumerate(points):
                tint = 0x58768a if point[1] > points[0][1]+.04 else 0x243948
                self.colours[start+4*i:start+4*i+3] = tint.to_bytes(3, 'big')


    def arrays(self):
        # Share normals across shallow creases of the same painted panel.
        # Glass, pillars and hard edges keep their own highlights.
        groups = {}
        vectors = list(struct.iter_unpack('<3f', self.normals))
        for i, point in enumerate(struct.iter_unpack('<3f', self.xyz)):
            if self.colours[4*i+3] in (201, 244, 245):
                groups.setdefault((point, bytes(self.colours[4*i:4*i+4])), []).append(i)
        for indices in groups.values():
            for i in indices:
                n = vectors[i]
                adjacent = [vectors[j] for j in indices if abs(sum(a*b for a, b in zip(n, vectors[j]))) > .78]
                normal = [0., 0., 0.]
                for m in adjacent:
                    sign = 1 if sum(a*b for a, b in zip(n, m)) > 0 else -1
                    for axis in range(3):
                        normal[axis] += m[axis]*sign
                length = hypot(*normal)
                struct.pack_into('<3f', self.normals, 12*i, *(v/length for v in normal))
        return self.xyz, self.normals, self.colours, b'', b'', self.faces, b'', b''


def wheel(body, x, z, r, side, thickness=1):
    # Revolve a rounded tyre section around the axle, with recessed rim and
    # brake disc behind five machined spokes.
    def point(angle, radius, offset):
        return (side*(x+offset*r*thickness), r*(1+radius*cos(angle)), z+r*radius*sin(angle))

    profile = [(.01, -.65), (.85, -.65), (.97, -.57), (1, -.47), (1, -.13),
               (.97, -.04), (.89, 0), (.67, 0), (.63, -.04), (.55, -.04),
               (.55, -.14), (.18, -.14), (.18, 0), (0, 0)]
    finishes = [BLACK, TYRE, TYRE, BLACK, TYRE, TYRE, TYRE, BLACK, METAL, BLACK,
                (0x424950, 75), METAL, BLACK]
    def section(t):
        return [point(t, *p) for p in profile]
    for i in range(32):
        body.strip(section(i*pi/16), section((i+1)*pi/16), finishes)
    # Polished rim bead and recessed lug caps.
    for i in range(32):
        a, b = i*pi/16, (i+1)*pi/16
        body.panel([point(t, v, .006) for t,v in ((a,.60),(b,.60),(b,.64),(a,.64))], METAL)
    for i in range(5):
        a = i*2*pi/5
        body.panel([point(a+t, v, .014) for t, v in
                    ((-.24, .07), (.24, .07), (.18, .15), (-.18, .15))], METAL)
        body.panel([point(a+t, v, -.02) for t, v in
                    ((-.32, .16), (-.05, .58), (.17, .58), (.32, .16))], METAL)


def oval(body, x, y, z, rx, ry, rz, tint):
    # Faceted elliptical sections, tapered at the chin and crown.
    last = None
    for height, radius in ((-1, .42), (-.56, .86), (.18, 1), (.78, .8), (1, .32)):
        row = [(x+rx*radius*cos(a*pi/4), y+height*ry, z+rz*radius*sin(a*pi/4)) for a in range(8)]
        if last:
            body.strip(last+last[:1], row+row[:1], [tint]*8)
        else:
            body.panel(row, tint)
        last = row
    body.panel(last[::-1], tint)
