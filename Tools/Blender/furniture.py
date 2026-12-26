"""Shared café and waiting room pieces. +Y is up and seated people face -Z."""
from math import cos, sin, tau
from coaches import join, rounded
from market import lathe
from palette import paint as P
from rickshaws import blossom
from streetscape import StreetKit, WOOD


BRASS = (P.Mango, 75)
TEAL = (P.Peacock, 245)


def pad(b, x, y, z, w, h, d, cloth, seam, upright=False):
    """Piped upholstery with a slightly crowned face, horizontal or upright."""
    prev = None
    r = min(w, h if upright else d)*.185
    for t, inset, colour in ((-.5,.42,cloth), (-.32,.09,cloth), (.07,0,cloth),
                             (.18,0,seam), (.345,.065,cloth), (.48,.41,cloth), (.5,.72,cloth)):
        offset = inset*r
        corners = rounded(w/2-offset, (h if upright else d)/2-offset, r-offset)
        row = [(x+a, y+c, z-d*t) if upright else (x+a, y+h*t, z+c) for a,c in corners]
        if prev:
            join(b, prev, row, colour)
        else:
            b.panel(row, cloth)
        prev = row
    b.panel(row[::-1], cloth)


def frame(b, w, d, height, paint):
    for s in (-1, 1):
        for t in (-1, 1):
            x, z = s*(w/2-.074), t*(d/2-.071)
            # Splayed legs with brass ferrules at the floor.
            b.tube((x,.035,z), (x*.91,height,z*.8), .033, WOOD, 8)
            b.tube((x,0,z), (x,.054,z), .038, BRASS, 8)
    pad(b, 0, height, 0, w, .085, d, paint, P.Mango)


def cafe_chair():
    b = StreetKit()
    frame(b,.56,.52,.332,WOOD)
    pad(b,0,.406,-.026,.57,.098,.512,P.Bottle,P.Butter)
    for s in (-1,1):
        b.tube((s*.216,.33,.205),(s*.245,.822,.262),.028,WOOD,10)
        lathe(b,s*.246,.262,[(.797,.034,P.Chai),(.829,.044,BRASS),(.854,.036,BRASS)],10)
    for i in range(-2,3):
        b.tube((i*.072,.353,.224),(i*.083,.764,.251),.014,P.Chai,8)
    pad(b,0,.78,.248,.558,.195,.072,P.Peacock,P.Butter,True)
    for s in (-1,1):
        blossom(b,lambda u,v:(-s*u,.78+v,.248+s*.037),.074,P.Cream)
    return b


def sofa(large=False):
    b = StreetKit()
    n = 3 if large else 2
    width, depth, height = (2.67,.904,.275) if large else (1.824,.816,.189)
    dark, cloth, piping = (P.Bottle,P.Lagoon,P.Cream) if large else (P.Plum,P.Rose,P.Blush)
    frame(b,width,depth,height,WOOD)
    pad(b,0,height+.29,depth/2-.065,width,.645,.137,dark,piping,True)
    pitch = (width-.332)/n
    for i in range(n):
        x = (i-(n-1)/2)*pitch
        pad(b,x,height+.119,-.078,pitch-.006,.177,depth-.172,cloth,piping)
        pad(b,x,height+.412,depth/2-.213,pitch-.007,.47,.199,cloth,piping,True)
        for s in (-1,1):
            b.tube((x+s*.118,height+.412,depth/2-.31),
                   (x+s*.118,height+.412,depth/2-.32),.019,dark,10)
    for s in (-1,1):
        x = s*(width/2-.085)
        pad(b,x,height+.187,-.048,.163,.34,depth-.081,dark,piping)
        pad(b,x,height+.368,-.048,.196,.079,depth-.079,cloth,piping)
        # Two loose kantha cushions on the lobby sofa.
        if large:
            x -= s*.33
            pad(b,x,.649,-.032,.423,.374,.171,P.Hibiscus,P.Butter,True)
            blossom(b,lambda u,v:(x+u,.65+v,-.119),.141,P.Cream)
    return b


def travel_bench():
    b = StreetKit()
    frame(b,2.414,.7,.335,P.River)
    for i in (-1,0,1):
        x = .787*i
        for s in (-1,1):
            b.tube((x+.24*s,.31,.231),(x+.24*s,.878,.319),.031,WOOD,8)
        pad(b,x,.432,-.044,.761,.136,.642,P.Indigo,P.Butter)
        pad(b,x,.766,.283,.761,.464,.15,P.River,P.Butter,True)
        pad(b,x,.962,.221,.48,.155,.071,P.Cream,P.Butter,True)
        blossom(b,lambda u,v:(x+u,.962+v,.184),.064,P.Coral)
    for x in (-1.175,1.175):
        b.tube((x,.351,-.209),(x,.646,-.209),.024,BRASS)
        pad(b,x,.64,0,.138,.082,.583,P.Chai,P.Mango)
    return b


def table():
    b = StreetKit()
    lathe(b,0,0,[(0,.36,P.Bottle),(.034,.38,P.Bottle),(.055,.375,BRASS),(.09,.21,TEAL),
                 (.13,.14,TEAL),(.16,.135,BRASS),(.2,.094,WOOD),(.28,.062,P.Chai),
                 (.51,.055,P.Chai),(.55,.078,BRASS),(.6,.09,WOOD),(.71,.18,P.Chai),
                 (.735,.43,WOOD),(.757,.625,WOOD),(.771,.65,TEAL),(.786,.66,TEAL),
                 (.796,.66,BRASS),(.817,.654,P.Chai),(.83,.631,0xe4a366)],48)
    # Leave the middle clear for two place settings. Only the rim is inlaid.
    def p(a,r):
        return r*cos(a),.8308,r*sin(a)
    for i in range(48):
        a, end = i*tau/48, (i+1)*tau/48
        for r in (.487,.61):
            b.panel([p(a,r),p(end,r),p(end,r+.009),p(a,r+.009)], P.Cream)
        if not i%4:
            blossom(b,lambda x,y:(.553*cos(a)+x,.8308,.553*sin(a)+y),.05,
                    P.Hibiscus if i%8 else P.Cream)
        if i%2:
            b.panel([p(a-.064,.551),p(a,.566),p(a+.064,.551),p(a,.533)], P.Bottle)
    return b


# Each model exports at its own floor pivot, independent of the library arrangement.
def pieces():
    yield 'TeaTable', table(), (2.5,0,0)
    yield 'CafeChair', cafe_chair(), (2.5,1.01,0)
    yield 'Sofa', sofa(large=True), (-3,-2.6,0)
    yield 'Settee', sofa(), (0,-2.6,0)
    yield 'TravelBench', travel_bench(), (3,-2.6,0)
