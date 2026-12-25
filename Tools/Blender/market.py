"""Dhaka workshop models. Dimensions use the game's Y-up local coordinates."""
from math import cos, sin, tau, pi

import canopy
from streetscape import StreetKit, IRON, WOOD
from vehicles import BLACK, METAL

RED, TEAL = (0xb51b3d, 245), (0x107672, 245)
MILK, SUN = 0xffe8ad, 0xffb024
BRASS = (0xe4a239, 74)


def lathe(b, x, z, profile, n=24):
    """A stack of turned sections. The finish belongs to the rising edge."""
    last = None
    for y, r, finish in profile:
        ring = [(x+r*cos(tau*i/n), y, z+r*sin(tau*i/n)) for i in range(n)]
        if last:
            b.strip(last+last[:1], ring+ring[:1], [finish]*n)
        else:
            b.panel(ring, finish)
        last = ring
    b.panel(last[::-1], finish)


def flower(b, x, y, z, radius, petals, tint, depth=0):
    # Each petal has a pointed tip and two flanks, like painted tin cutwork.
    for i in range(petals):
        a = tau*i/petals
        def p(t, r):
            return (x+r*radius*cos(a+t), y+r*radius*sin(a+t), z-depth*r)
        b.panel([p(0,.12), p(2.5/petals,.59), p(0,1), p(-2.5/petals,.59)], tint)
    b.panel([(x+radius*.22*cos(-i*tau/10), y+radius*.22*sin(-i*tau/10), z-.001)
             for i in range(10)], SUN)


def gallery():
    """One repeatable 3.5 m cusped arch and lattice rail."""
    b = StreetKit()
    for sign in (-1,1):
        b.box(1.67*sign,1.31,0,.16,2.62,.24,TEAL)
        for h,w in ((.1,.22),(.27,.18),(1.49,.21),(1.59,.26),(2.49,.23)):
            b.box(sign*(1.75-w/2),h,0,w,.085,.31,MILK)
    b.box(0,2.55,0,3.5,.19,.34,TEAL)
    b.box(0,2.66,0,3.5,.065,.39,BRASS)
    def arch(i,d=0):
        a = pi*i/32
        r = .92 + .08*abs(sin(8*a)) + d
        return (-1.62*r*cos(a),1.51+.83*r*sin(a),-.132-.05*d)
    for j in range(32):
        a,end = arch(j),arch(j+1)
        b.panel([a,(a[0],2.51,a[2]),(end[0],2.51,a[2]),end],TEAL)
        b.panel([a,arch(j,.045),arch(j+1,.045),end],MILK)
    for h in (.09,.82,.925):
        b.box(0,h,0,3.41,.065,.19,BRASS if h==.82 else TEAL)
    for i in range(8):
        x = (i-3.5)*.39
        for s in (-1,1):
            b.tube((x,.12,0),(x+s*.195,.46,0),.026,TEAL,4)
            b.tube((x,.79,0),(x+s*.195,.46,0),.026,TEAL,4)
        flower(b,x,.46,-.04,.135,6,RED)
    return b


def shop():
    b = StreetKit()
    for s in (-1,1):
        b.box(s*1.14,1.16,0,.12,2.32,.22,TEAL)
        for y in (.19,1.93,2.25):
            b.box(s*1.14,y,0,.18,.10,.26,BRASS)
        b.tube((s*1.14,1.96,0),(s*1.14,2.26,-.67),.028,BRASS)
    for i in range(10):
        x = (i-5)*.25
        tint = MILK if i%2 else RED
        b.panel([(x,2.26,-.7),(x,2.55,.14),(x+.25,2.55,.14),(x+.25,2.26,-.7)],tint)
        row = [(x+j/24,2.185-.066*sin(pi*j/6),-.71) for j in range(7)]
        b.strip([(p[0],2.27,-.7) for p in row],row,[tint]*6)
    b.box(0,2.69,-.045,2.49,.48,.17,TEAL)
    for y in (2.46,2.92):
        b.box(0,y,-.144,2.5,.032,.038,BRASS)
    return b


def signboard():
    # Atlas cell 0 is a placeholder. The baker can substitute any of 16 prints.
    b = StreetKit()
    b.box(0,0,0,2.36,.42,.056,IRON)
    b.print_board(0,0,0,-.03,2.34,.405)
    return b


