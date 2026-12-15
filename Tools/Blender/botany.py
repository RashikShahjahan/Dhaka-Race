"""Additional street tree silhouettes, each with three matching LODs."""
from math import cos, sin, pi
from random import Random

from canopy import spray, fronds
from market import trunk
from streetscape import StreetKit

NAMES = ('Mango','MastTree','Krishnachura','FanPalm','Coconut')


def tuft(b, centre, angle, width, length, tilt, colour, tile):
    x,y,z = centre
    def point(u,v):
        r = length*v*cos(tilt)
        return (x-width*u*sin(angle)+r*cos(angle), y+length*v*sin(tilt),
                z+width*u*cos(angle)+r*sin(angle))
    # The right half of the atlas is signalled by an extra -2 in U.
    def coord(u,v):
        return (-2+.5*(tile%2+.013+.974*u),.5*(tile//2+.013+.974*v))
    spray(b,[point(-1,0),point(1,0),point(1,1),point(-1,1)],colour,
          [coord(0,1),coord(1,1),coord(1,0),coord(0,0)])


def broadleaf(b,kind,lod):
    mast, flame = kind==1, kind==2
    high = 9.4 if mast else 3.56
    def axis(t):
        return (.14*sin(4*t),t*high,.21*t*t)
    trunk(b,(12,7,4)[lod],(11,8,6)[lod],axis,
          lambda t: (.18 if mast else .24)*(1.53-.92*t+.26*cos(6*t)))
    palette = ((0x476133,0x6a8b43,0x8b9a49,0x527543),
               (0x547742,0x829946,0x6c9545,0x4f6e3e),
               (0x718d3e,0x94aa4f,0x638337,0x809c42))[kind]
    rng = Random(740+kind)
    count = (19,24,16)[kind]
    for i in range(count):
        a = i*2.399+.46*sin(i)
        f = i/count
        h = 2.68+6.68*f if mast else (4.7+1.62*f if flame else 4.02+4.42*f)
        reach = (1.44*(1-.78*f**3) if mast else (4.21 if flame else 3.27)*(1-.87*f**2))
        root = axis(.26+.68*f if mast else .65+.35*f)
        centre = (reach*cos(a),h,reach*sin(a))
        elbow = (.6*centre[0],(root[1]+h)*.49+.36*sin(7*i),.6*centre[2])
        if lod == 0:
            b.tube(root,elbow,.064 if mast else .102,0x554235,6)
            b.tube(elbow,centre,.048,0x644a38,4)
        elif lod == 1 or i%2==0:
            b.tube(root,centre,.063,0x624938,3)
        for k in range((14,7,3)[lod]):
            ang = a+k*2.399
            r = .26+.37*sin(2.4*k)**2
            at = (centre[0]+r*cos(ang),h+.28*cos(k*4.3),centre[2]+r*sin(ang))
            if not lod and k%3==0:
                b.tube(centre,at,.018,0x584534,3)
            size = (1,1.26,1.57)[lod]
            shade = palette[(k+i)%4]
            if flame:
                tuft(b,at,ang,1.05*size,1.07*size,.29+.66*sin(k),shade,0)
                if k%3==0:
                    point = (at[0],at[1]+.45,at[2])
                    tuft(b,point,ang,.48*size,.69*size,.54+sin(i),0xff5325 if i%3 else 0xee8826,3)
            elif mast:
                tuft(b,at,ang,.63*size,1.38*size,-1.12+.32*sin(i+k),shade,1)
            else:
                tuft(b,at,ang,.98*size,1.33*size,.19+1.18*cos(i+k),shade,0)
        if not lod and kind==0 and i%3==0:
            from vehicles import oval
            for k in range(3):
                oval(b,centre[0]+.09*k,h-.31-.13*k,centre[2],.072,.115,.067,0xa49e40)


def palm(b,kind,lod):
    fan = kind==3
    n = (18,10,5)[lod]
    def axis(t):
        return (.62*t*t+(0 if fan else 1.04*sin(pi*t)),9.25*t,.41*sin(4*pi*t))
    trunk(b,n,(10,8,6)[lod],axis,lambda t: (.201 if fan else .15)+.13*(1-t)**4)
    if fan:
        for k in range(24):
            a = 2.399*k
            tilt = -.87+k*.096
            r = 1.43*cos(tilt)
            end = (.62+r*cos(a),9.25+1.43*sin(tilt),r*sin(a))
            b.tube(axis(1),end,.064,0x8e813f,5-lod)
            tuft(b,end,a,1.17,2.15,tilt,(0x809749,0x567546,0x97a556)[k%3],2)
            if lod==0:
                tuft(b,end,a+.12,1.03,2.14,tilt-.21,0x6b8d47,2)
    else:
        fronds(b,lod)
        if lod<2:
            from vehicles import oval
            for j in range(12):
                a=j*2.399
                oval(b,.62+.3*cos(a),9.08+.19*sin(j),.3*sin(a),.14,.19,.14,0x989038)


def variants():
    for kind,name in enumerate(NAMES):
        for level in range(3):
            b = StreetKit()
            (broadleaf if kind<3 else palm)(b,kind,level)
            yield name+str(level),[b.arrays()]
