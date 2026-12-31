"""Cycle rickshaw and CNG masters for Dhaka.blend. Y is up, +Z is forward."""
from math import cos, sin, pi, tau

from palette import paint as P
from vehicles import Body, BLACK, METAL, TYRE
from transit import cycle, cng, motor_axle, shell, fender, BOTTLE, GREEN, GOLD, CREAM

RED = (0xc52241, 245)
TEAL = (0x107672, 245)
BRASS = (0xe4a239, 75)


def spoke_wheels(front):
    """A cream sidewall, stout tyre and alternating crossed wire spokes."""
    b = Body()
    y, z = .103, .322 if front else -.201
    for x in ([0] if front else [-.178,.178]):
        def circle(r, dx, a):
            return (x+dx, y+r*cos(a), z+r*sin(a))

        last = None
        for r, dx, tint in ((.082,-.004,METAL), (.087,-.008,METAL), (.092,-.009,CREAM),
                            (.100,-.007,TYRE), (.103,0,TYRE), (.100,.007,TYRE), (.092,.009,TYRE),
                            (.087,.008,CREAM), (.082,.004,METAL), (.082,-.004,BRASS)):
            row = [circle(r, dx, tau*i/32) for i in range(33)]
            if last:
                b.strip(last, row, [tint]*32)
            last = row
        b.tube((x-.012,y,z), (x+.012,y,z), .014, BRASS, 12)
        # Valve stem and a single wrapped spoke mark each revolution.
        b.tube(circle(.071,0,.157),circle(.086,0,.157),.0025,BLACK,5)
        for i in range(20):
            s = 1 if i%2 else -1
            a = i*tau/20
            b.tube(circle(.01,s*.007,a+.48*s), circle(.083,0,a), .0015, METAL, 3)
            if not i%5:
                b.tube(circle(.055,0,a), circle(.078,0,a), .0045, RED if i else GOLD, 5)
    return b.arrays()


def blossom(b, place, scale, tint):
    """Five rounded petals and a centre, oriented to a side panel or tail."""
    def petal(a, r):
        return place(r*scale*cos(a),r*scale*sin(a))

    for i in range(5):
        a = tau*i/5 + pi/2
        b.panel([petal(a+angle,r) for angle,r in
                 ((0,.32), (.52,.65), (.31,.92), (0,1), (-.31,.92), (-.52,.65))], tint)
    b.panel([petal(-i*pi/4,.32) for i in range(8)], GOLD)