def table():
    b = StreetKit()
    lathe(b,0,0,[(0,.36,IRON),(.034,.38,IRON),(.055,.375,BRASS),(.09,.21,IRON),
                 (.13,.14,IRON),(.16,.135,BRASS),(.2,.094,WOOD),(.28,.062,WOOD),
                 (.51,.055,WOOD),(.55,.078,BRASS),(.6,.09,WOOD),(.71,.18,WOOD),
                 (.735,.43,WOOD),(.765,.643,WOOD),(.79,.66,BRASS),(.818,.66,WOOD),
                 (.83,.645,0xb97546)],48)
    # Concentric inlays sit just above the lacquered top.
    for r in (.29,.545,.6):
        for i in range(48):
            b.panel([(d*cos(j*tau/48),.8306,d*sin(j*tau/48))
                     for d,j in ((r,i),(r,i+1),(r+.009,i+1),(r+.009,i))],BRASS)
    for i in range(16):
        a = tau*i/16
        for s in (-1,1):
            b.panel([(d*cos(a+s*w),.8308,d*sin(a+s*w))
                     for d,w in ((.31,0),(.415,.122),(.54,0),(.415,.067))], MILK if s>0 else WOOD)
    return b


def cart():
    b = StreetKit()
    b.box(0,.584,0,2.22,.7,.81,TEAL)
    for x in (-1.04,1.04):
        for z in (-.35,.35):
            b.box(x,.19,z,.112,.38,.11,WOOD)
            b.box(x,.049,z,.122,.098,.12,BRASS)
        b.box(x,1.65,.35,.085,1.82,.09,WOOD)
        b.tube((x,1.7,.35),(x,2.36,-.66),.033,IRON)
    for y in (.27,.87):
        b.box(0,y,-.421,2.27,.052,.048,BRASS)
    b.box(0,.968,0,2.53,.104,1.06,WOOD)
    b.box(0,1.028,0,2.56,.018,1.08,METAL)
    b.print_board(12,0,.57,-.41,1.51,.56)
    for s in (-1,1):
        flower(b,s*.92,.57,-.413,.155,9,MILK)
    # Stove, kettle with rolled rim, angled spout and insulated bail.
    k = -.705
    lathe(b,k,0,[(1.037,.239,IRON),(1.18,.224,RED),(1.21,.23,BLACK),
                 (1.218,.163,IRON),(1.254,.208,METAL),(1.33,.227,METAL),
                 (1.424,.17,METAL),(1.438,.138,IRON),(1.455,.16,METAL),
                 (1.481,.072,METAL),(1.505,.041,BLACK),(1.54,.048,BLACK)])
    for i in range(12):
        def handle(j):
            return (k+.189*cos(pi*j/12),1.399+.268*sin(pi*j/12),0)
        b.tube(handle(i),handle(i+1),.019 if 3<=i<9 else .009,BLACK if 3<=i<9 else METAL)
    b.tube((k+.16,1.28,0),(k+.29,1.35,0),.058,METAL,10)
    b.tube((k+.29,1.35,0),(k+.397,1.5,0),.035,METAL,10)
    for i in range(3):
        x = .28+i*.337
        h = 1.42+.055*(i%2)
        lathe(b,x,.172,[(1.035,.125,WOOD),(1.09,.148,0xbe632e),(h,.148,0xd68c39),
                        (h+.038,.121,MILK),(h+.093,.14,RED)],12)
        b.box(x,1.26,.023,.155,.105,.01,MILK)
    for i in range(5):
        lathe(b,.026+i*.21,-.294,[(1.038,.052,WOOD),(1.19,.085,0xc66139),
                                  (1.207,.088,MILK),(1.21,.073,0x8e431d)],10)
    for i in range(12):
        x = (i-6)*.23
        tint = MILK if i%2 else RED
        def roof(j,t):
            return (x+.23*j,2.35+.23*t-.036*sin(pi*j),-.81+1.44*t)
        for j in range(4):
            a, end = j/4,(j+1)/4
            b.panel([roof(a,0),roof(a,1),roof(end,1),roof(end,0)],tint)
            b.panel([roof(a,0),roof(end,0),(x+.23*end,2.23-.083*sin(pi*end),-.82),
                     (x+.23*a,2.23-.083*sin(pi*a),-.82)],tint)
    for x in (-.91,.91):
        b.tube((x,1.92,-.53),(x,2.43,-.53),.014,IRON)
    return b


