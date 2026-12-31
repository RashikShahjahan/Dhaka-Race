"""Original street vehicles. Local +Z points down the lane, +Y is up.

Loft the sill, fenders and shoulder together, then fit a separate greenhouse
to the belt line. Keep all detail inside the existing driver footprints.
"""
from math import cos, sin, pi, sqrt
import struct

import numpy as np
from palette import paint as P
from vehicles import Body, METAL, LAMP, BLACK, INSET, TYRE, WINDSCREEN, MIRROR
from cabin import interior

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

GLASS = (0x344e65, 201)

# Roof, running board and hub. The main enamel in FLEET still uses the
# source swatches in models.LIVERIES so the city bake can repaint it.
TRIM = {
    'taxi':             (P.Cream, P.Ink, P.Mango),
    'sedan':            (P.Mint, P.Peacock, P.Lagoon),
    'van':              (P.Peacock, P.Bottle, P.Jade),
    'suv':              (P.Sky, P.Ink, P.Indigo),
    'delivery':         (P.Butter, P.Chai, P.Saffron),
    'hatchback-sports': (P.Cream, P.Hibiscus, P.Coral),
}


def car_wheel(body, x, z, r, side, hub):
    # The outer rim and the tread use the same track as the earlier tyre.
    # A five-petal flower picks out the movement of the rolling axle.
    def point(a, radius, offset):
        return (side*(x+offset*r), r*(1+radius*cos(a)), z+r*radius*sin(a))

    profile = [(.01,-.65), (.85,-.65), (.98,-.54), (1,-.43), (1,-.18),
               (.97,-.07), (.86,0), (.72,0), (.67,-.03), (.59,0),
               (.49,.006), (.42,-.018), (.23,-.018), (.16,.014)]
    finishes = [BLACK, TYRE, TYRE, TYRE, TYRE, TYRE, TYRE, BLACK, METAL,
                (P.Cream,245), METAL, (hub,245), (P.Butter,75)]
    def section(i):
        return [point(i*pi/12, *p) for p in profile]
    for i in range(24):
        body.strip(section(i), section(i+1), finishes)
    body.panel([point(i*pi/12, .16, .014) for i in range(24)], METAL)
    for i in range(5):
        a = i*2*pi/5
        # Recesses, bright lug caps and a single enamel index mark.
        body.panel([point(a+.63+angle, r, .008) for angle,r in
                    ((-.17,.27),(-.32,.47),(.32,.47),(.17,.27))], BLACK)
        body.panel([point(a+angle, r, .011) for angle,r in
                    ((-.13,.17),(-.1,.24),(.1,.24),(.13,.17))], P.Mango if i==0 else METAL)
        body.panel([point(a+angle, radius, 0) for angle, radius in
                    ((-.16,.24),(-.28,.33),(-.14,.39),(.14,.39),(.28,.33),(.16,.24))], P.Cream)


def oval_panel(body, x, y, z, rx, ry, tint, count=16):
    body.panel([(x+rx*cos(i*2*pi/count),y+ry*sin(i*2*pi/count),z)
                for i in range(count)], tint)


