"""Banasree ground floors. Resolve street sides once, before writing the city."""
from collections import defaultdict
import hashlib
import math
import random
import struct

from palette import paint as P
from streetscape import CONCRETE, GRILLE, StreetKit

STYLES = ('tiled', 'stair', 'plaster')
FIRST = 484  # Four orientations per gate, followed by balcony fittings.


def street_groups(sites, rule, graph):
    """Group by finite link and signed side, independent of site or camera order."""
    names, nodes, edges = graph
    points = list(struct.iter_unpack('<2f', nodes))
    grid = defaultdict(list)
    for a, b, flags in struct.iter_unpack('<3I', edges):
        if flags & 8:
            continue
        start, end = sorted((points[a], points[b]))
        length = math.dist(start, end)
        if length < 1:
            continue
        dx, dz = ((v-u)/length for u, v in zip(start, end))
        for i in range(math.floor((start[0]-35)/64), math.floor((end[0]+35)/64)+1):
            for j in range(math.floor((min(start[1], end[1])-35)/64), math.floor((max(start[1], end[1])+35)/64)+1):
                grid[i, j].append((names[flags >> 8], start, end, dx, dz, length, flags & 7))

    groups = defaultdict(list)
    record = 0
    for x, z, yaw, w, h, d, model in sites:
        if model > 16 and model != 19:
            continue
        parcel = hashlib.blake2b(struct.pack('<3f', x, z, yaw)+b'buildings', digest_size=8).hexdigest()
        edit = rule.get('lots', {}).get(parcel, {})
        x, z = x/.08, z/.08
        options = []
        for name, start, end, dx, dz, length, road in grid[math.floor(x/64), math.floor(z/64)]:
            t = (x-start[0])*dx+(z-start[1])*dz
            cross = (z-start[1])*dx-(x-start[0])*dz
            distance = math.hypot(cross, t-max(0, min(length, t)))
            if distance > 35 or name != edit.get('street', name):
                continue
            side = 1 if cross > 0 else -1
            # The local shop looks down -Z. Turn the residential entrance
            # independently so through lots keep their shop on the other road.
            turn = round((yaw-math.degrees(math.atan2(-dz*side, -dx*side)))/90) % 4
            options.append((distance, name, start, end, side, t, turn, road))
        if not options and 'street' in edit:
            raise ValueError(f'{parcel}: selected street is not beside this lot')
        _, name, start, end, side, t, turn, road = min(options, default=(0, '', (), (), 0, 0, 0, 0))
        groups[name, start, end, side, road].append((t, parcel, record, model, turn, edit))
        if model <= 16:
            record += 4

    return groups


def street_sides(sites, plans, rule, graph):
    groups = street_groups(sites, rule, graph)
    report = []
    for (name, start, end, side, road), lots in sorted(groups.items()):
        busy = any(m <= 4 or 8 <= m <= 10 or m == 19 or e.get('entrance') == 'shop'
                   for _, _, _, m, _, e in lots)
        # Outside the road search radius, use the district's mixed-use
        # fallback. A distant stall must not determine this lot's use.
        if not start:
            role = 'district'
        elif road >= 2:
            role = 'avenue'
        elif busy:
            role = 'mixed'
        else:
            role = 'residential' if name else 'unclassified'
        last = None
        for t, parcel, i, model, turn, edit in sorted(lots):
            if model == 19:
                continue
            pinned = edit.get('entrance')
            style = 'shop'
            if pinned:
                style, reason = pinned, 'lot override'
            elif plans[i+1] == 40 or not 5 <= model <= 7:
                reason = 'existing building family'
            elif role in ('avenue', 'unclassified') or (role in ('mixed', 'district') and turn == 0 and model == 5):
                reason = 'street trade' if role in ('avenue', 'mixed') else 'district default'
            else:
                # Keep a quiet run along the backs of shops. The first
                # occupied corner breaks it on the trading side only.
                variants = [s for s in STYLES if s != last]
                style = variants[int(parcel, 16) % len(variants)]
                reason = 'district default' if role == 'district' else 'street side'
            if style in STYLES:
                if not 5 <= model <= 7 or plans[i+1] == 40:
                    raise ValueError(f'{parcel}: gate needs a finished single shop bay')
                # Low three bits retain the district overlay. Zero high bits
                # are the original DHK6 record with no apartment treatment.
                plans[i] |= (1 + 4*STYLES.index(style) + turn) << 3
            last = style
            report.append(dict(lot=parcel, street=name, start=start, end=end, side=side, metres=round(t, 2),
                               use=role, entrance=style, turn=turn, reason=reason))
    return report


