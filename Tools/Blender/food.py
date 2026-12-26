"""Dhaka tableware, meals and groceries. Work in millimetres, +Y up, -Z facing the diner."""
import sys
from math import sin, cos, tau, pi, hypot, sqrt
from random import Random
import bpy
from export import HERE, export, from_library
from coaches import cap, join, rounded
from market import lathe
from models import SERVINGS
from palette import paint as P
from rickshaws import blossom
from streetscape import StreetKit

CHINA, ENAMEL, GOLD = (P.Cream, 245), (P.Peacock, 245), (P.Mango, 75)
CRUST, TOAST, RICE = 0xab5028, 0xe1923d, 0xffedaf


class Serving(StreetKit):
    def panel(self, points, finish):
        super().panel([(x*.001, y*.001, z*.001) for x,y,z in points], finish)

    def oval(self, x, y, z, w, h, d, colour, angle=0, n=10):
        """Soft tapered food shapes, turned in the plane of the plate."""
        def point(t, a):
            u, v = w*cos(t)*cos(a), d*cos(t)*sin(a)
            return (x+u*cos(angle)-v*sin(angle), y+h*sin(t), z+u*sin(angle)+v*cos(angle))
        last = None
        for t in (-1.27, -.61, 0, .65, 1.27):
            row = [point(t,i*tau/n) for i in range(n)]
            if last:
                join(self,last,row,colour)
            else:
                self.panel(row,colour)
            last = row
        self.panel(last[::-1],colour)

    def fleck(self, x, y, z, w, d, a, colour):
        # A slivered nut, grain or toasted spot. A shallow crown catches light.
        rim = [(x+u*w*cos(a)-v*d*sin(a), y, z+u*w*sin(a)+v*d*cos(a))
               for u,v in ((1,0), (0,1), (-1,0), (0,-1))]
        for i in range(4):
            self.panel([rim[i],rim[i-1],(x,y+.6*d,z)],colour)


def pipe(b, sections, finish, n=10):
    """Continuous ceramic handle or curved spout lying in the YZ plane."""
    last = None
    for i,(y,z,r) in enumerate(sections):
        a = sections[max(0,i-1)]
        c = sections[min(i+1,len(sections)-1)]
        dy, dz = c[0]-a[0], c[1]-a[1]
        s = r/hypot(dy,dz)
        row = [(r*cos(j*tau/n),y-dz*s*sin(j*tau/n),z+dy*s*sin(j*tau/n)) for j in range(n)]
        if last:
            join(b,last,row,finish)
        last = row
    return last


