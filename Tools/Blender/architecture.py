"""Author interchangeable Dhaka building parts. X across, +Y up, -Z towards street."""
from math import cos, sin, pi
import struct

from buildings import FAMILIES, GROUND
from facades import Facade, lobby, loading_bay, retail
from palette import paint as P
from streetscape import StreetKit, STONE, IRON

CREAM, STEEL, BRASS = 0xF6E5BE, (0x35464B, 71), (0xD89C51, 74)


class Kit(StreetKit):
    lod = 2

    def panel(self, points, finish):
        start = len(self.uv)
        super().panel(points, finish)
        for i in range(start, len(self.uv), 8):
            struct.pack_into('<f', self.uv, i, self.lod-4)

    def face(self, x, y, z, w, h, paint, atlas=None):
        self.panel([(x+i*w/2, y+j*h/2, z) for i,j in
                    ((-1,-1), (-1,1), (1,1), (1,-1))], paint)
        if atlas:
            l,b,r,t = atlas
            struct.pack_into('<8f', self.uv, len(self.uv)-32, l,b,l,t,r,t,r,b)

    def ledge(self, x, y, z, w, h, d, paint, radius):
        """Round the two exposed corners in plan. Keep the wall seam square."""
        r = min(radius, d*.95, w*.45)
        edge = [(-w/2, d/2)]
        for side in (-1, 1):
            for i in range(4):
                angle = pi+(i+(3 if side>0 else 0))*pi/6
                edge.append((side*(w/2-r)+r*cos(angle), -d/2+r+r*sin(angle)))
        edge.append((w/2, d/2))
        bottom, top = [[(x+a, y+b, z+c) for a,c in edge] for b in (-h/2,h/2)]
        self.panel(bottom, paint)
        self.panel(top[::-1], paint)
        self.strip(bottom+bottom[:1], top+top[:1], [paint]*len(edge))

    def sign(self, left, right, lo, hi, z, back, atlas):
        # The gold bevel stays outside the print. Clip only the background
        # at the corners, without stretching the Bangla lettering.
        def rim(depth, margin):
            points = []
            for a,b,start in ((left+.13,lo+.13,3), (left+.13,hi-.13,2),
                              (right-.13,hi-.13,1), (right-.13,lo+.13,0)):
                for i in range(4):
                    t = (start-i/3)*pi/2
                    points.append((a+(.13+margin)*cos(t), b+(.13+margin)*sin(t), depth))
            return points
        face, lip, rear = rim(z-.014,0), rim(z,.04), rim(back,.04)
        self.strip(face+face[:1],lip+lip[:1],[(P.Mango,74)]*len(face))
        self.strip(lip+lip[:1],rear+rear[:1], [STEEL]*len(face))
        start = len(self.uv)
        self.panel(face,0xffffff)
        u0,v0,u1,v1 = atlas
        for i,(x,y,_) in enumerate(face):
            struct.pack_into('<ff',self.uv,start+8*i,
                             u0+(u1-u0)*(x-left)/(right-left), v0+(v1-v0)*(y-lo)/(hi-lo))

    def grille(self, x, y, z, width, height, count):
        # Folded flat bars form linked diamonds between the uprights.
        step = width/count
        for i in range(count+1):
            a = x-width/2+i*step
            self.box(a,y,z,.05,height,.05,STEEL)
            if i == count:
                break
            def loop(inset):
                return [(a+step/2+dx*(step/2-inset), y+dy*(height/2-inset), z-.026)
                        for dx,dy in ((-1,0),(0,1),(1,0),(0,-1),(-1,0))]
            self.strip(loop(.065),loop(0),[BRASS]*4)

    def railing(self, width, z, color):
        self.box(0, .71, z, width, .1, .11, color)
        self.ledge(0, 1.19, z, width, .11, .18, color, .12)
        self.box(0, .43, z, width, .5, .16, color)
        self.lod = 0
        self.grille(0,.95,z,width-.08,.41,6)

    def arch(self, w, y, rise, trim):
        # Extruded elliptical archivolt and keystone.
        def ring(r, z):
            return [(r*w*cos(pi*i/12), y+r*rise*sin(pi*i/12), z) for i in range(13)]
        for a,b in ((ring(1,-.58),ring(.85,-.58)), (ring(.85,-.58),ring(.85,0)),
                    (ring(1,0),ring(1,-.58))):
            self.strip(a,b,[trim]*12)
        self.box(0, y+rise-.045, -.41, .22, .26, .52, CREAM)


