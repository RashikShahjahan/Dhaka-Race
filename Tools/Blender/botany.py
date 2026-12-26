"""Additional street tree silhouettes, each with three matching LODs."""
from math import cos, sin, pi, tau

from canopy import cluster, fronds, tuft
from palette import paint as P
from market import trunk
from streetscape import StreetKit

NAMES = ('Mango','MastTree','Krishnachura','FanPalm','Coconut')


def broadleaf(b,kind,lod):
    mast, flame = kind==1, kind==2
    high = 9.4 if mast else 3.56
    def axis(t):
        return (.14*sin(4*t),t*high,.21*t*t)
    trunk(b,(12,7,4)[lod],(11,8,6)[lod],axis,
          lambda t: (.18 if mast else .24)*(1.53-.92*t+.26*cos(6*t)))
    # Each tier is (number, reach, height, crown radius, crown half-height).
    # Keep the mast tree upright and the Krishnachura wide and flat.
    tiers = (
        ((6,2.54,4.94,1.84,1.74),(4,1.65,6.95,1.88,1.83),(1,.45,7.78,1.94,1.85)),
        ((4,1.09,3.02,1.16,1.55),(4,.88,5.23,1.09,1.64),(3,.62,7.04,.92,1.52),(1,.09,8.17,.89,1.23)),
        ((7,3.53,5.14,1.88,1.04),(4,1.57,6.04,2.04,1.16)),
    )[kind]
    palette = ((0x497e4e,0x5a9654,0x74a852,0x6da15e),
               (0x417c56,0x528b58,0x69964c,P.Leaf),
               (0x75a34d,0x8bb756,0x6a974e,0x82b95f))[kind]
    i = 0
    for layer,(count,reach,y,radius,height) in enumerate(tiers):
        for j in range(count):
            i += 1
            a = j*tau/count+.72*layer
            h = y+.24*sin(4*i) if count>1 else y
            root = axis((h-.88)/high if mast else .68+.31*i/11)
            x,z = reach*cos(a),reach*sin(a)
            centre = (x,h,z)
            if lod == 0:
                elbow = (.6*x,(root[1]+h)*.49+.28*sin(7*i),.6*z)
                b.tube(root,elbow,.067 if mast else .119,0x694435,6)
                b.tube(elbow,centre,.062,0x784f39,5)
            elif not mast:
                b.tube(root,centre,.094,0x694435,5-lod)
            width = radius*(1+.08*sin(8*i))
            cluster(b,centre,width,height,a,palette[(layer+i)%4],lod)
            for k in range((10,5,2)[lod]):
                ang = a+k*2.399
                tilt = -.43+.51*sin(i+k) if mast else .73*sin(i+1.87*k)
                d = .84*width*cos(tilt)
                at = (x+d*cos(ang),h+.84*height*sin(tilt),z+d*sin(ang))
                if mast:
                    tuft(b,at,ang,.47,1.12,-1.04+.25*sin(k),palette[(i+k)%4],1)
                else:
                    tuft(b,at,ang,.55,.89,tilt,(0x82b456,0xa1c660,0x71a659)[k%3],0)
                if flame and k%2==0:
                    # Bright clusters sit on the rim, visible from underneath.
                    blossom = (x+.81*width*cos(ang),h-.26+.27*sin(k),z+.81*width*sin(ang))
                    tuft(b,blossom,ang+.27,.68,1.13,1.15+.29*sin(i+k),P.Coral if i%3 else P.Saffron,3)
            if lod == 0 and kind == 0 and layer == 0 and i%2:
                from vehicles import oval
                for k in range(3):
                    ang = a+k*.16
                    px,pz = x+.65*width*cos(ang),z+.65*width*sin(ang)
                    py = h-.82*height-.14*(k%2)
                    b.tube((px,py+.41,pz),(px,py,pz),.022,P.Leaf,3)
                    oval(b,px,py,pz,.135,.196,.12,P.Mango if k else 0xabb542)


def palm(b,kind,lod):
    fan = kind==3
    n = (18,10,5)[lod]
    def axis(t):
        return (.62*t*t+(0 if fan else 1.04*sin(pi*t)),9.25*t,.41*sin(4*pi*t))
    trunk(b,n,(10,8,6)[lod],axis,lambda t: (.201 if fan else .15)+.13*(1-t)**4)
    if fan:
        cluster(b,axis(1),1.21,1.06,.42,0x63934b,lod)
        for k in range(24):
            a = 2.399*k
            tilt = -.87+k*.097
            r = .94*cos(tilt)
            end = (.62+r*cos(a),9.25+.94*sin(tilt),r*sin(a))
            b.tube(axis(1),end,.064,0x8e813f,5-lod)
            tuft(b,end,a,1.55,2.66,tilt,(0x7da64c,P.Leaf,0x96bb60)[k%3],2,.52)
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
