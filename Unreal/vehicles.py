"""Original street vehicles. Local +Z points down the lane, +Y is up.

Loft the sill, fenders and shoulder together, then fit a separate greenhouse
to the belt line. Keep all detail inside the existing driver footprints.
"""
from math import cos, sin, pi, hypot, sqrt
import struct

# Width, height, length, paint, rear glass base/top and windscreen top/base.
# Stations are fractions of the half length, increasing towards the nose.
FLEET = {
    'taxi':             (.390, .365, .850, 0xf6af20, -.71, -.40, .21, .57),
    'sedan':            (.393, .330, .880, 0x32758a, -.73, -.39, .18, .55),
    'van':              (.407, .436, .940, 0xe1e6db, -.95, -.87, .51, .81),
    'suv':              (.410, .391, .893, 0x485466, -.94, -.76, .28, .63),
    'delivery':         (.430, .496, 1.02, 0xeee5d0, -.96, -.90, .46, .78),
    'hatchback-sports': (.384, .323, .797, 0xb73430, -.95, -.70, .27, .61),
}

# Alpha is M_Dhaka's surface finish selector.
GLASS, METAL, LAMP = (0x253c4b, 201), (0xb5c2c8, 75), (0xffeed0, 0)
BLACK, TYRE, INSET = 0x172027, (0x22252a, 244), 0x0e1418


WINDSCREEN = (0x355064, 201)


class Body:
    def __init__(self):
        self.xyz, self.normals, self.colours, self.faces = (bytearray() for _ in range(4))

    def panel(self, points, finish):
        if finish == GLASS:
            # Rolled-down side glass leaves the driver visible above the sill.
            a, b, c, d = points
            points = [a, b] + [tuple(.68*x+.32*y for x, y in zip(p, q)) for p, q in ((b, c), (a, d))]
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
            tint = rgb
            if finish == WINDSCREEN:
                tint = 0x58768a if p[1] > a[1]+.04 else 0x243948
            self.colours.extend((*tint.to_bytes(3, 'big'), tag))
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


