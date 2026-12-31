"""Dhaka buses and motorcycle. +Z faces forward and Y=0 is the road.

The two coach step wells line up with the sliding doors in Scene::drawVehicle.
The baker supplies the shared interior and Transit print atlas. The driver
and passengers are seated by the renderer.
"""
from math import cos, sin, pi, tau
import struct

from palette import paint as P
from vehicles import Body, METAL, LAMP, TYRE, WINDSCREEN, MIRROR, oval

# Keep the six source paints for the city baker's LIVERIES lookup.
LIVERIES = ((0x96c4b1, P.Peacock), (0xdaa29f, P.Hibiscus), (0xa1b6c6, P.Indigo),
            (0xf5d392, P.Saffron), (0xbda8bf, P.Plum), (0xabcaa4, P.Leaf))
INK, CREAM, HONEY = (P.Ink, 245), (P.Cream, 245), (P.Mango, 245)
BRASS = (0xffc75a, 75)
STOP, BLINK = (0xb32942, 245), (0xe57925, 245)
COACH_HUBS = (-.491, .506)
BIKE_RADIUS = .07188705
BIKE_HUBS = (BIKE_RADIUS-.226, BIKE_RADIUS+.079)


def join(b, a, c, tint):
    b.strip(a+a[:1], c+c[:1], [tint]*len(a))


def rounded(w, h, r, steps=3):
    """Counterclockwise perimeter, starting on the right at the top corner."""
    for i, (u, v) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        for j in range(steps+1):
            angle = (i+j/steps)*pi/2
            yield u*(w-r)+r*cos(angle), v*(h-r)+r*sin(angle)


def cap(b, sections, colours):
    """Loft rounded sections in the horizontal plane, from base to crown."""
    prev = None
    for index, (y, w, z, length, r) in enumerate(sections):
        row = [(x, y, z+v) for x,v in rounded(w, length, r)]
        if prev is None:
            b.panel(row, colours[0])
        else:
            join(b, prev, row, colours[index-1])
        prev = row
    b.panel(prev[::-1], colours[-1])


def disc(b, x, y, z, radius, tint, edge=BRASS, sides=14):
    """Rolled bezel, with a slightly inset lens."""
    sign = 1 if z > 0 else -1
    def rim(scale, depth):
        return [(x+sign*radius*scale*cos(i*tau/sides), y+radius*scale*sin(i*tau/sides),
                 z+sign*depth*radius) for i in range(sides)]
    outer, lip, lens = rim(1, 0), rim(.92, .17), rim(.78, .14)
    join(b, lip, outer, edge)
    join(b, lens, lip, INK)
    b.panel(lens, tint)
    if tint == LAMP:
        for i in range(6):
            a = i*tau/6
            b.panel([(x+radius*r*cos(a+t), y+radius*r*sin(a+t), z+radius*.16)
                     for t,r in ((-.14,.46),(-.27,.75),(.27,.75),(.14,.46))], P.Butter)


