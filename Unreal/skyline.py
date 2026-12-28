"""G16 street assemblies. Y is up, Z follows the route. Lengths in scene units."""
from math import cos, sin, tau, pi, floor

from palette import paint as P
from streetscape import StreetKit, IRON

CAST = (0xD6C9AC, 72)
SHADE = (0x988B80, 72)
STEEL = (0x485568, 71)
LIGHT = (P.Butter, 0)
GLASS = (0x385D70, 78)


def mosque_roofs(venues, sites, plans, unit):
    """Reserve bit 6 of the crown byte on a nearby, finished low roof.

    Use a spatial join so the existing address order and district seeds survive.
    The compressed map doesn't have a separate parcel for every place of worship.
    """
    pins = {}
    for v in venues:
        if v['category'] == 'Mosque':
            x, z = v['x']*unit, v['z']*unit
            pins.setdefault((floor(x/2), floor(z/2)), []).append((x, z))
    nearest = {}
    record = 0
    for x, z, _, w, h, d, model in sites:
        if model > 16:
            continue
        i = record + 2
        record += 4
        if min(w, d) < 1.4 or plans[i+1] > 3 or plans[i-1] >= 40:
            continue
        for a in range(floor(x/2)-1, floor(x/2)+2):
            for b in range(floor(z/2)-1, floor(z/2)+2):
                for pin in pins.get((a, b), ()):
                    distance = (pin[0]-x)**2 + (pin[1]-z)**2
                    if distance < nearest.get(pin, (4,))[0]:
                        nearest[pin] = distance, i
    for _, index in nearest.values():
        plans[index] |= 64


def deck(rail):
    b = StreetKit()
    # Paired longitudinal girders, bearing shelf and edge stripe.
    for side in (-1, 1):
        b.box(side*.37, .08, 0, .24, .16, 1, SHADE)
        b.box(side*.37, .027, 0, .29, .054, 1, CAST)
    b.box(0, .184, 0, 1.38, .105, 1, CAST)
    for side in (-1, 1):
        b.box(side*.66, .273, 0, .06, .14, 1, CAST)
        b.box(side*.69, .218, 0, .013, .041, 1, P.Jade if rail else P.Peacock)
        b.box(side*.66, .35, 0, .07, .024, 1, P.Cream)
        if rail:
            for x in (.18, .43):
                b.box(side*x, .259, 0, .026, .046, 1, STEEL)
            for i in range(12):
                b.box(side*.305, .244, (i-5.5)/12, .4, .015, .035, SHADE)
        else:
            b.box(side*.575, .245, 0, .02, .012, 1, P.Butter)
    if not rail:
        b.box(0, .238, 0, 1.25, .005, 1, 0x55515B)
        for i in (-1, 0, 1):
            b.box(0, .243, i*.333, .024, .006, .18, P.Cream)
    return b


def pier():
    b = StreetKit()
    b.box(0, .09, 0, .224, .18, .34, SHADE)
    b.box(0, .98, 0, .184, 1.68, .278, CAST)
    for side in (-1, 1):
        b.box(side*.093, 1.14, 0, .008, 1.25, .113, SHADE)
    for i in range(4):
        b.box(0, .205+.08*i, 0, .201, .08, .302, P.Mango if i%2 else P.Ink)
        b.box(0, 1.81+i*.052, 0, .19+.01*i, .054, .30+.052*i, CAST)
    return b


def bearing():
    b = StreetKit()
    b.box(0, .075, 0, .36, .15, 1, CAST)
    b.box(0, .165, 0, .43, .045, 1, SHADE)
    b.box(0, .204, 0, .32, .033, .96, STEEL)
    # Haunch over the kerb and recessed panels along the precast cap.
    for x in (-.18, .18):
        b.box(x, .083, 0, .009, .052, .89, SHADE)
    for i in range(4):
        length = .25-.048*i
        b.box(0, -.024-i*.044, -.48+length/2, .164, .05, length, CAST)
    return b