def vehicle(name, axles=None):
    width, height, length, paint, rear, back, front, hood = FLEET[name]
    van = name in ('van', 'delivery')
    wagon = name in ('suv', 'hatchback-sports')
    cab = name == 'taxi'
    body = Body()
    panel, box = body.panel, body.box
    w, l = width/2, length/2
    roof = height - (.033 if cab else .013 if name == 'suv' else 0)
    belt = roof * (.54 if van else .62)
    base = .05 if name == 'suv' else .038
    r = .078 if van or name == 'suv' else .068
    axle = .665 if van or wagon else .624
    colour = (paint, 245)
    dark = (int.from_bytes(bytes(int(v*.72) for v in paint.to_bytes(3, 'big')), 'big'), 245)

    def shoulder(t):
        end = max(0, (abs(t)-.8)*5)
        slope = max(0, (t-hood)/(1-hood))
        return w*(.922 - .14*end**3), belt - end**2*(.009 if van else .024) - t*.006 - .012*slope**2

    # Include exact arch samples in the loft to keep the tyre reveals clean.
    arch = 1.1*r
    stations = {-1, -.975, -.93, -.87, rear, back, -.27, 0, front, hood, .83, .92, .97, 1}
    for s in (-1, 1):
        for end in (-1, 1):
            stations.add(s*axle + end*(arch+.004)/l)
        for i in range(13):
            stations.add(s*axle + arch*cos(i*pi/12)/l)
    stations = sorted(stations)
    for side in (-1, 1):
        last = None
        for t in stations:
            x, y = shoulder(t)
            z = l*t
            q = abs(abs(t)-axle)*l
            cut = r+sqrt(max(0, arch**2-q*q)) if q <= arch+.000001 else base
            flare = max(0, 1-abs(q-arch)/.045)
            edge = side*(x+.004*flare)
            row = [(side*.64*w, cut, z), (edge*.975, cut, z), (edge, cut+.006, z),
                   (edge, cut+(y-cut)*.58, z), (side*x, y-.015, z), (side*x*.985, y-.005, z),
                   (side*x*.92, y, z), (side*x*.61, y+.006, z), (0, y+.009, z)]
            if last:
                # Stop the hood and boot at the glass. The cabin needs a recessed
                # interior instead of a body-coloured panel across the seats.
                top = 7 if rear < t <= hood else len(row)
                body.strip(last[:top], row[:top], [INSET, BLACK if wagon else dark] + [colour]*(top-3))
            last = row
        for end in (-1, 1):
            wheel(body if axles is None else axles[end], w*.94, axle*l*end, r, side)
    box(0, .092, 0, 1.29*w, .11, 1.93*l, INSET)

    box(0, .137, (hood+rear)*l/2, 1.76*w, .012, (hood-rear)*l, INSET)
    for side in (-1, 1):
        box(side*w*.829, (belt+.14)/2, (hood+rear)*l/2, .016, belt-.14, (hood-rear)*l, BLACK)

    # The cabin cross-section rolls inward over the gutters. Pillars, rubber
    # seals and glass all share edges, including on the sloped windscreen.
    pillars = [(rear, back, colour), (rear+.076, back+.075, GLASS)]
    if van or wagon:
        pillars += [(-.50, -.50, BLACK), (-.46, -.46, GLASS)]
    split = .24 if van else -.04
    pillars += [(split-.052, split-.052, BLACK), (split, split, GLASS),
                (hood-.074, front-.078, colour), (hood, front, colour)]
    centre = (back+front)/2
    for i, (_, top, finish) in enumerate(pillars):
        if top > centre:
            pillars.insert(i, (centre, centre, pillars[i-1][2]))
            break
    for side in (-1, 1):
        last = None
        for t, top, finish in pillars:
            x, y = shoulder(t)
            x *= side
            crown = .018*((2*top-back-front)/(front-back))**2
            row = [(x*.93, y-.004, t*l), (x*.91, y+.011, t*l),
                   (side*w*.774, roof-.029, top*l), (side*w*.737, roof-.013, top*l),
                   (side*w*.68, roof-.005, top*l), (side*w*.46, roof-.001, top*l), (0, roof, top*l)]
            row[2:] = [(a, b-crown, c) for a, b, c in row[2:]]
            if last:
                glass = colour if name == 'delivery' and t <= split else previous
                body.strip(last, row, [METAL if not van else dark, glass, BLACK, colour, colour, colour])
            previous, last = finish, row
            if t in (rear, hood):
                blank = name == 'delivery' and t == rear
                # Bow the glass between the pillars, sealing its top into the roof.
                end = 1 if t == hood else -1
                edge = row[:4]
                for u in (.16, .33, .5, .67, .84, 1):
                    curve = u*(2-u)
                    middle = [(a*(1-u), b+rise*curve, c+end*.012*curve)
                              for (a, b, c), rise in zip(row, (.01, .009, .013, .008))]
                    # Bowed, tinted windshield with a darker sun strip. Use a
                    # separate finish from the partially open side windows.
                    body.strip(edge, middle, [BLACK, colour if blank else WINDSCREEN, BLACK])

                    if end == 1 and .16 < u < 1:
                        # A blade follows the bowed lower edge of each glass half.
                        def blade(line, t):
                            return tuple((1-t)*a+t*b+offset for a,b,offset in
                                         zip(line[1], line[2], (0, .001, .002)))
                        panel([blade(edge, .06), blade(middle, .06),
                               blade(middle, .091), blade(edge, .091)], BLACK)
                    edge = middle
                panel(row[3:]+[edge[3]], colour)
        # Door cut lines, recessed handles, rocker trim and mirrors.
        for t in (split, hood-.08, rear+.14):
            x, y = shoulder(t)
            low = 2*r+.011 if abs(t)>.39 else base+.014
            box(side*x, (y+low)/2, t*l, .002, y-low, .003, BLACK)
            if t < hood-.08:
                box(side*(x+.002), y-.029, t*l+.046, .007, .009, .042, METAL)
        box(side*w*.903, base+.012, 0, .016, .024, 2*(axle*l-arch-.004), BLACK if wagon else dark)
        box(side*w*.89, belt+.025, (hood-.13)*l, w*.14, .013, .018, BLACK)
        def mirror(scale, depth):
            return [(side*w*(.90+.10*scale*cos(i*pi/6)), belt+.039+.014*scale*sin(i*pi/6),
                     (hood-.13)*l+depth) for i in range(13)]
        lip, rim, cap = mirror(.81, -.014), mirror(1, -.01), mirror(.76, .009)
        panel(lip[:-1], METAL)
        body.strip(lip, rim, [BLACK]*12)
        body.strip(rim, cap, [colour]*12)
        body.strip(cap, mirror(.05, .017), [colour]*12)
        if name == 'suv':
            box(side*w*.60, roof+.005, -.19*l, .014, .016, .89*l, METAL)
        if name == 'delivery':
            for j, tint in enumerate((0x0d6864, 0xe89439)):
                box(side*w*.926, belt-.032-.024*j, -.37*l, .003, .022, l, tint)
        if cab:
            for i in range(14):
                box(side*w*.928, belt-.037+.012*(i%2), -.134+.02*i, .003, .012, .02, BLACK)

    for end in (-1, 1):
        x, y = shoulder(end)
        z = end*l
        # The centre of each fascia is inset for trim, number plate and lamps.
        box(0, (base+y-.012)/2, z-end*.011, x*1.956, y-base-.012, .016, colour)
        for side in (-1, 1):
            profile = [(side*x*u, y+v, z) for u, v in
                       ((0, .009), (.61, .006), (.92, 0), (.985, -.005), (1, -.015))]
            body.strip(profile, [(a, y-.021, z) for a, _, _ in profile], [colour]*4)
        box(0, base+.017, z-end*.007, x*1.97, .034, .014, BLACK)
        box(0, base+.039, z-end*.006, x*1.98, .009, .012, dark)
        if end == 1:
            # Tapered grille with a chrome perimeter and lower intake.
            for width, depth, offset, finish in ((.555,.032,.002,METAL),(.51,.028,.001,INSET)):
                panel([(x*width*u, y-.038+depth*v, z-offset) for u,v in
                       ((-.78,-1),(.78,-1),(1,.66),(.9,1),(-.9,1),(-1,.66))],finish)
            panel([(x*u,base+v,z-.0006) for u,v in
                   ((-.52,.005),(.52,.005),(.42,.03),(-.42,.03))], INSET)
            for i in range(4):
                box(0, y-.056+.010*i, z-.0004, x*(.76+i*.04), .002, .0008, METAL if i == 3 else 0x485056)
            box(0, y-.037, z-.0003, .025, .014, .0006, METAL)
        else:
            box(0, y-.025, z+.004, 1.48*x, .009, .008, METAL)
        box(0, base+.047, z-end*.003, .094, .027, .006, 0xe3ebd2 if not cab else 0x217b58)
        for i in range(7):
            box((i-3)*.01, base+.047, z-end*.0005, .005, .013, .001, BLACK)
        for side in (-1, 1):
            def light(u, v):
                return (side*x*u, y+v, z)
            surround = [light(.50, -.057), light(.995, -.046), light(.995, -.012), light(.54, -.022)]
            panel([(a, b, c-end*.0008) for a, b, c in surround], INSET)
            for u, v in ((.54, .71), (.74, .88), (.90, .975)):
                panel([light(u, -.065+.023*u), light(v, -.065+.023*v),
                       light(v, -.035+.02*v), light(u, -.035+.02*u)],
                      0x9c5018 if u == .90 else LAMP if end == 1 else 0x8b191b)
            box(side*x*.72, base+.017, z-end*.001, .036, .009, .002, METAL if end == 1 else 0x9a1921)
    # Right-hand drive, with a low dash and a passenger behind the driver.
    box(0, belt-.016, (hood-.1)*l, w*1.45, .026, .062, BLACK)
    seat(body, .48*w, roof-.069, (front-.095)*l, 0, driver=True)
    if name != 'delivery':
        seat(body, -.48*w, roof-.065, (back+.22)*l, 1)
    if cab:
        box(0, roof+.014, -.047, .129, .038, .052, BLACK)
        box(0, roof+.018, -.047, .118, .025, .055, (0xffcc55, 0))
        # Inset lettering on both illuminated taxi faces.
        for side in (-1, 1):
            for j, glyph in enumerate(("111010010010010", "010101111101101", "101101010101101", "111010010010111")):
                for i, pixel in enumerate(glyph):
                    if pixel == '1':
                        x = -side*((j-1.5)*.019+(i%3-1)*.004)
                        y = roof+.018+(2-i//3)*.004
                        z = -.047+side*.029
                        panel([(x+dx,y+dy,z) for dx,dy in
                               ((-.002,-.002),(.002,-.002),(.002,.002),(-.002,.002))], INSET)
    return body.arrays()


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


def seat(body, x, y, z, style, driver=False):
    # The origin is at eye level. Seat backs, collars and forearms remain
    # visible through the open windows at street zoom.
    skin = (0xbc7650, 0xdb996d, 0x99512e)[style]
    shirt = (0x49a6af, 0xe25244, 0xe8ae3a)[style]
    body.box(x, y-.09, z-.042, .092, .128, .022, 0x374150)
    oval(body, x, y-.084, z, .049, .064, .033, shirt)
    body.box(x, y-.03, z, .026, .033, .025, skin)
    oval(body, x, y, z, .024, .031, .026, skin)
    oval(body, x, y+.018, z-.005, .026, .018, .028, 0x241b21)
    if style == 2:
        oval(body, x, y-.001, z-.026, .027, .038, .018, 0x291e23)
        oval(body, x, y-.038, z, .033, .014, .031, 0x165c59)
    body.box(x, y-.006, z+.025, .008, .011, .008, skin)
    for side in (-1, 1):
        body.box(x+side*.01, y, z+.024, .006, .004, .004, BLACK)
        body.box(x+side*.044, y-.073, z+.009, .02, .053, .03, shirt)
        body.box(x+side*.044, y-.093, z+.043, .016, .016, .068 if driver else .043, skin)
    if driver:
        body.box(x, y-.087, z+.078, .095, .012, .012, BLACK)


def motorcycle(axles=None):
    body = Body()
    box = body.box
    paint = (0xbc3027, 245)
    for end in (-1, 1):
        z = .157*end
        for side in (-1, 1):
            wheel(body if axles is None else axles[end], .020, z, .069, side, .45)
            box(.027*side, .111, z, .009, .1, .012, METAL)
        box(0, .147, z, .066, .014, .093, paint)
    box(0, .118, 0, .084, .084, .143, BLACK)
    for j in range(4):
        box(0, .105+.012*j, .008, .092, .006, .1, METAL)
    box(.055, .09, -.109, .021, .027, .195, METAL)
    box(0, .172, -.081, .085, .024, .21, BLACK)
    oval(body, 0, .174, .071, .052, .038, .072, paint)
    box(0, .203, .158, .065, .059, .047, BLACK)
    box(0, .203, .184, .055, .04, .009, LAMP)
    box(0, .163, -.198, .133, .024, .012, BLACK)
    box(0, .16, -.201, .055, .018, .008, 0x901016)
    box(0, .202, .178, .133, .024, .015, BLACK)
    box(0, .131, -.202, .054, .03, .006, 0xe3ebd2)
    for side in (-1, 1):
        box(side*.057, .169, -.205, .021, .02, .008, 0xad541b)
        box(side*.057, .203, .187, .021, .02, .008, 0xad541b)
    box(0, .221, .125, .174, .012, .013, BLACK)
    # Riding posture, boots on pegs, gloved hands on the bars.
    oval(body, 0, .25, -.016, .057, .083, .052, 0x18767c)
    oval(body, 0, .351, .018, .046, .051, .052, (0xe8ebe4, 245))
    oval(body, 0, .35, .047, .044, .03, .033, (0x283747, 201))
    for side in (-1, 1):
        box(side*.049, .18, .005, .031, .035, .119, 0x283445)
        box(side*.054, .134, .041, .029, .085, .03, 0x283445)
        box(side*.056, .091, .055, .031, .022, .057, BLACK)
        oval(body, side*.052, .259, .021, .018, .039, .047, 0x18767c)
        box(side*.06, .233, .084, .022, .025, .085, 0x18767c)
        box(side*.063, .224, .122, .026, .024, .03, BLACK)
        box(side*.067, .251, .141, .005, .055, .006, METAL)
        box(side*.075, .28, .142, .031, .023, .011, BLACK)
    return body.arrays()


def accessories():
    for style in range(3):
        body = Body()
        seat(body, 0, 0, 0, style, driver=style == 0)
        yield 44+style, 'seated', body.arrays()
    for model, tint in ((47, 0xff2312), (48, 0xff980c)):
        body = Body()
        body.box(0, 0, 0, 1, 1, 1, (tint, 0))
        yield model, 'lamp', body.arrays()



def cabin(model):
    """Frames and instrument panels exposed by opening the Studio windows."""
    body = Body()
    box = body.box
    if model == 36:
        for side in (-1, 1):
            box(side*.141, .305, .167, .014, .17, .018, BLACK)
            box(side*.141, .305, -.216, .014, .17, .018, BLACK)
            box(side*.157, .318, .158, .04, .009, .01, METAL)
        box(0, .226, .173, .282, .024, .051, BLACK)
        box(0, .225, -.089, .274, .008, .269, 0x30423a)
    else:
        for side in (-1, 1):
            box(side*.19, .423, .76, .024, .19, .032, BLACK)
            box(side*.179, .446, .759, .208, .012, .015, BLACK)
        box(0, .35, .754, .404, .03, .094, BLACK)
        box(0, .255, -.018, .455, .018, 1.416, 0x3b4045)
        for row in range(6):
            for side in (-1, 1):
                box(side*.15, .266, .42-.214*row, .119, .026, .107, 0x303644)
                box(side*.15, .317, .375-.214*row, .117, .101, .026, 0x303644)
    return body
