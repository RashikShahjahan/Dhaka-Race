"""Shop windows for the lobby wings and displays fitted to the Blender counters."""
import json
import struct
from math import cos, sin, tau

from palette import paint as P
from streetscape import SHUTTER, StreetKit, WOOD, IRON, delivery_crate

# Shared with LifeTypes.h. The old 4x4 boards occupy the bottom quarter of
# Shopfronts.png, followed by four rows of counter prints and eight of shop signs.
FIRST_SHOP = 420
FIRST_COUNTER = 452
BRASS = (P.Mango, 74)
LIGHT = (P.Butter, 0)
# The G37 counter inserts share these goods without passing through
# Stage.cpp's window tag conversion. Use the closing fade there too.
SHOP_LIGHT = 203
GOODS = (P.Saffron, P.Cream, P.Rose, P.Lagoon, P.Lime, P.Papaya)
# Existing Bangla atlas cells. Keep notices on the raised shutter,
# away from the shop name, service opening and neighbouring doorway.
NOTICES = {'books': 8, 'stationery': 8, 'coaching': 11, 'print': 9,
           'photo': 10, 'sari': 10, 'flowers': 10}
DELIVERIES = {'fruit': P.Mango, 'juice': P.Lime, 'grocery': P.Coral,
              'tong': None, 'dairy': None, 'bakery': None}
# Back of the display to the front of the counter. Leave the wall
# behind z=0 intact so the same inserts fit shallow office wings.
DEPTH = {'tong': .51, 'pharmacy': .47, 'sari': .55, 'cycle': .44, 'spices': .60}
REPAIRS = ('cycle', 'hardware', 'paint')


def atlas_uv(arrays):
    # Blender modules and StreetKit address cells in units of 1/4 on both
    # axes. Convert printed V only, including the original pavement posters.
    result = list(arrays)
    uv = bytearray(result[3])
    for i, (u, v) in enumerate(struct.iter_unpack('<ff', uv)):
        if u >= 0:
            struct.pack_into('<f', uv, i*8+4, v/4)
    result[3] = uv
    return result