def coach(cab):
    b = StreetKit()
    # Chamfered aluminium shell, tinted ribbon, paired sliding doors.
    b.box(0, .101, 0, .408, .121, 1.99, STEEL)
    for z in (-.68, .68):
        b.box(0, .052, z, .323, .104, .36, IRON)
    for y, w, h, d, c in ((.171,.472,.105,1.99,P.Cream), (.235,.475,.042,2,P.Jade),
                          (.269,.476,.026,2,P.Hibiscus), (.38,.47,.201,1.99,P.Cream),
                          (.497,.441,.052,1.98,0xDBE3DC), (.531,.38,.028,1.93,0xB6C8C8)):
        b.box(0, y, 0, w, h, d, c)
    for side in (-1, 1):
        x = side*.236
        for k in (-1, 0, 1):
            z = k*.61
            b.box(x, .312, z, .014, .327, .238, 0x8CA4A5)
            for sign in (-1, 1):
                b.box(x*1.04, .316, z+sign*.057, .013, .306, .102, 0xCFDBD4)
                b.box(x*1.07, .382, z+sign*.057, .012, .116, .078, GLASS)
        for z in (-.85, -.305, .305, .85):
            b.box(x, .385, z, .012, .146, .322 if abs(z)<.5 else .193, GLASS)
        b.box(0, .565, .51*side, .29, .055, .48, 0x90A1A6)
        if side < 0 or not cab:
            b.box(0, .309, side*1.009, .315, .34, .071, STEEL)
    if cab:
        b.box(0, .308, 1, .448, .332, .034, P.Bottle)
        b.box(0, .399, 1.021, .388, .155, .015, GLASS)
        b.box(0, .464, 1.031, .139, .029, .01, LIGHT)
        for sign in (-1, 1):
            b.box(.152*sign, .227, 1.022, .096, .035, .018, LIGHT)
        b.tube((0,.25,1.023),(0,.25,1.035),.055,P.Hibiscus,12)
    return b


def footbridge():
    b = StreetKit()
    b.box(0, .044, 0, .424, .088, 1, CAST)
    b.box(0, .595, 0, .52, .045, 1, P.Peacock)
    b.box(0, .63, 0, .34, .03, 1, P.Jade)
    for side in (-1, 1):
        x = .195*side
        for y in (.12, .2, .29, .54):
            b.box(x, y, 0, .032, .018, 1, P.Mango)
        for i in range(9):
            z = (i-4)*.122
            b.box(x, .331, z, .029, .52, .009, P.Bottle)
            if i < 8:
                b.tube((x, .112, z), (x, .29, z+.122), .008, P.Bottle)
                b.tube((x, .29, z), (x, .112, z+.122), .008, P.Bottle)
    return b


def stairs():
    b = StreetKit()
    # The landing is at the negative end, the lower step faces +Z.
    b.box(0, 1.06, -.9, .204, 2.12, .245, CAST)
    b.box(0, 2.088, -.89, .23, .104, .43, P.Bottle)
    for i in range(26):
        b.box(0, 2.1-(i+1)*.08, -.635+i*.068, .23, .091, .071, CAST)
    for x in (-.109, .109):
        for i in range(0, 26, 5):
            b.box(x, 2.122-i*.08, -.635+i*.068, .015, .245, .016, P.Bottle)
        for y, r, c in ((2.195,.016,P.Mango), (1.943,.041,P.Bottle)):
            b.tube((x, y+.08, -.703), (x, y-1.995, 1.061), r, c)
    return b


def crossing():
    b = StreetKit()
    for i in range(24):
        b.box(0, .002, (i-11.5)/24, .468, .004, .018, 0x675450)
    for x in (-.143,.143):
        b.box(x, .005, 0, .055, .006, 1, IRON)
        b.box(x, .009, 0, .023, .004, 1, 0xC0CED7)
    return b