def ground(style, turn):
    """Fit a gate and the retained shop within a 15 x 15 lot."""
    k = StreetKit()
    plaster = ((P.Cream, P.Peach, 0xD8BE94)[style], 72)
    steel = ((P.Bottle, P.Indigo, 0x433C40)[style], GRILLE)
    trim = (P.Peacock, P.Coral, P.Chai)[style]
    shade = 0x302D3F

    def box(x, bottom, z, w, h, depth, finish):
        a, b = ((x, z), (-z, x), (-x, -z), (z, -x))[face]
        if face % 2:
            w, depth = depth, w
        k.box(a, bottom+h/2, b, w, h, depth, finish)

    def point(x, y, z):
        return ((x, y, z), (-z, y, x), (-x, y, -z), (z, y, -x))[face]

    # A deep reveal, not a second wall on top of the old shop. The shop
    # always stays on face zero. Unused faces retain unbroken plaster.
    for face in range(4):
        gate = face == turn
        # The shared entrance aligns with the ramp at local X=0.
        # Match World.cpp's offset and scale for the retained shop.
        centre = -1.25 if not turn else 0
        shop = 4.05 if not turn else 0
        openings = [(shop-2.7, shop+2.7, 2.92)] if face == 0 else []
        if gate:
            openings.append((centre-2.15, centre+2.15, 3.28 if style == 1 else 2.82))
        edge = -7.5 if face % 2 == 0 else -6.35
        def wall(left, right, bottom):
            if right <= left:
                return
            box((left+right)/2, bottom, -6.86, right-left, 3.65-bottom, 1.02, plaster)
            if not bottom:
                box((left+right)/2, 0, -7.395, right-left, .5, .05, (trim, CONCRETE))
                if gate and style == 1 and right-left > 4:
                    # A high strip of ventilating blocks beside the stair.
                    for j in range(6):
                        a = left+.65+j*.73
                        box(a, 2.58, -7.38, .51, .28, .06, shade)
                        box(a, 2.52, -7.42, .62, .064, .12, P.Papaya)
        for left, right, top in sorted(openings):
            wall(edge, left, 0)
            wall(left, right, top)
            edge = right
        wall(edge, 7.5 if face % 2 == 0 else 6.35, 0)
        if not gate:
            continue
        x = centre
        box(x, 0, -6.25, 4.32, 3.35, .22, shade)
        box(x, 0, -6.85, 4.3, .16, 1.25, (P.Peach, CONCRETE))
        for sign in (-1, 1):
            box(x+sign*2.04, .16, -6.86, .24, 2.65, 1.16, trim)
        if style == 0:
            # Glazed returns run around the corner into the deep gate.
            for sign in (-1, 1):
                for row in range(8):
                    tint = P.Mint if row % 3 else P.Peacock
                    box(x+sign*2.08, .18+.325*row, -7.465, .53, .30, .06, tint)
                    box(x+sign*1.91, .18+.325*row, -6.88, .04, .30, 1.08, tint)
            box(x, 2.81, -6.96, 5.06, .32, 1.07, P.Bottle)
            box(x, 2.84, -7.48, 5.05, .055, .04, P.Butter)
            # Twin lamps and inset brass diamonds on the folding steel leaves.
            for sign in (-1, 1):
                box(x+sign*2.08, 2.34, -7.46, .31, .35, .08, (P.Butter, 0))
                a = x+sign*.98
                for size, colour in ((.43, P.Mango), (.32, P.Bottle)):
                    z = -6.65 if size > .4 else -6.67
                    k.panel([point(a+dx*size, .69+dy*size, z)
                             for dx, dy in ((-1, 0), (0, 1), (1, 0), (0, -1))], (colour, 74))
                box(x+sign*.98, .16, -6.56, 1.91, 1.04, .13, steel)
                box(x+sign*.12, 1.04, -6.67, .062, .53, .10, P.Mango)
            for j in range(-8, 9):
                box(x+j*.226, 1.2, -6.55, .058, 1.58, .07, steel)
            for y in (1.18, 2.26, 2.68):
                box(x, y, -6.615, 3.9, .07, .08, trim)
        elif style == 1:
            # Half flight behind tall fins, with a slit of sky-coloured glass.
            box(x, 2.82, -6.35, 3.85, .46, .13, P.Sky)
            for j in range(9):
                box(x-1.65+j*.39, .16, -6.8, .40, .24*(j+1), .69, P.Papaya)
            for j in range(11):
                box(x-1.78+j*.355, .16, -7.27, .115, 3.09, .37, steel)
            box(x, 3.24, -6.98, 4.78, .4, 1.02, trim)
            box(x+1.99, .16, -7.32, .36, 3.08, .33, P.Coral)
        else:
            # Lichen, a chipped lintel and three pots behind an iron grille.
            box(x, 2.80, -6.99, 4.68, .17, .94, (0x9B866B, CONCRETE))
            for j in range(7):
                box(x-1.8+.58*j, 2.98, -7.38, .17+.02*j, .09+.06*(j%4), .03, 0xB69F7D)
            box(x, .16, -6.86, 4.1, .49, 1.06, (P.Chai, 76))
            for j, tint in enumerate((P.Chai, P.Coral, P.Papaya)):
                a = x-1.22+j*1.15
                box(a, .65, -6.77, .51, .48, .48, tint)
                box(a, 1.06, -6.77, .62, .11, .56, P.Peach)
                for i in range(-2, 3):
                    def leaf(dx, y, z):
                        return point(a+dx, y, z)
                    h = 2.13-.15*abs(i)+.07*j
                    k.panel([leaf(0, 1.15, -6.81), leaf(i*.23-.15, h-.18, -6.91),
                             leaf(i*.28, h, -7.08), leaf(i*.23+.15, h-.18, -6.91)], P.Leaf if i%2 else P.Jade)
            for j in range(-6, 7):
                box(x+j*.30, .65, -7.25, .052, 2.15, .065, steel)
            for y in (.73, 2.34, 2.63):
                box(x, y, -7.29, 3.88, .056, .06, steel)
    return k.arrays()


def modules():
    for i, style in enumerate(STYLES):
        for turn in range(4):
            yield FIRST+4*i+turn, f'{style}Gate{turn}', ground(i, turn)
    # Sockets are on the outer edge of the selected balcony bay.
    k = StreetKit()
    for x in (-1.8, 1.8):
        k.box(x, 1.64, .69, .085, 2.92, 1.44, (P.Bottle, GRILLE))
    for y in (.26, 1.3, 2.85, 3.09):
        k.box(0, y, 0, 3.66, .075, .08, (P.Bottle, GRILLE))
    for j in range(-7, 8):
        k.box(j*.225, 1.66, 0, .041, 2.86, .051, (P.Peacock, GRILLE))
    yield 496, 'BalconyCage', k.arrays()
    k = StreetKit()
    k.washing(0, random.Random(36))
    yield 497, 'BalconyCloth', k.arrays()
