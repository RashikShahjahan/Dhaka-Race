"""Shop houses for reviewed street links in the historic core."""
import random
import struct

from entrances import street_groups
from facades import Facade, display_stand
from palette import paint as P
from shopfronts import Window
from streetscape import CONCRETE, GRILLE, WOOD, StreetKit

STYLES = ('shutter', 'fold', 'approach', 'corner')
FIRST = 624
CODE = 13  # DHK6 follows the twelve oriented apartment entrances.
SHADE = 0x302538


def plan(sites, plans, rule, graph):
    links = {tuple(sorted((tuple(row[:2]), tuple(row[2:])))) for row in rule['marketLinks']}
    pending = {key for key, edit in rule.get('lots', {}).items() if 'market' in edit}
    records = []
    used = set()
    for (name, start, end, side, road), lots in sorted(street_groups(sites, rule, graph).items()):
        if (start, end) not in links:
            continue
        # Respect cross streets and the original trading face. Alternate
        # along each pavement, starting on opposite beats across the lane.
        index = int(side > 0)
        for t, lot, i, model, turn, edit in sorted(lots):
            if model > 4 or turn or plans[i+1] == 40:
                continue
            if 'market' in edit:
                style, reason = edit['market'], 'lot override'
                pending.remove(lot)
            elif road >= 2:
                style, reason = 'approach', 'wide road'
            else:
                style, reason = STYLES[index % 2], 'lane side'
            index += 1
            plans[i] |= (CODE + STYLES.index(style)) << 3
            used.add((start, end))
            records.append(dict(lot=lot, street=name, start=start, end=end, side=side,
                                metres=round(t, 2), frontage=style, reason=reason))
    if pending or links - used:
        raise ValueError(f'No eligible market face for {sorted(pending)} on {sorted(links-used)}')
    return records


def folding_gate(k, centre, width, finish):
    # Linked diamonds cross the pleated steel sheets. The pull sits
    # between the two leaves, a little in front of the sliding track.
    for i in range(10):
        a = centre + width*(i/10-.5)
        b = a + width/10
        near, far = (-7.23, -7.04) if i % 2 else (-7.04, -7.23)
        k.panel([(a,.16,near), (a,2.55,near), (b,2.55,far), (b,.16,far)], finish)
        k.box(a, 1.35, -7.25, .044, 2.4, .07, WOOD)
        for y in (.38, 1.33):
            for left, right in ((a,b), (b,a)):
                k.panel([(left, y, -7.30), (left, y+.12, -7.30),
                         (right, y+.96, -7.30), (right, y+.84, -7.30)], P.Papaya)
    for sign in (-1, 1):
        k.box(centre+sign*.105, 1.12, -7.37, .065, .51, .13, P.Mango)


def canopy(k, x, width, colour, drop):
    # A pitched valance and two brackets, all contained by the lot.
    for i in range(9):
        a = x + width*(i/9-.5)
        b = a + width/9
        tint = P.Butter if i % 3 == 1 else colour
        k.panel([(a, drop, -7.47), (a, 2.84, -5.8),
                 (b, 2.84, -5.8), (b, drop, -7.47)], tint)
        k.box((a+b)/2, drop-.083, -7.46, width/9, .17, .048, tint)
    for sign in (-1, 1):
        a = x+sign*(width/2-.09)
        k.tube((a, 1.94, -6.16), (a, drop, -7.42), .029, WOOD)


