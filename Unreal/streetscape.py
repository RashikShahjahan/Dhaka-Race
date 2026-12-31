"""Instanced street additions. The fronts start at the shop's outer edge,
span 15 local units and face -Z. Pavement props have their own site bounds."""
from math import cos, sin, tau, hypot
import random
import struct

from palette import paint as P


IRON, WOOD, STONE = 0x373639, 0x79422A, (0xBEAC91, 72)
BRICK = (0xAD5439, 76)
# M_Exterior finishes. Keep separate from ordinary plaster and painted steel.
CONCRETE, SHUTTER, GRILLE = 83, 84, 85


class Body:
    def __init__(self):
        self.xyz, self.normals, self.colours, self.faces = (bytearray() for _ in range(4))

    def panel(self, points, finish):
        first = len(self.xyz) // 12
        rgb, tag = finish if isinstance(finish, tuple) else (finish, 255)
        a, b, c = points[:3]
        x, y, z = (v-u for u, v in zip(a, b))
        i, j, k = (v-u for u, v in zip(a, c))
        n = (y*k-z*j, z*i-x*k, x*j-y*i)
        length = hypot(*n)
        if length < 1.e-12:
            return
        normal = struct.pack('<3f', *(v/length for v in n))
        for p in points:
            self.xyz.extend(struct.pack('<3f', *p))
            self.normals.extend(normal)
            self.colours.extend((*rgb.to_bytes(3, 'big'), tag))
        for v in range(1, len(points)-1):
            self.faces.extend(struct.pack('<3I', first, first+v, first+v+1))

    def strip(self, a, b, finishes):
        for i, finish in enumerate(finishes):
            self.panel((a[i], b[i], b[i+1], a[i+1]), finish)

    def box(self, x, y, z, w, h, d, finish):
        rows = [[(x+i*w/2, y+j*h/2, z+k*d/2) for i, j in
                 ((-1, -1), (-1, 1), (1, 1), (1, -1))] for k in (-1, 1)]
        self.panel(rows[0], finish)
        self.panel(rows[1][::-1], finish)
        self.strip(*(r+r[:1] for r in rows), [finish]*4)


