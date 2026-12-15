"""Procedural branch sprays and feather palm fronds for the shared tree meshes."""
from math import cos, sin, pi, hypot
from random import Random
from pathlib import Path
import struct


def leaf_atlas(path):
    # Two cutouts in one square. RGB supplies veins and the change in tone
    # through each leaf. Alpha cuts gaps all the way through the shadow pass.
    rng = Random(51)
    n = 1024
    pixels = bytearray(bytes((148, 181, 161, 0)) * n*n)
    def blade(a, b, width, shade, stem=False):
        x, y = a
        u, v = b[0]-x, b[1]-y
        length = hypot(u, v)
        for i in range(int(length*1.5)+1):
            t = i/(length*1.5)
            w = width*(1-.6*t if stem else max(0, sin(pi*t))**.68)
            for j in range(-int(1.5*w), int(1.5*w)+1):
                s = j/1.5
                ix, iy = round(x+t*u-s*v/length), round(y+t*v+s*u/length)
                if not (2 < ix < n-3 and 2 < iy < (n if a[1]>512 else 512)-2):
                    continue
                f = shade*(.87+.16*t+(.13 if j>0 else 0)+(.17 if j==0 else 0))
                rgb = (132,170,177) if stem else (161,207,192)
                k = (ix + iy*n)*4
                pixels[k:k+4] = bytes([*(min(255, int(c*f)) for c in rgb),255])
    for j in range(44):
        a = rng.uniform(-1.31,1.31)
        end = (512+425*sin(a)*rng.uniform(.55,1), 265-215*cos(a)+rng.uniform(-27,100))
        joint = (512+sin(a)*137,390+rng.uniform(-51,21))
        blade((512,497), joint, 3, .54, True)
        blade(joint, end, 2.2, .62, True)
        value = rng.uniform(.62,1.12)
        for i in range(13):
            t = .11+i*.073
            start = tuple(p+t*(q-p) for p,q in zip(joint,end))
            angle = a+(-1 if i%2 else 1)*rng.uniform(.44,1.42)
            size = rng.uniform(31,63)
            blade(start,(start[0]+size*sin(angle),start[1]-size*cos(angle)),rng.uniform(7,16),
                  value*rng.uniform(.86,1.18))
    blade((4,769),(1018,769),6,.83,True)
    for side in (-1,1):
        for i in range(44):
            x = 17+i*21+rng.uniform(-5,5)
            f = sin(pi*x/1024)**.62
            blade((x,769),(min(1015,x+rng.uniform(60,160)),769+side*f*rng.uniform(174,240)),
                  rng.uniform(6,13),rng.uniform(.68,1.17))
    original = pixels
    pixels = bytearray(bytes((132,166,162,0))*n*n)
    # Mango sprays and long, pendant leaves for columnar crowns.
    for tile in range(2):
        for k in range(22):
            a = rng.uniform(-1.14,1.14)
            origin = (256+512*tile,475)
            x = origin[0]+sin(a)*rng.uniform(80,200)
            y = 367-cos(a)*rng.uniform(113,290)
            blade(origin,(x,y),2,.65,True)
            for j in range(7):
                t = .26+j*.119
                stem = (origin[0]+t*(x-origin[0]),475+t*(y-475))
                angle = a+(-1 if j%2 else 1)*rng.uniform(.59,1.36)
                tip = (min(505+512*tile,max(7+512*tile,stem[0]+sin(angle)*(85-47*tile))),
                       min(498,max(9,stem[1]-cos(angle)*78-40*tile)))
                blade(stem,tip,rng.uniform(9,18)-4*tile,rng.uniform(.61,1.16))
    # A palmate fan with split tips and a short central petiole.
    for k in range(49):
        a = -1.32+k*.055
        blade((255,991),(255+236*sin(a),966-411*cos(a)*rng.uniform(.81,1)),
              rng.uniform(6,11),rng.uniform(.74,1.14))
    # Clusters of flower petals, tinted per inflorescence on the mesh.
    for j in range(47):
        a = j*2.399
        r = 190*(j/47)**.5
        x,y = 766+r*cos(a),769+r*sin(a)
        for i in range(6):
            angle = a+i*pi/3
            blade((x,y),(x+48*cos(angle),y+42*sin(angle)),17,rng.uniform(.86,1.36))
    rows = (sheet[4096*i:4096*(i+1)] for i in range(n) for sheet in (original,pixels))
    path.write_bytes(struct.pack('<BBB9xHHBB',0,0,2,2*n,n,32,40)+b''.join(rows))