def bay(style):
    k = Kit()
    box = k.box
    side = style in ('Return','Curtain','Clerestory')
    wall, accent = (0xC8B79D, 0x6E665B) if side else FAMILIES[style][2:4]
    glazed = style in ('Commercial','Fin','Curtain')
    factory = style in ('Works','Clerestory')
    brick = style in ('Garden','Frame') or factory
    finish = (wall,76 if brick else 72)
    glass = (0x507786 if glazed else 0x385864,78)
    if side and not factory:
        finish = (0x3C555F if glazed else wall,72)
    w,h,y = (3.56,2.72,1.69) if glazed else (2.94,1.41,1.92) if factory else (2.04,1.76,1.63)
    if style in ('Garden','Terrace','Wharf','Gallery'):
        w,h,y = 2.6,2.46,1.48
    # Four independently tiled elevations. The wide outer wall fills the
    # seams, the opening sits in a deep frame, and sills catch shadows.
    k.face(0,1.69,0,3.75,3.02,finish)
    k.face(0,y,-.024,w,h,glass)
    k.lod = 1
    for s in (-1,1):
        box(s*(w+.1)/2,y,-.073,.1,h+.18,.17,STEEL if glazed else accent)
    if side:
        box(0,y-h/2,-.11,w+.3,.115,.31,accent)
    else:
        k.ledge(0,y-h/2,-.11,w+.3,.115,.31,accent,.18)
    box(0,y+h/2,-.075,w+.24,.1,.19,accent)
    k.lod = 0
    box(0,y,-.067,.067,h,.108,STEEL)
    box(0,y+h*.23,-.071,w,.063,.115,STEEL)
    if side and not factory:
        if not glazed:
            box(0,2.65,-.16,2.53,.1,.39,STONE)
        return k
    k.lod = 1
    if style in ('Gallery','Arcade'):
        for s in (-1,1):
            x = s*1.55
            box(x,1.69,-.24,.32,3.02,.62,accent if style=='Gallery' else finish)
            for j in range(3):
                box(x,2.13+j*.086,-.28,.44+.08*j,.08,.71+j*.06,CREAM)
        k.arch(1.53,2.28,.79,accent if style=='Arcade' else CREAM)
        if style=='Gallery':
            k.ledge(0,.23,-.5,3.74,.16,1.07,accent,.29)
            k.railing(3.69,-.94,accent)
            for i in range(5):
                box((i-2)*.68,.43,-1.03,.52,.31,.05,BRASS)
        else:
            for s in (-1,1):
                box(s*.58,1.55,-.11,.08,1.73,.18,CREAM)
            k.ledge(0,.51,-.18,2.78,.31,.45,accent,.24)
    elif style == 'Courtyard':
        k.ledge(0,2.72,-.33,3.25,.16,.76,accent,.36)
        k.ledge(0,.61,-.14,2.47,.23,.43,CREAM,.21)
        k.lod = 0
        k.grille(0,1.35,-.22,2.06,.62,4)
        for i in range(-2,3):
            box(i*.515,2.08,-.22,.05,.84,.05,STEEL)
            box(i*.515,.87,-.22,.05,.34,.05,STEEL)
        for y in (1.04,1.66,2.08):
            box(0,y,-.22,2.22,.044,.05,STEEL)
        box(-1.65,1.69,-.09,.119,3.02,.18,accent)
    elif style == 'Commercial':
        for y in (.35,2.97):
            box(0,y,-.24,3.74,.31,.51,accent)
            box(0,y,-.505,3.74,.072,.04,CREAM)
        box(-1.7,1.69,-.26,.21,3.02,.54,finish)
    elif style == 'Fin':
        for x in (-1.55,.29):
            box(x,1.69,-.35,.14,3.02,.8,(accent,74))
            box(x+.095,1.69,-.72,.12,3.02,.085,CREAM)
        box(0,3.08,-.17,3.74,.24,.37,finish)
    elif style in ('Terrace','Garden','Wharf'):
        k.ledge(0,.24,-.63,3.75,.2,1.29,finish,.37)
        if style == 'Terrace':
            box(0,.78,-1.14,3.73,.86,.075,(0x779A9B,78))
            box(0,1.24,-1.14,3.73,.072,.105,STEEL)
            for x in (-1.56,-1.39,-1.22):
                box(x,1.76,-.53,.079,2.88,1.11,accent)
        elif style == 'Garden':
            box(-1.53,1.73,-.56,.55,2.94,1.19,finish)
            box(.25,.59,-1,3.16,.52,.46,accent)
            k.ledge(.25,.91,-1,3.13,.14,.59,CREAM,.25)
            k.lod = 0
            for i in range(19):
                x = -1.12+i*.15
                k.panel([(x-.14,.95,-1.23),(x+.21*sin(i*4),1.43+.23*cos(i*5),-1.31),
                         (x+.17,.94,-1.22)],(0x426535,0x65813E,0x89944A)[i%3])
            for i in range(6):
                box(1.59,1.23+i*.325,-.9,.51,.18,.58,finish)
        else:
            for x in (-1.68,1.68):
                box(x,1.75,-.98,.15,2.9,.17,accent)
            for i in range(9):
                k.panel([(x,y,z) for x,y,z in
                         [(-1.875+i*3.75/9,3.16,0),(-1.875+i*3.75/9,2.66,-1.38),
                          (-1.875+(i+1)*3.75/9,2.66,-1.38),(-1.875+(i+1)*3.75/9,3.16,0)]],
                        accent if i%2 else CREAM)
            k.railing(3.6,-1.12,accent)
    elif style == 'Frame':
        box(-1.62,1.69,-.28,.46,3.02,.73,STONE)
        box(0,2.99,-.24,3.75,.42,.69,STONE)
        box(0,.48,-.25,3.73,.56,.54,finish)
        k.ledge(0,.85,-.36,3.74,.12,.82,STONE,.32)
        k.lod = 0
        for i in range(4):
            box(1.43,1.25+i*.31,-.14,.54,.13,.32,accent)
    elif factory:
        box(-1.69,1.69,-.12,.25,3.02,.36,STONE)
        box(0,2.77,-.25,3.37,.17,.56,STEEL)
        k.lod = 0
        for i in (-2,-1,1,2):
            box(i*.49,y,-.062,.045,h,.08,STEEL)
        for i in range(3):
            box(0,.5+i*.17,-.056,2.64,.11,.16,accent)
    return k


