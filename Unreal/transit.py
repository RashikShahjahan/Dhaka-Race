"""Close-up Dhaka transit meshes, in Studio's Y-up, Z-forward coordinates."""
from math import cos, sin, pi
from streetscape import StreetKit
from vehicles import Body, BLACK, INSET, METAL, LAMP, WINDSCREEN, oval, wheel

GREEN = (0x078457, 245)
GOLD = (0xffbb28, 245)
CANVAS = (0x212729, 244)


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


def fender(body, x, y, z, radius, width, tint):
    # Rolled edges with a raised centre rib.
    last = None
    for i in range(25):
        a = (i-12)*pi/20
        row = [(x+u*width, y+r*radius*cos(a), z+r*radius*sin(a))
               for u, r in ((-.5, 1), (-.49, 1.055), (-.31, 1.09),
                            (.31, 1.09), (.49, 1.055), (.5, 1))]
        if last:
            body.strip(last, row, [METAL, tint, tint, tint, METAL])
        last = row


def motor_axle(bus, front):
    body = Body()
    for side in (-1, 1):
        if bus:
            wheel(body, .264, .506 if front else -.491, .105, side)
        elif front:
            wheel(body, .028, .216, .071, side, .62)
        else:
            wheel(body, .173, -.170, .071, side)
    return body.arrays()


def cng():
    b = StreetKit()
    # Low step-through floor, engine cover and separate steering cowl.
    shell(b, [(.067, .135, -.267, .144, .037), (.085, .154, -.281, .152, .047),
              (.110, .158, -.282, .156, .049)], [BLACK, GREEN])
    shell(b, [(.105, .15, -.28, -.064, .036), (.154, .169, -.285, -.059, .04),
              (.211, .168, -.282, -.061, .04), (.219, .164, -.279, -.062, .04),
              (.235, .159, -.273, -.064, .04)], [GREEN, GREEN, GOLD, GREEN])
    shell(b, [(.105, .14, .115, .169, .026), (.164, .154, .121, .235, .055),
              (.216, .157, .131, .252, .060), (.244, .15, .14, .248, .052),
              (.25, .148, .14, .244, .05)], [GREEN, GREEN, GREEN, GOLD])
    shell(b, [(.237, .15, -.27, -.197, .034), (.391, .154, -.256, -.198, .028)],
          [CANVAS])
    shell(b, [(.379, .166, -.273, .213, .049), (.394, .17, -.279, .219, .056),
              (.414, .164, -.274, .211, .06), (.437, .142, -.256, .188, .068),
              (.447, .104, -.223, .155, .078)], [GOLD, CANVAS, CANVAS, CANVAS])
    b.box(0, .236, -.234, .284, .012, .07, CANVAS)
    b.box(0, .31, -.267, .203, .098, .016, BLACK)
    b.box(0, .31, -.276, .186, .082, .003, WINDSCREEN)
    b.box(0, .162, -.286, .158, .064, .006, INSET)
    for i in range(5):
        b.box(0, .138+.012*i, -.29, .15, .004, .006, GREEN)
    b.box(0, .10, -.286, .26, .014, .013, METAL)
    b.box(0, .105, -.295, .086, .036, .004, 0xcee5c7)
    b.box(0, .178, -.147, .265, .03, .106, BLACK)
    b.box(0, .177, .064, .11, .03, .087, BLACK)
    fender(b, 0, .071, .216, .078, .071, GREEN)
    lens(b, 0, .199, .25, .038)
    for s in (-1, 1):
        fender(b, s*.158, .071, -.17, .077, .064, GREEN)
        b.tube((s*.031, .071, .216), (s*.031, .176, .179), .007, METAL)
        b.tube((s*.149, .219, -.078), (s*.149, .39, -.078), .006, GREEN)
        b.tube((s*.149, .108, -.078), (s*.149, .22, -.078), .006, GREEN)
        for y in (.25, .277, .304, .331, .358):
            b.tube((s*.15, y, -.21), (s*.15, y, -.078), .0025, METAL)
        b.tube((s*.15, .248, .184), (s*.15, .39, .164), .008, BLACK)
        b.tube((s*.15, .264, .182), (s*.183, .305, .18), .0035, METAL)
        oval(b, s*.181, .309, .18, .014, .022, .008, BLACK)
        b.box(s*.119, .17, -.282, .056, .027, .01, 0x991819)
        b.box(s*.119, .2, -.282, .025, .021, .01, 0xda6617)
        b.box(s*.119, .2, .246, .026, .021, .015, 0xda6617)
        b.tube((s*.165, .117, -.06), (s*.165, .117, .127), .005, METAL)
    def screen(x, top):
        return (x, .384 if top else .249, (.208 if top else .246)-.056*(x/.15)**4)
    xs = [i*.015 for i in range(-10, 11)]
    b.strip([screen(x, False) for x in xs], [screen(x, True) for x in xs], [WINDSCREEN]*20)
    b.tube((0, .252, .25), (-.084, .338, .221), .003, BLACK)
    b.tube((-.111, .303, .223), (-.04, .372, .216), .004, BLACK)
    return Body.arrays(b)


