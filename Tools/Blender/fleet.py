"""Original street vehicles. Local +Z points down the lane, +Y is up.

Loft the sill, fenders and shoulder together, then fit a separate greenhouse
to the belt line. Keep all detail inside the existing driver footprints.
"""
from math import cos, sin, pi, sqrt
import struct

import numpy as np
from vehicles import Body, METAL, LAMP, BLACK, INSET, WINDSCREEN, wheel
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

GLASS = (0x253c4b, 201)


def vehicle(name, axles):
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
            wheel(axles[end], w*.94, axle*l*end, r, side)
            # Rolled arch lip, following the flare of the stamped wing.
            def lip(i, radius):
                z = l*axle*end+radius*cos(i*pi/12)
                x = shoulder(z/l)[0]
                return (side*(x+.0046),r+radius*sin(i*pi/12),z)
            body.strip([lip(i,arch) for i in range(13)],
                       [lip(i,arch+.003) for i in range(13)], [BLACK if wagon else dark]*12)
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
                body.strip(last[:2],row[:2],[METAL if not van else dark])
                body.strip(last[2:],row[2:],[BLACK, colour, colour, colour])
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
                panel(row[3:]+[edge[3]], colour)
        # Door cut lines, recessed handles, rocker trim and mirrors.
        for t in (split, hood-.08, rear+.14):
            x, y = shoulder(t)
            low = 2*r+.011 if abs(t)>.39 else base+.014
            if low < y:
                box(side*x, (y+low)/2, t*l, .002, y-low, .002, BLACK)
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
                box(side*w*.925, belt-.037+.009*(i%2), -.134+.02*i, .001, .009, .02, BLACK)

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
        # Registration in Bangla, reversed horizontally on the front.
        box(0, base+.047, z-end*.004, .091, .039, .006, BLACK)
        corners = [(-1,-1),(-1,1),(1,1),(1,-1)]
        panel([(-end*i*.043, base+.047+j*.017, z) for i,j in corners], 0xffffff)
        for k,(i,j) in enumerate(corners):
            struct.pack_into('<2f',body.uv,len(body.uv)-32+8*k,
                             (.625 if cab or van else .375)+.120*i,
                             (.125 if cab or van else .875)-.119*j)
        for side in (-1, 1):
            # Wrap the lamps and bumper round the corner of the fender.
            edge = None
            for t in (1,.97,.94,.91,.88):
                wing, _ = shoulder(end*t)
                def pt(h):
                    return (side*(wing+.0016),h,end*t*l)
                lift = (1-t)*.119
                row = [pt(base), pt(base+.023), pt(base+.027),
                       pt(y-.047+lift), pt(y-.021+lift)]
                if edge:
                    body.strip(edge,row,[BLACK, METAL, colour,
                               (0xb25f19 if end>0 else 0x9a1719) if t>.90 else colour])
                edge = row
            def light(u, v):
                return (side*x*u, y+v, z)
            surround = [light(.50, -.057), light(.995, -.046), light(.995, -.012), light(.54, -.022)]
            panel([(a, b, c-end*.0008) for a, b, c in surround], INSET)
            for u, v in ((.54, .71), (.74, .88), (.90, .975)):
                panel([(a,b,c-end*.00035) for a,b,c in (
                       light(u, -.065+.023*u), light(v, -.065+.023*v),
                       light(v, -.035+.02*v), light(u, -.035+.02*u))],
                      0x9c5018 if u == .90 else LAMP if end == 1 else 0x8b191b)
            if end == 1:
                for u in (.63,.81):
                    panel([light(u+.062*cos(i*pi/6),-.049+.02*u+.011*sin(i*pi/6))
                           for i in range(12)], METAL)
            box(side*x*.72, base+.017, z-end*.001, .036, .009, .002, METAL if end == 1 else 0x9a1921)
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


def occupant(source, shirt, driver=False, close=False):
    """Cluster a Studio bust in bind space. Preserve separate seams at the hair and eyes."""
    xyz, normals, colors, _, dye, faces, _, _ = source
    v = np.frombuffer(xyz,'<f4').reshape(-1,3)
    n = np.frombuffer(normals,'<f4').reshape(-1,3)
    c = np.frombuffer(colors,'u1').reshape(-1,4).copy()
    cloth = np.frombuffer(dye,'<f4').reshape(-1,2).max(axis=1) > .5
    c[cloth,:3] = shirt
    c[:,3] = 255
    f = np.frombuffer(faces,'<u4').reshape(-1,3)
    f = f[(v[f,1] > 1.01).all(axis=1)]
    active, f = np.unique(f.ravel(),return_inverse=True)
    v, n, c = v[active], n[active], c[active]
    grid = np.where(v[:,1:2] > 1.47, .026, .057)
    if close:
        # Seen through the windshield at arm's length. Keep the nose, eye
        # sockets, chin and wrist silhouettes at a finer spacing.
        face = (v[:,1:2]>1.48)&(v[:,2:3]<-.045)
        grid = np.where(face, .012, np.where(abs(v[:,0:1])>.16,.029,grid))
    key = np.column_stack([np.round(v/grid), c[:,0]//105])
    _, idx = np.unique(key,axis=0,return_inverse=True)
    idx = idx.ravel()
    count = np.bincount(idx)[:,None]

    def average(values):
        return np.stack([np.bincount(idx,weights=a) for a in values.T],axis=1)/count

    f = idx[f].reshape(-1,3)
    f = f[(f != np.roll(f,1,axis=1)).all(axis=1)]
    # Several small triangles can collapse to the same three corners.
    _, keep = np.unique(np.sort(f,axis=1),axis=0,return_index=True)
    f = f[keep]
    v, n = average(v), average(n)
    head = np.clip((v[:,1:2]-1.43)/.08,0,1)
    v -= [0,1.614,0]
    scale = np.array([-.208,.216,-.208])*(1-head*[.27,.15,.22])
    v *= scale
    n /= scale
    # Bend arms forward at the elbows in the driver's seat.
    if driver:
        arm = np.clip((np.abs(v[:,0])-.029)/.009,0,1)
        reach = np.clip((-v[:,1]-.085)/.042,0,1)*arm
        v[:,2] += .063*reach
        v[:,1] += .054*reach
    n /= np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1.e-9)
    return (v.astype('<f4').tobytes(), n.astype('<f4').tobytes(),
            average(c).round().astype('u1').tobytes(), b'', b'', f.astype('<u4').tobytes(), b'', b'')


def masters():
    from export import people
    from models import TRAFFIC
    woman, man = people()
    driver = occupant(man,(174,196,193),True)
    motorist = occupant(man,(146,175,192),True,True)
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
    for z, name in ((-.491,'BusRear'),(.506,'BusFront')):
        axle = Body()
        for side in (-1,1):
            wheel(axle,.239,z,.105,side)
        yield name, [axle.arrays()]
    yield 'Driver', [driver]
    yield 'Passenger', [occupant(man,(115,147,177))]
    yield 'Rider', [occupant(woman,(186,74,58))]