class StreetKit(Body):
    def __init__(self):
        super().__init__()
        self.uv = bytearray()

    def panel(self, points, finish):
        start = len(self.xyz)
        super().panel(points, finish)
        self.uv.extend(struct.pack('<ff', -2, 0) * ((len(self.xyz)-start)//12))

    def print_board(self, index, x, y, z, width, height, tilt=0, side=0):
        # The reverse side of a projecting board gets its own readable print.
        points = []
        for i, j in ((-1, -1), (-1, 1), (1, 1), (1, -1)):
            dx = i*width*.5
            points.append((x if side else x+dx, y+j*height*.5+tilt*dx, z+side*dx))
        self.panel(points, (0xffffff, 77))
        for k, (u, v) in enumerate(((0, 0), (0, 1), (1, 1), (1, 0))):
            struct.pack_into('<ff', self.uv, len(self.uv)-32+k*8,
                             (index%4+.012+.976*u)/4, (index//4+.025+.95*v)/4)

    def arrays(self):
        return self.xyz, self.normals, self.colours, self.uv, b'', self.faces, b'', b''

    def module(self, arrays, x=0, y=0, z=0, print_index=0):
        # Batch each assembly once. Only the lettering samples the shared atlas.
        xyz, normals, colors, uv, _, indices, _, _ = arrays
        first = len(self.xyz)//12
        for a, b, c in struct.iter_unpack('<3f', xyz):
            self.xyz.extend(struct.pack('<3f', x+a, y+b, z+c))
        self.normals.extend(normals)
        self.colours.extend(colors)
        for u, v in struct.iter_unpack('<2f', uv):
            if u >= 0:
                u += (print_index%4)/4
                v += (print_index//4)/4
            self.uv.extend(struct.pack('<2f', u, v))
        for i, in struct.iter_unpack('<I', indices):
            self.faces.extend(struct.pack('<I', first+i))

    def tube(self, a, b, radius, finish, sides=5):
        # Circular section in the plane perpendicular to the segment.
        u, v, w = (j-i for i, j in zip(a, b))
        size = hypot(u, v, w)
        t = hypot(u, w)
        l, m = (w/t, -u/t) if t else (1, 0)
        p, q = (l, 0, m), (v*m/size, (w*l-u*m)/size, -v*l/size)
        def ring(center):
            return [tuple(c + radius*(s*cos(i*tau/sides) + r*sin(i*tau/sides))
                          for c, s, r in zip(center, p, q)) for i in range(sides)]
        r, s = ring(a), ring(b)
        self.strip(r+r[:1], s+s[:1], [finish]*sides)
        self.panel(r[::-1], finish)
        self.panel(s, finish)

    def cord(self, a, b, sag, radius=.021):
        prev = a
        for i in range(1, 9):
            t = i/8
            x, y, z = (u+(v-u)*t for u, v in zip(a, b))
            curr = (x, y-4*t*(1-t)*sag, z)
            # Crossed ribbons are visible from above and below the bundle.
            for offset in ((0, radius, 0), (0, 0, radius)):
                def shift(p):
                    return tuple(j+k for j, k in zip(p, offset))
                self.panel([prev, curr, shift(curr), shift(prev)], 0x251E23)
            prev = curr

    def washing(self, x, rng):
        # The gallery cables cross at -1.41. Allow room behind the folds
        # for the cord, clips and the outermost balcony rails.
        z = -1.56
        self.cord((x-2.6, 5.98, z), (x+2.6, 5.98, z), .23, .032)
        for dx in (-2.6, 2.6):
            self.box(x+dx, 5.98, z/2, .07, .07, .12-z, IRON)
        fabrics = (P.Peacock, P.Coral, P.Butter, P.Mango, P.Indigo, P.Rose)
        previous = None
        for i in range(5):
            left = x-2.42+i
            color = rng.choice(fabrics)
            if color == previous:
                color = fabrics[(fabrics.index(color)+3) % len(fabrics)]
            previous = color
            length = rng.uniform(.72, 1.52)
            shirt = i in (1, 3)
            def hem(j, t):
                dx = left+j*.21-x
                # Fold the shoulders in, leaving room for short sleeves.
                if shirt:
                    dx = left+.42-x+(j-2)*.146
                return (x+dx+.09*t, 5.75+.23*(dx/2.6)**2-length*t+.03*sin(j*3.7)*t,
                        z-t*(.16+.1*sin(j*2.5)))
            for j in range(4):
                for a, b, tint in ((0, .84, color), (.84, .91, P.Cream), (.91, 1, color)):
                    self.panel([hem(j,b), hem(j,a), hem(j+1,a), hem(j+1,b)], tint)
            if shirt:
                a,b,c = hem(2,0)
                self.panel([(a-.105,b,c-.012), (a+.105,b,c-.012),
                            (a+.01,b-.125,c-.048)], P.Cream)
            for side in (-1,1):
                j = 2+2*side
                a,b,c = hem(j,0)
                self.box(a,b,c-.022,.052,.14,.06,P.Chai)
                if shirt:
                    sleeve = [(a,b,c), (a+.17*side,b-.10,c-.04),
                              (a+.14*side,b-.32,c-.09), hem(j,.23)]
                    self.panel(sleeve[::side], color)

    def planter(self, x, y, rng):
        self.box(x, y, -.44, 4.2, .42, .83, 0x98492D)
        self.box(x, y+.2, -.44, 4.35, .09, .91, 0xE3915D)
        for i in range(32):
            a = x+rng.uniform(-1.96, 1.96)
            top, end = y+rng.uniform(.38, .96), y-rng.uniform(-.08, .86)
            tint = rng.choice([0x31482A, 0x527031, 0x728839, 0x839C46])
            self.panel([(a-.17,y+.22,-.64), (a-.12,top,-.85),
                        (a+.16,top-.12,-.92), (a+.14,y+.2,-1)], tint)
            self.panel([(a-.15,y+.32,-.96), (a+.16,y+.33,-.96), (a+.08,end,-1.11)], tint)


def frontage(style, variant, modules):
    kit = StreetKit()
    box = kit.box
    rng = random.Random(29*style+variant)
    sign = -1 if variant%2 else 1
    if style == 1:  # Old Dhaka, deep shaded galleries and projecting trade signs
        trim = [0x2A796C, 0x89362D, 0x315665, 0x964936][variant]
        box(0, 3.78, -.25, 14.94, .26, 2.16, trim)
        box(0, 3.92, -1.33, 15, .09, .12, 0xF1B558)
        for x in (-5.25, -1.75, 1.75, 5.25):
            kit.module(modules['GalleryBay'], x, 3.91, -1.15)
        kit.washing(-sign*3.42, rng)
        for x in (-7.2, 7.2):
            box(x, 5.64, -.32, .12, .14, 2.31, IRON)
            box(x, 5.64, -1.41, .07, .75, .08, IRON)
        for i in range(3+variant):
            kit.cord((-7.2, 5.42+i*.1, -1.41), (7.2, 5.88-i*.08, -1.41),
                     rng.uniform(.38, 1.44), .035 if i else .063)
        # A coil of slack at one end, with a service drop to the shop.
        x = sign*7.2
        kit.cord((x,5.56,-1.41), (x*.72,3.91,-1.38), .42, .039)
        for j in range(3):
            def loop(k):
                theta = k*tau/14
                return (x-.26*sign+(.28+.036*j)*cos(theta), 5.21+.43*sin(theta), -1.49-.02*j)
            for k in range(14):
                a, b = loop(k), loop(k+1)
                kit.panel([a,b,(b[0],b[1],b[2]+.05),(a[0],a[1],a[2]+.05)],IRON)
        x = 6.52*sign
        # A suspended board faces both approaches. Vary the drop and reach.
        reach = 2.14 + .27*variant
        box(x, 3.93, -reach*.5, .11, .09, reach+.14, IRON)
        for z in (-.32, .35-reach):
            box(x, 3.77, z, .045, .34, .045, IRON)
        box(x, 3.18, -reach*.5, .13, .97, reach, trim)
        for side in (-1, 1):
            kit.print_board(12+variant, x+.074*side, 3.18, -reach*.5, reach-.05, .93, side=side)
    elif style == 2:  # Gulshan, bronze fins and a cantilevered entrance
        trim = [0xA88351, 0x486772, 0xCCB087, 0x335362][variant]
        box(0, 3.73, -.94, 14.9, .22, 3.16, 0x283743)
        box(0, 3.77, -2.55, 14.9, .15, .11, trim)
        box(0, 3.62, -2.42, 14.5, .035, .075, (0xFCE2A7, 0))
        for x in (-7.14, 7.14):
            box(x, 1.82, -.28, .43, 3.64, 1.24, 0x393F42)
            box(x, 1.82, -.92, .12, 3.64, .06, trim)
        for i in range(1 + variant%2):
            kit.module(modules['SunScreen'], sign*(6.04-i*2.42), 3.84, -.51)
        box(0, 6.73, -.26, 14.9, .15, 1.52, 0xECE7D8)
    elif style == 3:  # Mirpur, raw concrete bays, partial infill and site hoardings
        for x in (-7.18, -2.4, 2.4, 7.18):
            box(x, 5.08, -.29, .42, 3.04, 1.6, STONE)
        for y in (3.73, 6.54):
            box(0, y, -.35, 14.87, .34, 1.76, STONE)
        box(4.76*sign, 5.09, -.32, 4.35, 2.6, .62, BRICK)
        box(0, 4.28, -.32, 4.42, .79, .62, BRICK)
        kit.print_board(4+variant, 4.76*sign, 5.23, -.66, 4.14, 1.68, .02)
        # The side elevations often face a lane. Continue the frame around
        # both corners, alternating open bays and painted sections of wall.
        for side in (-1, 1):
            for z in (1, 5.7, 10.4, 15.1):
                box(side*7.37, 3.27, z, .46, 6.54, .35, STONE)
            for y in (3.73, 6.54):
                box(side*7.37, y, 8.05, .46, .34, 14.44, STONE)
            bay = (variant + side) % 3
            box(side*7.33, 5.08, 3.35+4.7*bay, .42, 2.68, 4.42, BRICK)
            z = 5.7 if side == sign else 10.4
            box(side*7.33, 1.8, z, .42, 3.6, 9.4, BRICK)
            if side == sign:
                kit.print_board(variant, side*7.56, 1.97, z-2.35, 2.98, 1.39, side=side)
        for i in range(3):
            kit.tube((-6.89+i*.24, 0, -.19), (-6.89+i*.24, 4.08, -.15), .063, 0x997548)
        if variant != 2:
            kit.washing(-sign*4.24, rng)
    elif style == 4:  # Dhanmondi, warm brick piers and planted verandas
        box(0, 3.8, -.51, 14.83, .34, 2.32, BRICK)
        for x in (-7.12, 7.12):
            box(x, 3.21, -.12, .61, 6.42, 1.44, BRICK)
        for x in (5.73, 3.76):
            kit.module(modules['BrickScreen'], sign*x, 4.02, -.9)
        for i in range(3):
            box(0, 4.21+.29*i, -1.34, 14.14, .065, .09, 0x384944)
        for x in (-6.78, -2.22, 2.22, 6.78):
            box(x, 4.38, -1.34, .08, .96, .08, IRON)
        kit.planter(-4.43*sign, 4.05, rng)
        kit.planter(.21, 4.05, rng)
        box(0, 6.48, -.51, 14.83, .21, 2.32, 0xF1DABD)
    else:
        kit.washing(sign*3.5, rng)
    if style not in (2, 4):
        # Layered paper on a narrow notice board at the end of the row.
        x = sign*6.81
        box(x, 1.09, .22, 1.24, 2.18, .82, 0x51443B)
        for i in range(2+variant%3):
            kit.print_board(8+(i+variant)%4, x+.06*sin(i*2), .46+.47*i,
                            -.21-i*.021, 1.15, .55, rng.uniform(-.1, .1))
        if variant in (0, 3):
            kit.print_board(1+style%3, x, 1.68, -.29, 1.19, .63, -.04)
    return kit


def roof(unfinished):
    kit = StreetKit()
    box = kit.box
    if unfinished:
        for x in (-6.9, -2.3, 2.3, 6.9):
            for z in (-6.53, 6.53):
                box(x, 1.39, z, .42, 3.36, .42, STONE)
                for dx in (-.13, .13):
                    box(x+dx, 3.58, z, .044, 1.2, .044, 0x774533)
        for z in (-6.53, 6.53):
            box(0, 2.95, z, 14.3, .4, .47, STONE)
            box(-4.6, 1.24, z, 4.21, 2.65, .26, BRICK)
            box(0, .48, z, 4.21, 1.21, .26, BRICK)
        for x in (-6.9, 6.9):
            box(x, 2.95, 0, .42, .4, 13, STONE)
    else:
        # One turned shell with rolled ribs and a domed shoulder. Keep the
        # plinth and inlet inside the original roof socket on setback lots.
        box(0,.285,0,2.61,.57,2.61,STONE)
        profile = [(.56,1.01,P.Ink), (.67,1.13,P.Ink)]
        for y in (.83,1.44,2.05):
            profile.extend(((y,1.13,P.Ink), (y+.055,1.19,P.River),
                            (y+.14,1.19,P.River), (y+.195,1.13,P.Ink)))
        profile.extend(((2.51,1.13,P.Ink), (2.69,1.06,P.Ink), (2.83,.89,P.Ink),
                        (2.91,.56,P.Ink), (3.01,.56,P.Peacock), (3.08,.48,P.Mint)))
        prev = None
        for y,r,colour in profile:
            ring = [(r*cos(i*tau/14),y,r*sin(i*tau/14)) for i in range(14)]
            if prev:
                kit.strip(prev+prev[:1],ring+ring[:1],[colour]*14)
            prev = ring
        kit.panel(ring[::-1],P.Peacock)
        pipe = [(1.27,0,0),(1.27,3.13,0),(1.21,3.26,0),(1.08,3.32,0),
                (.47,3.32,0),(.34,3.26,0),(.28,3.13,0),(.28,3.05,0)]
        for a,b in zip(pipe,pipe[1:]):
            kit.tube(a,b,.06,(P.Butter,74),6)
    return kit


def motorbike():
    kit = StreetKit()
    box, tube = kit.box, kit.tube
    chrome = 0xB3B6AE
    for x in (-.69,.69):
        for i in range(14):
            def rim(k):
                return (x+.271*cos(k*tau/14),.332+.271*sin(k*tau/14),0)
            tube(rim(i), rim(i+1), .064, 0x212127)
            tube((x,.332,0),rim(i),.012,chrome,3)
        tube((x,.332,-.09),(x,.332,.09),.082,IRON,8)
    for z in (-.086,.086):
        tube((.69,.332,z),(.43,1.08,z),.037,chrome)
        tube((-.69,.332,z),(-.38,.79,z),.029,IRON)
        tube((-.69,.332,z),(.18,.38,z),.033,IRON)
        tube((-.69,.308,z*2),(.08,.276,z*2),.063,chrome,7)
    box(-.02,.53,0,.44,.35,.32,IRON)
    for i in range(4):
        box(.064,.5+i*.051,0,.31,.02,.36,chrome)
    tube((-.72,.68,0),(.35,.77,0),.134,0x8D271B,8)
    tube((-.76,.79,0),(-.014,.76,0),.109,0x232028,8)
    tube((.055,.81,0),(.37,.86,0),.17,0xBA3823,8)
    tube((.46,.95,0),(.65,.95,0),.119,(0xF6D598,74),10)
    tube((.41,1.09,-.35),(.41,1.09,.35),.033,IRON)
    box(-.87,.73,0,.099,.091,.22,0xEC3821)
    return kit


def delivery_crate(b, x, y, z, colour, stock):
    """Slatted returnable box with a handhold and a top row of produce."""
    b.box(x, y+.13, z, .585, .26, .32, 0x422F32)
    for dy in (.056, .151, .257):
        b.box(x, y+dy, z, .64, .074, .352, colour)
    for side in (-1, 1):
        b.box(x+side*.274, y+.16, z-.177, .046, .32, .032, colour)
        b.box(x+side*.201, y+.305, z-.17, .235, .076, .038, colour)
    b.box(x, y+.354, z, .65, .044, .368, colour)
    if stock:
        for i in (-1, 0, 1):
            b.tube((x+i*.19,y+.307,z), (x+i*.19,y+.416,z), .092, stock, 7)
            b.box(x+i*.19, y+.424, z, .077, .02, .043, P.Leaf)


def loaded_cart(module):
    b = StreetKit()
    b.module(module)
    # Beneath the handles, between the cart axle and the trestle.
    delivery_crate(b, .302, 0, -.281, P.Peacock, P.Mango)
    return b.arrays()


def mason_supplies(module):
    b = StreetKit()
    b.module(module)
    # A pointed mortar trowel laid across the top cement sack.
    b.panel([(.49,.51,-.34),(.65,.51,-.088),(.764,.51,-.282)], (0x94AAA5,74))
    b.tube((.696,.518,-.19),(.754,.568,-.16),.016,IRON)
    b.tube((.754,.568,-.16),(.979,.588,-.042),.035,P.Hibiscus,7)
    return b.arrays()


def drain_covers():
    """Three mismatched precast lids and a slotted iron replacement."""
    b = StreetKit()
    b.box(0, .07, 0, 1, .14, 1, 0x342E33)
    for z in (-.46, .46):
        b.box(0, .28, z, 1, .56, .08, 0x705B51)
    for i, (h, colour) in enumerate(((.78, 0xBBAC94), (1, 0xCFBFA3), (.65, 0xA6947E))):
        x = -.372 + .248*i
        # Clip a different corner of each lid. Shallow bevel around the rim.
        cut = .018 + .012*i
        outline = [(-.119, -.405), (-.119, .405), (.119-cut, .405),
                   (.119, .405-4*cut), (.119, -.405)]
        rings = [[(x+u*r, y, z*r) for u, z in outline]
                 for y, r in ((.13, 1), (h-.19, 1), (h, .94))]
        b.strip(rings[0]+rings[0][:1], rings[1]+rings[1][:1], [0x817568]*5)
        b.strip(rings[1]+rings[1][:1], rings[2]+rings[2][:1], [0xE1D0B6]*5)
        b.panel(rings[2], (colour, CONCRETE))
        for z in (-.263, .263):
            b.box(x, h-.04, z, .053, .09, .061, 0x524844)
    # Rust collects where the slats meet the frame. Leave the void
    # between ribs dark enough to see through the rain film.
    for i in range(7):
        x = .265+.036*i
        b.box(x, .46, 0, .019, .58, .85, (0x526162,74))
        for z in (-.38,.38):
            b.box(x, .749, z, .019, .019, .078, 0x995338)
    b.box(.373, .51, 0, .244, .55, .081, (0x758284,74))
    for z in (-.447,.447):
        b.box(.373,.616,z,.251,.22,.098,IRON)
        for x in (.273,.472):
            b.box(x,.749,z,.022,.046,.059,(0xC18F58,74))
    return b


def garage_ramp():
    """Unit wedge. The street sets the run and actual kerb rise."""
    b = StreetKit()
    # The two concrete wheel tracks have inset traction grooves.
    def point(x, t):
        return (x, t, t-.5)
    for lo, hi, colour in ((-.5, -.435, 0xE9CC98), (-.435, -.135, 0xAD9D8A),
                           (-.135, .135, 0x8F8173), (.135, .435, 0xBAA997), (.435, .5, 0xE9CC98)):
        count = 6 if hi-lo > .28 else 1
        for i in range(count):
            a, c = i/count, (i+1)/count
            mid = c-.031 if count > 1 else c
            b.panel([point(lo, a), point(lo, mid), point(hi, mid), point(hi, a)], colour)
            if mid < c:
                b.panel([point(lo, mid), point(lo, c), point(hi, c), point(hi, mid)], 0x665A54)
    for x in (-.5, .5):
        wall = [point(x, 0), (x, 0, .5), point(x, 1)]
        b.panel(wall if x < 0 else wall[::-1], 0x786550)
    return b


def transformer():
    """Finned tank on a braced rack beyond the last pole of a span."""
    b = StreetKit()
    for x in (-.14, .14):
        b.box(x, 3.52, .61, .09, .11, 1.42, IRON)
        b.tube((x, 2.78, 0), (x, 3.5, 1.18), .04, IRON)
    for z in (.33, 1.1):
        b.box(0, 3.62, z, 1.16, .095, .14, 0x687777)
    b.box(0, 4.21, .74, .89, 1.1, .84, P.Peacock)
    for y in (3.73, 4.78):
        b.box(0, y, .74, 1.03, .085, .99, 0x375357)
    for side in (-1, 1):
        for i in range(7):
            b.box(.49*side, 4.22, .409+i*.11, .19, .76, .051, 0x648E8A)
        b.box(.59*side, 4.18, .74, .03, .32, .29, P.Mango)
        # Enamel high-voltage plate.
        for a, c in [((.77, 4.31), (.68, 4.18)), ((.68, 4.18), (.8, 4.18)), ((.8, 4.18), (.71, 4.06))]:
            b.tube((.612*side, a[1], a[0]), (.612*side, c[1], c[0]), .019, P.Ink)
    for i in (-1, 0, 1):
        x = .31*i
        b.tube((x, 4.8, .74), (x, 5.29, .74), .049, P.Chai, 8)
        for j in range(3):
            y = 4.87+j*.124
            b.tube((x, y, .74), (x, y+.06, .74), .099, P.Butter, 8)
        lead = [(x, 5.29, .74), (x, 5.61, .81), (x, 5.91, .66), (.42*i, 6.25, 0)]
        for a, c in zip(lead, lead[1:]):
            b.tube(a, c, .024, P.Ink)
    return b


def bundled_lines(lines):
    # Lash a twisted service bundle to the lower rail. Keep the cross section
    # independent of span length, including on the 100 m Road 5 run.
    b = StreetKit()
    b.module(lines)
    for strand in range(3):
        last = None
        for i in range(25):
            t = i/24
            phase = tau*(2*t+strand/3)
            x = .26+.044*cos(phase)
            y = 6.06-4*t*(1-t)*1.45+.044*sin(phase)
            z = 6*t-3
            row = [(x+.041*cos(j*tau/5), y+.041*sin(j*tau/5), z) for j in range(6)]
            if last:
                b.strip(last, row, [0x24222C if strand else 0x44383B]*5)
            if strand == 0 and i in (4, 8, 12, 16, 20):
                b.tube((.26, y-.044*sin(phase), z-.016), (.26, y-.044*sin(phase), z+.016),
                       .095, 0xA07147, 8)
            last = row
    return b


def courtyard_pots():
    """A perforated red brick wall with clay pots and a fan of canna leaves."""
    b = StreetKit()
    b.box(0,.09,0,3.35,.18,.86,STONE)
    for i in range(3):
        for j in range(7-i%2):
            b.box((j-3+.5*(i%2))*.47,.27+i*.19,0,.42,.18,.68,
                  BRICK if (i+j)%3 else P.Chai)
    b.box(0,.8,0,3.35,.12,.82,P.Butter)
    for j,x in enumerate((-1.09,0,1.09)):
        b.tube((x,.86,0),(x,1.21,0),.29,P.Chai,8)
        b.tube((x,1.18,0),(x,1.3,0),.35,P.Coral,8)
        b.tube((x,1.3,0),(x,1.32,0),.29,WOOD,8)
        for i in range(7):
            a = tau*i/7+j
            ox,oz = .48*cos(a),.48*sin(a)
            # Fold each blade along a lighter central ridge.
            tip = (x+ox,1.62+.17*((i+j)%4),oz)
            root = (x,1.31,0)
            mid = (x+ox*.46,tip[1]-.03,oz*.46)
            for s,colour in ((-1,P.Leaf),(1,P.Lime if i%3 else P.Jade)):
                edge = (mid[0]-s*.29*oz,mid[1]-.12,mid[2]+s*.29*ox)
                b.panel([root,edge,mid][::s],colour)
                b.panel([mid,edge,tip][::s],colour)
    return b


def cloth_rack():
    """Rolled cloth below striped saris hanging over a bamboo crossbar."""
    b = StreetKit()
    for x in (-1.32,1.32):
        b.box(x,.08,0,.28,.16,1.02,WOOD)
        b.tube((x,.14,0),(x,2.57,0),.062,P.Chai)
        b.tube((x,2.29,0),(x,2.47,0),.083,P.Butter)
    b.tube((-1.5,2.38,0),(1.5,2.38,0),.061,WOOD)
    b.box(0,.33,0,2.76,.24,.86,P.Plum)
    for j,colour in enumerate((P.Hibiscus,P.Mango,P.Peacock,P.Rose,P.Indigo)):
        x = (j-2)*.49
        for z in (-.24,.21):
            b.tube((x,.47,z),(x,.98+.11*((j+int(z>0))%3),z),.193,colour,8)
        for k in range(4):
            def hem(i,t):
                return (x+.108*(i-2),2.45-t*(1.42-.13*(j%3)),-.07-.06*(i%2)-t*.24)
            for lo,hi,tint in ((0,.71,colour),(.71,.76,P.Butter),(.76,.85,P.Plum),
                               (.85,.88,P.Butter),(.88,1,colour)):
                b.panel([hem(k,hi),hem(k,lo),hem(k+1,lo),hem(k+1,hi)],tint)
    return b


def avenue_hedge():
    """Long limestone planter and a row of clipped, rounded shrubs."""
    b = StreetKit()
    b.box(0,.085,0,4.44,.17,.85,P.Ink)
    b.box(0,.41,0,4.62,.53,.96,P.Cream)
    b.box(0,.69,0,4.7,.12,1.04,P.River)
    b.box(0,.76,0,4.55,.04,.92,WOOD)
    for i in range(5):
        x = (i-2)*.88
        for y,r in ((.77,.37),(1.08,.52),(1.37,.46),(1.52,.28),(1.57,.01)):
            ring = [(x+r*cos(tau*k/8),y,r*sin(tau*k/8)) for k in range(9)]
            if y > .77:
                b.strip(prev,ring,[P.Leaf if y>1.37 else P.Bottle if (i+k)%3 else P.Jade for k in range(8)])
            prev = ring
        # Low white blossoms follow the clipped hedge, inside its silhouette.
        for j in range(3):
            a = (i+j*2)*1.23
            for k in range(4):
                def bloom(t, r):
                    u = t*tau/4
                    return (x+.479*cos(a)-r*sin(a)*cos(u), 1.36+r*sin(u), .479*sin(a)+r*cos(a)*cos(u))
                b.panel([bloom(k,0),bloom(k-.52,.058),bloom(k,.108),bloom(k+.52,.058)], P.Cream)
    return b


def lake_rail():
    """Open wave panels between capped masonry posts keep the water visible."""
    b = StreetKit()
    for x in (-2.06,2.06):
        b.box(x,.57,0,.33,1.14,.37,P.Cream)
        b.box(x,.13,0,.46,.26,.52,P.Peacock)
        b.box(x,1.15,0,.46,.13,.5,P.Saffron)
        b.box(x,1.25,0,.38,.08,.41,P.Butter)
    for y in (.23,1.05):
        b.tube((-1.92,y,0),(1.92,y,0),.061,P.Peacock,8)
    for i in range(4):
        x = (i-1.5)*.94
        b.box(x-.47,.64,0,.052,.82,.06,P.River)
        for s in (-1,1):
            arc = [(x+.94*(k/8-.5),.64+s*.33*sin(tau*k/16),0) for k in range(9)]
            for a,c in zip(arc,arc[1:]):
                b.tube(a,c,.036,P.Lagoon if s==1 else P.River)
    # Brass water lilies sit in the open wave panels. Both faces are
    # visible from the promenade and the opposite shore.
    for x in (-.94,.94):
        for side in (-1,1):
            z = side*.075
            b.box(x,.6,z*.5,.13,.2,.084,P.Peacock)
            for j in range(-2,3):
                a = j*.55
                def petal(r,w):
                    return (x+r*sin(a)+w*cos(a), .48+r*cos(a)-w*sin(a), z-.003*side*abs(j))
                b.panel([petal(0,0),petal(.22,-.091),petal(.41,0),petal(.22,.091)][::side],
                        (P.Butter if j%2 else P.Saffron,75))
    return b


# District fittings share the facade atlas and a four-and-a-half metre bay.
# The back rail meets the wall at Z=0. Keep the bottom above the shop lintel.
def window_garden(variant):
    b = StreetKit()
    rng = random.Random(81 + variant)
    clay, rim = ((P.Chai, P.Papaya), (P.Peacock, P.Mint))[variant]
    for x in (-1.56, 1.56):
        b.box(x, .11, -.38, .12, .22, .82, IRON)
    b.box(0, .31, -.4, 4.1, .38, .76, (clay, 76))
    b.box(0, .48, -.4, 4.22, .09, .8, rim)
    b.box(0, .53, -.4, 4, .03, .65, WOOD)
    for i in range(19):
        x = (i-9)*.207
        top = rng.uniform(.85, 1.64)
        dx = rng.uniform(-.25, .25)
        root = (x, .52, -.37)
        tip = (x+dx, top, -.75)
        fold = (x+dx*.6, top*.77, -.9)
        for side, tint in ((-1, P.Leaf), (1, P.Lime if i%3 else P.Jade)):
            edge = (x+dx*.5+side*.21, top*.78, -.7)
            b.panel([root, edge, fold][::side], tint)
            b.panel([fold, edge, tip][::side], tint)
        if i%3 != variant:
            b.panel([(x-.17,.65,-.83), (x+.13,.65,-.86),
                     (x+dx,rng.uniform(.02,.36),-.99)], P.Bottle if i%2 else P.Leaf)
        else:
            # Five cut petals at the tip of a flowering stem.
            for j in range(5):
                def petal(k, r):
                    a = k*tau/5
                    return (x+dx+r*cos(a), top+r*sin(a), -.78)
                b.panel([petal(j,0), petal(j-.55,.092), petal(j,.164),
                         petal(j+.55,.092)], (P.Hibiscus, P.Mango)[variant])
    return b


def bazaar_cloth(variant):
    b = StreetKit()
    dyes = ((P.Hibiscus, P.Mango, P.Plum, P.Coral),
            (P.Peacock, P.Rose, P.Indigo, P.Saffron))[variant]
    for x in (-1.88, 1.88):
        b.box(x, .94, -.055, .1, 1.92, .15, WOOD)
        b.box(x, 1.85, -.42, .09, .1, .88, WOOD)
    b.tube((-2.21,1.85,-.84), (2.21,1.85,-.84), .064, P.Chai)
    for j, dye in enumerate(dyes):
        x = (j-1.5)*1.04
        drop = 1.82-.19*((j+variant)%3)
        # Carry the woven borders over each pleat. Paint the lozenge
        # directly into the central stripe to avoid a coplanar decal.
        def point(u, v):
            return (x+u, 1.91-v*drop, -.94-.065*cos(tau*u*2)-.11*v)
        for i in range(4):
            left, right = -.5+.25*i, -.25+.25*i
            for top, bottom, colour in ((0,.08,P.Butter),(.08,.63,dye),(.63,.69,P.Cream),
                                        (.69,.85,P.Bottle),(.85,.9,P.Butter),(.9,1,dye)):
                a,c = point(left,top), point(right,bottom)
                p,q = point(right,top), point(left,bottom)
                if top == .69:
                    mid = [tuple((v+w)/2 for v,w in zip(u,t)) for u,t in ((a,p),(p,c),(c,q),(q,a))]
                    b.panel(mid, P.Mango)
                    for k, corner in enumerate((a,p,c,q)):
                        b.panel([corner,mid[k],mid[k-1]], colour)
                else:
                    b.panel([a,p,c,q], colour)
    return b


def avenue_fins(variant):
    b = StreetKit()
    enamel, metal = ((P.Indigo, 0xD59D53), (P.Peacock, 0xEDC787))[variant]
    for y in (.09, 2.42):
        b.box(0,y,-.33,4.4,.16,.68,enamel)
        b.box(0,y,-.68,4.41,.05,.045,(metal,75))
    for j in range(9):
        x = .49*(j-4)
        reach = .86 if j%4 == 0 else .65
        b.box(x,1.25,-reach/2,.083,2.39,reach,enamel)
        b.box(x,1.25,-reach,.104,2.39,.06,(metal,75))
    return b


def workshop_shade(variant):
    b = StreetKit()
    for x in (-1.83, 1.83):
        b.tube((x,.06,0), (x,.38,-.92), .052, IRON)
    for i in range(24):
        def ridge(j, z):
            return ((j-12)*.18, .86+.41*z+.085*(j%2), z)
        b.panel([ridge(i,0), ridge(i+1,0), ridge(i+1,-1.1), ridge(i,-1.1)],
                (0x829696, 0xB75E40)[variant] if i%2 else 0xBAC6BD)
    b.box(0,.38,-1.09,4.36,.17,.08,(P.Rose,P.Mango)[variant])
    return b


def lakeside_brow(variant):
    b = StreetKit()
    b.box(0,.15,-.46,4.44,.18,.92,P.Cream)
    for i in range(16):
        def edge(j, y):
            return ((j-8)*.275, y+.075*sin(tau*j/8), -.94)
        b.panel([edge(i,.16), edge(i,.32), edge(i+1,.32), edge(i+1,.16)],
                (P.Peacock,P.River)[variant])
    return b


def additions(atlas, modules):
    # IDs shared with Streetscape.cpp and World.cpp. All share one texture.
    for style in range(5):
        for variant in range(4):
            model = 960+4*style+variant
            arrays = list(frontage(style, variant, modules).arrays())
            if model == 960:
                arrays[6] = atlas
            yield model, f'front_{style}_{variant}', arrays
    tea = StreetKit()
    tea.module(modules['ChaCart'])
    tea.module(modules['TradeSign'], 0, 1.965, -.55)
    yield 980, 'tea', tea.arrays()
    yield 981, 'motorbike', motorbike().arrays()
    yield 982, 'Builders', mason_supplies(modules['Builders'])
    yield 983, 'cistern', roof(False).arrays()
    yield 984, 'extension', roof(True).arrays()
    for i, name in enumerate(('Bicycle', 'BenchPot', 'FruitCart', 'NoticeBin', 'Pole'), 985):
        yield i, name, loaded_cart(modules[name]) if name == 'FruitCart' else modules[name]
    yield 990, 'Lines', bundled_lines(modules['Lines']).arrays()
    yield 552, 'DrainCovers', drain_covers().arrays()
    yield 553, 'GarageRamp', garage_ramp().arrays()
    yield 554, 'Transformer', transformer().arrays()
    yield 556, 'CourtyardPots', courtyard_pots().arrays()
    yield 557, 'ClothRack', cloth_rack().arrays()
    yield 558, 'AvenueHedge', avenue_hedge().arrays()
    yield 559, 'LakeRail', lake_rail().arrays()
    # Pairs in DistrictKit order. The same two finishes recur along a street.
    for i, kit in enumerate((window_garden, bazaar_cloth, avenue_fins, workshop_shade, lakeside_brow)):
        for variant in (0, 1):
            yield 611+2*i+variant, kit.__name__+str(variant), kit(variant).arrays()


def seated_legs(b, x, y, z, knees, floor, cloth):
    """Sit on a cushion at y, reaching forward along +Z to the footboard."""
    for side in (-1,1):
        hip = (x+side*.022,y+.016,z)
        knee = (x+side*.025,y+.012,knees)
        ankle = (x+side*.024,floor+.02,knees-.005)
        b.tube(hip,knee,.02,cloth,8)
        b.tube(knee,ankle,.016,cloth,8)
        b.tube((ankle[0],floor+.005,knees+.01),(ankle[0],floor+.018,knees+.01),.019,P.Chai,8)
        b.box(ankle[0],floor+.004,knees+.008,.034,.008,.055,P.Ink)


def cycle_lap():
    # Bus passengers share the same bust. Only the open cycle needs
    # the longer seated pose down to its tread, in eye-relative space.
    b = StreetKit()
    seated_legs(b,0,.308-.444,0,.13,.166-.444,P.Plum)
    return b.arrays()


def bus_door(side):
    """One sliding leaf in body space. Its closed position is also baked into the distant bus."""
    b = StreetKit()
    x = side*.256
    b.box(x,.207,.22,.012,.204,.22,(P.Peacock,245))
    for z in (.118,.322):
        b.box(x,.323,z,.012,.436,.016,P.Ink)
    b.box(x,.534,.22,.012,.022,.218,P.Ink)
    b.box(x,.305,.22,.014,.016,.218,P.Ink)
    b.panel([(x,y,z) for y,z in ((.312,.125),(.312,.315),(.524,.315),(.524,.125))],
            (0x354f68,201))
    for y,colour in ((.278,P.Cream),(.165,P.Mango)):
        b.box(x,y,.22,.015,.012,.209,(colour,245))
    b.tube((side*.266,.243,.299),(side*.266,.366,.299),.005,(P.Mango,75))
    return b.arrays()


def transit_cabin(bus):
    """Fittings in chassis coordinates, shared across the bus liveries."""
    b = StreetKit()
    trim = (0xb2aaa0,75)
    black = 0x252526
    if bus:
        # Recess the steps between the two openings. Keep the second
        # window free for the boarding animation on either pavement.
        for start, end in ((-.765,.115),(.325,.765)):
            b.box(0,.235,(start+end)/2,.457,.018,end-start,0x484139)
        b.box(0,.235,.22,.245,.018,.21,0x484139)
        b.box(0,.344,.741,.436,.063,.107,(0x484641,247))
        b.box(0,.378,.76,.43,.007,.085,black)
        b.tube((.117,.319,.763),(.117,.367,.709),.012,black,8)
        ring = [(.117+.049*cos(i*tau/16),.369+.029*sin(i*tau/16),.709+.039*sin(i*tau/16))
                for i in range(16)]
        for a,c in zip(ring,ring[1:]+ring[:1]):
            b.tube(a,c,.004,black)
        for i in (0,5,10):
            b.tube((.117,.367,.709),ring[i],.006,black)
        for s in (-1,1):
            # Aisle rails, grab loops and seat backs aligned to passenger rows.
            b.tube((s*.077,.523,-.751),(s*.077,.523,.621),.004,trim)
            for row,z in enumerate((.444,.006,-.154,-.314,-.474,-.634)):
                x = s*.15
                b.box(x,.301,z,.139,.023,.119,(P.Bottle,247))
                b.box(x,.361,z-.054,.14,.129,.023,(P.Peacock,247))
                # The contrasting head cloth folds over the top, leaving
                # the aisle and the seated silhouettes clear.
                b.box(x,.406,z-.054,.122,.042,.028,(P.Butter,247))
                b.box(x,.392,z-.054,.123,.006,.029,(P.Coral,247))
                for dx in (-.052,.052):
                    b.tube((x+dx,.309,z-.039),(x+dx,.384,z-.039),.005,(P.Jade,247),5)
                b.tube((x-.055,.434,z-.054),(x+.055,.434,z-.054),.004,trim)
                b.tube((s*.077,.522,z),(s*.077,.483,z),.003,0x47362a)
                b.tube((s*.077,.483,z-.012),(s*.077,.483,z+.012),.004,0xe7ad37)
                if row%2==0:
                    b.tube((s*.077,.244,z-.057),(s*.077,.534,z-.057),.004,trim)
    else:
        seated_legs(b,-.05,.249,-.137,-.042,.110,P.Ink)
        seated_legs(b,0,.198,.067,.117,.110,P.Indigo)
        b.box(0,.269,-.192,.275,.071,.019,(0x6b402c,247))
        b.box(0,.243,-.131,.279,.012,.102,(0x7d482d,247))
        for i in range(-5,6):
            b.tube((i*.024,.249,-.185),(i*.024,.301,-.185),.012,(P.Chai,247),8)
        b.tube((-.131,.304,-.184),(.131,.304,-.184),.004,(P.Butter,247),6)
        b.box(0,.232,.036,.112,.073,.017,(0x4f362b,247))
        b.tube((0,.201,.164),(0,.269,.147),.007,trim)
        b.tube((-.071,.268,.147),(.071,.268,.147),.005,trim)
        for s in (-1,1):
            b.tube((s*.04,.268,.147),(s*.081,.261,.138),.007,black)
        b.box(.091,.264,.184,.054,.035,.029,black)
        b.box(.091,.264,.168,.042,.022,.003,0x76a699)
    return b.arrays()
