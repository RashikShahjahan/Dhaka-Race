"""Dhaka street trees. Local Y is up. Keep species order in sync with the baker."""
from math import cos, sin, pi, tau
from random import Random

from canopy import cluster, fronds, limb, tuft
from palette import paint as P
from market import trunk
from streetscape import StreetKit
from vehicles import oval

# Trunk height, spray tile, four swatches from deep shade to fresh growth,
# then (branch count, reach, height, spread, rise) for each tier.
CROWNS = {
    'Mango': (3.65, 0, (0x326551,0x45834b,0x70a34c,0x9db854),
              [(6,2.26,5.11,2.23,2.04),(4,1.54,6.89,2.14,2.21),(1,.42,7.67,1.96,2.16)]),
    'MastTree': (8.03, 1, (0x285b48,0x387653,0x538951,0x719d54),
                 [(4,.89,3.36,1.32,1.65),(4,.81,5.14,1.25,1.82),(3,.56,6.91,1.15,1.78),(1,.09,8.26,1.04,1.79)]),
    'Krishnachura': (3.52, 0, (0x476e3c,0x68973e,0x87ad46,0xabc55a),
                     [(7,3.43,5.14,2.32,1.14),(4,1.54,6.13,2.28,1.41)]),
    'Banyan': (4.15, 0, (0x295746,0x407447,0x608f43,0x8da84e),
               [(7,3.13,5.16,2.47,1.77),(4,1.59,6.93,2.58,1.84)]),
    'Mahogany': (5.24, None, (0x345848,0x537a42,0x759747,0x9db458),
                 [(5,2.34,6.28,1.94,1.84),(4,1.81,8.28,1.91,1.99),(1,.56,9.23,1.82,1.78)]),
    'Bakul': (3.42, 0, (0x23594a,0x34754f,0x538f55,0x85ae5b),
              [(5,1.52,4.39,1.77,1.42),(4,1.29,5.83,1.76,1.71),(1,.21,6.81,1.53,1.49)]),
}


def creeper(b, axis, width):
    # A winding stem with alternating sprays close to the bark.
    for k in range(23):
        t = .07+.039*k
        x,y,z = axis(t)
        angle = 9*t+.13*sin(k)
        r = width(t)+.021
        p = (x+r*cos(angle),y,z+r*sin(angle))
        if k:
            b.tube(prev,p,.021,0x516239,3)
        tuft(b,p,angle+(-.79 if k%2 else .79),.175,.36,-.44+.37*sin(k),
             (0x85b446,0x559642,0x669e46)[k%3],0,.05)
        prev = p