def tea_set(b, pot):
    if pot:
        lathe(b,0,0,[(0,54,ENAMEL),(6,58,ENAMEL),(10,57,GOLD),(17,49,ENAMEL),
                     (28,64,CHINA),(44,76,CHINA),(65,82,CHINA),(80,81,CHINA),
                     (96,73,CHINA),(105,62,CHINA),(110,53,ENAMEL),(118,55,GOLD),
                     (124,50,ENAMEL),(133,32,ENAMEL),(138,12,ENAMEL),(144,11,GOLD),
                     (150,17,P.Hibiscus),(160,14,P.Hibiscus),(164,7,P.Coral)])
        pipe(b,[(94,62,9),(110,96,10),(109,112,11),(100,119,11),(86,119,11),
                (66,115,10),(50,104,10),(31,82,9),(28,56,8)],ENAMEL)
        tip = pipe(b,[(47,-53,26),(56,-85,21),(78,-103,15),(100,-111,13),
                      (114,-120,16),(118,-121,18)],ENAMEL,16)
        lip = [(x*.68,y+(118-y)*.32,z+(-121-z)*.32) for x,y,z in tip]
        join(b,tip,lip,GOLD)
        b.panel(lip[::-1],P.Ink)
        radius,cy,size = 83,68,29
    else:
        lathe(b,0,0,[(0,28,ENAMEL),(4,30,ENAMEL),(9,56,ENAMEL),(15,74,ENAMEL),
                     (19,74,GOLD),(19,69,CHINA),(15,59,ENAMEL),(9,40,CHINA)],32)
        lathe(b,0,0,[(9,24,ENAMEL),(15,27,ENAMEL),(18,26,GOLD),(26,35,CHINA),
                     (39,43,CHINA),(56,50,CHINA),(62,52,CHINA),(66,53,ENAMEL),
                     (71,53,GOLD),(71,49,CHINA),(64,48,CHINA),(63,46,CRUST),
                     (63,41,(0xce7a40,245))],32)
        pipe(b,[(56,45,6),(60,57,6),(60,68,6),(56,74,6),(48,75,6),
                (40,71,6),(34,64,6),(28,46,6),(28,32,6)],ENAMEL)
        for i in range(5):
            a = 3.45+i*.16
            b.fleck(35*cos(a),63.3,35*sin(a),3.6,1.8,a+pi/2,P.Butter)
        radius,cy,size = 46.5,44,16
    # Wrap the same painted flower as the rickshaws around both sides.
    for s in (-1,1):
        def glaze(u,v):
            r = radius+(.43*v if not pot else .061*v-.013*v*v)
            return s*sqrt(r*r-u*u),cy+v,s*u
        blossom(b,glaze,size,(P.Hibiscus,245))
        for sign in (-1,1):
            b.panel([glaze(sign*u*size,v*size) for u,v in
                     ((.87,-.35),(1.21,-.08),(1.55,-.14),(1.21,-.49))][::sign],ENAMEL)


def plate(b, trim):
    lathe(b,0,0,[(0,94,ENAMEL),(6,96,ENAMEL),(13,132,CHINA),(30,170,CHINA),
                 (35,174,trim),(39,172,GOLD),(39,165,trim),(32,148,trim),
                 (30,143,CHINA),(28,138,trim),(19,118,CHINA)],32)
    for i in range(20):
        a = i*tau/20
        def petal(t,r):
            return r*cos(a+t),33+(r-148)*.4,r*sin(a+t)
        b.panel([petal(0,151),petal(.068,157),petal(0,164),petal(-.068,157)],CHINA)


def cucumber(b, x, y, z):
    lathe(b,x,z,[(y,23,P.Bottle),(y+10,25,P.Leaf),(y+11,21,P.Lime),(y+11,16,P.Mint)],14)
    for i in range(3):
        a = tau*i/3
        b.fleck(x+8*cos(a),y+11.4,z+8*sin(a),5,2,a,P.Cream)


