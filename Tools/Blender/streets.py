"""Build the curbside library. The game uses +Y up, with signs facing -Z."""
import sys
from math import sin, cos, tau
from random import Random
import bpy
from export import HERE, export, from_library
from market import lathe, flower
from streetscape import StreetKit, IRON, WOOD, STONE

TEAL, JADE, RED = 0x145960, 0x178261, 0xBD402D
CREAM, GOLD, DARK = 0xFFEABA, 0xF4B439, 0x212325
STEEL, CHROME = (0x50585C, 71), (0xADB9B9, 71)


def wheel(b, x, z, r):
    # A continuous revolved tyre and rim with alternating spokes.
    def ring(a):
        return [(x+r*k*cos(a), r+r*k*sin(a), z+r*d) for k, d in
                ((.82, .05), (.88, .05), (.94, .085), (1, .047), (1, -.047),
                 (.94, -.085), (.88, -.05), (.82, -.05), (.82, .05))]
    for i in range(24):
        t = tau*i/24
        b.strip(ring(t), ring(t+tau/24), [CHROME, DARK, DARK, DARK, DARK, DARK, CHROME, STEEL])
        if i%3:
            b.tube((x, r, z+(-1)**i*.032), ring(t)[0], .0035, CHROME, 3)
    b.tube((x, r, z-.065), (x, r, z+.065), .029, STEEL, 8)


def bicycle():
    b = StreetKit()
    for x in (-.57, .57):
        wheel(b, x, 0, .345)
    crank, seat, head = (-.12, .305, 0), (-.27, .885, 0), (.435, .89, 0)
    for a, end in ((crank, seat), (crank, head), (seat, head), (head, (.49, .65, 0))):
        b.tube(a, end, .021, TEAL, 8)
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
    lathe(b, -.29, 0, [(.93,.065,DARK), (.969,.124,DARK), (.99,.11,WOOD)], 10)
    b.tube(head, (.4, 1.05, 0), .019, CHROME)
    b.tube(crank, (-.24, 0, -.20), .012, STEEL)
    for i in range(5):
        b.box(-.725+i*.079, .783, 0, .022, .018, .18, CHROME)
    # Open wire basket with curled lip and handlebar stays.
    b.box(.61, .79, 0, .273, .021, .32, WOOD)
    for s in (-1, 1):
        b.tube(head, (.47, .99, s*.135), .011, STEEL)
        for i in range(6):
            t = i/5-.5
            b.tube((.61+t*.27, .79, s*.16), (.61+t*.32, 1, s*.19), .006, WOOD)
            b.tube((.61+s*.135, .79, t*.32), (.61+s*.16, 1, t*.38), .006, WOOD)
        for y, w, d in ((.894,.148,.175), (1,.16,.19)):
            b.box(.61, y, s*d, 2*w, .016, .016, WOOD)
            b.box(.61+s*w, y, 0, .016, .016, 2*d, WOOD)
    return b


def fruit_cart():
    b = StreetKit()
    for s in (-1, 1):
        wheel(b, -.12, s*.48, .34)
        b.tube((-.12,.34,s*.48), (-.12,.69,s*.37), .035, TEAL)
        b.tube((.68,.04,s*.32), (.68,.72,s*.32), .039, WOOD)
        b.tube((-.88,.7,s*.32), (1.32,.7,s*.32), .039, WOOD)
    b.box(0, .74, 0, 1.94, .15, .92, JADE)
    b.box(0, .94, .455, 1.96, .26, .04, TEAL)
    b.box(0, .865, -.47, 1.96, .13, .04, RED)
    # Raked display tray. Each row climbs 52 mm over a 178 mm run.
    b.panel([(-.94,.816,-.405), (-.94,1.063,.44),
             (.94,1.063,.44), (.94,.816,-.405)], WOOD)
    for x in (-.96, -.32, .32, .96):
        b.box(x, .935, 0, .038, .28, .93, WOOD)
    for x in (-.77, .77):
        flower(b, x, .78, -.50, .094, 8, CREAM, .013)
    b.print_board(1, 0, .79, -.505, 1.11, .39)
    rng = Random(28)
    for j, color in enumerate((0xEE9832, 0x8DA839, 0xCB4531)):
        for row in range(4):
            for col in range(3):
                x = (j-1)*.64+(col-1)*.183+rng.uniform(-.014,.014)
                z = -.295+.178*row
                y = .954+.052*row+rng.uniform(-.005,.005)
                lathe(b, x, z, [(y-.1,.043,color), (y-.035,.099,color),
                                 (y+.035,.09,color), (y+.076,.037,color)], 7)
                if not col:
                    b.panel([(x,y+.072,z), (x+.105,y+.107,z), (x+.06,y+.105,z-.071)], JADE)
    # Twelve stitched canvas panels with a hanging scalloped skirt.
    b.tube((0,.76,.13), (0,2.48,.13), .034, STEEL, 8)
    b.tube((0,2.454,.13), (0,2.48,.13), .061, GOLD, 12)
    def rib(a):
        return [(r*1.16*cos(a), y, .13+r*.64*sin(a))
                for r, y in ((.035,2.47),(.58,2.31),(1,2.015))]
    for i in range(12):
        a, end = i*tau/12, (i+1)*tau/12
        color = (RED, CREAM, GOLD, JADE)[i%4]
        p, q = rib(a), rib(end)
        b.strip(p, q, [color]*2)
        b.tube(p[1], p[2], .012, CREAM)
        x,y,z = p[2]
        u,_,v = q[2]
        b.panel([p[2], q[2], (u,y-.09,v), ((x+u)/2,y-.156,(z+v)/2), (x,y-.09,z)],color)
    return b