def tailboard(b, landscape):
    """The scalloped surround is common to both paintings."""
    def outline(w, h, z):
        half = [(.82,-1),(.94,-.96),(.98,-.85),(1,.47),(.97,.59),(.86,.64),
                (.73,.64),(.67,.84),(.46,.94),(.24,.99)]
        return [(x*w,.303+y*h,z) for x,y in half+[(0,1)]+[(-x,y) for x,y in reversed(half)]]

    last = None
    for w, h, z, tint in ((.15,.105,-.328,BOTTLE), (.161,.114,-.344,TEAL),
                          (.162,.114,-.351,BRASS), (.155,.107,-.356,GOLD),
                          (.15,.102,-.357,CREAM)):
        row = outline(w,h,z)
        if last:
            b.strip(last+last[:1],row+row[:1],[tint]*len(row))
        else:
            b.panel(row,tint)
        last = row
    # A fan from the middle keeps the notched shoulders clear.
    for a, end in zip(last,last[1:]+last[:1]):
        b.panel([(0,.303,-.357),end,a], BOTTLE)

    if landscape:
        river(b)
        return

    def leaf(x, y, u, v, width, z, light, dark):
        # Two brush strokes meeting on the midrib, from base to pointed tip.
        for s, tint in ((-1,light), (1,dark)):
            b.panel([(x+t*u-s*h*v*width, y+t*v+s*h*u*width, z) for t,h in
                     ((0,0),(.28,.86),(.51,1),(.74,.79),(1,0))], tint)

    b.box(0,.252,-.3585,.007,.07,.001,P.Lime)
    for s in (-1,1):
        leaf(0,.219,s*.085,.043,.13,-.359,P.Lime,P.Jade)
        leaf(s*.03,.231,s*.011,.036,.21,-.360,P.Lime,P.Jade)
        leaf(s*.086,.268,s*.038,-.007,.28,-.359,P.Butter,P.Mango)
        leaf(s*.088,.313,s*.022,.03,.27,-.359,P.Lime,P.Jade)
        leaf(s*.108,.315,s*.03,.007,.25,-.359,P.Jade,P.Lime)
        blossom(b, lambda x,y:(s*.111+x,.294+y,-.361),.024,P.Coral)
        blossom(b, lambda x,y:(s*.128+x,.223+y,-.361),.014,P.Blush)
        leaf(0,.279,s*.082,.041,.19,-.360,P.Blush,P.Rose)
        leaf(0,.279,s*.06,.085,.225,-.361,P.Rose,P.Hibiscus)
    leaf(0,.279,0,.111,.265,-.362,P.Blush,P.Rose)
    for s in (-1,1):
        leaf(0,.279,s*.051,.028,.27,-.363,P.Papaya,P.Coral)
    leaf(0,.279,0,.065,.305,-.364,P.Butter,P.Mango)
    b.panel([(.014*cos(i*pi/6),.279-.014*sin(i*pi/6),-.367) for i in range(12)], GOLD)


def river(b):
    """A red-sailed country boat, evening sun and two palm-lined banks."""
    def paint(layer, tint, *points):
        b.panel([(x*.001, y*.001, -.3576-layer*.00063) for x,y in points], tint)

    def disc(x,y,r,layer,tint):
        paint(layer,tint,*[(x+r*cos(i*pi/12),y+r*sin(i*pi/12)) for i in range(24)])

    # Work in thousandths of a body unit. Keep the notches of the brass
    # frame exposed. A fan of long brush strokes lights the sky.
    paint(0,P.Saffron,(-140,280),(140,280),(140,346),(99,353),(88,382),
          (46,396),(0,399),(-46,396),(-88,382),(-99,353),(-140,346))
    for x in (-125,-65,-16,36,87,123):
        y = 343 if abs(x)>90 else 382 if abs(x)>50 else 395
        paint(1,P.Mango,(-48,309),(x-7,y),(x+7,y))
    disc(-48,319,37,2,P.Butter)
    disc(-48,319,30,3,P.Cream)
    paint(4,P.River,(-133,214),(133,214),(141,290),(-141,290))
    for s in (-1,1):
        for x,y,r in ((128,287,14),(109,288,17),(85,286,11),(70,287,8),(51,286,6)):
            disc(s*x,y,r,3,P.Peacock)
        paint(4,P.Bottle,(s*143,312),(s*126,297),(s*89,291),(s*34,286),(s*143,279))
        paint(5,P.Lime,(s*140,284),(s*70,287),(s*142,291))
        # Tapered trunks with a bent crown and split leaves.
        paint(5,P.Ink,(s*121,287),(s*111,318),(s*91,339),(s*106,317),(s*114,287))
        for dx,dy in ((-31,-14),(-36,3),(-17,21),(13,20),(36,3),(26,-12)):
            paint(6,P.Bottle,(s*92,336),(s*(92+dx*.54),345+dy*.6),
                  (s*(92+dx),336+dy),(s*(92+dx*.54),338+dy*.6))
        for x,y in ((16,367),(48,350)):
            paint(4,P.Ink,(x,y),(x+s*6,y+7),(x+s*15,y+8),(x+s*6,y+4))
        blossom(b,lambda x,y:(s*.113+x,.237+y,-.362),.022,P.Rose)
    for i,(x,y,w) in enumerate(((-45,281,34),(-41,272,24),(-49,264,29),(-46,255,19),
                                 (-55,244,22),(-46,233,14),(-49,223,8),(76,272,21),
                                 (-105,262,26),(40,217,22),(2,231,26),(66,230,19))):
        paint(5,P.Butter if i<7 else P.Lagoon,(x-w,y),(x,y+3),(x+w,y),(x-6,y-3))
    paint(6,P.Ink,(-53,267),(-21,257),(58,255),(92,268),(71,244),(39,237),(-24,244))
    paint(7,P.Mango,(-44,261),(17,249),(86,263),(25,244))
    paint(7,P.Ink,(12,254),(15,357),(19,257))
    paint(8,P.Cream,(10,345),(9,270),(-48,273))
    paint(9,P.Papaya,(9,334),(9,275),(-5,277))
    paint(8,P.Hibiscus,(20,347),(59,315),(76,269),(20,261))
    paint(9,P.Coral,(24,338),(54,310),(64,274),(42,270))
    paint(9,P.Mango,(15,358),(42,354),(15,348))


