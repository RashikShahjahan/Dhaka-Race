"""Procedural branch sprays and feather palm fronds for the shared tree meshes."""
from math import cos, sin, pi, tau, hypot, atan2
from random import Random
from pathlib import Path
import struct


def leaf_atlas(path):
    # The left half holds the rain tree and feather palm. Four smaller
    # tiles fit on the right. Keep an alpha gutter around every tile.
    rng = Random(51)
    n = 1024
    pixels = bytearray(bytes((148, 181, 161, 0)) * n*n)
    def blade(a, b, width, shade, stem=False, petal=False):
        x, y = a
        u, v = b[0]-x, b[1]-y
        length = hypot(u, v)
        for i in range(int(length*1.5)+1):
            t = i/(length*1.5)
            w = width*(1-.6*t if stem else sin(pi*t)**.51*(.48+.95*t if petal else 1))
            for j in range(-int(1.5*w), int(1.5*w)+1):
                s = j/1.5
                ix, iy = round(x+t*u-s*v/length), round(y+t*v+s*u/length)
                if not (7 < ix < n-8 and 7 < iy%512 < 504 and iy//512 == y//512):
                    continue
                if secondary and not (7 < ix%512 < 504 and ix//512 == x//512):
                    continue
                f = shade*(.86+.19*t+(.12 if j>0 else 0)+(.19 if abs(s)<.085*w else 0))
                rgb = (132,170,177) if stem else (161,207,192)
                k = (ix + iy*n)*4
                pixels[k:k+4] = bytes([*(min(255, int(c*f)) for c in rgb),255])
    # Overlap fans of paired leaflets in depth. Leave gaps for sunlight.
    secondary = False
    for j in range(9):
        a = (j-4)*.31
        end = (512+387*sin(a), 118+122*(1-cos(a))+rng.uniform(-23,23))
        joint = (512+sin(a)*155,378+rng.uniform(-19,16))
        blade((512,505),joint,7,.7,True)
        blade(joint,end,5,.73,True)
        value = rng.uniform(.89,1.06)
        for i in range(7):
            t = .12+i*.138
            start = tuple(p+t*(q-p) for p,q in zip(joint,end))
            angle = a+(-1 if i%2 else 1)*rng.uniform(.7,1.19) if i<6 else a
            size = rng.uniform(64,95)
            blade(start,(start[0]+size*sin(angle),start[1]-size*cos(angle)),rng.uniform(22,30),
                  value*rng.uniform(.92,1.14))
    blade((8,769),(1015,769),10,.86,True)
    for side in (-1,1):
        for i in range(20):
            x = 25+i*46+rng.uniform(-6,6)
            f = sin(pi*(x+59)/1024)**.54
            blade((x,769),(min(998,x+111),769+side*f*rng.uniform(193,237)),
                  rng.uniform(19,27),rng.uniform(.85,1.12))
    original = pixels
    pixels = bytearray(bytes((132,166,162,0))*n*n)
    secondary = True
    # Mango sprays and long, pendant leaves for columnar crowns.
    for tile in range(2):
        for k in range(5):
            a = (k-2)*.53
            origin = (256+512*tile,505)
            x = origin[0]+sin(a)*(146-45*tile)
            y = 259-cos(a)*113+rng.uniform(-13,13)
            blade(origin,(x,y),6,.71,True)
            for j in range(7):
                t = .24+j*.126
                stem = (origin[0]+t*(x-origin[0]),origin[1]+t*(y-origin[1]))
                angle = a+(-1 if j%2 else 1)*rng.uniform(.6,1.19) if j<6 else a
                tip = (stem[0]+sin(angle)*(88-22*tile),stem[1]-cos(angle)*84-24*tile)
                blade(stem,tip,rng.uniform(24,35)-6*tile,rng.uniform(.82,1.14))
    # A palmate fan with a scalloped upper edge and split tips.
    for k in range(19):
        a = -1.32+k*(2.64/18)
        blade((255,1016),(255+222*sin(a),975-417*cos(a)*rng.uniform(.92,1)),
              rng.uniform(15,20),rng.uniform(.87,1.12))
    # Five-petal clusters with a lighter, upright standard petal.
    for j in range(9):
        a = j*2.399
        r = 162*(j/9)**.5
        x,y = 766+r*cos(a),769+r*sin(a)
        for i in range(5):
            angle = a+i*2*pi/5
            blade((x,y),(x+76*cos(angle),y+71*sin(angle)),33,
                  1.48 if i==0 else rng.uniform(.85,1.22),petal=True)
        blade((x,y+14),(x,y-14),14,1.67)
    rows = (sheet[4096*i:4096*(i+1)] for i in range(n) for sheet in (original,pixels))
    path.write_bytes(struct.pack('<BBB9xHHBB',0,0,2,2*n,n,32,40)+b''.join(rows))


def spray(b, vertices, colour, uv):
    first = len(b.uv)
    b.panel(vertices, (colour, 79))
    if len(b.uv) > first:
        for i,(x,y) in enumerate(uv):
            struct.pack_into('<ff',b.uv,first+8*i,x-4,1-y)


def tuft(b, centre, angle, width, length, tilt, colour, tile, fold=0):
    # Inset each tile. Local V runs from the anchored stem to the free tips.
    x,y,z = centre
    def point(u,v):
        r = length*v*cos(tilt)
        return (x-width*u*sin(angle)+r*cos(angle), y+length*v*sin(tilt)+fold*(1-abs(u))*v,
                z+width*u*cos(angle)+r*sin(angle))
    def coord(u,v):
        if tile is None:  # Rain tree, top left half
            return (.008+.984*u,.007+.486*v)
        return (-2+.5*(tile%2+.013+.974*u),.5*(tile//2+.013+.974*v))
    strips = 2 if fold else 1
    for i in range(strips):
        u,v = i/strips,(i+1)/strips
        spray(b,[point(2*u-1,0),point(2*v-1,0),point(2*v-1,1),point(2*u-1,1)],colour,
              [coord(u,1),coord(v,1),coord(v,0),coord(u,0)])


def limb(b, root, elbow, tip, radius, lod):
    """Taper one continuous sleeve along a crooked limb. Keep the bend at distance."""
    sides = (7, 4, 3)[lod]
    dx, dy, dz = (v-u for u,v in zip(root,tip))
    length = hypot(dx,dy,dz)
    a = atan2(dz,dx)
    last = None
    bark = (0x654337,0x74503e,0x825940,0x624436)
    for (x,y,z),r in zip((root,elbow,tip),(radius,.71*radius,.19*radius)):
        row = []
        for i in range(sides):
            u,v = r*cos(tau*i/sides),r*sin(tau*i/sides)/length
            row.append((x-u*sin(a)-v*dy*cos(a),y+v*hypot(dx,dz),z+u*cos(a)-v*dy*sin(a)))
        if last:
            b.strip(last+last[:1],row+row[:1],(bark*2)[:sides])
        last = row


def cluster(b, centre, radius, height, angle, palette, lod, tile):
    """Three interleaved whorls. The same stems, tips and UVs survive every LOD."""
    x,y,z = centre
    for k in range(11):
        a = angle+2.39996*k
        c,s = cos(a),sin(a)
        tier = k%3
        tilt = (-.62,.04,.91)[tier]+.23*sin(4*a)
        if tile == 1:  # pendant Debdaru leaves
            tilt = -1.13+.31*sin(3*a) if tier != 2 else .83
        reach = radius*cos(tilt)
        lift = height*sin(tilt)
        length = hypot(reach,lift)*(1.04+.12*sin(7*a))
        width = radius*(.51+.12*cos(3*a))
        if tile is None:
            width *= 1.22
        tint = palette[tier+(k%4==0)]
        tuft(b,centre,a,width,length,atan2(lift,reach),tint,tile,
             -.09*height if lod == 0 else 0)
        if lod < 2 and k%2 == 0:
            # Fine branchlets split inside the fan. Keep them inside its outline.
            fork = (x+.47*reach*c,y+.46*lift,z+.47*reach*s)
            tuft(b,fork,a+.51,width*.57,length*.54,tilt-.29,palette[tier],tile)
            if lod == 0:
                b.tube(centre,fork,.027,0x785239,3)


def fit_crown(b, start, anchor, bounds, reference=None):
    # City::loadData normalises the foot of models 17 and 18 against the whole
    # mesh. Fit only the new crown to the existing local envelope, leaving
    # the trunk, root collar and normalised collision footprint unchanged.
    points = list(struct.iter_unpack('<3f',b.xyz[start:]))
    scales = []
    for axis,c,(lo,hi) in zip(zip(*(reference or points)),anchor,bounds):
        scales.append((1 if lo is None else (lo-c)/(min(axis)-c), (hi-c)/(max(axis)-c)))
    for i,point in enumerate(points):
        offset = start+i*12
        scale = [s[v>c] for s,v,c in zip(scales,point,anchor)]
        struct.pack_into('<3f',b.xyz,offset,*(c+(v-c)*s for c,v,s in zip(anchor,point,scale)))
        n = [v/s for v,s in zip(struct.unpack_from('<3f',b.normals,offset),scale)]
        length = hypot(*n)
        struct.pack_into('<3f',b.normals,offset,*(v/length for v in n))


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
    start = len(b.xyz)
    for i in range(12):
        # A wide tier over the outer forks, four overlapping upper lobes
        # and an off-centre cap. Each tier has its own green.
        a = i*tau/7 if i<7 else .53+i*tau/4
        r,h = (2.92,5.84) if i<7 else (1.58,7.32) if i<11 else (.44,8.14)
        h += rng.uniform(-.33,.33)
        x,z = r*cos(a),r*sin(a)
        rise = 2.48+.11*i+.26*sin(3.32*i)
        origin = (.085*rise,rise,.095*sin(1.5*rise))
        tip = (x,h,z)
        fork = (.18+x*.63,h-1.54,z*.61+.36*sin(i))
        limb(b,origin,fork,tip,.166-.005*i,level)
        cluster(b,tip,2.10+.22*cos(4*i),1.58+.17*sin(7*i),a,
                (0x38745b,0x5b924b,0x78a84f,0x9cbc5d),level,None)
    fit_crown(b,start,(.3,4,0),((-4.47333956,5.46580458),(None,9.78887939),(-5.06856155,4.46024752)))


def palm_sprays(b, level, coconut):
    from palette import paint as P
    for i in range(17):
        a = i*2.399+.14*sin(5*i)
        length = 4.83-.126*i
        if coconut:
            length *= 1.08+.13*sin(4*i)
        def p(t,w=0):
            # Rounded arches fall away from a shared bud. The sides hang
            # below the rib and taper at the tip without collapsing to it.
            w *= (.85 if coconut else 1.04)-.41*t*t
            drop = 3.43 if coconut else 2.47
            return (.62+cos(a)*length*t-sin(a)*w,
                    9.25+(.56+.23*i)*t+1.74*sin(t*pi)-drop*t*t-.42*abs(w),
                    sin(a)*length*t+cos(a)*w)
        steps = (9,6,3)[level]
        tint = (0x72a052,P.Leaf,0x91b966,0x599466,0x5b8043)[i%5]
        for k in range(steps):
            u,v = k/steps,(k+1)/steps
            for side in (-1,1):
                y = .75+side*.243
                l,r = .008+.984*u,.008+.984*v
                spray(b,[p(u),p(v),p(v,side),p(u,side)],tint,[(l,.75),(r,.75),(r,y),(l,y)])
            if not level:
                b.tube(p(u),p(v),.047-.032*u,0x99ab52,3)


def fronds(b, level, coconut=False):
    from streetscape import StreetKit
    start = len(b.xyz)
    palm_sprays(b,level,coconut)
    if coconut:
        return
    # Fit all levels against the same envelope. The far mesh omits ribs and
    # some arch samples, which otherwise changes even the shared tip positions.
    reference = None
    if level:
        near = StreetKit()
        palm_sprays(near,0,False)
        reference = struct.iter_unpack('<3f',near.xyz)
    fit_crown(b,start,(.62,9.25,0),
              ((-3.95284724,5.52965641),(None,12.36793518),(-4.75233698,4.36580658)),reference)


if __name__ == '__main__':
    leaf_atlas(Path(__file__).resolve().parents[2]/'Unreal/Data/Art/Canopy.tga')