def bench():
    b = StreetKit()
    for x in (-.78,.78):
        for s in (-1,1):
            b.tube((x, .04, s*.275), (x,.435,s*.188), .035, TEAL, 8)
            b.box(x,.026,s*.275,.156,.052,.115,STEEL)
        b.tube((x,.4,-.275),(x,.4,.246),.041,TEAL)
        b.tube((x,.37,.193),(x,.965,.313),.034,TEAL)
        b.tube((x,.4,-.209),(x,.626,-.209),.027,TEAL)
        b.tube((x,.626,-.209),(x,.626,.247),.027,TEAL)
    for i in range(5):
        b.box(0,.45,(i-2)*.106,1.94,.057,.092,0xAA6030 if i%2 else WOOD)
    for i in range(3):
        b.box(0,.617+i*.144,.20+i*.03,1.94,.116,.056,WOOD if i%2 else 0xB36B38)
        for x in (-.78,.78):
            b.tube((x,.617+i*.144,.16+i*.03),(x,.617+i*.144,.18+i*.03),.014,CHROME)
    # A terracotta pot with folded leaves.
    lathe(b,1.34,0,[(0,.18,WOOD),(.39,.26,0xB55333),(.415,.29,0xD57D51),
                    (.48,.29,0xCE7446),(.48,.24,0xF19964),(.45,.235,0x422821)],12)
    for i in range(19):
        a = 2.4*i
        h, r = .84+.36*sin(i*.44), .33+.11*cos(i)
        p = (1.34,.45,0)
        m = (1.34+r*.5*cos(a),.5*(h+.52),r*.5*sin(a))
        tip = (1.34+r*cos(a),h,r*sin(a))
        for s in (-1,1):
            b.panel([p,(m[0]+s*.087*sin(a),m[1]-.05,m[2]-s*.087*cos(a)),tip,m],
                    (0x276246,0x5F8A37,0x8FAB4D)[(i+s)%3])
    return b


def notice_bin():
    b = StreetKit()
    for x in (-.78,.28):
        b.tube((x,0,0),(x,1.88,0),.035,TEAL)
    b.box(-.25,1.16,0,1.21,1.51,.08,TEAL)
    for i in range(3):
        b.print_board(8+i,-.25, .71+.457*i,-.049-.006*i,1.09,.424,.029*cos(i*3))
        b.print_board(9+i,-.25, .71+.457*i,.05,-.99,.419)
    b.box(-.25,1.956,0,1.32,.084,.38,RED)
    lathe(b,.69,0,[(0,.211,DARK),(.08,.244,STEEL),(.73,.268,JADE),(.77,.28,CREAM),
                  (.89,.28,TEAL),(.922,.236,TEAL),(.92,.187,CHROME),(.82,.168,DARK)],14)
    for i in range(14):
        a = tau*i/14
        b.tube((.69+.244*cos(a),.094,.244*sin(a)),(.69+.268*cos(a),.69,.268*sin(a)),.012,TEAL)
    return b


def builders():
    b = StreetKit()
    for row in range(6):
        for i in range(5-row//2):
            b.box(-.97+i*.247+row%2*.083,.058+row*.119,-.192,.237,.111,.43,
                  (0xAD5334,0xCE6C3F,0x993D27)[(i+2*row)%3])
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
    lathe(b,0,0,[(0,.179,STONE),(.27,.176,STONE),(.30,.135,IRON),
                 (1.24,.131,0xAE4B2C),(1.42,.128,CREAM),(9,.087,STONE)],10)
    for y, w in ((6.1,1.1),(8.61,1.76)):
        b.box(0,y,0,w,.087,.13,STEEL)
        for s in (-1,1):
            b.tube((0,y-.48,0),(s*w*.41,y,0),.027,STEEL)
            x = s*(.42 if y<7 else .76)
            lathe(b,x,0,[(y,.039,STEEL),(y+.09,.039,STEEL),(y+.12,.095,CREAM),
                         (y+.15,.055,CREAM),(y+.20,.08,CREAM),(y+.23,.045,CREAM)],7)
    b.box(.19,4.24,0,.26,.72,.419,0x475152)
    b.box(.33,4.28,0,.037,.46,.355,0x747E74)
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
    b.box(0,2.28,0,.26,.29,.55,WOOD)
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