def spray(b, vertices, colour, uv):
    first = len(b.uv)
    b.panel(vertices, (colour, 79))
    if len(b.uv) > first:
        for i,(x,y) in enumerate(uv):
            struct.pack_into('<ff',b.uv,first+8*i,x-4,1-y)


def crown(b, level):
    # Stable scaffolding and crown centres across all three draw distances.
    rng = Random(134)
    if level == 0:
        for i in range(7):
            # Fluted root collar. Each buttress meets the trunk just above grade.
            a = 2.399*i
            c,s = cos(a),sin(a)
            base = .47+.17*sin(1.6*i)**2
            last = None
            for d,r,h in ((.14,.141,.62+.37*sin(i)**2),(.32,.12,.23),(base,.065,.055)):
                row = [(d*c-r*t*s,y,d*s+r*t*c) for t,y in ((-1,0),(-.55,.77*h),(0,h),(.63,.78*h),(1,0))]
                if last:
                    b.strip(last,row,[0x604b39,0x715443,0x68503c,0x594939])
                last = row
    for i in range(14):
        a = i*2.399
        r = 3.11-.188*i
        h = 5.26+.229*i+rng.uniform(-.24,.24)
        x,z = r*cos(a),r*sin(a)
        rise = 2.48+.101*i+.26*sin(3.32*i)
        origin = (.085*rise,rise,.095*sin(1.5*rise))
        elbow = (.25+x*.27+.24*sin(i),rise+.63+.38*sin(i*3.21)**2,z*.23+.3*cos(i))
        fork = (.18+x*.63,h-.91,z*.61+.36*sin(i))
        tip = (x,h,z)
        if level == 2:
            b.tube(origin,tip,.086,0x594939,3)
        else:
            b.tube(origin,elbow,.127-.004*i,0x5c4938,7-level*2)
            b.tube(elbow,fork,.088-.002*i,0x5c4938,6-level*2)
            b.tube(fork,tip,.051,0x60503f,5-level)
        for j in range((16,8,4)[level]):
            t = j*2.399+a
            d = (.84+.55*sin(j*5.31+i)) if j else .04
            cx,cy,cz = x+d*cos(t),h+.67*sin(3.4*j+i),z+d*sin(t)
            if level == 0 and j%2 == 0:
                b.tube(tip,(cx,cy,cz),.027,0x564337,3)
            # Overlapping open sprays tilt from vertical at the perimeter
            # to horizontal across the crown, so the canopy reads from below.
            tilt = .86+.96*sin(2*j+.6*i)
            w = (1.09,1.35,1.74)[level]*(1+.13*cos(i+7*j))
            side = (-sin(t)*w,0,cos(t)*w)
            stem = (cos(t)*cos(tilt)*w,sin(tilt)*w,sin(t)*cos(tilt)*w)
            def point(u,v):
                return tuple(p+u*s+v*m for p,s,m in zip((cx,cy,cz),side,stem))
            tint = (0x557346,0x709448,0x86a551,0x9aaf57,0x617c40)[(i+j*3)%5]
            spray(b,[point(-1,-.27),point(1,-.27),point(1,.88),point(-1,.88)],
                  tint,[(0,.5),(1,.5),(1,0),(0,0)])


def fronds(b, level):
    for i in range(19):
        a = i*2.399
        length = 4.9-.102*i
        def p(t,w=0):
            w *= .86
            return (.62+cos(a)*length*t-sin(a)*w,
                    9.25+(.52+.20*i)*t+1.62*sin(t*pi)-2.54*t*t-.4*abs(w),
                    sin(a)*length*t+cos(a)*w)
        steps = (10,6,3)[level]
        tint = (0x91a64b,0x607c38,0x9caf59,0x628539,0x59722f)[i%5]
        for k in range(steps):
            u,v = k/steps,(k+1)/steps
            for side in (-1,1):
                y = .75+side*.25
                spray(b,[p(u),p(v),p(v,side),p(u,side)],tint,[(u,.75),(v,.75),(v,y),(u,y)])
            if not level:
                b.tube(p(u),p(v),.036-.026*u,0x879448,3)


if __name__ == '__main__':
    leaf_atlas(Path(__file__).resolve().parents[2]/'Unreal/Data/Art/Canopy.tga')
