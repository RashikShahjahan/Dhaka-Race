"""Instanced street additions. The fronts start at the shop's outer edge,
span 15 local units and face -Z. Pavement props have their own site bounds."""
from math import cos, sin, tau, hypot
import random
import struct

from vehicles import Body

IRON, WOOD, STONE = 0x373639, 0x79422A, (0xBEAC91, 72)
BRICK = (0xAD5439, 76)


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
        self.cord((x-2.6, 5.98, -.61), (x+2.6, 5.98, -.61), .23, .032)
        for dx in (-2.6, 2.6):
            self.box(x+dx, 5.98, .18, .07, .07, 1.7, IRON)
        for i in range(5):
            left = x-2.42+i
            color = rng.choice([0x19877F, 0xD45240, 0xF1D7AF, 0xE39927, 0x39649C, 0xB33156])
            length = rng.uniform(.72, 1.52)
            def hem(j, t):
                dx = left+j*.21-x
                return (x+dx+.13*t, 5.75+.23*(dx/2.6)**2-length*t+.03*sin(j*3.7)*t,
                        -.61-t*(.16+.1*sin(j*2.5)))
            for j in range(4):
                for a, b, tint in ((0, .84, color), (.84, .91, 0xF4D8A2), (.91, 1, color)):
                    self.panel([hem(j,b), hem(j,a), hem(j+1,a), hem(j+1,b)], tint)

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


def frontage(style, variant):
    kit = StreetKit()
    box = kit.box
    rng = random.Random(29*style+variant)
    sign = -1 if variant%2 else 1
    if style == 1:  # Old Dhaka, deep shaded galleries and projecting trade signs
        trim = [0x2A796C, 0x89362D, 0x315665, 0x964936][variant]
        box(0, 3.78, -.25, 14.94, .26, 2.16, trim)
        box(0, 3.92, -1.33, 15, .09, .12, 0xF1B558)
        for x in (-7, -3.5, 0, 3.5, 7):
            box(x, 5.17, -1.15, .16, 2.65, .16, trim)
            for y in (4.05, 6.21):
                box(x, y, -1.15, .32, .16, .32, 0xE9BE84)
        for x in (-5.25, -1.75, 1.75, 5.25):
            for k in range(10):
                def arch(i):
                    return (x-1.75*cos(i*tau/20), 5.48+.91*sin(i*tau/20), -1.17)
                a, b = arch(k), arch(k+1)
                kit.panel([a, (a[0],6.55,-1.17), (b[0],6.55,-1.17), b], trim)
        box(0, 4.79, -1.19, 14, .08, .08, trim)
        for i in range(52):
            box(-6.86+i*.27, 4.34, -1.18, .048, .87, .05, trim)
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
        for i in range(5+variant):
            box(sign*(7.15-i*.62), 5.25, -.3, .15, 2.98, 1.42, trim)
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
        for i in range(9):
            box(sign*(6.5-.42*i), 5.18, -.92, .17, 2.64, .58, WOOD)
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
        box(0, .19, 0, 2.61, .76, 2.61, STONE)
        kit.tube((0,.55,0), (0,2.88,0), 1.15, 0x222831, 14)
        for i in range(5):
            y = .72+i*.51
            kit.tube((0,y,0), (0,y+.09,0), 1.19, 0x353D42, 14)
        kit.tube((0,2.87,0), (0,3.09,0), .57, 0x22282B, 12)
        box(1.27, 1.62, 0, .12, 3.48, .12, 0x879693)
        box(.94, 3.32, 0, .77, .12, .12, 0x879693)
    return kit


def tea():
    kit = StreetKit()
    box = kit.box
    box(0,.51,0,2.38,.99,.87,WOOD)
    box(0,1,0,2.52,.09,1.03,0xDEB66B)
    kit.print_board(12,0,.54,-.445,2.23,.78)
    for x in (-1.13, 1.13):
        box(x,1.58,.36,.083,1.89,.08,WOOD)
        kit.tube((x,1.68,.36),(x,2.36,-.68),.039,IRON)
    for i in range(12):
        x = (i-5.5)*.23
        tint = 0xB83421 if i%2 else 0xEFB64B
        kit.panel([(x-.116,2.35,-.81),(x-.116,2.58,.63),(x+.116,2.58,.63),(x+.116,2.35,-.81)],tint)
        box(x,2.26,-.81,.23,.2,.04,tint)
    kit.print_board(0,0,2,-.52,1.52,.52)
    box(0,2,-.475,1.54,.54,.08,IRON)
    for x in (-.64,.64):
        box(x,2.26,-.49,.03,.43,.03,IRON)
    # Kettle with raised handle, biscuit jars and clay cups.
    kit.tube((-.69,1.05,0),(-.69,1.38,0),.211,0x949B98,10)
    kit.tube((-.55,1.22,0),(-.34,1.43,0),.048,0x9D9F98)
    kit.tube((-.69,1.38,0),(-.69,1.42,0),.144,IRON,10)
    for x in (-.86,-.52):
        box(x,1.47,0,.038,.22,.04,IRON)
    box(-.69,1.6,0,.36,.042,.054,IRON)
    for i in range(3):
        x = .36+i*.31
        kit.tube((x,1.04,.15),(x,1.46,.15),.14,0xDBA147,8)
        kit.tube((x,1.46,.15),(x,1.51,.15),.147,0xAB3826,8)
        kit.tube((.26*i,1.04,-.23),(.26*i,1.2,-.23),.08,0xD39B6F,8)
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


def materials():
    kit = StreetKit()
    for i in range(4):
        for j in range(6-i):
            kit.box(-.44+.25*j, .062+i*.127, -.16, .239,.12,.43,
                    [0xAD5334,0xBE613F,0x993D27][(i+2*j)%3])
    for i in range(6):
        y = .06+.09*(i//3)
        z = .16+.13*(i%3)
        kit.tube((-1,y,z),(.89-.07*i,y,z),.057,0x756556)
    return kit


def additions(atlas):
    # IDs shared with Streetscape.cpp and World.cpp. All share one texture.
    for style in range(5):
        for variant in range(4):
            model = 960+4*style+variant
            arrays = list(frontage(style, variant).arrays())
            if model == 960:
                arrays[6] = atlas
            yield model, f'front_{style}_{variant}', arrays
    for i, build in enumerate((tea, motorbike, materials)):
        yield 980+i, build.__name__, build().arrays()
    yield 983, 'cistern', roof(False).arrays()
    yield 984, 'extension', roof(True).arrays()