def door_art(body, name, side, w, l, belt, roof):
    """Flat enamel on the doors. Leave the arches and the pulls clear."""
    def stripe(points, tint):
        body.panel([(side*(w*.922+.0014), belt+y, z*l) for z,y in points], tint)

    if name == 'taxi':
        for i in range(14):
            a, b = (i-7)*.025, (i-6)*.025
            for j in (0,1):
                y = -.080+.017*j
                body.panel([(side*(w*.922+.001),belt+v,u) for u,v in
                            ((a,y),(b,y),(b,y+.017),(a,y+.017))], P.Ink if (i+j)%2 else P.Cream)
    elif name == 'delivery':
        # Mango and leaf over two speed stripes, on the sloping cargo side.
        def fruit(points, tint, layer):
            def stamp(z,y):
                height = .090 + y
                u = (height-.009)/(roof-.036-belt-.009)
                x = w*(.922*.921*(1-u)+.825*u)+.001+.0006*layer
                return (side*x, belt+height, -.15+z)
            body.panel([stamp(*p) for p in points],tint)

        for j,tint in enumerate((P.Bottle,P.Hibiscus)):
            y = -.052+.035*j
            fruit([(-.214,y),(.147,y),(.185,y+.026),(-.183,y+.026)], tint, 0)
        def badge(r):
            return [(r*cos(i*pi/12),r*sin(i*pi/12)) for i in range(24)]
        fruit(badge(.079),P.Bottle,1)
        fruit(badge(.072),P.Cream,2)
        fruit([(-.055,-.019),(-.011,.028),(.009,.037),(.033,.031),
               (.047,.014),(.045,-.018),(.030,-.040),(.012,-.049),(-.019,-.050),(-.041,-.041)],P.Mango,3)
        fruit([(-.048,.057),(-.027,.056),(.007,.039),(-.021,.033),(-.038,.041)],P.Jade,3)
        fruit([(.006,.037),(.012,.054),(.041,.057),(.029,.038)],P.Bottle,3)
        fruit([(.026,.019),(.036,.009),(.029,-.013),(.024,.003)],P.Cream,4)
    elif name == 'van':
        # A river bend ripples across each door.
        for i in range(16):
            a,b = i/16,(i+1)/16
            def wave(t,y):
                return (t*.74-.37, -.107+.016*sin(2*pi*t)+y)
            for j,tint in enumerate((P.Peacock,P.Lagoon,P.Mango)):
                y = j*.015
                stripe([wave(a,y),wave(b,y),wave(b,y+.015),wave(a,y+.015)],tint)
    elif name == 'suv':
        stripe([(-.40,-.143),(.40,-.143),(.40,-.129),(-.40,-.129)],P.Sky)
        for i in range(3):
            z = -.39+.09*i
            stripe([(z,-.129),(z+.062,-.129),(z+.14,-.101),(z+.078,-.101)],P.Butter)
    elif name == 'hatchback-sports':
        for y,h in ((-.115,.008),(-.103,.022)):
            stripe([(-.38,y),(.32,y),(.36,y+h),(-.34,y+h)],P.Cream)
    else:
        stripe([(-.37,-.116),(.32,-.116),(.38,-.109),(-.32,-.109)],P.Mint)