def slab():
    k = Kit()
    k.box(0,.09,0,15.12,.18,15.12,STONE)
    return k


def roof(style):
    k = Kit()
    box = k.box
    wall, accent = FAMILIES[style][2:4]
    box(0,.11,0,15.14,.22,15.14,STONE)
    if style == 'Works':
        # Three north-light sawteeth with glazed vertical monitors.
        for i in range(3):
            z = -7.5+i*5
            k.panel([(-7.5,.22,z),(-7.5,2.66,z+5),(7.5,2.66,z+5),(7.5,.22,z)],accent)
            k.face(0,1.44,z+5,15,2.44,(0x537884,78))
            for x in (-7.5,7.5):
                k.panel([(x,.22,z),(x,2.66,z+5),(x,.22,z+5)],(wall,76))
            k.lod = 1
            for j in range(19):
                x = j*.8-7.2
                k.tube((x,.24,z),(x,2.68,z+5),.038,STEEL,4)
            k.lod = 2
        return k
    for s in (-1,1):
        box(s*7.31,.55,0,.28,.74,14.95,wall)
        box(0,.55,s*7.31,14.33,.74,.28,wall)
    k.ledge(0,.94,-7.31,15,.14,.55,accent,.27)
    if style=='Frame':
        return k
    modern = style in ('Fin','Commercial','Terrace')
    x = -2.7 if modern else 2.85
    box(x,1.35,2.83,5.4,2.32,4.64,wall)
    k.ledge(x,2.58,2.83,5.85,.23,5.16,accent,.46)
    k.lod = 1
    box(x-1,1.22,.48,1.41,2,.15,STEEL)
    for i in range(5):
        box(x+1,1.3+i*.19,.42,1.47,.107,.22,accent)
    if style == 'Commercial':
        # Mechanical penthouse with a screened cooling plant.
        box(3,1.08,-2.4,5.93,1.76,4.26,STEEL)
        for i in range(7):
            box(3,.41+i*.23,-4.57,6.12,.09,.23,wall)
        for x in (1.5,4.5):
            k.tube((x,1.91,-2.4),(x,2.16,-2.4),1.13,accent,12)
            k.tube((x,2.15,-2.4),(x,2.18,-2.4),.94,IRON,12)
    elif modern or style=='Garden':
        for i in (-1,1):
            for j in (-1,1):
                box(3+i*2.64,1.45,-2+j*2.25,.18,2.58,.18,accent)
        for i in range(10):
            box(3,2.79,-4.57+i*.57,5.88,.21,.19,accent)
        if style == 'Garden':
            for i in range(3):
                box(-4.7+i*3,.53,-5.33,2.71,.68,1.42,accent)
                for j in range(9):
                    box(-5.83+i*3+j*.28,1,-5.33,.32,.31+.63*sin(j*4)**2,.92,0x577746)
    elif style in ('Gallery','Arcade'):
        for i in (-1,0,1):
            box(5*i,1.33,-7.19,2.31,.69,.48,wall)
            box(5*i,1.72,-7.19,2.49,.14,.61,accent)
            for j in (-1,0,1):
                box(5*i+j*.52,1.34,-7.45,.31,.44,.09,CREAM)
    elif style == 'Wharf':
        for s in (-1,1):
            k.panel([(x,y,z) for x,y,z in ((-.4,2.49,2.83+s*2.8),(-.4,3.66,2.83),
                                            (6.1,3.66,2.83),(6.1,2.49,2.83+s*2.8))],accent)
    return k