def ground(style):
    k = Window()
    box = k.box
    wide, corner = style == 'approach', style == 'corner'
    wall, paint, accent = {
        'shutter': (P.Papaya, P.Bottle, P.Coral),
        'fold': (P.Peach, P.Plum, P.Mango),
        'approach': (P.Cream, P.Indigo, P.Sky),
        'corner': (P.Butter, P.Hibiscus, P.Peacock),
    }[style]
    # The reveal is carved out of the ground floor. Leave the two shop
    # positions at -28% and +25% open, regardless of the seller's seed.
    # Leave a gap behind the counter (back edge at -6.39). The
    # deepest shelf projects .35 from the rear wall.
    depth = 5.96 if wide else 5.34
    box(0, 1.8, .16, 14.52, 3.55, 10.46, (wall, 72))
    box(0, 1.79, 6.41, 14.98, 3.58, 2.14, (wall, 72))
    box(0, 1.39, -(depth+5.03)/2, 14.24, 2.78, depth-5.03, SHADE)
    box(0, .095, 0, 15, .19, 15, (P.Chai, CONCRETE))
    box(0, 3.18, .03, 14.84, .84, 14.94, (wall, 72))
    box(0, 3.52, -7.425, 15, .12, .15, paint)
    half = 1.24 if wide else 2.39
    for sign in (-1, 1):
        box(sign*7.32, 1.45, -6.2, .36, 2.9, 2.6, (wall, CONCRETE))
        box(sign*half, 1.46, -6.31, .25, 2.9, 2.35, paint)
        box(sign*half, .37, -7.3, .41, .4, .4, accent)
        box(sign*7.34, 1.46, .15, .16, 2.9, 10.2, (wall, 72))
    if style == 'shutter':
        k.shutter(0, 2*half-.24, -7.21, .23, 2.78, 0x49666B)
        box(0, 2.75, -7.38, 4.92, .13, .15, P.Bottle)
    else:
        folding_gate(k, 0, 2*half-.22, (paint, GRILLE))
        box(0, 2.65, -7.22, 2*half-.23, .22, .55, accent)
    for j in range(2):
        sign = j*2-1
        x = sign*(half+7.14)/2
        width = 7.14-half-.15
        tint = paint if not j else accent
        box(x, 1.45, -depth, width, 2.47, .08, SHADE)
        box(x, .57, -6.78, width-.65, .78, .78, WOOD)
        box(x, .56, -7.18, width-.86, .49, .05, tint)
        box(x, .93, -6.81, width-.56, .07, .9, P.Butter)
        for row in range(3):
            box(x, .89+.45*row, -depth-.19, width-.35, .065, .32, WOOD)
            for i in range(6):
                height = .22+.06*((i+row)%3)
                box(x+(i-2.5)*.52, .9225+.45*row+height/2, -depth-.15, .43,
                    height, .17, (P.Chai, tint, P.Papaya)[(row+i)%3])
        box(sign*4.51, 3.13, -7.46, 5.23, .76, .04, paint)
        if wide:
            box(x, 2.73, -7.26, width, .13, .48, paint)
        else:
            canopy(k, x, width, tint, 2.38+.12*j)
    if corner:
        # The south return faces the lane. Continue the red band around
        # the turn, ending in a closed pair of ochre shutters.
        box(-7.455, 3.13, 0, .09, .69, 15, paint)
        for z in (-2.65, 2.65):
            box(-7.34, 1.43, z, .26, 2.5, 4.91, P.Chai)
            for j in range(16):
                box(-7.48, .31+.15*j, z, .04, .13, 4.74, P.Papaya)
    return k.arrays()


