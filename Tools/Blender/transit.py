"""Close-up Dhaka transit meshes, in Studio's Y-up, Z-forward coordinates."""
from math import cos, sin, pi, tau
from palette import paint as P
from vehicles import Body, BLACK, INSET, METAL, LAMP, WINDSCREEN, MIRROR, oval, TYRE

GREEN = (0x078457, 245)
GOLD = (0xffbb28, 245)
CANVAS = (0x26233a, 244)
BOTTLE = (P.Bottle, 245)
CREAM = (P.Cream, 245)
COPPER = (0xde9044, 75)


def shell(body, sections, finishes):
    """Loft rounded horizontal sections, varying the taper at each end."""
    last = None
    for i, (y, w, rear, front, radius) in enumerate(sections):
        row = []
        for corner in range(4):
            x = (w-radius) * (1 if corner in (0, 3) else -1)
            z = front-radius if corner < 2 else rear+radius
            for step in range(6):
                angle = (corner+step/5)*pi/2
                row.append((x+radius*cos(angle), y, z+radius*sin(angle)))
        if last:
            body.strip(last+last[:1], row+row[:1], [finishes[i-1]]*len(row))
        else:
            body.panel(row, finishes[0])
        last = row
    body.panel(last[::-1], finishes[-1])


def lens(body, x, y, z, radius):
    def ring(r, d):
        return [(x+r*radius*cos(i*pi/10), y+r*radius*sin(i*pi/10), z+d*radius)
                for i in range(20)]
    last = ring(1, 0)
    for r, d, tint in ((.95, .24, BLACK), (.79, .31, METAL), (.68, .29, INSET)):
        row = ring(r, d)
        body.strip(last+last[:1], row+row[:1], [tint]*20)
        last = row
    body.panel(last, LAMP)
    for i in range(8):
        a = i*tau/8
        body.panel([(x+radius*r*cos(a+t),y+radius*r*sin(a+t),z+radius*.30)
                    for t,r in ((-.12,.44),(-.22,.65),(.22,.65),(.12,.44))], P.Butter)


def fender(body, x, y, z, radius, width, tint):
    # Rolled edges with a raised centre rib.
    last = None
    for i in range(17):
        a = (i-8)*pi/14 if 0 < i < 16 else (i-8)*pi*.075
        row = [(x+u*width, y+r*radius*cos(a), z+r*radius*sin(a))
               for u, r in ((-.5, 1), (-.49, 1.055), (-.31, 1.09),
                            (.31, 1.09), (.49, 1.055), (.5, 1))]
        if last:
            body.strip(last, row, [COPPER, GOLD, tint, GOLD, COPPER])
        last = row


def motor_axle(front):
    """One tyre with two visible faces up front, two wheels at the back."""
    b = Body()
    hub = .216 if front else -.170
    def ring(x, r):
        return [(x, .071+r*cos(i*tau/24), hub+r*sin(i*tau/24)) for i in range(25)]

    for s in (-1, 1):
        x = .02861632 if front else .173994
        # Mirror half a tyre across the fork, or roll the back edge under
        # the engine housing. Keep the same contact track as the old axles.
        row = ring(0 if front else s*.12685, .071 if front else .060)
        if not front:
            b.panel(row[:-1], BLACK)
            shoulder = ring(s*.138, .071)
            b.strip(row, shoulder, [TYRE]*24)
            row = shoulder
        for d, r, tint in ((.011,.071,TYRE), (.005,.067,TYRE), (.002,.060,TYRE),
                           (.002,.055,CREAM), (.003,.049,TYRE), (0,.044,METAL),
                           (.004,.040,COPPER), (.006,.018,BOTTLE), (.001,.015,METAL)):
            edge = ring(s*(x-d), r)
            b.strip(row, edge, [tint]*24)
            row = edge
        b.panel(row[:-1], GOLD)
        # Offset valve and cap, inside the tyre envelope.
        b.panel([(s*(x-.001),.071+r*cos(t),hub+r*sin(t))
                 for r,t in ((.048,-.06),(.054,-.05),(.054,.05),(.048,.06))],COPPER)
        for j in range(6):
            a = tau*j/6
            b.panel([(s*(x-.003), .071+r*cos(a+t), hub+r*sin(a+t)) for r,t in
                     ((.018,-.25), (.033,-.18), (.039,0), (.033,.18), (.018,.25))], CREAM)
    return b.arrays()