def rice(b, dish):
    # A soft mound in the centre, with visible long grains and fried onions.
    chicken, fried = dish == 'MorogPolao', dish == 'EggRice'
    red = dish in ('Kacchi','Tehari')
    base = 0xf6bc58 if red else P.Butter if fried else RICE
    lathe(b,0,0,[(18,112,base),(32,127,base),(55,112,base),(79,81,base),(88,56,base)],20)
    rng = Random(86)
    for i in range(102):
        a = i*2.4
        r = 122*sqrt(i/102)
        y = min(88,88-(r-56)*.36,79-(r-81)*.774,55-(r-112)*1.53)
        colour = rng.choice([P.Cream,RICE,P.Saffron if red or fried else P.Butter,TOAST])
        if fried and i%6 == 0:
            b.oval(r*cos(a),y,r*sin(a),7,7,7,P.Leaf if i%12 else P.Coral,n=6)
        else:
            b.fleck(r*cos(a),y+.8,r*sin(a),10,4,a+rng.uniform(.7,2.45),colour)
    for i in range(3):
        a = .17+i*.35
        cucumber(b,126*cos(a),31+i*5,126*sin(a))
    if dish == 'DalRice':
        # A deep brass bati of masoor dal tucked into the rice.
        lathe(b,-46,-21,[(57,43,GOLD),(81,65,GOLD),(121,75,GOLD),(126,74,CHINA),
                           (126,68,GOLD),(118,65,P.Mango)],20)
        for i in range(23):
            r = 53*sqrt(i/23)
            b.fleck(-46+r*cos(2.4*i),119,-21+r*sin(2.4*i),8,4,i,(P.Leaf,CRUST,P.Butter)[i%3])
        b.oval(-46,121,-21,29,5,8,P.Hibiscus,-.42)
    elif fried:
        # Scalloped fried egg with a raised, shiny yolk.
        for i in range(6):
            a = i*tau/6
            b.oval(30*cos(a),88,30*sin(a),38,9,34,0xfffbed,n=8)
        b.oval(4,96,1,31,21,31,(P.Mango,245),n=16)
    elif chicken:
        # Roast leg, narrow neck and a double knuckle at the bone end.
        b.oval(-24,100,-6,75,39,48,0xbf5622,-.51,n=14)
        b.oval(37,100,-42,39,23,28,0xe57b30,-.51)
        b.tube((40,101,-44),(101,114,-79),11,P.Cream,8)
        for s in (-1,1):
            b.oval(101+s*6,114,-79+s*10,15,15,14,P.Cream,n=8)
        for i in range(3):
            b.oval(-50+i*19,136,8-i*11,6,3,21,CRUST,-.83,n=6)
    else:
        rezala = dish == 'RezalaPolao'
        meat = 0xc28651 if rezala else 0x88402b if red else 0x722f22
        b.oval(-31,86,9,79,20,62,0xe49e54 if rezala else CRUST,.24)
        for i in range(5 if dish == 'Tehari' else 3):
            a = i*2.4
            b.oval(-25+44*cos(a),102,4+31*sin(a),36,28,29,meat,a,n=6)
        if dish == 'Kacchi':
            b.oval(61,92,3,39,37,42,TOAST,n=8)  # whole golden potato
            b.oval(12,101,-49,36,23,29,P.Cream)
            b.oval(12,118,-49,19,10,16,P.Mango)
        elif dish == 'ChuiJhal':
            for i in range(3):
                b.tube((-68,124,44-17*i),(32+13*i,126,-8-14*i),7,0xd57839,6)
        else:
            for i in range(3):
                b.oval(-10+i*13,132,8,7,5,32,P.Cream if rezala else P.Hibiscus,.51,n=6)
    # Slender chilli and stem.
    b.oval(-15,87,69,47,9,10,P.Hibiscus if chicken else P.Jade,.14,n=8)
    b.tube((-54,87,63),(-73,96,48),4,P.Bottle)


def breakfast(b, dish):
    rng = Random(22)
    if dish == 'Singara':
        # Three folded pastry pyramids with a thick crimped edge.
        for i in range(3):
            a = i*tau/3+.35
            def point(u,v,y):
                return (71+v)*cos(a)-u*sin(a),y,(71+v)*sin(a)+u*cos(a)
            last = None
            for y,s in ((20,.78),(34,1),(55,.93),(114,.21),(120,.09)):
                row = [point(u*s,v*s,y) for u,v in
                       ((0,-68),(14,-62),(62,19),(60,43),(-60,43),(-62,19),(-14,-62))]
                if last:
                    join(b,row,last,TOAST if y < 114 else P.Mango)
                last = row
            b.panel(last,TOAST)
            b.tube(point(0,-59,39),point(0,-5,118),8,CRUST,7)
            for j in range(5):
                b.oval(*point(0,-58+j*11,46+j*15),11,7,10,TOAST,n=6)
        return
    if dish == 'Omelette':
        for i in range(2):
            z = 63*i-36
            b.oval(-4,41+i*10,z,109,22,53,TOAST,.28)
            b.oval(0,51+i*10,z,109,18,52,P.Mango,.28)
            for j in range(15):
                x = rng.uniform(-81,81)
                b.fleck(x,69+i*10,z+.28*x+rng.uniform(-21,21),12,6,j,
                        rng.choice([P.Hibiscus,P.Leaf,CRUST,P.Butter]))
        return
    plain = dish == 'Paratha'
    for i in range(2 if plain else 5):
        x, z = (12*(-1)**i,4*i) if plain else (64*cos(i*2.4),61*sin(i*2.4))
        r, y = (111,20+i*23) if plain else (64,20+i*16)
        lathe(b,x,z,[(y,r*.84,CRUST),(y+6,r,TOAST),(y+9,r*.97,CRUST),
                     (y+15,r,TOAST),(y+20,r*.86,P.Butter if plain else TOAST)],16)
        if plain:
            for j in range(22):
                a = j*2.4
                k = 89*sqrt(j/22)
                b.oval(x+k*cos(a),y+20,z+k*sin(a),rng.uniform(5,14),3,6,
                       rng.choice([TOAST,CRUST,P.Mango]),a,n=5)
        else:
            for j in range(3):
                b.fleck(x+19*(j-1),y+21,z,25,4,1.35,CRUST)