def gallery(wood):
    k = StreetKit()
    box = k.box
    paint, trim = (P.Plum, P.Papaya) if wood else (P.Bottle, P.Butter)
    box(0, 1.6, .99, 14.79, 3.19, 13.02, (trim, 72))
    # A screened return keeps the upstairs room visible around the bend.
    for side in (-1, 1):
        box(side*7.41, 1.57, 1, .045, 2.72, 13, (trim, 72))
        for z in (-3.4, .9, 5.2):
            box(side*7.44, 1.65, z, .04, 1.75, 2.7, SHADE)
            box(side*7.46, 1.65, z-.62, .04, 1.72, 1.12, paint)
            box(side*7.46, .76, z, .08, .12, 3, paint)
            for i in range(-3, 4):
                box(side*7.48, 1.65, z+i*.37, .04, 1.75, .055, (paint, GRILLE))
    box(0, .105, 0, 15, .21, 15, (P.Chai, CONCRETE))
    box(0, 3.08, 0, 15, .24, 15, paint)
    # Project the enclosed rooms alternately. A dark return behind the
    # half-drawn curtain and a lit shade give the grille real depth.
    for j in range(5):
        x = (j-2)*3
        closed = (j+int(wood)) % 2
        z = -7.15 if closed else -5.6
        box(x, 1.57, (z-5.5)/2, 3, 2.78, -z-5.5, (trim, 72))
        box(x, 1.57, z-.04, 2.54, 2.14, .11, SHADE)
        box(x-.69, 1.57, z-.15, .91, 2.09, .12, P.Hibiscus if wood else P.Peacock)
        box(x+.65, 2.04, z-.19, .49, .35, .24, (P.Butter, 0))
        box(x+.65, 2.42, z-.19, .028, .44, .035, WOOD)
        box(x, .59, -7.32, 2.98, .71, .18, paint)
        box(x, .96, -7.36, 3, .09, .27, trim)
        for sign in (-1, 1):
            box(x+sign*1.41, 1.58, -6.5, .18, 2.76, 1.95, paint)
        if not closed:
            continue
        for n in range(-4, 5):
            box(x+n*.29, 1.82, -7.43, .065, 1.75, .08, (paint, GRILLE))
        for y in (1.21, 2.46):
            box(x, y, -7.47, 2.8, .071, .05, trim)
        for n in range(-2, 3):
            a = x+n*.58
            if wood:
                for y in (1.55, 1.97):
                    box(a, y, -7.45, .48, .12, .09, WOOD)
            else:
                for sign in (-1, 1):
                    k.panel([(a+sign*dx, y, -7.49) for dx,y in
                             ((0,1.23), (.07,1.23), (.36,1.81), (.29,1.81))], trim)
    cloth = StreetKit()
    cloth.washing(0, random.Random(37+int(wood)))
    # Hang only inside the open bay, clear of the adjoining ironwork.
    cloth.xyz = bytearray().join(struct.pack('<3f', x*.49, y, z)
                                 for x, y, z in struct.iter_unpack('<3f', cloth.xyz))
    k.module(cloth.arrays(), 3 if wood else 0, -3.27, -5.65)
    return k.arrays()


def signs(model):
    """Keep both original bilingual signs and displays, even on a corner lot."""
    k = Window()
    for j, (left, right) in enumerate(((.003, .681), (.687, .997))):
        side = j*2-1
        # Same two strips as Base_old_0..3. Leave these UVs in the
        # original shop atlas, separate from the shared street prints.
        def panel(points):
            k.panel(points, 0xFFFFFF)
            for i, (u, v) in enumerate(((left,.932), (left,.865), (right,.865), (right,.932))):
                struct.pack_into('<ff', k.uv, len(k.uv)-32+8*i, u, v)
        x = side*4.51
        panel([(x+dx, y, -7.49) for dx,y in
               ((-2.53,2.81), (-2.53,3.45), (2.53,3.45), (2.53,2.81))])
        # Two printed faces on a little blade attached to the outer jamb.
        x = side*6.98
        k.box(x, 2.02, -6.77, .10, .51, 1.44, WOOD)
        for y in (1.79, 2.25):
            k.box(side*7.09, y, -6.24, .28, .055, .19, (P.Chai, GRILLE))
        for face in (-1, 1):
            panel([(x+.057*face, y, -6.77+face*dz) for dz,y in
                   ((-.68,1.8), (-.68,2.24), (.68,2.24), (.68,1.8))])
    # The two shop addresses and their products follow Data/City/shops.json.
    left, right = (('grocery', 'tong'), ('transit', 'grocery'),
                   ('gold', 'pitha'), ('sari', 'salon'))[model-1]
    for x, trade in ((-4.51,left), (4.51,right)):
        stock = Window()
        if trade == 'gold':
            stand = Facade()
            for i in (-1, 0, 1):
                display_stand(stand, i*.84, 0, .84-.21*abs(i), True)
            stock.module(stand.arrays(), 0, -.04)
        elif trade == 'transit':
            for i, tint in enumerate((P.Chai, P.Peacock, P.Coral)):
                pos = (i-1)*.91
                stock.box(pos, 1.24, 0, .83, .56, .35, tint)
                stock.box(pos, 1.54, 0, .28, .088, .06, WOOD)
                for dx in (-.25,.25):
                    stock.box(pos+dx, 1.24, 0, .072, .57, .36, P.Papaya)
        else:
            stock.goods(trade)
        k.module(stock.arrays(), x, 0, -6.74)
    return k.arrays()


def modules():
    for i, style in enumerate(STYLES):
        yield FIRST+i, style, ground(style)
    for i, name in enumerate(('GalleryIron', 'GalleryWood')):
        yield FIRST+4+i, name, gallery(bool(i))