def badge(b, x, y, z, w, h, r, edge, face, direction=-1):
    """Rolled surround for a lamp or the rear window. The face is at z."""
    def rim(scale, depth):
        row = []
        for i in range(4):
            cx = x + (w*.5-r)*(1 if i in (0, 3) else -1)
            cy = y + (h*.5-r)*(1 if i < 2 else -1)
            for j in range(4):
                a = (i+j/3)*pi/2
                row.append((cx+r*scale*cos(a), cy+r*scale*sin(a), z-direction*depth))
        return row+row[:1]

    outer, lip, inner = rim(1, .014), rim(.90, .002), rim(.70, 0)
    b.strip(outer, lip, [edge]*16)
    b.strip(lip, inner, [edge]*16)
    b.panel(inner[:-1] if direction > 0 else inner[:0:-1], face)


def cng():
    b = Body()
    # Keep the step-through opening, clear the two rear tyres and finish
    # the engine cover just beneath the upholstered bench in transit_cabin.
    shell(b, [(.067,.116,-.267,.144,.037), (.085,.124,-.281,.152,.047),
              (.110,.124,-.282,.156,.049)], [CANVAS, BOTTLE])
    shell(b, [(.104,.124,-.28,-.064,.036), (.143,.124,-.282,-.059,.034),
              (.158,.16,-.284,-.059,.035), (.178,.169,-.284,-.059,.033),
              (.207,.169,-.284,-.061,.033), (.214,.167,-.283,-.062,.034),
              (.222,.166,-.281,-.063,.035), (.235,.154,-.273,-.064,.038)],
          [BOTTLE, BOTTLE, GREEN, GREEN, GOLD, CREAM, GREEN])
    # Rounded nose and a single large pearl lamp.
    shell(b, [(.105,.129,.112,.161,.024), (.141,.15,.118,.204,.041),
              (.164,.158,.121,.239,.051), (.202,.161,.13,.253,.055),
              (.232,.156,.137,.25,.052), (.24,.153,.139,.248,.05),
              (.25,.151,.139,.244,.05)], [BOTTLE, GREEN, GREEN, GREEN, CREAM, GOLD])
    lens(b, 0, .199, .25, .042)
    fender(b, 0, .071, .216, .078, .071, GREEN)

    # Rolled canvas sides, tinted rear window and broad green crown.
    shell(b, [(.232,.152,-.271,-.214,.025), (.306,.158,-.273,-.215,.028),
              (.39,.154,-.265,-.217,.022)], [CANVAS, CANVAS])
    # Return the liner up inside the crown. The rear passenger's hair
    # reaches .406 while the finished lip sits lower, at .380.
    shell(b, [(.417,.117,-.220,.163,.047), (.401,.144,-.25,.19,.05),
              (.38,.158,-.27,.211,.046), (.386,.171,-.275,.222,.053),
              (.394,.174,-.279,.223,.06), (.412,.169,-.274,.216,.066),
              (.431,.15,-.26,.199,.077), (.442,.119,-.237,.177,.086),
              (.447,.081,-.205,.149,.068)],
          [CANVAS, CANVAS, BOTTLE, GOLD, BOTTLE, GREEN, GREEN, GREEN])
    badge(b, 0, .308, -.279, .204, .102, .029, GOLD, WINDSCREEN)
    badge(b, 0, .155, -.296, .119, .051, .019, BOTTLE, INSET)
    for i in range(3):
        b.box(0,.143+.012*i,-.296,.098,.005,.002,METAL)
    b.box(0, .105, -.286, .249, .015, .013, METAL)
    b.box(0, .105, -.295, .086, .036, .004, CREAM)
    shell(b, [(.109,.038,.03,.089,.015), (.174,.038,.03,.089,.015),
              (.181,.064,.018,.111,.02), (.19,.064,.017,.113,.021),
              (.198,.054,.022,.105,.019)], [BOTTLE, CANVAS, CANVAS, (P.Chai,247)])

    for s in (-1, 1):
        fender(b, s*.158, .071, -.17, .077, .064, GREEN)
        b.tube((s*.031, .071, .216), (s*.031, .176, .179), .007, METAL)
        b.tube((s*.15, .232, -.078), (s*.15, .39, -.078), .007, BOTTLE)
        b.tube((s*.15, .248, .184), (s*.15, .39, .164), .008, BLACK)
        b.tube((s*.15, .264, .182), (s*.183, .305, .18), .0035, METAL)
        oval(b, s*.181, .309, .18, .014, .022, .008, BOTTLE)
        b.panel([(s*.181+.011*cos(i*pi/6),.309+.018*sin(i*pi/6),.172)
                 for i in range(12)], MIRROR)
        # World.cpp places the active brake and turn lenses just outside.
        badge(b, s*.119, .17, -.287, .061, .032, .014, CANVAS, 0xae2127)
        badge(b, s*.119, .20, -.287, .030, .026, .012, CANVAS, 0xea7921)
        badge(b, s*.119, .20, .254, .031, .027, .013, COPPER, 0xea7921, 1)
        b.tube((s*.15, .38, -.078), (s*.15, .38, .164), .006, BOTTLE)
        b.tube((s*.15, .275, -.08), (s*.15, .115, .002), .004, GOLD)
        b.tube((s*.151, .111, -.06), (s*.151, .111, .133), .007, METAL)
        b.box(s*.137,.102,.036,.035,.018,.184,BOTTLE)
        # Open grille and a brass diamond at the centre of each side.
        for z in (-.211, -.18, -.148, -.116):
            b.tube((s*.15,.231,z), (s*.15,.382,z), .003, METAL)
        for y in (.256, .305, .354):
            b.tube((s*.15,y,-.219), (s*.15,y,-.078), .003, METAL)
        points = [(s*.153, .305+.046*cos(a), -.148+.034*sin(a)) for a in (0,pi/2,pi,3*pi/2)]
        for a, end in zip(points, points[1:]+points[:1]):
            b.tube(a,end,.0036,GOLD)

    def screen(x, top):
        return (x, .384 if top else .249, (.208 if top else .246)-.056*(x/.15)**4)
    xs = [i*.015 for i in range(-10, 11)]
    b.strip([screen(x, False) for x in xs], [screen(x, True) for x in xs], [WINDSCREEN]*20)
    b.tube((0, .252, .25), (-.084, .338, .221), .003, BLACK)
    b.tube((-.111, .303, .223), (-.04, .372, .216), .004, BLACK)
    return b.arrays()


