"""Small seated figures for the G5 fleet. Eye level is local Y=0, gaze faces +Z."""
from math import cos, sin, tau, hypot
import struct

from palette import paint as P
from streetscape import StreetKit


def oval(b, centre, size, colour, sides=10, rows=6, tilt=0):
    """A smooth ellipsoid with shared ring vertices, turned in the XY plane."""
    x, y, z = centre
    rx, ry, rz = size
    c, s = cos(tilt), sin(tilt)
    rgb, tag = colour if isinstance(colour, tuple) else (colour, 255)
    last = []
    for j in range(rows+1):
        v = tau*(j/rows-.5)/2
        ring = []
        for i in range(1 if j in (0, rows) else sides):
            u = tau*i/sides
            a, d, e = cos(u)*cos(v), sin(v), sin(u)*cos(v)
            nx, ny, nz = a/rx, d/ry, e/rz
            length = hypot(nx, ny, nz)
            ring.append(len(b.xyz)//12)
            b.xyz.extend(struct.pack('<3f', x+c*rx*a-s*ry*d, y+s*rx*a+c*ry*d, z+rz*e))
            b.normals.extend(struct.pack('<3f', (c*nx-s*ny)/length, (s*nx+c*ny)/length, nz/length))
            b.colours.extend((*rgb.to_bytes(3, 'big'), tag))
            b.uv.extend(struct.pack('<ff', -2, 0))
        if last:
            for i in range(sides):
                k = (i+1)%sides
                if len(ring) > 1:
                    b.faces.extend(struct.pack('<3I', last[i%len(last)], ring[i], ring[k]))
                if len(last) > 1:
                    b.faces.extend(struct.pack('<3I', last[i], ring[k%len(ring)], last[k]))
        last = ring


def bust(role):
    b = StreetKit()
    driver = role in ('Driver', 'Motorist')
    bun = role == 'Rider'
    skin, shirt, trim = {
        'Driver': (0xa85a3b, P.Peacock, P.Butter),
        'Motorist': (0xb86c48, P.River, P.Sky),
        'Passenger': (0xe39965, P.Indigo, P.Mint),
        'Rider': (0xc47a50, P.Hibiscus, P.Mango),
    }[role]
    hair = 0x291d2a
    # Broad cheek line, smaller jaw and overlapping locks. Leave the top
    # 49 millimetres of the eye-relative model clear of roof linings.
    oval(b, (0,.002,0), (.036,.035,.032), skin, 16, 10)
    oval(b, (0,.015,-.008), (.038,.033,.031), hair, 14, 8)
    if bun:
        oval(b, (0,.016,-.037), (.021,.021,.018), hair)
    for side in (-1, 1):
        def bead(x, y, z, rx, ry, rz, paint, tilt=0):
            oval(b, (side*x,y,z), (rx,ry,rz), paint, 8, 4, tilt*side)
        bead(.034,-.006,0,.006,.009,.006,skin)
        if bun:
            bead(.036,-.015,.002,.003,.004,.003,(P.Mango,75))
        bead(.017,.028,.016,.022,.011,.014,hair,-.52 if bun or side > 0 else .41)
        bead(.032,.013,.009,.006,.016,.012,hair,.25)
        bead(.014,.001,.029,.007,.009,.003,P.Cream)
        bead(.013,.001,.031,.005,.008,.002,0x241c2a)
        bead(.012,.004,.033,.0016,.0016,.001,P.Cream)
        bead(.014,.013,.027,.009,.002,.002,hair,-.11)
        bead(.022,-.009,.023,.006,.003,.002,0xc35c44)
        b.tube((0,-.016,.028),(side*.007,-.014,.027),.0014,0x642831)
        # Rolled sleeves. Car hands are fitted to each steering wheel in cabin.py.
        bead(.04,-.07,.003,.014,.026,.019,shirt,.24)
        bead(.044,-.085,.005,.012,.006,.016,trim)
        if driver:
            b.tube((side*.044,-.086,.006),(side*.039,-.072,.055),.01,skin,7)
            if role == 'Driver':
                bead(.042,-.06,.056,.011,.015,.012,skin)
        else:
            b.tube((side*.044,-.086,.006),(side*.024,-.105,.031),.009,skin,7)
            bead(.016,-.105,.033,.014,.009,.009,skin)
    oval(b, (0,-.007,.031), (.004,.005,.004), skin, 8, 4)
    b.tube((0,-.052,0),(0,-.022,0),.017,skin,10)
    oval(b, (0,-.085,0), (.044,.047,.025), shirt, 12)
    oval(b, (0,-.044,0), (.027,.009,.022), trim)
    b.box(0,-.073,.024,.005,.035,.003,trim)
    return b.arrays()


def masters():
    for name in ('Driver', 'Passenger', 'Rider'):
        yield name, [bust(name)]
    # Unit lens. Runtime scales the same curved face to each lamp recess.
    for name, colour in (('BrakeLight', 0xff3b29), ('Indicator', P.Mango)):
        b = StreetKit()
        oval(b, (0,0,0), (.5,.5,.5), (colour,0), 12)
        yield name, [b.arrays()]
