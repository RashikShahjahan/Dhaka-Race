"""Street life props in cast metres. Wearables use the spine or head joint as origin."""
from math import cos, sin, tau

from palette import paint as P
from streetscape import StreetKit


def satchel():
    b = StreetKit()
    # A two-tone book bag with a front pocket, reflectors and shoulder straps.
    for s in (-1, 1):
        path = [(.115*s, .14, .18), (.13*s, .27, .055), (.13*s, .27, -.055),
                (.122*s, .16, -.115), (.106*s, -.07, -.132)]
        for a, c in zip(path, path[1:]):
            b.tube(a, c, .018, P.Indigo, 8)
        b.box(.108*s, .035, .226, .095, .33, .125, P.Ink)
    b.box(0, .04, .205, .32, .395, .162, P.Indigo)
    b.box(0, .192, .232, .31, .10, .149, P.Mango)
    b.box(0, -.032, .297, .267, .166, .064, P.River)
    b.box(0, .012, .331, .253, .022, .009, P.Cream)
    # Matching school tie on the chest.
    b.tube((0,.262,-.096), (0,.167,-.15), .025, P.Indigo, 8)
    b.box(0,.102,-.154,.049,.153,.016,P.Indigo)
    b.box(0,.065,-.164,.05,.02,.005,P.Butter)
    return b


def lanyard():
    b = StreetKit()
    for s in (-1, 1):
        b.tube((.086*s,.258,-.09), (.067*s,.176,-.136), .009, P.River)
        b.tube((.067*s,.176,-.136), (0,.044,-.155), .009, P.River)
    b.box(0,.001,-.158,.096,.121,.012,P.Cream)
    b.box(0,.046,-.166,.096,.027,.005,P.Jade)
    b.box(-.016,.004,-.166,.04,.045,.005,P.Indigo)
    b.box(0,-.035,-.166,.076,.009,.005,P.Ink)
    return b


def cap():
    b = StreetKit()
    b.tube((0,.265,0), (0,.406,0), .222, P.Ink, 20)
    b.tube((0,.282,0), (0,.31,0), .224, P.Butter, 20)
    b.tube((0,.266,-.173), (0,.282,-.173), .158, P.Ink, 18)
    b.tube((0,.344,-.22), (0,.344,-.232), .034, P.Mango, 6)
    return b


def glass():
    b = StreetKit()
    for y, h, r, c in ((0,.019,.042,P.Cream), (.019,.095,.047,0xB95622),
                       (.095,.109,.051,P.Butter), (.109,.111,.042,0x70301E)):
        b.tube((0,y,0), (0,h,0), r, c, 14)
    return b


def wicket():
    b = StreetKit()
    b.box(0,.032,0,.308,.064,.143,P.Ink)
    for x in (-.102,0,.102):
        b.tube((x,.04,0),(x,.732,0),.024,P.Butter,8)
        b.tube((x,.54,0),(x,.62,0),.025,P.Hibiscus,8)
    b.tube((-.132,.744,0),(.132,.744,0),.018,P.Mango,8)
    return b


def bat():
    b = StreetKit()
    b.tube((0,.105,0),(0,-.255,0),.032,P.Bottle,9)
    b.box(0,-.464,0,.151,.513,.061,0xEDB56D)
    b.box(0,-.388,0,.149,.155,.065,P.Hibiscus)
    b.box(0,-.427,0,.151,.028,.067,P.Butter)
    return b


def ball():
    b = StreetKit()
    for j in range(-4,5):
        r, y = .052*cos(j*tau/16), .052*sin(j*tau/16)
        row = [(r*cos(tau*i/12), y, r*sin(tau*i/12)) for i in range(13)]
        if j > -4:
            b.strip(prev, row, [P.Lime if j == 0 else 0xF5EA43]*12)
        prev = row
    return b


def modules():
    for slot, build in enumerate((satchel, lanyard, cap, glass, wicket, bat, ball), 472):
        yield slot, build.__name__.title(), build().arrays()