def gate():
    b = StreetKit()
    b.box(0, .117, 0, .19, .234, .212, P.Mango)
    for i in range(13):
        b.box(.063, .211+.072*i, 0, .035, .073, .051, P.Hibiscus if i%2 else P.Cream)
    b.box(-.039, .453, 0, .028, .48, .038, STEEL)
    for sign in (-1, 1):
        b.tube((-.039,.623,sign*.157),(-.039,.834,-sign*.157),.029,P.Cream)
        for end in (-1, 1):
            b.tube((-.039,.728+end*.081,sign*end*.121),(-.039,.728+end*.106,sign*end*.158),.031,P.Hibiscus)
        b.tube((-.071,.476,sign*.066),(-.009,.476,sign*.066),.062,IRON,10)
        b.tube((-.076,.476,sign*.066),(-.004,.476,sign*.066),.042,0x962334,10)
    return b


def arch():
    b = StreetKit()
    # A bowstring and a comb of hangers outside each walking strip.
    b.box(0, .045, 0, .172, .09, 1, CAST)
    for y in (.128,.19,.259):
        b.box(0, y, 0, .035, .021, 1, P.Peacock)
    for i in range(21):
        z = i/20-.5
        y = .265+1.64*sin(pi*i/20)
        b.box(0, y/2, z, .024, y, .004, P.Cream)
        # Keep every section perpendicular to the water. Scaling Z to
        # suit a longer crossing must not also stretch the rib thickness.
        ring = [(.067*cos(tau*k/8), y+.089*sin(tau*k/8), z) for k in range(9)]
        if i:
            b.strip(prev, ring, [P.Coral]*8)
        else:
            b.panel(ring[:-1][::-1], P.Coral)
        prev = ring
        if i%5 == 0:
            b.box(0, .176, z, .102, .35, .013, STEEL)
            b.box(0, .364, z, .112, .063, .015, LIGHT)
    b.panel(ring[:-1], P.Coral)
    return b


def minaret():
    b = StreetKit()
    for low, high, radius, c in ((0,1.36,.158,P.Cream), (1.36,2.18,.122,P.Butter),
                                  (2.18,2.55,.102,P.Cream)):
        b.tube((0,low,0),(0,high,0),radius,c,12)
        for i in range(8):
            x,z = radius*cos(tau*i/8),radius*sin(tau*i/8)
            b.tube((x,low+.045,z),(x,high-.08,z),.014,P.Peacock)
    for y, radius in ((1.27,.24), (2.08,.201)):
        for dy, r, c in ((-.057,.79,P.Jade), (0,1,P.Bottle), (.045,.97,P.Cream), (.178,1,P.Mango)):
            b.tube((0,y+dy,0),(0,y+dy+.042,0),radius*r,c,12)
        for i in range(12):
            x,z = radius*.97*cos(tau*i/12),radius*.97*sin(tau*i/12)
            b.tube((x,y+.08,z),(x,y+.19,z),.013,P.Cream)
            b.box(x*.95,y+.117,z*.95,.021,.045,.021,LIGHT)
    for y,r in ((2.53,.12),(2.57,.146),(2.63,.155),(2.69,.127),(2.74,.072),(2.81,.016)):
        ring = [(r*cos(tau*i/16),y,r*sin(tau*i/16)) for i in range(17)]
        if y > 2.53:
            b.strip(prev, ring, [P.Bottle,P.Jade]*8)
        prev = ring
    b.tube((0,2.76,0),(0,2.987,0),.014,P.Mango)
    b.tube((0,2.84,0),(0,2.902,0),.043,P.Mango,8)
    return b


def modules():
    parts = (('MetroDeck', deck(True)), ('Flyover', deck(False)), ('Pier', pier()),
             ('Bearing', bearing()), ('MetroCab', coach(True)), ('Coach', coach(False)),
             ('Footbridge', footbridge()), ('Stairs', stairs()), ('Tracks', crossing()),
             ('RailGate', gate()), ('LakeArch', arch()), ('Minaret', minaret()))
    for slot, (name, mesh) in enumerate(parts, 460):
        yield slot, name, mesh.arrays()