def hood(b, landscape):
    """Three bowed sections with raised piping and a scalloped leading edge."""
    def bow(t, a, relief=0):
        # Stretch the cloth over a higher front bow. Gather the sides
        # down towards the fixed grab rails without narrowing the seat.
        r = .162 + .006*sin(pi*t) + relief
        r += (.009*t + .005*sin(pi*t))*sin(a)**2
        return (r*cos(a), .39+(r+.016+.003*t)*sin(a), -.337+.244*t+.026*t*sin(a))

    def row(t, relief=0):
        return [bow(t,i*pi/32,relief) for i in range(33)]

    # Splay the folds at the front like the ribs hinged to each arm rest.
    last = row(0)
    for t, relief, tint in ((.024,.004,GOLD),(.05,0,RED),(.17,.003,RED),(.31,0,RED),
                            (.338,.004,GOLD),(.37,0,TEAL),(.5,.003,TEAL),(.63,0,TEAL),
                            (.662,.004,GOLD),(.69,0,RED),(.83,.003,RED),(.95,0,RED),
                            (.976,.004,GOLD),(1,0,GOLD)):
        edge = row(t,relief)
        if landscape and tint == RED:
            tint = (P.Indigo,245)
        b.strip(last,edge,[tint]*32)
        last = edge
    # Gold lozenges sit just proud of the centre pleat.
    for i in range(12):
        a = (i+.5)*pi/12
        b.panel([bow(t,a+delta,.005) for t,delta in
                 ((.416,0),(.5,.076),(.584,0),(.5,-.076))], CREAM)
    for t in (0,1):
        hems = []
        for i in range(33):
            x,y,z = bow(t,i*pi/32,-.017-.009*sin(i*pi/4)**2)
            hems.append((x,y,z+.005*(2*t-1)))
        b.strip(row(t), hems, [GOLD]*32)
    # Two embroidered fans meeting above the back painting.
    for i in range(11):
        a = (i+1)*pi/12
        def stitch(u,v):
            return (.131*cos(a)*u-.013*sin(a)*v, .39+.151*sin(a)*u+.013*cos(a)*v, -.339)
        b.panel([stitch(u,v) for u,v in ((.43,0),(.73,1),(1,0),(.73,-1))],
                P.Mango if i%2 else P.Butter)
        b.panel([(x,y,-.34) for x,y,_ in (stitch(.55,0),stitch(.73,.55),stitch(.92,0),stitch(.73,-.55))],
                P.Hibiscus if i%2 else P.Jade)
    # Fluted lining closes the back behind the tall cushion.
    rear = row(0)
    for i in range(32):
        x0, y0, z0 = rear[i]
        x1, y1, z1 = rear[i+1]
        b.panel([(x0,.382,z0),(x1,.382,z1),(x1,y1,z1),(x0,y0,z0)],
                (P.Plum if i%4==0 else P.Hibiscus, 247))


