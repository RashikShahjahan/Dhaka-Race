"""Buriganga passenger launch. The existing 42-unit river socket points along +X."""
from math import cos, sin, tau
from palette import paint as P
from streetscape import StreetKit

CREAM, RIVER, RED = (P.Cream,245), (P.River,245), (P.Hibiscus,245)
BRASS, GLASS = (P.Mango,75), (0x354f68,201)


def launch():
    b = StreetKit()

    # Broad transom, flared bow and a raised sheer line. Match vertices
    # between bands so the bright stripe follows the rise of the bow.
    last = None
    for y, width, length, colour in (
            (-1.15,3.7,18.4,RED), (.31,4.44,20,RED), (.52,4.55,20.1,P.Mango),
            (1.9,4.94,20.9,RIVER), (2.16,5,21,P.Ink), (2.36,4.97,20.96,CREAM)):
        row = []
        for side in (1,-1):
            edge = [(-1,.65),(-.99,.84),(-.958,.968),(-.91,1),(.49,1),
                    (.63,.976),(.75,.88),(.86,.68),(.95,.37),(1,.055)]
            row.extend((x*length, y+.65*max(0,(x-.57)/.43)**2, side*w*width)
                       for x,w in edge[::side])
        if last:
            b.strip(last+last[:1],row+row[:1],[colour]*len(row))
        else:
            b.panel(row,colour)
        last = row
    b.panel(row[::-1], P.Chai)

    def deck(x, y, length, width, height, radius, colour):
        def rim(h):
            for i in range(4):
                a = x+(1 if i in (0,3) else -1)*(length/2-radius)
                z = (1 if i < 2 else -1)*(width/2-radius)
                for j in range(5):
                    angle = tau*(i+j/4)/4
                    yield a+radius*cos(angle), h, z+radius*sin(angle)
        lo, hi = list(rim(y)), list(rim(y+height))
        b.strip(lo+lo[:1],hi+hi[:1],[colour]*len(lo))
        b.panel(lo,colour)
        b.panel(hi[::-1],colour)

    def ring(x, y, z, radius, width, colour, stripes=False):
        for i in range(16):
            def point(j, r):
                a = tau*j/16
                return x+r*cos(a), y+r*sin(a), z
            paint = CREAM if stripes and i%4 == 0 else colour
            b.panel([point(i,radius),point(i+1,radius),
                     point(i+1,radius-width),point(i,radius-width)],paint)

    # The two covered galleries share a rhythm of paired windows, brass
    # rails and red life rings. Shorten each deck towards the bridge.
    for level, count in enumerate((12,10)):
        y = 2.36+level*3.33
        length = count*2.65
        end = length/2
        deck(-1,y,length,7.4,3.13,1.35,CREAM)
        deck(-1,y+3.08,length+3.9,9.92,.26,1.76,CREAM)
        deck(-1,y+3.1,length+4,10,.13,1.8,RED if level else RIVER)
        for side in (-1,1):
            z = 4.66*side
            for h, r, tint in ((.48,.043,CREAM),(1,.073,BRASS)):
                b.tube((-end-1,y+h,z),(end-1,y+h,z),r,tint)
            for i in range(count):
                x = (i+.5)*2.65-end-1
                b.box(x,y+1.69,side*3.71,2.19,1.72,.06,P.Peacock)
                for dx in (-.51,.51):
                    b.box(x+dx,y+1.72,side*3.75,.91,1.5,.05,GLASS)
                    b.box(x+dx,y+2.36,side*3.79,.91,.14,.03,P.Sky)
                b.tube((x,y,z),(x,y+3.1,z),.067,CREAM)
                if i%4 == 1:
                    ring(x,y+.94,side*4.77,.59,.21,RED,True)
            for i in range(4):
                b.box(-1+side*(end+.01),y+1.66,(i-1.5)*1.31,.06,1.58,1.15,GLASS)
    for side in (-1,1):
        for i in range(9):
            x = -17+i*3.5
            b.tube((x,1.77,side*4.93),(x,2.47,side*4.78),.055,P.Chai)
            ring(x,1.45,side*4.97,.61,.2,P.Ink)
        for x in (17,18.5):
            b.tube((x,2.8,side*1.95),(x,3.21,side*1.95),.16,P.Ink)

    # Curved wheelhouse roof, twin capped funnels and a small river flag.
    deck(8,9.02,6.6,6.94,2.86,1.2,CREAM)
    deck(8,11.86,7.6,7.74,.35,1.46,RIVER)
    deck(8,12.21,7.25,7.38,.13,1.38,P.Sky)
    for i in range(5):
        b.box(11.32,10.76,(i-2)*.98,.12,1.35,.86,GLASS)
    for side in (-1,1):
        for i in range(3):
            b.box(6.54+1.46*i,10.76,3.48*side,1.27,1.35,.08,GLASS)
        b.tube((8,12.34,2.52*side),(8,12.62,2.52*side),.18,
               ((P.Hibiscus if side > 0 else P.Jade),0),8)
        z = side*1.73
        for low,high,r,tint in ((9,10.8,1.06,RED),(10.8,11.26,1.06,CREAM),
                                (11.26,11.95,1.08,P.Ink),(11.95,12.1,1.17,P.Ink)):
            b.tube((-6,low,z),(-6,high,z),r,tint,12)
    b.tube((6.5,12.3,0),(6.5,15.62,0),.093,BRASS)
    b.box(4.9,14.39,0,3.2,1.92,.043,P.Bottle)
    for side in (-1,1):
        b.panel([(5.04+.64*cos(tau*i/16),14.39+.64*sin(tau*i/16),.028*side)
                 for i in range(16)],RED)
    return b.arrays()
