"""Build the curbside library. The game uses +Y up, with signs facing -Z."""
import sys
from math import sin, cos, tau
from random import Random
import bpy
from export import HERE, export, from_library
from coaches import cap, join, rounded
from market import lathe
from palette import paint as P
from rickshaws import blossom
from streetscape import StreetKit, IRON, WOOD, STONE

TEAL, JADE, RED = P.Bottle, P.Jade, P.Hibiscus
CREAM, GOLD, DARK = P.Cream, P.Mango, P.Ink
BRASS = (GOLD, 75)
STEEL, CHROME = (0x50585C, 71), (0xADB9B9, 71)


def slat(b, x, y, z, w, h, d, r, finish, flat=False, steps=2):
    """Round the visible outline, leaving the mounting faces flat."""
    outline = list(rounded(w/2, (d if flat else h)/2, r, steps))
    a, c = [[(x+u, y+s*h/2, z+v) if flat else (x+u, y-v, z+s*d/2)
             for u, v in outline] for s in (-1, 1)]
    b.panel(a, finish)
    join(b, a, c, finish)
    b.panel(c[::-1], finish)


def wheel(b, x, z, r):
    # A continuous revolved tyre and rim with alternating spokes.
    def ring(a):
        return [(x+r*k*cos(a), r+r*k*sin(a), z+r*d) for k, d in
                ((.82, .05), (.88, .05), (.94, .085), (1, .047), (1, -.047),
                 (.94, -.085), (.88, -.05), (.82, -.05), (.82, .05))]
    for i in range(24):
        t = tau*i/24
        b.strip(ring(t), ring(t+tau/24), [CHROME, CREAM, DARK, DARK, DARK, CREAM, CHROME, STEEL])
        if i%2:
            b.tube((x, r, z+(-1)**(i//2)*.032), ring(t)[0], .006, CHROME, 3)
    b.tube((x, r, z-.065), (x, r, z+.065), .038, BRASS, 8)


def bicycle():
    b = StreetKit()
    for x in (-.57, .57):
        wheel(b, x, 0, .345)
    crank, seat, head = (-.12, .305, 0), (-.27, .885, 0), (.435, .89, 0)
    for a, end in ((crank, seat), (crank, head), (seat, head), (head, (.49, .65, 0))):
        b.tube(a, end, .028, P.Peacock, 8)
    for s in (-1, 1):
        rear = (-.57, .345, s*.048)
        b.tube(seat, rear, .013, TEAL)
        b.tube(crank, rear, .013, TEAL)
        b.tube(head, (.57, .345, s*.048), .017, TEAL)
        b.tube(rear, (-.75, .775, s*.082), .01, CHROME)
        b.tube((-.75, .775, s*.082), (-.29, .775, s*.082), .012, CHROME)
        b.tube((.4, 1.05, 0), (.35, 1.08, s*.26), .014, CHROME)
        b.tube((.35, 1.08, s*.26), (.22, 1.08, s*.29), .02, DARK)
        b.tube((-.12, .305, s*.065), (-.12, .305+s*.153, s*.065), .014, CHROME)
        b.box(-.12, .305+s*.153, s*.12, .072, .029, .11, DARK)
        b.tube((-.57, .345+s*.042, -.062), (-.12, .305+s*.094, -.062), .008, DARK)
    b.tube((-.12, .305, -.065), (-.12, .305, -.049), .094, STEEL, 16)
    b.tube(seat, (-.28, .946, 0), .021, CHROME)
    lathe(b, -.29, 0, [(.93,.065,DARK), (.955,.124,WOOD), (.973,.124,P.Chai),
                       (.99,.10,P.Chai)], 10)
    lathe(b, .38, -.15, [(1.048,.037,TEAL), (1.07,.047,TEAL), (1.094,.038,BRASS),
                         (1.099,.022,BRASS)], 8)
    b.tube(head, (.4, 1.05, 0), .019, CHROME)
    b.tube(crank, (-.24, 0, -.20), .012, STEEL)
    for i in range(5):
        b.box(-.725+i*.079, .783, 0, .022, .018, .18, CHROME)
    # A tapered wicker basket. Sample the same rounded outline for both
    # hoops and the open weave between them.
    slat(b,.61,.79,0,.273,.021,.32,.075,WOOD,flat=True)
    for s in (-1, 1):
        b.tube(head, (.47, .99, s*.135), .011, STEEL)
    def rim(t, offset=0):
        return [(.61+x, .79+.21*t+offset, z) for x,z in
                rounded(.135+t*.025, .16+t*.03, .08+t*.016, 3)]
    for a,c in zip(rim(0),rim(1)):
        b.tube(a,c,.009,P.Chai,4)
    for t in (.4,.65,1):
        join(b,rim(t,-.013),rim(t,.013),GOLD if t == 1 else P.Saffron)
    blossom(b,lambda x,y:(.61+x,.921+y,-.201),.073,RED)
    return b


def fruit_cart():
    b = StreetKit()
    for s in (-1, 1):
        wheel(b, -.12, s*.48, .34)
        b.tube((-.12,.34,s*.48), (-.12,.69,s*.37), .035, TEAL)
        b.tube((.68,0,s*.32), (.68,.72,s*.32), .039, WOOD)
        b.tube((.68,0,s*.32), (.68,.068,s*.32), .049, TEAL)
        b.tube((-.88,.7,s*.32), (1.32,.7,s*.32), .039, WOOD)
    cap(b, [(.665,.93,0,.42,.11),(.70,.97,0,.46,.14),
            (.785,.97,0,.46,.14),(.815,.945,0,.435,.12)], [TEAL,JADE,GOLD])
    slat(b,0,.94,.455,1.96,.26,.04,.081,TEAL)
    slat(b,0,.855,-.47,1.96,.15,.04,.065,RED)
    # Raked display tray. Each row climbs 52 mm over a 178 mm run.
    b.panel([(-.94,.816,-.405), (-.94,1.063,.44),
             (.94,1.063,.44), (.94,.816,-.405)], WOOD)
    for x in (-.96, -.32, .32, .96):
        b.box(x, .935, 0, .038, .28, .93, WOOD)
    for x in (-.77,.77):
        blossom(b,lambda u,v:(x+u,.803+v,-.498),.096,CREAM)
    slat(b,0,.79,-.481,1.18,.437,.036,.077,GOLD)
    b.print_board(1, 0, .79, -.505, 1.11, .39)
    rng = Random(28)
    for j, (color, light) in enumerate(((P.Saffron,GOLD), (P.Leaf,P.Lime), (RED,P.Coral))):
        for row in range(4):
            for col in range(3):
                x = (j-1)*.64+(col-1)*.183+rng.uniform(-.014,.014)
                z = -.295+.178*row
                y = .954+.052*row+rng.uniform(-.005,.005)
                lathe(b, x, z, [(y-.1,.043,color), (y-.035,.099,color),
                                 (y+.035,.09,light), (y+.076,.037,light)], 6)
                if not col:
                    b.panel([(x,y+.072,z), (x+.105,y+.107,z), (x+.06,y+.105,z-.071)], JADE)
    # The folded canvas bulges between the existing twelve ribs. Give the
    # skirt a narrow contrast hem that follows each scallop.
    b.tube((0,.76,.13), (0,2.43,.13), .034, STEEL, 8)
    lathe(b,0,.13,[(2.398,.064,TEAL),(2.432,.087,BRASS),
                    (2.465,.071,BRASS),(2.48,.043,BRASS)],10)
    def point(a,r,y):
        return (r*1.16*cos(a), y, .13+r*.64*sin(a))
    for i in range(12):
        a = i*tau/12
        color = (RED, CREAM, P.Peacock, GOLD)[i%4]
        b.tube(point(a,.58,2.31),point(a,1,2.015),.012,CREAM)
        prev = None
        for j in range(5):
            t = a+j*tau/48
            fold = sin(j*tau/8)
            edge = 1.97-.12*fold
            row = [point(t,r,y+.034*fold) for r,y in
                   ((.035,2.421),(.34,2.412),(.58,2.31),(.84,2.147))]
            row.extend([point(t,1,2.015),point(t,1,edge+.021),point(t,1,edge)])
            if prev:
                b.strip(prev,row,[color]*5+[TEAL if color==CREAM else CREAM])
            prev = row
    return b


def bench():
    b = StreetKit()
    for x in (-.78,.78):
        for s in (-1,1):
            b.tube((x, .04, s*.275), (x,.435,s*.188), .035, TEAL, 8)
            slat(b,x,.026,s*.275,.156,.052,.115,.044,STEEL,flat=True,steps=1)
        b.tube((x,.4,-.275),(x,.4,.246),.041,TEAL)
        b.tube((x,.37,.193),(x,.965,.313),.034,TEAL)
        # Bent iron handrail with a broad timber grip.
        rail = [(x,.44,-.225),(x,.56,-.225),(x,.61,-.201),(x,.634,-.146),
                (x,.634,.247)]
        for a,c in zip(rail,rail[1:]):
            b.tube(a,c,.032,TEAL)
        slat(b,x,.661,0,.113,.048,.389,.052,P.Chai,flat=True)
    for i in range(4):
        slat(b,0,.45,(i-1.5)*.131,1.94,.063,.119,.054,
             P.Chai if i%2 else 0xC77B49,flat=True)
    for i in range(3):
        y,z = .617+i*.155,.20+i*.03
        slat(b,0,y,z,1.94,.133,.061,.063,P.Chai if i%2 else 0xC77B49)
        for x in (-.78,.78):
            b.tube((x,y,z-.04),(x,y,z-.027),.022,BRASS)
    slat(b,0,.927,.219,.401,.196,.031,.096,TEAL,steps=3)
    blossom(b,lambda u,v:(u,.927+v,.2),.083,CREAM)
    # A turned terracotta planter with a slip stripe and rolled lip.
    lathe(b,1.34,0,[(0,.18,WOOD),(.045,.18,WOOD),(.11,.238,P.Chai),
                    (.275,.28,0xC96647),(.318,.28,P.Butter),(.39,.26,0xD57D51),
                    (.415,.29,P.Chai),(.458,.29,P.Saffron),(.48,.268,P.Papaya),
                    (.48,.24,P.Papaya),(.45,.235,0x422821)],12)
    for i in range(19):
        a = 2.4*i
        h, r = .84+.36*sin(i*.44), .33+.11*cos(i)
        p = (1.34,.45,0)
        m = (1.34+r*.5*cos(a),.5*(h+.66),r*.5*sin(a))
        tip = (1.34+r*cos(a),h,r*sin(a))
        for s in (-1,1):
            edge = (m[0]+s*.091*sin(a),m[1]-.046,m[2]-s*.091*cos(a))
            end = tuple(.72*u+.28*v for u,v in zip(edge,tip))
            b.panel([m,p,edge,(end[0],end[1]+.059,end[2]),tip],
                    (P.Leaf,TEAL,P.Jade,P.Lime)[(i+s)%4])
    return b


def notice_bin():
    b = StreetKit()
    for x in (-.78,.28):
        b.tube((x,0,0),(x,1.88,0),.042,TEAL)
        lathe(b,x,0,[(0,.083,TEAL),(.095,.083,TEAL),(.134,.056,BRASS),
                     (.17,.042,TEAL)],8)
    slat(b,-.25,1.16,0,1.21,1.51,.08,.105,TEAL,steps=3)
    for i in range(3):
        b.print_board(8+i,-.25, .71+.457*i,-.049-.006*i,1.09,.424,.029*cos(i*3))
        b.print_board(9+i,-.25, .71+.457*i,.05,-.99,.419)
        b.tube((-.25,.909+.457*i,-.067),(-.25,.909+.457*i,-.047),.014,BRASS)
    # The rain hood overlaps the top of the board, clear of the top print.
    slat(b,-.25,1.933,0,1.32,.072,.38,.115,RED,flat=True,steps=3)
    slat(b,-.25,1.974,0,1.25,.048,.315,.092,P.Coral,flat=True)
    slat(b,-.25,1.888,0,1.28,.033,.343,.116,GOLD,flat=True)
    lathe(b,.69,0,[(0,.211,DARK),(.08,.244,TEAL),(.15,.255,TEAL),
                   (.635,.269,JADE),(.70,.268,TEAL),(.741,.268,CREAM),
                   (.774,.28,TEAL),(.85,.28,P.Peacock),(.922,.236,P.Peacock),
                   (.924,.197,CREAM),(.901,.163,TEAL),(.796,.152,DARK)],14)
    for i in (1,3,4,6,8,10,11,13):
        a = tau*i/14
        b.tube((.69+.244*cos(a),.094,.244*sin(a)),(.69+.268*cos(a),.69,.268*sin(a)),
               .012,TEAL)
    return b


def builders():
    b = StreetKit()
    for row in range(6):
        for i in range(5-row//2):
            # Clip the brick arrises. One facet per corner is enough at this scale.
            slat(b,-.97+i*.247+row%2*.083,.058+row*.119,-.192,.237,.111,.43,
                 .019,(P.Chai,0xCE6C3F,0x993D27)[(i+2*row)%3],steps=1)
    for i in range(7):
        a = i*tau/6
        y, z = (.161,.29) if not i else (.161+.106*sin(a),.29+.106*cos(a))
        b.tube((-1.2,y,z),(1.18-.043*i,y,z),.052,0x89745D,7)
    for x in (-.72,.64):
        b.box(x,.163,.29,.042,.32,.324,STEEL)
    # Compressed cement sacks with a crimped seam around each belly.
    outline = [(1,0),(.97,.78),(.83,.96),(0,1),(-.83,.96),(-.97,.78),
               (-1,0),(-.97,-.78),(-.83,-.96),(0,-1),(.83,-.96),(.97,-.78)]
    for i in range(3):
        x = .72+.02*(-1)**i
        rings = [[(x+.35*u*r, i*.168+y, -.18+.264*v*r) for u,v in outline]
                 for y,r in ((0,.78),(.034,.94),(.077,1),(.09,1),(.136,.94),(.168,.78))]
        b.panel(rings[0],0xAB926D)
        b.panel(rings[-1][::-1],0xE6C69A)
        for lo,hi,c in zip(rings,rings[1:],(0xB49670,0xC6AB83,0xA87D56,0xD8BA8F,0xE6C69A)):
            b.strip(lo+lo[:1],hi+hi[:1],[c]*len(outline))
    b.print_board(5,.72,.249,-.447,.53,.21)
    return b


def pole():
    b = StreetKit()
    lathe(b,0,0,[(0,.179,STONE),(.21,.179,STONE),(.27,.165,STONE),(.30,.135,IRON),
                 (.92,.131,TEAL),(1.16,.131,CREAM),(1.32,.131,RED),
                 (1.42,.128,CREAM),(9,.087,STONE)],10)
    for y, w in ((6.1,1.1),(8.61,1.76)):
        slat(b,0,y,0,w,.087,.13,.041,STEEL)
        for s in (-1,1):
            b.tube((0,y-.48,0),(s*w*.41,y,0),.027,STEEL)
            x = s*(.42 if y<7 else .76)
            lathe(b,x,0,[(y,.039,STEEL),(y+.09,.039,STEEL),(y+.12,.095,CREAM),
                         (y+.15,.055,CREAM),(y+.20,.08,CREAM),(y+.23,.045,CREAM)],7)
    slat(b,.19,4.24,0,.26,.72,.419,.068,TEAL)
    slat(b,.33,4.28,0,.037,.46,.355,.016,P.Peacock)
    for i in range(5):
        b.box(.352,4.17+i*.049,0,.025,.024,.272,IRON)
    for y in (3.91,4.58,5.54):
        b.tube((0,y,0),(0,y+.075,0),.137,STEEL,8)
    for x in (-.18,-.235):
        b.tube((x,4.46,0),(x,6.18,0),.028,DARK)
        for i in range(18):
            def point(j):
                return (x,5.23+.487*cos(j*tau/18),.42*sin(j*tau/18))
            b.tube(point(i),point(i+1),.028,DARK,4)
    b.tube((-.234,4.46,0),(.18,3.96,0),.028,DARK)
    slat(b,0,2.28,0,.26,.29,.55,.025,TEAL)
    for s in (-1,1):
        b.print_board(11, s*.137,2.28,0,.51,.245,side=s)
    return b


def lines():
    b = StreetKit()
    # Both anchors share the pole's local crossarm sockets. Z is stretched
    # independently, so a short span retains the same conductor thickness.
    for x,y,sag in [(-.76,8.83,.42),(.76,8.83,.54),(0,8.96,.36),
                    (-.42,6.31,.79),(.42,6.31,.68),(-.17,6.06,.99),
                    (-.21,6.06,1.12),(-.25,6.06,.84),(.05,6.06,1.29)]:
        last = None
        for i in range(13):
            t = i/12
            p = (x,y-4*t*(1-t)*sag,6*t-3)
            r = .021 if y > 6.2 else .035
            row = [(p[0]+r*cos(j*tau/4),p[1]+r*sin(j*tau/4),p[2]) for j in range(5)]
            if last:
                b.strip(last,row,[0x26242A]*4)
            last = row
    return b


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mat = bpy.data.materials.new('Paint')
    mat.use_nodes = True
    color = mat.node_tree.nodes.new('ShaderNodeVertexColor')
    color.layer_name = 'Paint'
    mat.node_tree.links.new(color.outputs[0],mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    for name, make, location in [('Bicycle',bicycle,(-3,0,0)), ('FruitCart',fruit_cart,(0,0,0)),
                                 ('BenchPot',bench,(3,0,0)), ('NoticeBin',notice_bin,(-2,3,0)),
                                 ('Builders',builders,(1,3,0)), ('Pole',pole,(-5,-1,0)),
                                 ('Lines',lines,(-5,2,0))]:
        export(name, make(), location)
        bpy.data.objects[name].asset_mark()
    other = bpy.data.objects['Pole'].copy()
    other.location = (-5,5,0)
    bpy.context.collection.objects.link(other)
    bpy.ops.object.select_all(action='DESELECT')
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                area.spaces.active.shading.color_type = 'VERTEX'
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(HERE/'Streets.blend'),compress=True)


if __name__ == '__main__':
    if '--from-blend' in sys.argv:
        from_library('Streets.blend')
    else:
        main()