def print_panel(b, centre, width, height, cell, side=False):
    """Transit.png panels use inverted V. Finishes 16 and 17 use the text mask."""
    x,y,z = centre
    route = cell in (16, 17)
    sign = 1 if (x if side else z) > 0 else -1
    corners = ((-1,-1), (1,-1), (1,1), (-1,1))
    points = [(x, y+j*height/2, z+sign*i*width/2) if side else
              (x-sign*i*width/2, y+j*height/2, z) for i,j in corners]
    b.panel(points[::-1], (0xfff2b8, cell) if route else (0xffffff, 245))
    for k,(i,j) in enumerate(corners[::-1]):
        u,v = ((1+i)/2, (1+j)/2) if route else ((cell%4+.5)/4+.121*i, (cell//4+.5)/4-.121*j)
        struct.pack_into('<ff', b.uv, len(b.uv)-32+k*8, u, v)


def coach_side(b, s, paint, accent):
    # The skirt clears the full tyre, even below the hub. A dark return
    # closes the depth of the opening behind the raised cream arch.
    def point(z, y, x=.244):
        return (s*x,y,z)
    def panel(z0, z1, y0, y1, tint, x=.244):
        pts = [point(z0,y0,x),point(z0,y1,x),point(z1,y1,x),point(z1,y0,x)]
        b.panel(pts[::s], tint)

    for z in COACH_HUBS:
        def arch(r, x):
            return [point(z-r,.086,x)] + [point(z-r*cos(i*pi/12),.105+r*sin(i*pi/12),x)
                                          for i in range(13)] + [point(z+r,.086,x)]
        lip = arch(.118,.248)
        edge = arch(.128,.244)
        b.strip(arch(.118,.168), lip, [INK]*14)
        b.strip(lip, edge, [CREAM]*14)
        b.strip(edge[1:-1], [(x,.331,v) for x,_,v in edge[1:-1]], [paint]*12)
    rear, front = COACH_HUBS
    for a,c in ((-.763,rear-.128), (rear+.128,.115), (.325,front-.128), (front+.128,.763)):
        panel(a,c,.086,.331,paint)
        panel(a,c,.086,.126,accent,.245)
        panel(a,c,.13,.136,CREAM,.245)
    for a,c in ((-.763,.115),(.325,.763)):
        panel(a,c,.235,.315,accent,.245)
        panel(a,c,.317,.323,HONEY,.245)
        panel(a,c,.331,.348,CREAM)
    # Match the awning scallops over the operator's sign, leaving room
    # for the two floral bands over the wheels.
    for j in range(5):
        z = -.133+(j-2)*.097
        b.panel([point(z+.045*cos(t*pi/6),.315-.039*sin(t*pi/6),.246)
                 for t in range(7)], HONEY)
    print_panel(b,point(-.133,.212,.248),.424,.113,4,side=True)
    print_panel(b,point(-.575,.269,.248),.315,.053,7,side=True)
    print_panel(b,point(.554,.269,.248),.355,.053,7,side=True)

    # Deep reveals ring the rolled-down windows. All faces stay visible
    # between the upper edge of the safety glass and the top frame.
    for a,c,n in ((-.763,.115,5),(.325,.763,2)):
        for i in range(n):
            half = (c-a)/n/2
            centre = a+(2*i+1)*half
            def frame(inset, x):
                return [point(centre+z,.444+y,x) for z,y in
                        rounded(half-inset,.096-inset,.031-inset,2)][::-s]
            rim = frame(.008,.247)
            # A square outer edge fills the corners between rounded openings.
            surround = [point(centre+u*half,.444+v*.096) for u,v in
                        ((1,1),(-1,1),(-1,-1),(1,-1)) for _ in range(3)][::-s]
            # One fan per corner avoids zero-area triangles at the posts.
            for k in range(12):
                q = (k+1)%12
                pts = [surround[k],rim[k],rim[q]]
                if surround[k] != surround[q]:
                    pts.append(surround[q])
                b.panel(pts, CREAM)
            join(b, rim, frame(.015,.236), accent)
            panel(centre-half+.014,centre+half-.014,.36,.392,WINDSCREEN,.237)
            panel(centre-half+.014,centre+half-.014,.39,.396,INK,.238)

    # Boarding can start on either pavement. Leave a .21-wide gap at Z=.22.
    for z in (.11,.33):
        b.box(s*.235,.324,z,.025,.438,.01,accent)
        # Keep the brass proud of the jamb but inside the sliding leaf.
        rail = .116 if z < .22 else .324
        b.tube(point(rail,.195,.244),point(rail,.491,.244),.005,BRASS)
    for i,y in enumerate((.11,.162,.214)):
        b.box(s*(.225-.041*i),y-.007,.22,.044,.014,.21,INK)
        b.box(s*(.246-.041*i),y-.004,.22,.005,.009,.21,HONEY)

    # Arm reaches forward to a two-tone mirror in the old clearance envelope.
    b.tube(point(.734,.502),point(.775,.514,.286),.006,BRASS)
    b.box(s*.285,.463,.773,.036,.103,.025,accent)
    b.box(s*.285,.462,.759,.032,.096,.005,INK)
    for y,h in ((.477,.059),(.43,.026)):
        b.panel([(s*.285+x,y+dy,.755) for x,dy in rounded(.014,h/2,.004)], MIRROR)


def coach(index):
    primary, secondary = LIVERIES[index]
    paint, accent = (primary,245), (secondary,245)
    b = Body()
    for s in (-1,1):
        coach_side(b,s,paint,accent)
        # Quarter posts continue the rolled shoulder into both fascias.
        for end in (-1,1):
            last = None
            for j in range(6):
                a = j*pi/10
                x, z = s*(.181+.063*cos(a)), end*(.763+.063*sin(a))
                row = [(x,y,z) for y in (.086,.126,.235,.315,.331,.348,.54)]
                if last:
                    b.strip(last,row,[accent,paint,accent,paint,CREAM,paint])
                last = row
    for end in (-1,1):
        z = end*.826
        b.box(0,.214,z-end*.012,.363,.256,.024,paint)
        cap(b,[(.0693576,.194,end*.792,.032,.022),(.087,.229,end*.792,.052,.038),
               (.111,.231,end*.792,.049,.035),(.119,.217,end*.792,.043,.029)],
            [INK,accent,CREAM])
        # Tall front and rear glass below the cream roof.
        b.panel([(end*x,y+.439,z) for x,y in rounded(.181,.101,.012)], WINDSCREEN)
        b.box(0,.345,z,.368,.012,.01,CREAM)
        b.box(0,.519,z,.382,.078,.011,INK)
        print_panel(b,(0,.519,end*.833),.36,.068,16 if end>0 else 17)
        print_panel(b,(0,.286,end*.829),.358,.08,4 if end>0 else 8)
        b.box(0,.144,end*.828,.12,.056,.01,INK)
        print_panel(b,(0,.144,end*.835),.111,.049,2)
        for y in (.182,.197,.212,.227):
            b.box(0,y,end*.829,.215,.008,.008,accent)
        for s in (-1,1):
            if end>0:
                b.tube((s*.172,.207,.815),(s*.172,.207,.826),.034,accent,14)
                disc(b,s*.172,.207,.826,.035,LAMP)
                b.box(s*.181,.158,.824,.042,.021,.015,BLINK)
                b.tube((s*.079,.35,.83),(s*.148,.431,.83),.003,INK)
            else:
                b.box(s*.20,.201,-.817,.049,.093,.022,INK)
                b.box(s*.20,.182,-.83,.042,.04,.006,STOP)
                b.box(s*.20,.227,-.83,.042,.019,.006,BLINK)
    # Soft double crown with two shallow vents.
    cap(b,[(.54,.244,0,.826,.063),(.553,.249,0,.836,.07),(.566,.249,0,.836,.07),
           (.591,.233,0,.822,.078),(.61,.185,0,.79,.087),(.617,.126,0,.715,.1)],
        [accent,HONEY,CREAM,CREAM,CREAM])
    for z in (-.4,.426):
        cap(b,[(.611,.115,z,.124,.032),(.621,.115,z,.124,.032),(.637,.097,z,.105,.035)],
            [accent,paint])
    xyz,n,c,_,*rest = b.arrays()
    return (xyz,n,c,b.uv,*rest)


def axle(z, bike):
    """Plump sidewalls, porcelain rims and a domed brass hub."""
    b = Body()
    radius = BIKE_RADIUS if bike else .105
    x, width = (0,.012) if bike else (.206,.034)
    count = 20 if bike else 24

    for s in (-1,1):
        def wheel_point(angle, scale, depth):
            return (s*(x+width*depth),radius*(1+scale*cos(angle)),z+scale*radius*sin(angle))

        def rim(angle):
            return [wheel_point(angle,r,d) for r,d in
                    ((1,0),(.965,.69),(.878,.95),(.682,.95),(.632,1),
                     (.568,.91),(.522,.64),(.219,.64),(.193,1),(.11,1.06))]

        profile = [TYRE,TYRE,TYRE,INK,CREAM,METAL,INK,BRASS,HONEY]
        for i in range(count):
            a,c = i*tau/count,(i+1)*tau/count
            b.strip(rim(a),rim(c),profile)
            if not bike:
                b.strip([wheel_point(k,1,0) for k in (a,c)],
                        [wheel_point(k,.88,-1) for k in (a,c)],[TYRE])
        if not bike:
            b.panel([wheel_point(i*tau/count,.88,-1) for i in range(count)],INK)
        b.panel([wheel_point(i*tau/count,.11,1.06) for i in range(count)],HONEY)
        for i in range(6):
            a = i*tau/6
            b.panel([wheel_point(a+t,v,1.04) for t,v in
                     ((-.12,.12),(-.1,.18),(.1,.18),(.12,.12))],INK if i else CREAM)
            b.panel([wheel_point(a+t,v,.71) for t,v in
                     ((-.23,.206),(-.13,.55),(.13,.55),(.23,.206))],CREAM)
    return b.arrays()


def rider(b):
    """A fitted jacket, boots on the pegs and a striped open-face helmet."""
    cloth, seam, denim = (P.Peacock,247), (P.Mint,247), (P.Indigo,247)
    skin = 0xb76b49
    # The shoulders tilt forward, putting the elbow behind the wrist.
    cap(b,[(.172,.036,-.058,.031,.022),(.2,.044,-.046,.037,.033),
           (.216,.041,-.037,.036,.028),(.227,.042,-.033,.036,.031),
           (.292,.05,-.007,.033,.03),(.308,.044,-.002,.03,.024),
           (.318,.031,0,.026,.024)],[denim,denim,HONEY,cloth,cloth,seam])
    for s in (-1,1):
        # Knees wrap the fuel tank. Low boots hide the ends of the pegs.
        knee = (s*.054,.154,.035)
        b.tube((s*.027,.195,-.055),knee,.021,denim,8)
        b.tube(knee,(s*.049,.085,-.02),.018,denim,8)
        oval(b,*knee,.021,.021,.021,denim)
        oval(b,s*.049,.082,-.009,.019,.017,.036,INK)
        arm, elbow = (s*.043,.291,-.008), (s*.063,.242,.02)
        b.tube(arm,elbow,.017,cloth,8)
        oval(b,*arm,.018,.018,.018,cloth)
        oval(b,*elbow,.017,.017,.017,seam)
        b.tube(elbow,(s*.064,.237,.083),.015,cloth,8)
        b.tube((s*.064,.237,.075),(s*.064,.237,.085),.016,HONEY,8)
        oval(b,s*.064,.236,.092,.014,.014,.014,INK)
    b.tube((0,.3,0),(0,.341,.017),.019,skin,8)

    # The visor follows the crown. Leave the chin clear of the raised brim.
    last = None
    for y,r in ((.319,.036),(.326,.043),(.36,.048),(.374,.047),
                (.388,.038),(.398,.024),(.402,.011)):
        ring = [(r*sin(i*pi/8),y,.018+r*cos(i*pi/8)) for i in range(16)]
        if last:
            for i in range(16):
                if y<=.374 and (i<3 or i>=13):
                    continue
                tint = INK if y==.326 else CREAM if i in (0,7,8,15) else (P.Hibiscus,245)
                j = (i+1)%16
                b.panel([last[i],last[j],ring[j],ring[i]],tint)
        last = ring
    b.panel(last,CREAM)
    oval(b,0,.347,.029,.038,.037,.041,skin)
    for s in (-1,1):
        oval(b,s*.014,.351,.063,.005,.007,.004,P.Ink)
        oval(b,s*.013,.354,.066,.002,.002,.002,P.Cream)
        b.tube((s*.01,.364,.063),(s*.02,.362,.058),.002,INK)
        b.tube((0,.334,.066),(s*.008,.336,.064),.0015,INK)
        b.tube((s*.044,.36,.031),(s*.05,.36,.031),.008,BRASS,8)
    rim = [(.051*sin(i*pi/8),.374,.018+.064*cos(i*pi/8)) for i in range(-3,4)]
    b.strip([(x,.368,z) for x,_,z in rim],rim,[WINDSCREEN]*6)
    b.panel([(0,.374,.018),*rim],INK)


def motorcycle():
    b = Body()
    red, rose = (P.Hibiscus,245), (0xd51d3e,245)
    rear,front = BIKE_HUBS
    # Keep the leading edge of the front fender at Z=.226.
    for z in BIKE_HUBS:
        last = None
        for i in range(13):
            a = (i-6)*pi/12 if z == front else (i-6)*pi/16
            row = [(x,BIKE_RADIUS+r*cos(a),z+r*sin(a)) for x,r in
                   ((-.02,.073),(-.013,.07511295),(.013,.07511295),(.02,.073))]
            if last:
                b.strip(last,row,[HONEY,red,HONEY])
            last = row

    # Dropped saddle, fuel tank and rear cowl.
    cap(b,[(.125,.028,-.101,.076,.024),(.155,.035,-.113,.092,.028),
           (.168,.038,-.12,.083,.029),(.178,.036,-.12,.08,.032),
           (.187,.034,-.114,.073,.031)],[rose,red,HONEY,INK])
    cap(b,[(.145,.028,.021,.065,.026),(.174,.04,.034,.067,.038),
           (.191,.041,.036,.064,.039),(.198,.04,.036,.062,.038),
           (.217,.03,.037,.047,.029),(.223,.018,.038,.03,.017)],
        [red,rose,CREAM,red,red])
    b.tube((-.034,.112,.023),(.034,.112,.023),.037,INK,10)
    b.tube((-.061,.066,-.016),(.061,.066,-.016),.006,METAL)
    for i in range(3):
        b.box(0,.135-i*.012,.033,.073,.005,.047,METAL)
    b.tube((.046,.065,.006),(.046,.071,-.189),.014,METAL,8)
    b.tube((.046,.071,-.185),(.046,.071,-.195),.01,INK,8)
    b.box(0,.161,-.199,.048,.05,.011,INK)
    b.box(0,.175,-.206,.046,.02,.01,STOP)
    b.box(0,.148,-.206,.04,.021,.006,CREAM)
    b.tube((0,.135,.046),(0,.207,.117),.015,INK)
    b.tube((0,.212,.11),(0,.237,.091),.013,INK)
    b.tube((-.087,.236,.092),(.087,.236,.092),.007,INK,8)
    for s in (-1,1):
        b.tube((s*.02,BIKE_RADIUS,front),(s*.02,.215,.113),.008,METAL)
        b.tube((s*.02,BIKE_RADIUS,rear),(s*.02,.096,.021),.009,INK)
        b.tube((s*.02,BIKE_RADIUS,rear),(s*.02,.16,-.103),.008,BRASS)
        b.tube((s*.054,.238,.092),(s*.073,.274,.101),.003,METAL)
        oval(b,s*.073,.279,.101,.014,.011,.006,INK)
        b.panel([(s*.073+.011*cos(i*pi/6),.279+.008*sin(i*pi/6),.095) for i in range(12)],MIRROR)
        b.box(s*.032,.208,.137,.02,.017,.01,BLINK)
        b.box(s*.033,.172,-.186,.02,.017,.007,BLINK)
    b.tube((0,.208,.108),(0,.208,.159),.029,red,14)
    disc(b,0,.208,.158,.03,LAMP)
    rider(b)
    return b.arrays()


def masters():
    for i in range(len(LIVERIES)):
        yield f'Bus{i}',[coach(i)]
    yield 'Motorcycle',[motorcycle()]
    for end, name in enumerate(('Rear','Front')):
        yield 'Bus'+name,[axle(COACH_HUBS[end],False)]
        yield 'Motorcycle'+name,[axle(BIKE_HUBS[end],True)]
