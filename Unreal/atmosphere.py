"""Pavement wildlife and seasonal planting. Metres, Y up, facing -Z."""
from math import cos, sin, tau

from palette import paint as P
from streetscape import StreetKit


def oval(b, x, y, z, w, h, d, colour, n=8):
    for j in range(5):
        a = (j-2)*tau/8
        row = [(x+w*cos(a)*cos(i*tau/n), y+h*sin(a), z+d*cos(a)*sin(i*tau/n)) for i in range(n+1)]
        if j in (1, 4):
            for i in range(n):
                b.panel((prev[i], row[i], row[i+1] if j == 1 else prev[i+1]), colour)
        elif j:
            b.strip(prev, row, [colour]*n)
        prev = row


def myna():
    b = StreetKit()
    oval(b, 0,.116,0, .063,.075,.101, 0x805139)
    oval(b, 0,.19,-.061, .058,.057,.058, P.Ink)
    b.tube((0,.19,-.106),(0,.179,-.162),.014,P.Mango)
    b.box(0,.113,.113,.065,.018,.12,P.Ink)
    b.box(0,.113,.169,.065,.019,.017,P.Cream)
    for s in (-1,1):
        x = s*.022
        b.tube((x,.009,0),(x,.075,.012),.008,P.Mango)
        b.box(x,.005,-.012,.022,.01,.048,P.Mango)
        oval(b,s*.05,.125,.032,.024,.049,.092,P.Ink)
        oval(b,s*.069,.132,.034,.007,.014,.047,P.Cream)
        oval(b,s*.048,.20,-.086,.009,.017,.022,P.Mango)
        oval(b,s*.055,.202,-.091,.007,.009,.009,0x231D24)
    return b


def tabby():
    b = StreetKit()
    oval(b,0,.144,.026,.116,.144,.121,P.Saffron,12)
    oval(b,0,.219,-.023,.087,.136,.088,P.Butter)
    for s in (-1,1):
        x = s*.053
        b.tube((x,.033,-.081),(x,.201,-.071),.032,P.Saffron,8)
        oval(b,x,.027,-.092,.04,.027,.053,P.Cream)
        oval(b,s*.094,.068,.033,.056,.068,.099,P.Saffron)
        for k in range(2):
            oval(b,s*.139,.096,.01+.045*k,.009,.029,.012,P.Chai)
    points = [(0,.056,.106),(.135,.06,.113),(.212,.048,.052),(.207,.036,-.075),(.172,.031,-.135),(.113,.032,-.153)]
    for i,(a,c) in enumerate(zip(points,points[1:])):
        b.tube(a,c,.024,P.Cream if i==4 else P.Chai if i%2 else P.Saffron,8)
    return b


def tabby_head():
    b = StreetKit()
    oval(b,0,.044,0,.115,.096,.095,P.Saffron,12)
    for s in (-1,1):
        x = s*.08
        tip = (x,.187,.003)
        a,c,d = (x*1.36,.072,-.041),(x*.27,.12,-.041),(x,.093,.042)
        for p,q in ((a,c),(c,d),(d,a)):
            b.panel([p,q,tip][::s],P.Papaya if p==a else P.Saffron)
        oval(b,s*.029,.018,-.084,.038,.026,.02,P.Cream)
        oval(b,s*.05,.059,-.082,.019,.022,.01,P.Ink)
        oval(b,s*.05-.004,.066,-.092,.006,.006,.003,P.Cream)
        oval(b,s*.031,.112,-.052,.01,.019,.021,P.Chai)
    oval(b,0,.032,-.105,.014,.009,.007,P.Plum)
    return b


def dog():
    # A resting street dog. The paws and muzzle fit between the bench legs.
    b = StreetKit()
    fur = 0xBA6B39
    oval(b,.06,.138,.026,.369,.138,.165,fur,12)
    oval(b,.311,.099,-.043,.149,.099,.123,P.Butter)
    b.tube((.42,.069,.088),(.501,.039,-.073),.034,fur,8)
    b.tube((.5,.039,-.073),(.403,.04,-.161),.035,P.Cream,8)
    for s in (-1,1):
        x = -.226+s*.093
        oval(b,x,.041,-.118,.064,.041,.137,P.Cream)
    oval(b,-.226,.185,-.08,.144,.122,.126,P.Butter,12)
    oval(b,-.226,.125,-.195,.08,.053,.078,P.Cream)
    oval(b,-.226,.145,-.26,.035,.023,.021,P.Ink)
    for s in (-1,1):
        oval(b,-.226+s*.132,.208,-.042,.041,.098,.078,P.Chai)
        x = -.226+s*.065
        b.tube((x-.023,.188,-.189),(x+.023,.188,-.189),.008,P.Ink)
    return b


def canna():
    b = StreetKit()
    for k in range(3):
        x,y,z = .18*cos(k*2.4),.90-.135*k,.18*sin(k*2.4)
        b.tube((0,0,0),(x,y,z),.018,P.Leaf)
        for i in range(5):
            a = tau*i/5
            oval(b,x+.068*cos(a),y+.031*sin(a),z+.068*sin(a),.062,.096,.064,
                 P.Coral if i%2 else P.Hibiscus,5)
        oval(b,x,y+.057,z,.065,.069,.064,P.Mango,5)
    return b


def modules():
    for slot, build in enumerate((myna, tabby, tabby_head, dog, canna), 479):
        yield slot, build.__name__.title(), build().arrays()