def sweet(b, dish):
    if dish == 'Naru':
        for i in range(10):
            a, r = i*tau/7, 84
            if i >= 7:
                a, r = (i-7)*tau/3+.36, 46
            x, y, z = r*cos(a), 57 if i < 7 else 111, r*sin(a)
            b.oval(x,y,z,37,37,37,0xcb7036,n=8)
            for j in range(6):
                b.fleck(x+21*cos(j),y+30,z+21*sin(j),8,4,j,P.Butter)
        return
    if dish == 'MilkToast':
        for x in (-38,38):
            last = None
            for y,w,d,col in ((19,35,73,CRUST),(44,36,73,TOAST),(51,30,67,CRUST)):
                row = [(x+u,y,v) for u,v in rounded(w,d,13)]
                if last:
                    join(b,last,row,col)
                last = row
            b.panel(last[::-1],P.Butter)
            b.box(x,58,0,39,14,36,(0xffd047,245))
            for i in (-1,1):
                for j in (-1,0,1):
                    b.fleck(x+j*18,51.5,i*45+j*5,6,4,j,TOAST)
        return
    deep = dish == 'Payesh'
    y = 103 if deep else 72
    glaze = ENAMEL if deep else P.Chai
    lathe(b,0,0,[(0,68,glaze),(11,72,glaze),(y*.52,112,glaze),(y-13,133,glaze),
                  (y-8,141,GOLD),(y,141,glaze),(y,133,glaze),(y-7,128,CHINA),
                  (y-8,123,P.Cream if deep else RICE)],24)
    for i in range(32):
        a,r = 2.4*i,105*sqrt(i/32)
        b.fleck(r*cos(a),y-7,r*sin(a),14,6,a+.75,(P.Leaf,TOAST,P.Chai,P.Lime)[i%4])
    if deep:
        for i in (-1,1):
            b.tube((i*64,y-3,-38),(i*14,y-3,46),6,CRUST,6)


def drink(b, lassi):
    col = P.Rose if lassi else P.Jade
    lathe(b,0,0,[(0,42,ENAMEL),(10,44,GOLD),(22,38,CHINA),(53,41,col),
                 (63,43,P.Cream),(135,51,col),(145,52,P.Cream),(166,54,col),
                 (170,56,GOLD),(174,55,CHINA),(174,49,CHINA),(170,47,P.Cream)],20)
    for s in (-1,1):
        blossom(b,lambda u,v:(s*u,100+v,-s*sqrt((49+v*.111)**2-u*u)),25,P.Cream)
    if lassi:
        b.oval(0,173,0,45,17,45,P.Cream)
        for i in range(10):
            b.fleck(24*cos(i),187,24*sin(i),8,3,i,P.Lime if i%2 else TOAST)
    else:
        for i in range(4):
            b.oval(16*cos(i*1.6),175,16*sin(i*1.6),21,6,11,P.Leaf if i%2 else P.Jade,i*1.6,n=6)