def vehicle(name, axles):
    width, height, length, paint, rear, back, front, hood = FLEET[name]
    van = name in ('van', 'delivery')
    wagon = name in ('suv', 'hatchback-sports')
    cab = name == 'taxi'
    roof_paint, trim, hub = TRIM[name]
    cap_colour = (roof_paint, 245)
    body = Body()
    panel, box = body.panel, body.box
    w, l = width/2, length/2
    roof = height - (.033 if cab else .013 if name == 'suv' else 0)
    belt = roof * (.54 if van else .62)
    base = .05 if name == 'suv' else .038
    r = .078 if van or name == 'suv' else .068
    axle = .665 if van or wagon else .624
    colour = (paint, 245)
    dark = (trim, 245)

    def shoulder(t):
        end = max(0, (abs(t)-.76)/.24)
        slope = max(0, (t-hood)/(1-hood))
        return w*(.922 - .14*end**3), belt - end**3*(.009 if van else .024) - t*.006 - .012*slope**2

    # Include exact arch samples in the loft to keep the tyre reveals clean.
    arch = 1.1*r
    stations = {-1, -.986, -.953, -.905, -.85, rear, back, -.27, 0, front, hood, .85, .905, .953, .986, 1}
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
            row = [(side*.64*w, cut, z), (edge*.940, cut, z), (edge*.982, cut+.006, z),
                   (edge, cut+.014, z), (side*x, y-.024, z), (side*x*.982, y-.011, z),
                   (side*x*.92, y, z), (side*x*.61, y+.008, z), (0, y+.012, z)]
            # A raised shoulder runs out into the nose. Fade both ends
            # into the fixed cowl and lamp surround without a vertical seam.
            if t >= hood:
                crown = sin(pi*(t-hood)/(1-hood))
                row[7:] = [(side*x*u,y+rise+crown*lift,z) for u,rise,lift in
                           ((.74,.004,.009),(.66,.007,.010),(.59,.008,.005),
                            (.30,.011,.008),(0,.012,.009))]
            if last:
                # Stop the hood and boot at the glass. The cabin needs a recessed
                # interior instead of a body-coloured panel across the seats.
                top = 7 if rear < t <= hood else len(row)
                body.strip(last[:top], row[:top], [INSET, dark, dark] + [colour]*(top-4))
            last = row
        for end in (-1, 1):
            car_wheel(axles[end], w*.94, axle*l*end, r, side, hub)
            # Rolled arch lip, following the flare of the stamped wing.
            def lip(i, radius):
                z = l*axle*end+radius*cos(i*pi/12)
                x = shoulder(z/l)[0]
                return (side*(x+.0046),r+radius*sin(i*pi/12),z)
            body.strip([lip(i,arch) for i in range(13)],
                       [lip(i,arch+.008) for i in range(13)], [dark]*12)
    box(0, .092, 0, 1.29*w, .11, 1.93*l, INSET)

    box(0, .137, (hood+rear)*l/2, 1.60*w, .012, (hood-rear)*l, INSET)
    for side in (-1, 1):
        box(side*w*.780, (belt+.14)/2, (hood+rear)*l/2, .016, belt-.14, (hood-rear)*l, BLACK)

    # The cabin cross-section rolls inward over the gutters. Pillars, rubber
    # seals and glass all share edges, including on the sloped windscreen.
    pillars = [(rear, back, colour), (rear+.076, back+.075, GLASS)]
    if van or wagon:
        pillars += [(-.50, -.50, BLACK), (-.46, -.46, GLASS)]
    split = .18 if van else -.13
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
            crown = .013*((2*top-back-front)/(front-back))**2
            row = [(x*.93, y-.004, t*l), (x*.921, y+.009, t*l),
                   (side*w*.825, roof-.034, top*l), (side*w*.804, roof-.019, top*l),
                   (side*w*.74, roof-.008, top*l), (side*w*.62, roof-.002, top*l), (0, roof, top*l)]
            row[2:] = [(a, b-crown, c) for a, b, c in row[2:]]
            if last:
                glass = colour if name == 'delivery' and t <= split else previous
                body.strip(last[:2],row[:2],[dark])
                body.strip(last[2:],row[2:],[dark, cap_colour, cap_colour, cap_colour])
                if glass == GLASS and t > split and name != 'suv':
                    # Front windows rolled down into the doors.
                    part = .16 if cab else .31
                    def pane(line):
                        return tuple(a+part*(b-a) for a,b in zip(line[1],line[2]))
                    panel([last[1], row[1], pane(row), pane(last)], GLASS)
                else:
                    panel([last[1], row[1], row[2], last[2]], glass)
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
                    # separate finish from the side windows.
                    body.strip(edge, middle, [BLACK, colour if blank else WINDSCREEN, BLACK])

                    if end == 1 and .16 < u < 1:
                        # A blade follows the bowed lower edge of each glass half.
                        def blade(line, t):
                            return tuple((1-t)*a+t*b+offset for a,b,offset in
                                         zip(line[1], line[2], (0, .001, .002)))
                        panel([blade(edge, .06), blade(middle, .06),
                               blade(middle, .091), blade(edge, .091)], BLACK)
                    edge = middle
                panel(row[3:]+[edge[3]], cap_colour)
        # Door cut lines, recessed handles, rocker trim and mirrors.
        for t in (split, hood-.08, rear+.14):
            x, y = shoulder(t)
            low = 2*r+.011 if abs(t)>.39 else base+.014
            if low < y:
                box(side*x, (y+low)/2, t*l, .002, y-low, .002, BLACK)
            if t == split or (t < split and name != 'delivery'):
                box(side*(x+.002), y-.029, t*l+.046, .007, .011, .046, METAL)
        box(side*w*.903, base+.012, 0, .016, .024, 2*(axle*l-arch-.004), dark)
        box(side*w*.89, belt+.025, (hood-.13)*l, w*.14, .013, .018, BLACK)
        def mirror(scale, depth):
            return [(side*w*(.90+.10*scale*cos(i*pi/6)), belt+.039+.014*scale*sin(i*pi/6),
                     (hood-.13)*l+depth) for i in range(13)]
        lip, rim, cap = mirror(.81, -.014), mirror(1, -.01), mirror(.76, .009)
        panel(lip[:-1], MIRROR)
        body.strip(lip, rim, [BLACK]*12)
        body.strip(rim, cap, [cap_colour]*12)
        body.strip(cap, mirror(.05, .017), [cap_colour]*12)
        if name == 'suv':
            box(side*w*.60, roof+.005, -.19*l, .014, .016, .89*l, METAL)
            for t in (-.59,.20):
                box(side*w*.60, roof-.006, t*l, .019, .021, .041, dark)
        door_art(body, name, side, w, l, belt, roof)

    for end in (-1, 1):
        x, y = shoulder(end)
        z = end*l
        # Roll the fenders into a recessed face. Leave the original end plane
        # for the printed plate and the active lamps fitted by drawVehicle.
        face = z-end*.004
        for side in (-1, 1):
            edge = [(side*x*u, y+v, z) for u, v in
                    ((0,.012),(.61,.008),(.92,0),(.982,-.011),(1,-.024))]
            edge += [(side*x*u,base+v,z) for u,v in ((1,.014),(.982,.006),(.94,0),(0,0))]
            inner = [(a*.985,b-.003 if b>base+.014 else b,face) for a,b,_ in edge]
            body.strip(edge,inner,[colour]*6+[dark]*2)
            panel(inner,colour)
        box(0,base+.012,z-end*.004,x*1.85,.024,.006,dark)
        box(0,base+.023,z-end*.002,x*1.86,.005,.004,METAL)
        if end == 1:
            # The grille sweeps upward at both ends, like a smile.
            last = None
            for i in range(-8,9):
                u = i/8
                v = y-.042+.015*u*u
                row = [(x*.42*u, v+dy, z-.002) for dy in (-.008,-.003,.010,.014)]
                if last:
                    body.strip(last,row,[METAL,P.Ink,METAL])
                last = row
        else:
            box(0,y-.026,z+.0025,.15,.008,.003,METAL)
        oval_panel(body,0,y-.022,z-end*.001,.013,.012,dark)
        oval_panel(body,0,y-.022,z,.008,.007,(P.Butter,75),8)
        # Registration in Bangla, reversed horizontally on the front.
        box(0, base+.047, z-end*.004, .091, .039, .006, BLACK)
        corners = [(-1,-1),(-1,1),(1,1),(1,-1)]
        panel([(-end*i*.043, base+.047+j*.017, z) for i,j in corners], 0xffffff)
        for k,(i,j) in enumerate(corners):
            struct.pack_into('<2f',body.uv,len(body.uv)-32+8*k,
                             (.625 if cab or van else .375)+.120*i,
                             (.125 if cab or van else .875)-.119*j)
        for side in (-1, 1):
            # Lamp centres match the original brake and indicator sockets.
            cx, cy = side*x*.71, y-.036
            lens = LAMP if end == 1 else P.Hibiscus
            oval_panel(body,cx,cy,z-end*.003,.033,.032,dark)
            oval_panel(body,cx,cy,z-end*.002,.029,.028,METAL)
            # Cut flutes inside the chrome bowl. Leave the centre clear
            # for the animated red face on the tail.
            oval_panel(body,cx,cy,z-end*.0015,.026,.024,BLACK)
            oval_panel(body,cx,cy,z-end*.001,.024,.022,lens)
            for i in range(8):
                angle = i*pi/4
                panel([(cx+cos(angle+a)*r,cy+sin(angle+a)*r*.91,z-end*.0005)
                       for a,r in ((-.13,.016),(-.24,.023),(.24,.023),(.13,.016))],
                      P.Butter if end==1 else P.Rose)
            oval_panel(body,cx-.006,cy+.007,z,.011,.009,0xffffff if end==1 else P.Coral,10)
            oval_panel(body,side*x*.938,y-.030,z-end*.001,.009,.012,P.Saffron,10)
            if name == 'sedan' and end == -1:
                box(side*.066,cy,z+.002,.025,.018,.004,METAL)
            box(side*.106,base+.013,z-end*.001,.036,.009,.002,P.Butter if end==1 else P.Hibiscus)
    interior(body,name,w,l,front,back,hood,roof,belt)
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
    xyz, normals, colors, _, *rest = body.arrays()
    return (xyz, normals, colors, body.uv, *rest)


def car_masters():
    from models import TRAFFIC
    from occupants import bust
    motorist = bust('Motorist')
    for slot, key in enumerate(FLEET,37):
        axles = {-1:Body(),1:Body()}
        parts = [vehicle(key,axles)]
        width, height, length, _, _, _, front, _ = FLEET[key]
        seat = [.215*width,height-(.104 if key=='taxi' else .084 if key=='suv' else .071), (front-.15)*length*.5]
        points = np.frombuffer(motorist[0],'<f4').reshape(-1,3)+seat
        parts.append((points.astype('<f4').tobytes(), *motorist[1:]))
        yield TRAFFIC[slot], parts
        for end, suffix in ((-1,'Rear'),(1,'Front')):
            yield TRAFFIC[slot]+suffix, [axles[end].arrays()]


def masters():
    import coaches
    import occupants
    from launch import launch
    yield from car_masters()
    yield from coaches.masters()
    yield from occupants.masters()
    yield 'Launch', [launch()]