def cycle():
    b = Body()
    crimson = (0xc52241, 245)
    # Mudguard stays, fork crown, bell and brake cables.
    fender(b, 0, .103, .322, .111, .028, crimson)
    oval(b, -.047, .328, .24, .014, .012, .014, GOLD)
    for s in (-1, 1):
        hub = (s*.014, .103, .322)
        b.tube(hub, (s*.014, .164, .419), .002, METAL)
        b.tube(hub, (s*.012, .166, .225), .002, METAL)
        b.tube(hub, (s*.01, .219, .277), .005, METAL)
        b.tube((s*.056, .317, .227), (s*.047, .31, .201), .003, METAL)
        cable = [(s*.056, .317, .227), (s*.04, .31, .292),
                 (s*.017, .282, .315), (s*.012, .237, .286)]
        for a, end in zip(cable, cable[1:]):
            b.tube(a, end, .0018, BLACK)
        # Chainring and rear sprocket.
        b.tube((.022, .109+s*.036, .1), (.022, .103+s*.016, -.201), .003, BLACK)
        b.tube((s*.015, .109, .1), (s*.035, .109, .1), .01, METAL)
        # Polished grab rails and a fluted tread at the edge of the step.
        b.tube((s*.146, .283, -.127), (s*.146, .349, -.127), .005, GOLD)
        b.tube((s*.146, .349, -.127), (s*.146, .349, -.313), .006, GOLD)
        oval(b, s*.146, .348, -.127, .009, .01, .009, METAL)
        b.tube((s*.141, .166, -.13), (s*.141, .166, -.011), .004, METAL)
        for j in range(5):
            b.box(s*.078, .165, -.025-j*.021, .103, .004, .006, BLACK)
        oval(b, s*.143, .184, -.347, .011, .019, .011, crimson)

    def rim(r):
        return [(.022, .109+r*cos(i*pi/8), .1+r*sin(i*pi/8)) for i in range(17)]

    b.strip(rim(.032),rim(.040),[METAL]*16)
    for point in rim(.036)[:-1:4]:
        b.tube((.022, .109, .1), point, .003, METAL)
    oval(b, 0, .239, .038, .036, .014, .045, (P.Plum, 244))
    shell(b, [(.284, .157, -.305, -.114, .034), (.292, .16, -.308, -.11, .035),
              (.296, .16, -.308, -.11, .035), (.308, .15, -.303, -.117, .036)],
          [crimson, GOLD, (P.Hibiscus, 247)])
    # Pendants beneath the hand-painted lotus panel.
    for i in range(-4, 5):
        x = i*.031
        b.tube((x, .198, -.35), (x, .18, -.35), .003, GOLD, 4)
        b.tube((x, .18, -.35), (x, .164, -.35), .009, (GOLD, crimson, GREEN)[i%3])
    return b.arrays()