def ground(name):
    style, variant = name.split('_')
    v = int(variant)
    front, height = GROUND[style]
    old, mill = style == 'old', style == 'mill'
    k = Kit()
    box = k.box
    # Shop pictures and lettering use the existing bilingual atlas. Build
    # new returns, entrance recesses, sign cases, counters and structural deck.
    modern = style in ('office','luxury')
    trim = (0x425864 if modern else 0x743F34 if mill else (0x426354,0x974932,0x59616A,0x82403B)[v])
    box(0,height/2,(7.5+front+.04)/2,14.56,height,7.46-front,STONE)
    for s in (-1,1):
        # Return the front trim around the corner. Recess windows and
        # ventilation grilles inside the 15-unit street frontage.
        box(s*7.39,height-.12,.3,.22,.24,14.4,trim)
        box(s*7.39,.22,.3,.22,.44,14.4,trim)
        k.lod = 1
        for z in (-6.54,-2.59,1.36,6.95):
            box(s*7.38,height/2,z,.19,height-.47,.26,STONE)
        for z in (-4.56,-.61):
            h = height-1.2 if modern else 1.47
            y = height*.5 if modern else height-1.31
            box(s*7.31,y,z,.08,h,3.18,STEEL)
            box(s*7.36,y,z,.045,h-.17,2.99,(0x517181,78))
            box(s*7.39,y-h/2,z,.21,.14,3.43,trim)
            k.lod = 0
            for j in (-1,0,1):
                box(s*7.41,y,z+j*.75,.08,h,.058,trim)
            for j in range(1 if modern else 4):
                box(s*7.425,y+.32-j*.26,z,.07,.054,3.04,STEEL)
            k.lod = 1
        box(s*7.36,height/2,5.87,.15,height-.28,.15,STEEL)
        k.lod = 0
        for y in (.62,1.68,2.82):
            box(s*7.38,y,5.87,.21,.08,.29,CREAM)
        k.lod = 2
    k.face(0,height/2,front,14.88,height,0xffffff,
           (.003,.53,.997,.408) if old else (.003,.747,.997,.472))
    top = 5.45 if mill else height
    if mill:
        box(0,4.825,0,15,1.25,15,(0x9D523F,76))
    elif front > -7.5:
        box(0,height-.1,(front-7.5)/2,15,.2,7.5+front+.12,STONE)
    if old:
        split = (2.48,2.1,1.72,2.54)[v]
        signs = [(-7.36,split-.08,2.61,3.55,-8.565,.003,.681),
                 (split+.08,7.36,2.61,3.55,-8.565,.687,.997)]
    else:
        w = 3.405 if mill else 7.335 if style=='suburb' else 3.075
        signs = [(-w,w,top-1.23,top-.14,-7.65,.003,.997)]
    for a,b,lo,hi,z,u,v1 in signs:
        k.sign(a,b,lo,hi,z,front,(u,.932,v1,.865) if old else (u,.903,v1,.753))
    for s in (-1,1):
        box(s*7.27,height/2,front-.12,.34,height,.46,STONE)
    box(0,.11,front-.36,14.92,.22,.88,STONE)
    k.lod = 1
    fittings = Facade()
    if style in ('luxury','office'):
        lobby(fittings,style,v,front,height)
        for i in (-1,1):
            box(i*1.2,1.34,front-.12,.08,2.28,.23,STEEL)
            box(i*.14,1.19,front-.27,.047,.74,.091,BRASS)
    elif mill:
        loading_bay(fittings,v,front)
    else:
        trim = (0xA83F31,0x226458,0x324E7B,0x954527)[v]
        counter = -8.24 if old else -7.48
        for x in (-4.74,4.46):
            box(x,.58,counter+.15,4.05,.81,.62,trim)
            k.ledge(x,.955,counter+.05,4.32,.09,.83,STONE,.27)
        retail(fittings,old,v)
        edge = (-8.95,-8.70,-8.97,-8.83)[v] if old else -7.51
        if not old or v!=2:
            end = split if old else 7.43
            for i in range(24):
                a,b = (-7.43+(end+7.43)*j/24 for j in (i,i+1))
                k.panel([(a,2.55,front),(a,2.09,edge),(b,2.09,edge),(b,2.55,front)],
                        trim if i%2 else CREAM)
            if old and v==1:
                k.panel([(end,2.55,front),(end,2.09,-8.62),(7.4,2.09,-8.62),(7.4,2.55,front)],trim)
    fittings.uv = bytearray(struct.pack('<2f',-4,0)*(len(fittings.xyz)//12))
    k.module(fittings.arrays())
    return k