class Window(StreetKit):
    def storage(self, trade):
        # Recess the plinth behind the front rail. All stock fits under
        # the original sill, including on the narrowest pavement kiosks.
        self.box(0,.52,-.056,2.25,.80,.09,IRON)
        self.box(0,.157,-.22,2.25,.095,.41,WOOD)
        if trade in DELIVERIES:
            for i, x in enumerate((-.713,0,.713)):
                colour = (P.Peacock, P.Chai, P.Hibiscus)[i]
                delivery_crate(self, x, .205, -.305, colour, DELIVERIES[trade])
                if i == 1 and not DELIVERIES[trade]:
                    self.box(x,.72,-.305,.56,.278,.314,P.Papaya)
                    self.box(x,.72,-.467,.096,.278,.019,P.Cream)
            return
        # Spare tubes bound together, or nested tins with enamel bands.
        if trade == 'cycle':
            for i, x in enumerate((-.76,-.66,-.56)):
                for j in range(12):
                    def point(a):
                        return (x+.31*cos(a), .553+.31*sin(a), -.20-.096*i)
                    self.tube(point(j*tau/12), point((j+1)*tau/12), .042,
                              P.Butter if j in (2,8) else P.Ink, 5)
        else:
            for i, x in enumerate((-.86,-.47)):
                for y, top, c in ((.205,.28,IRON),(.28,.59,(P.River,P.Saffron)[i]),
                                  (.59,.65,P.Butter),(.65,.702,IRON)):
                    self.tube((x,y,-.302),(x,top,-.302),.177,c,9)
        # A shallow red toolbox and a rack of spanners or brushes.
        self.box(.432,.389,-.302,1.17,.37,.376,P.Hibiscus)
        self.box(.432,.554,-.302,1.21,.071,.396,IRON)
        self.box(.432,.44,-.49,.34,.092,.029,BRASS)
        for i in range(5):
            x = -.014+.222*i
            y = .70+.041*(i%3)
            self.tube((x,.57,-.33),(x+.052,y,-.33),.024,WOOD)
            self.box(x+.052,y,-.33,.124,.09,.074,P.Mint if trade=='paint' else (0xB4C2BC,74))

    def disc(self, x, y, z, r, colour, aspect=1):
        self.panel([(x+r*cos(i*tau/12), y-r*aspect*sin(i*tau/12), z) for i in range(12)], colour)

    def shutter(self, x, width, z, bottom, top, paint):
        start = len(self.xyz)
        self.box(x, (bottom+top)/2, z, width, top-bottom, .05, (paint, SHUTTER))
        count = round((top-bottom)/.115)
        for i in range(count):
            y = top-(i+.5)*(top-bottom)/count
            self.panel([(x+a*width, y+b, z+c) for a,b,c in
                        ((-.5,0,-.045),(-.5,.036,-.026),(.5,.036,-.026),(.5,0,-.045))], (0x91A7AB,SHUTTER))
        # Wear follows the guides and the pull, even on partly raised shutters.
        # Negative U keeps the sheet and lips out of the bilingual print atlas.
        for i, (a, b, _) in enumerate(struct.iter_unpack('<3f', self.xyz[start:]), start//12):
            struct.pack_into('<2f', self.uv, i*8, -3.5+(a-x)/width, (b-bottom)/(top-bottom))
        self.box(x, bottom, z-.035, width, .075, .087, IRON)
        self.box(x, bottom+.08, z-.062, .28, .046, .055, BRASS)

    def tin(self, width):
        # Fold the roof sheet down each rib, with a rusted lip over the hatch.
        for i in range(32):
            x = width*(i/32-.5)
            rise = .048*(i%2)
            a = [(x, 2.20+rise, -.62), (x, 2.51+rise, .03)]
            b = [(x+width/32, y+.048-2*rise, z) for _,y,z in a]
            self.panel([a[0],a[1],b[1],b[0]], (0x729095 if i%2 else 0xA6B6AB,71))
            self.panel([a[0], (x,2.15,-.62), (b[0][0],2.15,-.62), b[0]], P.Chai)

        for x in (-1.62,1.62):
            self.tube((x,1.72,-.22),(x,2.19,-.59),.044,WOOD)

    def cloth(self, count, colour):
        # Shop-width valance ends at the jambs. The guide awning spans
        # the entrance and stays above the main bilingual fascia.
        for i in range(count):
            tint = colour if i%2 else P.Butter
            left, right = (3.52*(j/count-.5) for j in (i,i+1))
            self.panel([(left,2.29,-.59),(left,2.43,0),(right,2.43,0),(right,2.29,-.59)],tint)
            self.panel([(left,2.29,-.59),(right,2.29,-.59),(right,2.21,-.59),
                        ((left+right)/2,2.14,-.59),(left,2.21,-.59)],tint)

    def kettle(self):
        # Rounded body, brass lid, bent spout and handle.
        x, z = -.33, -.29
        self.box(x,1.02,z,.88,.12,.39,IRON)
        self.box(x,1.12,z,.73,.08,.31,P.Hibiscus)
        profile = ((1.16,.34), (1.24,.43), (1.42,.41), (1.53,.31), (1.59,.34), (1.63,0))
        rings = [[(x+r*cos(a*tau/12), y, z+.47*r*sin(a*tau/12)) for a in range(13)]
                 for y,r in profile]
        for a,b,tint in zip(rings,rings[1:-1],(0x88A4AD,0xB3C9CE,0xDBE2D8,BRASS)):
            self.strip(a,b,[tint]*12)
        for a,b in zip(rings[-2],rings[-2][1:]):
            self.panel([a,rings[-1][0],b],BRASS)
        self.tube((x,1.62,z),(x,1.71,z),.065,WOOD)
        for a,b in (((-.66,1.42),(-.69,1.88)), ((-.69,1.88),(.02,1.88)),
                    ((.02,1.88),(0,1.42))):
            self.tube((*a,z),(*b,z),.045,IRON)
        self.tube((.01,1.27,z),(.29,1.54,z),.098,0xB3C9CE)
        self.tube((.29,1.54,z),(.44,1.57,z),.062,BRASS)
        for i in range(3):
            y = .99+i*.136
            self.box(.78,y,-.28,.48,.056,.35,P.Butter)
            self.tube((.78,y,-.28),(.78,y+.13,-.28),.152,P.Cream,9)
        for i in range(6):
            x = -.94+i*.37
            self.box(x,2.11,-.2,.31,.30,.064,GOODS[i])
            self.disc(x,2.11,-.24,.082,P.Butter,.74)
        self.disc(.81,1.83,-.17,.16,(P.Mango,SHOP_LIGHT),1.18)
        self.box(.81,2,-.17,.22,.09,.12,WOOD)

    def dispensary(self):
        # Cool shelf strips and a projecting green cross. Alternate amber
        # bottles with pale cartons, keeping the centre of the case clear.
        for row in range(3):
            y = 1+row*.42
            self.box(0,y-.02,-.19,2.22,.05,.29,P.Peacock)
            self.box(0,y+.359,-.33,2.22,.037,.032,(P.Mint,0))
            for i in range(7):
                if i == 3:
                    continue
                x = (i-3)*.313
                if (row+i)%3:
                    self.box(x,y+.16,-.19,.263,.29,.16,P.Cream)
                    self.box(x,y+.11,-.276,.263,.07,.018,(P.Jade,P.River,P.Coral)[(i+row)%3])
                else:
                    self.tube((x,y,-.2),(x,y+.205,-.2),.098,WOOD,7)
                    self.box(x,y+.24,-.2,.13,.065,.13,P.Mint)
        self.box(0,1.58,-.369,.79,.79,.048,P.Bottle)
        for w,h in ((.66,.19),(.19,.66)):
            self.box(0,1.58,-.418,w,h,.072,(0x60FFAE,0))

    def textiles(self):
        # Hang sample lengths over a rail. Pleats run through the woven
        # border and cast a broken edge across the folded stack below.
        self.tube((-1.1,2.18,-.26),(1.1,2.18,-.26),.048,BRASS)
        for i, tint in enumerate((P.Rose,P.Peacock,P.Mango,P.Indigo)):
            x = -1.09+i*.55
            hem = (1.04,1.16,1.55,1.42)[i]
            for j in range(6):
                def edge(k,y):
                    return x+.09*k,y,-.26-.088*(k%2)
                for low, high, dye in ((hem,hem+.05,tint),(hem+.05,hem+.13,P.Butter),
                                        (hem+.13,hem+.16,tint),(hem+.16,hem+.18,P.Cream),
                                        (hem+.18,2.2,tint)):
                    self.panel([edge(j,low),edge(j,high),edge(j+1,high),edge(j+1,low)],dye)
        for i in range(4):
            self.box(.56,.998+i*.098,-.264,.95-.043*(i%3),.091,.36,GOODS[4-i])
        for x in (-.64,.64):
            self.box(x,2.28,-.32,.54,.065,.13,(P.Peach,SHOP_LIGHT))

    def wholesale(self):
        # Open loading bay. Stack strapped cartons on runners at the rear,
        # with three full jute sacks at the lip, under a single high lamp.
        for x in (-.89,0,.89):
            self.box(x,.19,-.28,.15,.15,.48,WOOD)
        self.box(0,.298,-.28,2.24,.08,.48,P.Chai)
        for i,x in enumerate((-.74,0,.74)):
            for j in range((4,3,2)[i]):
                y = .54+j*.405
                self.box(x,y,-.165,.722,.388,.196,(P.Chai,P.Papaya)[(i+j)%2])
                for dx in (-.21,.21):
                    self.box(x+dx,y,-.272,.04,.39,.017,P.Bottle)
            h = (.58,.74,.91)[i]
            rings = [[(x+r*cos(a*tau/10), .34+h*v, -.408+.40*r*sin(a*tau/10))
                      for a in range(11)] for v,r in ((0,.29),(.5,.36),(.81,.31),(.88,.32),(1,.29))]
            for a,b,c in zip(rings,rings[1:],(P.Butter,P.Papaya,P.Hibiscus,P.Butter)):
                self.strip(a,b,[c]*10)
            for a,b in zip(rings[-1],rings[-1][1:]):
                self.panel([a,(x,.51+h,-.408),b],(P.Mango,P.Hibiscus,P.Chai)[i])
        self.box(.6,2.23,-.26,.07,.28,.06,IRON)
        self.box(.6,2.1,-.26,.52,.09,.31,WOOD)
        self.box(.6,2.04,-.26,.41,.05,.22,(P.Saffron,0))

    def blade(self, cell, x, reach, colour):
        # Keep both prints inside the existing roof projection. The edge
        # stripe can still be picked out from directly across the road.
        z = -reach/2
        self.box(x,2.96,z,.067,.29,reach,colour)
        self.box(x,2.96,-reach+.015,.078,.26,.03,P.Butter)
        for face in (-1,1):
            self.print_board(cell,x+face*.036,2.96,z,reach-.052,.235,side=face)

    def goods(self, trade):
        # A 2.2-wide display between the sill and the roll-up door.
        box = self.box
        if trade == 'tong':
            self.kettle()
        elif trade == 'pharmacy':
            self.dispensary()
        elif trade == 'sari':
            self.textiles()
        elif trade == 'spices':
            self.wholesale()
        elif trade in ('juice', 'pitha', 'dairy', 'pots'):
            clay = trade in ('dairy','pots','pitha')
            for i, x in enumerate((-.73,0,.73)):
                height = (.54,.87,.68)[i]
                paint = (P.Chai, P.Saffron, P.Coral)[i] if clay else (P.Lime,P.Saffron,P.Hibiscus)[i]
                profile = ((0,.16),(.36,.31),(.68,.27),(.86,.13),(1,.17)) if clay else (
                    (0,.21),(.7,.21),(.82,.17),(.91,.2),(1,.2))
                for j,(h,r) in enumerate(profile):
                    ring = [(x+r*cos(k*tau/8),.96+h*height,-.19+.55*r*sin(k*tau/8)) for k in range(9)]
                    if j:
                        self.strip(prev,ring,[paint if j < 4 else P.Butter]*8)
                    prev = ring
                self.panel(ring[:-1][::-1], WOOD if clay else P.Cream)
                self.disc(x,.96+height*.39,-.37,.1,P.Butter)
        elif trade in ('cycle','clock','optician','radio','photo'):
            if trade == 'cycle':
                # Two hanging tyres and a caged blue work light.
                box(-.79,2.22,-.29,.52,.18,.18,IRON)
                box(-.79,2.19,-.395,.39,.1,.05,(P.Sky,0))
                for x in (-.91,-.79,-.67):
                    box(x,2.19,-.428,.021,.14,.022,IRON)
            for x in (-.53,.53):
                r = .32 if trade == 'optician' else .45
                if trade == 'radio':
                    box(x,1.48,-.17,.96,1.04,.19,WOOD)
                self.disc(x,1.5,-.28,r,P.Ink,.94 if trade=='cycle' else .65)
                self.disc(x,1.5,-.29,r*.8,P.Cream if trade=='clock' else P.Sky if trade=='optician' else IRON,.94 if trade=='cycle' else .65)
                if trade == 'cycle':
                    for i in range(5):
                        a = i*tau/10
                        self.tube((x-.36*cos(a),1.5-.338*sin(a),-.31),
                                  (x+.36*cos(a),1.5+.338*sin(a),-.31),.012,P.Cream,4)
                elif trade == 'clock':
                    for dx,dy in ((.14,.18),(-.28,.07)):
                        self.tube((x,1.5,-.31),(x+dx,1.5+dy,-.31),.027,P.Ink)
                elif trade != 'optician':
                    self.disc(x,1.5,-.3,.19,P.Peacock if trade=='photo' else P.Ink)
            if trade == 'cycle':
                for a,b in [((-.53,1.5),(-.21,1.86)), ((-.53,1.5),(-.04,1.5)),
                            ((-.04,1.5),(-.27,1.98)), ((-.04,1.5),(.34,1.88)),
                            ((-.21,1.86),(.34,1.88)), ((.53,1.5),(.25,2.05))]:
                    self.tube((*a,-.34),(*b,-.34),.031,P.Mango)
                box(-.27,1.98,-.34,.32,.068,.076,WOOD)
                box(.36,2.05,-.34,.26,.05,.06,P.Cream)
            elif trade == 'optician':
                box(0,1.58,-.3,.5,.061,.05,BRASS)
            elif trade == 'photo':
                box(0,1.5,-.12,2.18,1.03,.15,P.Indigo)
                box(-.57,2.09,-.12,.58,.19,.13,LIGHT)
        elif trade in ('flowers','nursery','electric','lanterns'):
            for i,x in enumerate((-.76,-.25,.25,.76)):
                y = 1.55+.16*(i%2)
                if trade in ('flowers','nursery'):
                    box(x,1.12,-.21,.4,.34,.22,P.Chai)
                    box(x,1.26,-.21,.46,.09,.24,P.Papaya)
                    box(x,y-.1,-.18,.047,.56,.06,P.Leaf)
                    for j in (-1,1):
                        self.panel([(x,1.41,-.23),(x+.19*j,1.57,-.23),(x+.14*j,1.41,-.23)],P.Jade)
                    if trade == 'flowers':
                        for j in range(5):
                            a = j*tau/5
                            self.disc(x+.117*cos(a),y+.089*sin(a),-.24,.111,GOODS[i],.78)
                        self.disc(x,y,-.25,.079,P.Mango,.72)
                    else:
                        for j in (-1,0,1):
                            self.disc(x+j*.12,y+.1*(not j),-.24,.127,(P.Jade,P.Leaf,P.Lime)[j+1],1.55)
                else:
                    box(x,(2.33+y)/2,-.2,.026,2.33-y,.03,IRON)
                    if trade == 'lanterns':
                        box(x,y,-.2,.37,.61,.15,P.Hibiscus)
                        box(x,y-.31,-.2,.42,.07,.21,BRASS)
                    self.disc(x,y,-.3,.15,LIGHT,1.46)
                    box(x,y+.21,-.22,.24,.11,.17,BRASS)
        elif trade in ('salon','tailor','hardware'):
            for i in range(6):
                x = -.91+.365*i
                h = .78+.16*(i%3)
                if trade == 'hardware':
                    box(x,1.54,-.18,.071,1.05,.08,WOOD)
                    box(x,1.07,-.19,.133,.28,.11,P.Hibiscus)
                    box(x,1.97,-.18,.31,.19 if i%2 else .09,.12,BRASS)
                elif trade == 'salon':
                    if i in (0,5):
                        for k in range(8):
                            box(x,1.04+.151*k,-.22,.25,.15,.14,(P.Hibiscus,P.Cream,P.River,P.Cream)[k%4])
                    elif i == 1:
                        self.disc(0,1.57,-.16,.65,BRASS)
                        self.disc(0,1.57,-.17,.58,P.Sky)
                else:
                    y = .96
                    box(x,y+h/2,-.21,.35,h,.22,GOODS[i])
                    for dy in (.08,.16):
                        box(x,y+dy,-.33,.35,.04,.025,BRASS)
        elif trade in ('coaching','print'):
            box(0,1.55,-.16,2.2,1.23,.13,WOOD)
            box(0,1.55,-.24,2.07,1.12,.035,P.Bottle if trade=='coaching' else P.Sky)
            self.print_board(11 if trade=='coaching' else 7,0,1.62,-.27,1.78,.8,.032)
            for i in range(3):
                box(.69-i*.42,1.027,-.31,.34,.12,.13,GOODS[i])
        else:
            # Two stocked shelves. Vary the silhouette and row spacing with the stock.
            columns, height = {
                'bakery': (3,.22), 'cosmetics': (6,.39),
                'books': (9,.42), 'stationery': (7,.32), 'shoes': (3,.23),
                'bags': (3,.39), 'mobile': (5,.48), 'grocery': (4,.42),
                'fruit': (5,.32), 'paint': (4,.39)
            }[trade]
            for row in range(2):
                y = .98+row*.58
                box(0,y-.035,-.16,2.24,.07,.33,WOOD)
                w = 2.2/columns
                for i in range(columns):
                    x = (i+.5)*w-1.1
                    h = height-.04*((i+row)%3)
                    colour = GOODS[(i+3*row)%len(GOODS)]
                    if trade in ('bakery','fruit'):
                        self.disc(x,y+h/2,-.23,w*.44,P.Butter if trade=='bakery' else colour,h/w)
                        continue
                    box(x,y+h/2,-.18,w*.84,h,.2,P.Ink if trade=='mobile' else colour)
                    if trade=='mobile':
                        box(x,y+h/2,-.29,w*.68,h*.78,.015,colour)
                    elif trade=='bags':
                        box(x,y+h+.045,-.16,.29,.09,.1,WOOD)
                    elif trade=='shoes':
                        box(x-.19,y+h+.05,-.17,.24,.14,.15,colour)
                    elif trade=='cosmetics':
                        box(x,y+h+.045,-.16,.16,.09,.1,BRASS)
                    else:
                        box(x,y+h*.68,-.29,w*.78,.07,.012,P.Cream)


def shop(index, trade, colour):
    k = Window()
    box = k.box
    # Side counter, recessed display and a partly shuttered service hatch.
    side = 1 if index % 2 else -1
    trim = (P.Butter, P.Mint, P.Peach, P.Sky)[index%4]
    box(0,1.73,.41,3.46,3.26,.84,colour)
    box(0,1.34,-.023,3.31,2.18,.035,P.Ink)
    storage = trade in DELIVERIES or trade in REPAIRS
    depth = DEPTH.get(trade)
    for x in (-1.68,1.68,side*.68):
        if trade in DEPTH:
            box(x,.48,-.16,.11,.81,.31,trim)
            box(x,1.665,-depth/2,.11,1.56,depth,trim)
        else:
            box(x,1.26,-.16,.11,2.37,.31,trim)
    if storage:
        kit = Window()
        kit.storage(trade)
        k.module(kit.arrays(),-side*.5)
    elif trade != 'spices':
        box(-side*.5,.55,-.17,2.25,.77,.33,WOOD)
        box(-side*.5,.56,-.35,2.03,.49,.04,colour)
    if trade not in DEPTH:
        box(-side*.5,.92,-.22,2.32,.08,.41,trim)
    elif trade != 'spices':
        box(-side*.5,.925,-(depth+.015)/2,2.24,.07,depth-.015,trim)
    goods = Window()
    goods.goods(trade)
    k.module(goods.arrays(),-side*.5)
    bottom = (.32,.61,1.06,1.38)[(index//2)%4]
    k.shutter(side*1.18,.88,-.15,bottom,2.36,0x516472)
    if trade in NOTICES:
        y = 2.09 if trade == 'sari' else 1.95
        k.print_board(NOTICES[trade],side*1.15,y,-.238,.77,.37,side*.068)
    k.print_board(31 if trade in ('pharmacy','optician') else 30,
                  side*1.19,1.64 if trade in NOTICES and bottom < 1.38 else 1.72,
                  -.252,.72,.324,-side*.07)
    tin = trade in ('tong','pitha','juice','cycle','spices','pots')
    fabric = trade in ('bakery','flowers','nursery','sari','bags','fruit','tailor','dairy')
    # Recess the fascia above the tin. Service shops have a flush lightbox.
    z = -.13 if tin else -.25 if fabric else -.35
    blade = trade in ('cycle','pharmacy','sari')
    width = 3.27 if blade else 3.51
    if blade:
        # Set the sign back so there is room to read both sides.
        z = -.085
        k.blade(32+index,side*1.69,.49 if trade == 'pharmacy' else .58,colour)
    box(0,2.91,z/2,width,1.06,-z,WOOD if tin else trim)
    if tin and trade in DEPTH:
        # Leave the lower strokes clear of the corrugated roof crest.
        k.print_board(32+index,0,3,z-.01,width-.08,.83)
    else:
        k.print_board(32+index,0,2.91,z-.01,width-.08,1)
    if tin:
        k.tin(3.55)
        if not storage and trade != 'spices':
            for i in range(8):
                box(-side*.5+(i-3.5)*.272,.56,-.376,.24,.49,.052,WOOD if i%2 else P.Chai)
            for y in (.33,.79):
                box(-side*.5,y,-.41,2.22,.051,.047,BRASS)
    elif fabric:
        k.cloth(7 if index%2 else 9, colour)
        if storage:
            return k
        for i in (-1,0,1):
            x = -side*.5+.62*i
            k.panel([(x-.24,.56,-.379),(x,.73,-.379),(x+.24,.56,-.379),(x,.39,-.379)],trim)
            k.disc(x,.56,-.39,.09,colour,.66)
    else:
        box(0,2.36,-.24,3.53,.09,.54,colour)
        if trade != 'pharmacy':
            box(0,2.30,-.36,2.75,.041,.06,LIGHT)
        if not storage:
            for y in (.41,.69):
                box(-side*.5,y,-.38,1.85,.028,.023,trim)
    return k


def counters(model):
    # Fit the paired inserts to architecture.ground and facades.retail.
    # Clear the opening between the counters and the props at y >= 1.
    k = Window()
    old = model <= 4
    z = -8.24 if old else -7.48
    for i,x in enumerate((-4.74,4.46)):
        side = i*2-1
        k.box(x,.58,z-.23,2.1,.59,.06,BRASS)
        k.print_board(16+(model-1)*2+i,x,.58,z-.27,2.02,.54)
        # A shutter on the outer jamb leaves room for the original jars,
        # jewellery stands, flower pots and the tea handoff.
        edge = x+side*1.49
        bottom = 1.12+.17*((model+i)%4)
        k.shutter(edge,.74,z+.3,bottom,2.16,0x495663)
        k.print_board(8+(model+i)%4,edge,1.92,z+.23,.66,.33,side*.07)
    return k


def shops(path):
    trades = json.loads(path.read_text())
    if len(trades) != FIRST_COUNTER-FIRST_SHOP or len({t[0] for t in trades}) != len(trades):
        raise ValueError('Expected 32 distinct shop windows')
    for i,(trade,_,_,colour) in enumerate(trades):
        yield FIRST_SHOP+i, trade, shop(i,trade,int(colour,16)).arrays()
    for model in range(1,8):
        yield FIRST_COUNTER+model-1, f'counters_{model}', counters(model).arrays()