def trunk(b, n, sides, path, width):
    last = None
    for j in range(n+1):
        t = j/n
        x,y,z = path(t)
        r = width(t)
        row = [(x+r*cos(i*tau/sides),y,z+r*sin(i*tau/sides)) for i in range(sides)]
        if last:
            b.strip(last+last[:1],row+row[:1],[0x714836 if (i+j)%4 else 0x815a40 for i in range(sides)])
        else:
            b.panel(row,WOOD)
        last = row
    b.panel(last[::-1],WOOD)


def palm(level):
    b = StreetKit()
    # Retain the same lean and frond tips at each distance.
    def lean(t):
        return (.62*t*t,9.25*t,-.31*sin(t*pi))
    n = (16,8,4)[level]
    trunk(b,n,8-level,lean,lambda t: .158+.089*(1-t)**3)
    if not level:
        for j in range(1,n):
            x,y,z = lean(j/n)
            r = .167+.089*(1-j/n)**3
            b.tube((x,y,z),(x,y+.046,z),r,0x996d4b,8)
    canopy.fronds(b, level)
    return b


def rain_tree(level):
    b = StreetKit()
    trunk(b,8-level*2,13-level*3,lambda t: (.34*t,4*t,.095*sin(t*6)),
          lambda t: .19+.23*(1-t)**6+.045*t*t)
    canopy.crown(b, level)
    return b


def apron(variant):
    b = StreetKit()
    tint = (0x135c61,0x862935)[variant]
    # Curved bib, woven bands and pocket. Blend the lower edge into the pelvis.
    rows = [(.706,.164,.201),(.73,.164,.206),(.749,.164,.208),(.792,.163,.211),
            (.82,.164,.211),(.945,.161,.203),(1.032,.153,.174),(1.136,.141,.154),
            (1.25,.127,.19),(1.3,.118,.182),(1.32,.115,.176)]
    last = None
    for i,(y,w,d) in enumerate(rows):
        row = [(w*j/8,y,-d+.059*(j/8)**2+variant*.023+.003*cos(j*pi)) for j in range(-8,9)]
        if last:
            b.strip(last,row,[MILK if i in (2,10) else SUN if i==4 else tint]*16)
        last = row
    for s in (-1,1):
        b.tube((s*.091,1.294,-.148+variant*.023),(s*.096,1.439,-.08),.013,tint,8)
        b.tube((s*.096,1.439,-.08),(s*.093,1.448,.069),.013,tint,8)
        b.tube((s*.093,1.448,.069),(s*.11,1.317,.123),.013,tint,8)
        b.tube((s*.143,1.018,-.118+variant*.023),(s*.178,1.017,.076),.013,tint,8)
        b.tube((s*.178,1.017,.076),(0,1.017,.167),.013,tint,8)
    b.box(0,.943,-.2+variant*.023,.169,.118,.029,0x1c3546)
    b.box(0,.994,-.216+variant*.023,.173,.011,.006,SUN)
    flower(b,0,1.24,-.197+variant*.023,.053,8,MILK)
    return b


def sun_screen():
    """Bronze return fins on a three-metre curtain wall bay."""
    b = StreetKit()
    for y in (.07,1.405,2.74):
        b.box(0,y,.18,2.4,.096,.35,0x313f4c)
    for i in range(5):
        x = .48*(i-2)
        # Folded sheet with a narrow polished edge directed toward the street.
        outline = [(x-.046,.31),(x+.046,.31),(x+.225,-.54),(x+.143,-.54)]
        rows = [[(a,y,z) for a,z in outline] for y in (0,2.81)]
        b.strip(rows[0]+rows[0][:1], rows[1]+rows[1][:1], [IRON,0x805532,BRASS,0xb87f48])
        for row in rows:
            b.panel(row,BRASS)
        for y in (.22,2.59):
            b.box(x+.184,y,-.551,.075,.068,.024,0xffde8f)
    return b


def brick_screen():
    """Staggered open brickwork for planted verandas."""
    b = StreetKit()
    for x in (-.91,.91):
        b.box(x,1.16,0,.096,2.32,.25,WOOD)
    for j in range(12):
        for i in range(4+j%2):
            x = (i-1.5-.5*(j%2))*.386
            tint = (0xaf4d33,0xb95937,0x9d432d,0xd77c52)[(j*5+i*3)%4]
            b.box(x,.094+j*.192,0,.313,.182,.21+.024*((i+j)%2),(tint,76))
    for y in (.026,2.29):
        b.box(0,y,0,1.94,.086,.32,0xdca570)
    return b