def rickshaw(landscape=False):
    b = Body()
    # The crank and saddle meet Clip::Pedal. Keep the front of the step
    # and the grab rails clear of the pavement-side boarding animation.
    for s in (-1,1):
        for a, end in [((.103,-.201),(.11,.1)), ((.103,-.201),(.237,.046)),
                       ((.11,.1),(.238,.043)), ((.11,.1),(.215,.276)),
                       ((.225,.055),(.236,.27)), ((.103,.322),(.234,.268))]:
            b.tube((s*.012,*a), (s*.012,*end), .0065, GREEN, 8)
        b.tube((s*.047,.31,.21), (0,.315,.244), .005, METAL, 8)
        b.tube((s*.047,.31,.21), (s*.047,.31,.169), .007, BLACK, 8)
        b.tube((s*.032,.109,.1), (s*.032,.109+s*.044,.1), .004, METAL)
        b.box(s*.047,.109+s*.044,.1,.036,.009,.019,BLACK)
        fender(b,s*.178,.103,-.201,.109,.031,GOLD)
        b.tube((s*.178,.103,-.201), (s*.168,.213,-.201), .003, METAL)
        b.tube((s*.12,.103,-.201), (s*.12,.181,-.265), .009, BLACK)
        b.tube((s*.12,.103,-.201), (s*.12,.181,-.127), .009, BLACK)
        # Petals on the valance, above the crest of the rear mudguard.
        for j, tint in enumerate((P.Cream,P.Coral,P.Cream)):
            blossom(b, lambda x,y:(s*.162,.254+y,-.275+j*.054+x),.023,tint)
        blossom(b, lambda x,y:(s*.077+x,.254+y,-.108),.023,P.Cream)
        for z in (-.096,-.215,-.324):
            b.tube((s*.146,.30,-.268),(s*.163,.39,z),.004,BRASS,6)
        b.tube((s*.164,.39,-.339),(s*.164,.39,-.092),.005,GOLD,6)
        b.tube((s*.146,.24,-.285), (s*.146,.419,-.324), .007, GOLD)
    b.tube((0,.215,.276), (0,.315,.244), .01, METAL, 10)
    b.tube((-.185,.103,-.201), (.185,.103,-.201), .009, BLACK)
    b.box(0,.155,-.081,.288,.016,.151,TEAL)
    shell(b, [(.179,.143,-.336,-.115,.032), (.216,.158,-.338,-.11,.033),
              (.224,.16,-.338,-.11,.033), (.282,.16,-.338,-.11,.033),
              (.287,.158,-.336,-.115,.033)], [BOTTLE, GOLD, TEAL, GOLD])
    # Rounded backrest and stitched channels. The top of the seat is .308.
    shell(b, [(.294,.144,-.337,-.31,.011), (.382,.148,-.337,-.31,.011),
              (.41,.134,-.337,-.31,.011)], [(P.Plum,247), (P.Hibiscus,247)])
    for j in range(-3,4):
        b.tube((j*.037,.30,-.318), (j*.037,.406,-.318), .019, (P.Hibiscus,247), 8)
    # A piped edge and contrasting buttons on the ribs of the seat.
    for j in range(-3,4):
        b.tube((j*.037,.36,-.302),(j*.037,.36,-.297),.005,BRASS,8)
    b.tube((-.126,.409,-.312),(.126,.409,-.312),.004,(P.Butter,247),8)
    tailboard(b, landscape)
    hood(b, landscape)
    return [b.arrays(), cycle()]


def masters():
    yield 'Cycle', rickshaw()
    yield 'CycleRiver', rickshaw(True)
    yield 'FrontWheel', [spoke_wheels(True)]
    yield 'RearWheels', [spoke_wheels(False)]
    yield 'CNG', [cng()]
    yield 'CNGFront', [motor_axle(True)]
    yield 'CNGRear', [motor_axle(False)]