def broadleaf(b,name,lod):
    high,tile,palette,tiers = CROWNS[name]
    mast = name == 'MastTree'
    banyan = name == 'Banyan'
    def axis(t):
        return (.14*sin(4*t),t*high,.21*t*t)
    def width(t):
        return (.18 if mast else .32 if banyan else .24)*(1.53-.92*t+.26*cos(6*t))
    trunk(b,(12,7,4)[lod],(11,8,6)[lod],axis,width)
    if lod == 0 and name in ('Banyan','Mango','Mahogany'):
        creeper(b,axis,width)
    i = 0
    for layer,(count,reach,y,radius,height) in enumerate(tiers):
        for j in range(count):
            i += 1
            a = j*tau/count+.72*layer+.14*sin(3*i)
            h = y+.31*sin(4*i)
            root = axis((h-.88)/high if mast else .59+.035*i)
            d = reach*(1+.11*cos(7*i))
            x,z = d*cos(a),d*sin(a)
            tip = (x,h,z)
            bend = .48+.19*sin(13*i)
            elbow = (bend*x-.42*sin(a+i),.43*root[1]+.57*h+.39*sin(7*i),bend*z+.39*cos(a+i))
            limb(b,root,elbow,tip,.079 if mast else .185 if banyan else .143,lod)
            spread = radius*(1+.08*sin(8*i))
            cluster(b,tip,spread,height,a,palette,lod,tile)
            if banyan and not layer and lod < 2:
                # Aerial roots stop above the walk. Only the planted bole reaches grade.
                for k in range(4 if lod == 0 else 2):
                    t = .28+.19*k
                    start = tuple(u+t*(v-u) for u,v in zip(elbow,tip))
                    u,v,w = start
                    end = (u+.095*sin(i+k),max(2.98,v-1.72-.61*sin(5*i+k)),w+.064*cos(i))
                    b.tube(start,end,.043-.005*k,0x816349,4-lod)
            if name == 'Krishnachura':
                for k in range(3):
                    # Start inside a near-horizontal spray and rise above it.
                    angle = a+2.39996*(1+3*k)
                    at = (x+.47*spread*cos(angle),h+.14*sin(4*angle),z+.47*spread*sin(angle))
                    tuft(b,at,angle,.68,1.06,.68+.38*sin(i+k),P.Coral if (i+k)%4 else P.Saffron,3,
                         .12 if lod == 0 else 0)
            if lod == 0 and name == 'Mango' and layer == 0 and i%2:
                for k in range(3):
                    ang = a+k*.16
                    px,pz = x+.51*spread*cos(ang),z+.51*spread*sin(ang)
                    py = h-.74*height-.14*(k%2)
                    b.tube((px,py+.64,pz),(px,py,pz),.022,P.Leaf,3)
                    oval(b,px,py,pz,.135,.196,.12,P.Mango if k else 0xabb542)


def palm(b,name,lod):
    fan = name == 'FanPalm'
    n = (18,10,5)[lod]
    def axis(t):
        return (.62*t*t+(0 if fan else 1.04*sin(pi*t)),9.25*t,.41*sin(4*pi*t))
    trunk(b,n,(10,8,6)[lod],axis,lambda t: (.201 if fan else .15)+.13*(1-t)**4)
    if fan:
        for k in range(24):
            a = 2.399*k
            tilt = -.87+k*.097
            r = .94*cos(tilt)
            end = (.62+r*cos(a),9.25+.94*sin(tilt),r*sin(a))
            b.tube(axis(1),end,.064,0x8e813f,5-lod)
            tuft(b,end,a,1.55,2.66,tilt,(0x7da64c,P.Leaf,0x96bb60)[k%3],2,.32)
    else:
        fronds(b,lod,coconut=True)
        if lod<2:
            for j in range(12):
                a=j*2.399
                oval(b,.62+.3*cos(a),9.08+.19*sin(j),.3*sin(a),.14,.19,.14,0x989038)


def verge(flowers):
    b = StreetKit()
    rng = Random(241)
    for i in range(13):
        a = i*2.399
        r = rng.uniform(.29,.59)
        x,z = r*cos(a),r*sin(a)
        for k in range(6):
            angle = a+2.39*k
            c,s = cos(angle),sin(angle)
            h = rng.uniform(.14,.41)
            w = .04 if k else .091
            mid = (x+.16*c,.78*h,z+.16*s)
            b.panel([(x+w*s,0,z-w*c), (x-w*s,0,z+w*c), (mid[0]-w*s,mid[1],mid[2]+w*c),
                     (x+.27*c,h,z+.27*s), (mid[0]+w*s,mid[1],mid[2]-w*c)],
                    ((0x53843c,0x86ac42,0x4c813e,0x94b84d)[k%4],81))
    if flowers:
        for i in range(15):
            a = i*2.399
            r = rng.uniform(.72,1.46)
            tuft(b,(r*cos(a),.009+.002*i,r*sin(a)),a,.16,.31,.013,P.Coral if i%4 else P.Saffron,3)
    return b


def variants():
    for name in (*CROWNS,'FanPalm','Coconut'):
        for level in range(3):
            b = StreetKit()
            (broadleaf if name in CROWNS else palm)(b,name,level)
            yield name+str(level),[b.arrays()]
    yield 'Verge',[verge(False).arrays()]
    yield 'Petals',[verge(True).arrays()]