def coach():
    b = StreetKit()
    b.box(0, .35, .754, .404, .03, .094, BLACK)
    b.box(0, .255, -.018, .455, .018, 1.416, 0x3b4045)
    for s in (-1, 1):
        for row in range(6):
            b.box(s*.15, .266, .42-.214*row, .119, .026, .107, 0x303644)
            b.box(s*.15, .317, .375-.214*row, .117, .101, .026, 0x303644)
        # Two panes meet below the destination board.
        for z, bottom in ((.803, .35), (-.806, .338)):
            b.box(s*.204, .431, z, .014, .174, .014, BLACK)
            b.box(s*.10, bottom, z, .205, .011, .012, BLACK)
            if s == 1:
                b.box(0, .43, z, .009, .164, .012, BLACK)
            b.panel([(0, bottom, z), (s*.204, bottom, z), (s*.204, .514, z), (0, .514, z)], WINDSCREEN)
        # Wraparound quarter lights meet the side pillars.
        for z, edge in ((.803, .758), (-.806, -.758)):
            b.panel([(s*.204, .35, z), (s*.233, .35, edge),
                     (s*.233, .514, edge), (s*.204, .514, z)], WINDSCREEN)
        b.tube((s*.055, .353, .817), (s*.129, .39, .817), .004, BLACK)
        b.tube((s*.098, .365, .82), (s*.161, .423, .82), .005, BLACK)
        b.box(s*.16, .205, .831, .094, .061, .005, BLACK)
        for x in (.139, .181):
            lens(b, s*x, .205, .834, .021)
        b.box(s*.16, .262, .828, .046, .024, .006, 0xeb7a19)
        for z in (.506, -.491):
            fender(b, s*.25, .105, z, .113, .04, BLACK)
        b.box(s*.241, .127, -.012, .007, .014, .738, METAL)
        for z in (-.29, -.075, .14):
            b.box(s*.242, .167, z, .004, .006, .049, METAL)
        b.box(s*.246, .188, -.692, .008, .076, .151, BLACK)
        for i in range(4):
            b.box(s*.251, .158+i*.019, -.692, .005, .005, .146, METAL)
    for y in (.184, .204, .224):
        b.box(0, y, .83, .201, .006, .008, METAL)
    return Body.arrays(b)


def cycle():
    b = StreetKit()
    crimson = (0xc52241, 245)
    # Mudguard stays, fork crown, bell and brake cables.
    fender(b, 0, .103, .322, .111, .028, crimson)
    oval(b, -.047, .328, .24, .014, .012, .014, GOLD)
    for s in (-1, 1):
        hub = (s*.014, .103, .322)
        b.tube(hub, (s*.014, .164, .419), .002, METAL)
        b.tube(hub, (s*.012, .166, .225), .002, METAL)
        b.tube(hub, (s*.01, .219, .277), .005, METAL)
        b.tube((s*.056, .317, .227), (s*.067, .303, .201), .003, METAL)
        cable = [(s*.056, .317, .227), (s*.04, .31, .292),
                 (s*.017, .282, .315), (s*.012, .237, .286)]
        for a, end in zip(cable, cable[1:]):
            b.tube(a, end, .0018, BLACK)
        # Chainring and rear sprocket.
        b.tube((.022, .109+s*.036, .1), (.022, .103+s*.016, -.201), .003, BLACK)
        b.tube((s*.015, .109, .1), (s*.035, .109, .1), .01, METAL)
        # Polished grab rails and a fluted tread at the edge of the step.
        b.tube((s*.146, .283, -.127), (s*.146, .349, -.127), .005, GOLD)
        b.tube((s*.146, .349, -.127), (s*.146, .349, -.26), .006, GOLD)
        oval(b, s*.146, .348, -.127, .009, .01, .009, METAL)
        b.tube((s*.141, .166, -.13), (s*.141, .166, -.011), .004, METAL)
        for j in range(5):
            b.box(s*.078, .165, -.025-j*.021, .103, .004, .006, BLACK)
        oval(b, s*.143, .184, -.347, .011, .019, .011, crimson)
    def rim(t):
        return (.022, .109+.036*cos(t), .1+.036*sin(t))

    for i in range(24):
        a, end = i*pi/12, (i+1)*pi/12
        b.tube(rim(a), rim(end), .004, METAL)
        if i % 4 == 0:
            b.tube((.022, .109, .1), rim(a), .003, METAL)
    oval(b, 0, .285, .038, .042, .014, .055, (0x30262a, 244))
    shell(b, [(.284, .157, -.305, -.114, .034), (.292, .16, -.308, -.11, .035),
              (.296, .16, -.308, -.11, .035), (.308, .15, -.303, -.117, .036)],
          [crimson, GOLD, (0xd32a53, 244)])
    # Brass trim under the hand-painted lotus panel.
    b.tube((-.16, .192, -.36), (.16, .192, -.36), .005, GOLD)
    for i in range(-6, 7):
        x = i*.023
        b.tube((x, .191, -.36), (x, .175, -.36), .002, GOLD)
        oval(b, x, .17, -.36, .007, .012, .007, (GOLD, crimson, GREEN)[i%3])
    return Body.arrays(b)