def groceries(b, name):
    if name == 'RiceSack':
        cap(b,[(0,69,0,47,29),(22,84,0,60,31),(165,87,0,58,29),
               (207,73,0,22,16),(218,85,0,8,6),(230,85,0,8,6)],
            [P.Chai,P.Butter,P.Butter,P.Cream,P.Hibiscus])
        for s in (-1,1):
            b.tube((0,86,59*s),(0,86,62*s),52,P.Hibiscus,20)
            b.tube((0,50,63*s),(0,129,63*s),3,P.Mango)
            for i in range(4):
                for sign in (-1,1):
                    b.tube((0,56+17*i,63*s),(21*sign,72+17*i,63*s),6,P.Cream)
    elif name == 'MilkCarton':
        cap(b,[(0,57,0,52,6),(48,57,0,52,6),(157,57,0,52,6),
               (207,57,0,4,3),(221,57,0,4,3)],[P.River,P.Sky,P.Cream,P.River])
        b.tube((19,179,-23),(19,191,-35),16,P.Peacock,12)
        for s in (-1,1):
            b.tube((0,87,52*s),(0,87,55*s),34,P.Cream,20)
            b.panel([(-30,100,56*s),(30,100,56*s),(0,148,56*s)][::s],P.Cream)
    else:
        lathe(b,0,0,[(0,61,ENAMEL),(11,67,GOLD),(24,67,P.Cream),(138,67,ENAMEL),
                     (151,67,P.Cream),(156,70,GOLD),(177,70,P.Hibiscus),(180,66,GOLD)])
        for i in range(5):
            def label(x,y):
                a = i*tau/5+x/68
                return 68*sin(a),79+y,-68*cos(a)
            blossom(b,label,32,P.Cream)
        blossom(b,lambda u,v:(u,181,v),53,P.Hibiscus)


def takeaway(b):
    profile = [(0,105,0,70,18),(8,109,0,74,18),(71,121,0,86,23),
               (78,125,0,89.3,24),(85,125,0,89.3,24),(98,117,0,82,22)]
    cap(b,profile,[P.Chai,P.Butter,P.Cream,P.Mango,P.Cream])
    # Bend the paper band around the lip on both sides, clear of the palm.
    for s in (-1,1):
        path = [(y,s*(d+.7)) for y,_,_,d,_ in profile]
        path.extend([(100,s*81),(100,0)])
        b.strip(*[[(x*s,y,z) for y,z in path] for x in (-36,36)], [P.Bottle]*(len(path)-1))
    blossom(b,lambda u,v:(u,101,v),34,P.Coral)


def make(name):
    b = Serving()
    if name in ('TeaCup','Teapot'):
        tea_set(b,name == 'Teapot')
    elif name == 'FoodBox':
        takeaway(b)
    elif name in ('Lassi','Borhani'):
        drink(b,name == 'Lassi')
    elif name in ('RiceSack','MilkCarton','BiscuitTin'):
        groceries(b,name)
    elif name in ('Firni','Payesh'):
        sweet(b,name)
    else:
        plate(b,(ENAMEL,(P.Hibiscus,245),(P.Bottle,245))[SERVINGS.index(name)%3])
        if name in ('Naru','MilkToast'):
            sweet(b,name)
        elif name in ('Paratha','Omelette','Singara','Bakarkhani'):
            breakfast(b,name)
        else:
            rice(b,name)
    return b


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mat = bpy.data.materials.new('Paint')
    mat.use_nodes = True
    color = mat.node_tree.nodes.new('ShaderNodeVertexColor')
    color.layer_name = 'Paint'
    mat.node_tree.links.new(color.outputs[0],mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    for i,name in enumerate((*SERVINGS,'FoodBox','TeaCup','Teapot')):
        export(name,make(name),((i%6-2.5)*.38,(1.5-i//6)*.39,0))
        bpy.data.objects[name].asset_mark()
    bpy.ops.object.select_all(action='DESELECT')
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                area.spaces.active.shading.color_type = 'VERTEX'
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Food.blend'),compress=True)


if __name__ == '__main__':
    if '--from-blend' in sys.argv:
        from_library('Food.blend')
    else:
        main()
