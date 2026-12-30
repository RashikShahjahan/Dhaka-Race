"""Shared Blender kit layout and deterministic recipes for the city baker."""
import hashlib
import math
import random
import struct

import rooftops
from palette import paint as P
from streetscape import CONCRETE, GRILLE, STONE, StreetKit


def classify_joinery(paint):
    """Identify the Blender library's stone and steel before district repainting."""
    swatches = {(*STONE[0].to_bytes(3, 'big'), STONE[1]): CONCRETE,
                (0x35, 0x46, 0x4B, 71): GRILLE}
    for i, rgba in enumerate(struct.iter_unpack('4B', paint)):
        if rgba in swatches:
            paint[4*i+3] = swatches[rgba]

# Two bay counts followed by the original Blender wall and accent swatches.
FAMILIES = {
    'Gallery': (4, 5, 0xE8B77E, 0x24665E),
    'Courtyard': (4, 3, 0xEACB9D, 0x348684),
    'Commercial': (6, 5, 0x95ACAB, 0x315763),
    'Terrace': (3, 4, 0xF4E3CB, 0x865237),
    'Fin': (5, 6, 0xD7E1DE, 0xBE8C50),
    'Garden': (3, 4, 0xAA5438, 0x713929),
    'Frame': (3, 4, 0xB75E40, 0x6A7B7C),
    'Works': (5, 4, 0x994A38, 0x517879),
    'Wharf': (4, 3, 0xE6CB99, 0x31777A),
    'Arcade': (4, 3, 0xEBDCC5, 0x984830),
}
# The Blender swatches in FAMILIES identify the source faces. Both paint
# schemes use the same authored geometry at all three viewing distances.
FINISHES = {
    'Gallery': ((P.Butter, P.Bottle), (P.Papaya, P.Plum)),
    'Courtyard': ((P.Peach, P.Peacock), (P.Mint, P.Hibiscus)),
    'Commercial': ((P.Sky, P.Indigo), (P.Cream, P.River)),
    'Terrace': ((P.Cream, P.Chai), (P.Blush, P.Plum)),
    'Fin': ((P.Mint, P.Saffron), (P.Sky, P.Peacock)),
    'Garden': ((P.Coral, P.Plum), (P.Papaya, P.Bottle)),
    'Frame': ((P.Papaya, P.River), (P.Butter, P.Leaf)),
    'Works': ((P.Chai, P.Mint), (P.Saffron, P.Ink)),
    'Wharf': ((P.Butter, P.Peacock), (P.Peach, P.Hibiscus)),
    'Arcade': ((P.Cream, P.Hibiscus), (P.Lilac, P.Bottle)),
}
PROFILES = {
    'old': ('Gallery', 'Wharf'), 'suburb': ('Courtyard', 'Frame'),
    'office': ('Commercial', 'Fin'), 'luxury': ('Terrace', 'Garden'),
    'gulshan': ('Fin', 'Terrace'), 'dhanmondi': ('Garden', 'Arcade'),
    'mirpur': ('Frame', 'Courtyard'), 'mill': ('Works', 'Frame'),
}
FRONTS = ('mixed', 'old', 'gulshan', 'mirpur', 'dhanmondi')
# One row per floor, shared by all buildings. Keep clear of street LOD ids.
ROWS = (721, 761, 821)
ROOFS = (861, 871)
# Course byte and first of three mesh IDs, shared with BuildingPlan.
# The regular row ranges end immediately before other occupied slots.
SPECIAL_ROWS = {40: ('construction', (897, 580, 583)), 41: ('weathered', (956, 586, 589))}
PLANTED = 42  # Four Garden bay/paint combinations with rooftop equipment.
FACADES = ('construction', 'weathered', 'garden')
OPTIONS = ('standard', *FACADES)
GROUND = {'old': (-7.5, 3.6), 'suburb': (-6.7, 3.65), 'office': (-6.7, 4.75),
          'luxury': (-6.45, 3.65), 'mill': (-6.9, 4.2)}


def row_id(course, level, floor=0):
    if course in SPECIAL_ROWS:
        return SPECIAL_ROWS[course][1][floor % 3] + level
    if course >= PLANTED:
        course = 4*list(FAMILIES).index('Garden') + course-PLANTED
    return ROWS[level] + course


def roof_detail(course, level):
    if course < 40:
        return 0
    return 592 + 2*(min(course, PLANTED)-40) + (level == 2)


def district(name, rule):
    primary, secondary = rule.get('architecture', PROFILES.get(rule['profile'], PROFILES['suburb']))
    # Keep a neighbourhood's character stable across rerolls of the world seed.
    a, b, c, d = hashlib.blake2s(name.encode(), digest_size=4).digest()
    return dict(primary=primary, secondary=secondary, mix=12+a%24, rhythm=b%4,
                recess=1+c%3, crown=15+d%45)


def facade_counts(plans):
    rows = plans[1::4]
    standard = sum(row < 40 for row in rows)
    frames, plaster = rows.count(40), rows.count(41)
    return dict(standard=standard, construction=frames, weathered=plaster,
                garden=len(rows)-standard-frames-plaster)


def generated_facade(mix, key, model, floors):
    # One independent draw per parcel. An unsuitable choice falls back to
    # the district's normal architecture, never to another special facade.
    roll = int.from_bytes(hashlib.blake2s(key + b'facade', digest_size=4).digest(), 'little') / 2**32
    residential = model <= 7 or 11 <= model <= 13
    if roll < mix.get('construction', 0):
        # Keep every candidate in CharacterSetup::begin and the tea and
        # florist counter displays. Three courses finish at the open deck.
        if floors <= 3 and not (residential and floors >= 2) and model not in (1, 5, 6):
            return 'construction'
    elif residential:
        roll -= mix.get('construction', 0)
        if roll < mix.get('weathered', 0):
            if floors <= 6:
                return 'weathered'
        elif roll < mix.get('weathered', 0) + mix.get('garden', 0) and floors >= 2:
            return 'garden'
    return None


def plans(name, rule, sites):
    """One four-byte record per building in site order, including manual lots."""
    spec = district(name, rule)
    profile = rule['profile']
    front = FRONTS.index(profile) if profile in FRONTS else 0
    prefix = struct.pack('<I', rule['seed']) + name.encode()
    primary, secondary = (list(FAMILIES).index(spec[k]) for k in ('primary', 'secondary'))
    facades = {lot: edit['facade'] for lot, edit in rule.get('lots', {}).items() if 'facade' in edit}
    mix = rule.get('facadeMix')
    result = bytearray()
    for x, z, yaw, width, height, depth, model in sites:
        if model > 16:
            continue
        pose = struct.pack('<3f', x, z, yaw)
        key = prefix + pose
        a, b, c, d, e, f = hashlib.blake2s(key, digest_size=6).digest()
        # Adjacent lots often share a builder. Group two thirds by a
        # roughly 90 m block, retaining the district mix and individual roofs.
        if c < 170:
            block = struct.pack('<ii', math.floor(x/7.2), math.floor(z/7.2))
            a, b = hashlib.blake2s(prefix + block, digest_size=2).digest()
        family = secondary if a*100 < spec['mix']*256 else primary
        rhythm = spec['rhythm'] if b < 158 else c%4
        roof = secondary if d*100 < spec['crown']*256 else family
        # Set back the uppermost floors on taller lots. High bits of the
        # roof byte encode the setback depth, in steps of 5% per side.
        setback = spec['recess'] if e < 142 else 0
        # Native Y is compressed differently from the horizontal map.
        floors = max(1, min(32, round((height/.195 - 6)/3.22 + (f-128)/300)))
        # The deep Old Dhaka gallery would obscure the wharf awnings.
        overlay = 0 if profile == 'old' and family != 0 else front
        row = family*4+rhythm
        facade = None
        if facades:
            # Match world.generate's stable parcel ID even after thinning.
            facade = facades.get(hashlib.blake2b(pose + b'buildings', digest_size=8).hexdigest())
        if facade is None and mix:
            facade = generated_facade(mix, key, model, floors)
        if facade == 'construction':
            # Vertical scaffolds meet at every slab. Leave the deck clear
            # for the exposed columns and rebar of the extension.
            row, roof, setback, overlay = 40, list(FAMILIES).index('Frame'), 0, 0
        elif facade == 'weathered':
            row, roof, overlay = 41, list(FAMILIES).index('Courtyard'), 0
        elif facade == 'garden':
            roof = list(FAMILIES).index('Garden')
            row, overlay = PLANTED+rhythm, 0
        result.extend((overlay, row, roof+16*setback, floors))
    return result


def course(family, variant):
    """Yield linked bay placements in local X,Y(up),Z space, quarter turns about Y."""
    count = FAMILIES[family][variant//2]
    yield 'Slab', 0, 0, 0, 1
    for side in range(4):
        n = count if side == 0 else 4
        span = 15/n
        bay = family+'FloorBay' if not side else (
            'Curtain' if family in ('Fin', 'Commercial') else
            'Clerestory' if family == 'Works' else 'Return')
        for j in range(n):
            along = (j+.5)*span - 7.5
            x, z = ((along, -7.5), (7.5, along), (-along, 7.5), (-7.5, -along))[side]
            yield bay, x, z, side, span/3.75


def rotate(x, z, side):
    return ((x, z), (-z, x), (-x, -z), (z, -x))[side]


def pane_coordinates(xyz, paint):
    """Map the single recessed pane in a bay before rotating the elevation.

    The terrace also has a glass balustrade. Only the pane at the standard
    reveal depth in architecture.py carries a room interior.
    """
    points = [(i, x, y) for i, (x, y, z) in enumerate(struct.iter_unpack('<3f', xyz))
              if paint[4*i+3] == 78 and abs(z+.024) < .001]
    if not points:
        return {}
    _, xs, ys = zip(*points)
    left, bottom = min(xs), min(ys)
    w, h = max(xs)-left, max(ys)-bottom
    if min(w, h) < .001:
        return {}
    # Negative U bypasses the paint atlas. Leave a margin in V so even
    # half-precision texture coordinates cannot round into the next room.
    return {i: (-4+(x-left)/w, .0625+.875*(y-bottom)/h) for i, x, y in points}


def assemble(parts, placements, level, palette=None):
    """Batch a row for instancing. Negative U selects the last visible LOD.
    Compact whole faces and transform normals by the inverse transpose."""
    positions, normals, colors, uv, triangles = (bytearray() for _ in range(5))
    panes = {}
    for room, (name, x, z, side, scale) in enumerate(placements):
        xyz, n, paint, coords, _, faces, _, _ = parts[name]
        if name not in panes:
            panes[name] = pane_coordinates(xyz, paint)
        lookup = {}
        for tri in struct.iter_unpack('<3I', faces):
            u = struct.unpack_from('<f', coords, 8*tri[0])[0]
            if u < -1 and u < level-4.5:
                continue
            for i in tri:
                if i not in lookup:
                    lookup[i] = len(positions)//12
                    a, b, c = struct.unpack_from('<3f', xyz, i*12)
                    a, c = rotate(a*scale, c, side)
                    positions.extend(struct.pack('<3f', x+a, b, z+c))
                    a, b, c = struct.unpack_from('<3f', n, i*12)
                    a, c = rotate(a/scale, c, side)
                    length = math.hypot(a, b, c)
                    normals.extend(struct.pack('<3f', a/length, b/length, c/length))
                    rgb = paint[4*i:4*i+3]
                    if palette:
                        rgb = palette.get(bytes(rgb), rgb)
                    colors.extend(rgb)
                    colors.append(paint[4*i+3])
                    if i in panes[name]:
                        u, v = panes[name][i]
                        uv.extend(struct.pack('<ff', u, room+v))
                    elif paint[4*i+3] == 78:
                        # A glass railing is reflective but has no lit room.
                        uv.extend(struct.pack('<ff', -1.5 if panes[name] else -2, room+.5))
                    else:
                        uv.extend(coords[8*i:8*i+8])
                triangles.extend(struct.pack('<I', lookup[i]))
    return positions, normals, colors, uv, b'', triangles, b'', b''


def infill(kit, level, variant, side, bay, steps):
    """Lay a continuous base, then a broken, half-bonded edge between columns."""
    span, offset = (4.14, (bay-1)*4.6) if side % 2 == 0 else (6.07, (bay-.5)*6.53)
    depth = -6.53 if side % 2 == 0 else -6.9
    rng = random.Random(variant*100+side*10+bay)
    clays = (0x9F4930, 0xBF5936, 0xA9482F, 0xCD7148, 0x95432F, 0xAC5034)
    colour = rng.choice(clays)
    def block(left, right, bottom, top, tint, thickness=.32):
        x, z = rotate(offset+(left+right)*.5, depth, side)
        w, d = right-left, thickness
        if side % 2:
            w, d = d, w
        kit.box(x, .19+(bottom+top)*.5, z, w, top-bottom, d, tint)

    # Twenty bed joints fit between slab and lintel. Coarse views retain
    # the same silhouette but merge adjacent bricks into a single strip.
    rise = 2.71/20
    unit = span/(12 if side % 2 == 0 else 18)
    low = min(steps)
    if low:
        block(-span/2, span/2, 0, low*rise, (colour, 76))
    for course in range(low, max(steps)):
        start = -span/2
        for i, height in enumerate(steps):
            end = span/2 if i+1 == len(steps) else -span/2+unit*(3*(i+1)+.5*(course%2))
            if height > course:
                if level == 0:
                    left = start
                    while left < end-.001:
                        right = min(end, left+unit*(.5 if course%2 and left == -span/2 else 1))
                        block(left+.004, right-.004, course*rise, (course+1)*rise-.004,
                              rng.choice(clays), rng.uniform(.306, .35))
                        left = right
                else:
                    block(start, end, course*rise, (course+1)*rise, colour)
            start = end


def construction_row(level, variant):
    """An open concrete frame with partly laid brickwork above a working shop."""
    kit = StreetKit()
    concrete = (0xACA192, CONCRETE)
    kit.box(0, .095, 0, 15, .19, 15, concrete)
    # Carry the roof extension's column grid down to the slab.
    for z in (-6.53, 6.53):
        for x in (-6.9, -2.3, 2.3, 6.9):
            kit.box(x, 1.55, z, .46, 2.72, .46, concrete)
        kit.box(0, 3.05, z, 14.32, .30, .52, concrete)
    for side in (-1, 1):
        x = side*6.9
        kit.box(x, 3.05, 0, .46, .30, 12.54, concrete)
        kit.box(x, 1.55, 0, .46, 2.72, .46, concrete)
    # Read from outside, left to right. The lower storeys are more complete.
    ends = (((20,)*4, (9, 7, 7, 8), (20,)*4),
            ((17, 15, 12, 11), (20,)*4, (6, 5, 4, 4)),
            ((8, 6, 4, 2), (1, 1, 2, 4), (11, 13, 16, 18)))
    returns = (((20,)*6, (10, 8, 7, 7, 8, 10)),
               ((5, 5, 4, 4, 5, 7), (20,)*6),
               ((14, 14, 12, 10, 8, 6), (3, 1, 0, 0, 1, 2)))
    for side in range(4):
        panels = (returns if side % 2 else ends)[variant]
        for bay, steps in enumerate(panels if side < 2 else reversed(panels)):
            infill(kit, level, variant, side, bay, steps)
    if level < 2:
        # The shop can face the lane behind an avenue. Run the scaffold
        # along both open elevations, including the one facing Road 5.
        for side in (-1, 1):
            scaffold(kit, side, level, variant)
    return kit.arrays()


def scaffold(kit, side, level, variant):
    kit.box(0, .32, side*7.09, 14.7, .11, .66, 0x815335)
    bamboo = 0xCF984E
    for x in (-7.1, -3.55, 0, 3.55, 7.1):
        kit.tube((x, 0, side*7.41), (x, 3.2, side*7.41), .066, bamboo)
        if level == 0:
            kit.tube((x, .23, side*7.5), (x, .23, side*6.36), .06, bamboo)
            for y in (.23, 1.37):
                kit.tube((x, y-.09, side*7.41), (x, y+.09, side*7.41), .085, 0x64432B)
    for y in (.23, 1.37):
        kit.tube((-7.4, y, side*7.32), (7.4, y, side*7.32), .065, bamboo)
    for x in (-7.1, 0):
        a, b = (3.14, .23) if variant == 1 else (.23, 3.14)
        kit.tube((x, a, side*7.46), (x+3.55, b, side*7.46), .057, bamboo)


def weathered_row(parts, level, variant):
    """Faded plaster with damp fans beneath the grilles and return sills."""
    kit = StreetKit()
    paint = {src.to_bytes(3, 'big'): dst.to_bytes(3, 'big')
             for src, dst in zip((*FAMILIES['Courtyard'][2:], 0xC8B79D, 0x6E665B),
                                 (0xDAC396, 0x41685D, 0xDAC396, 0x41685D))}
    kit.module(assemble(parts, course('Courtyard', 0), level, paint))
    for side in range(4):
        weathering(kit, side, variant, level)
    # Courtyard has diamond grilles on the front. The two side walls take
    # shutters at runtime, leaving the rear windows for painted ironwork.
    if level == 0:
        for bay in range(4):
            rear_grille(kit, (bay-1.5)*3.75, (variant+bay//2) % 3)
    return kit.arrays()


def rear_grille(kit, x, pattern):
    """Three welded designs between the sill and lintel of a Return bay."""
    iron = (0x354B47, GRILLE)
    enamel = ((0xD3AC68, 0xACC3A4, 0xDB9258)[pattern], GRILLE)
    for y in (.85, 1.26, 1.98, 2.40):
        kit.box(x, y, 7.69, 2.17, .045, .055, iron)
    for j in range(5):
        left = x+(j-2)*.51
        kit.box(left, 1.63, 7.71, .044, 1.73, .045, iron)
        if j == 4:
            break
        # Folded flat bar, with alternating diagonals, rectangular steps
        # or a row of touching oval rings. The central band stays open.
        if pattern == 0:
            low, high = (1.26, 1.98) if j % 2 else (1.98, 1.26)
            kit.tube((left, low, 7.73), (left+.51, high, 7.73), .033, enamel, 4)
        elif pattern == 1:
            for sign in (-1, 1):
                kit.box(left+.255+.137*sign, 1.63, 7.73, .045, .72, .04, enamel)
                kit.box(left+.255, 1.63+.20*sign, 7.73, .28, .045, .04, enamel)
        else:
            def oval(inset):
                return [(left+.255+(.255-inset)*math.cos(i*math.tau/12),
                         1.62+(.36-inset)*math.sin(i*math.tau/12), 7.73) for i in range(13)]
            kit.strip(oval(.052), oval(0), [enamel]*12)


def weathering(kit, side, variant, level):
    """Streaks originate under projecting edges. Only solid wall takes chips."""
    rng = random.Random(335+side+variant*4)
    def patch(points, colour, depth=.014, tag=72):
        panel = []
        for x, y in points:
            a, b = rotate(x, -7.5-depth, side)
            panel.append((a, y, b))
        kit.panel(panel, (colour, tag))

    def runoff(left, y, width, length, depth):
        # Narrow vertical tracks feather back to plaster at different heights.
        n = 13 if level == 0 else 4
        edge = y-length*rng.uniform(.3, .8)
        for i in range(n):
            x, step = left+i*width/n, width/n
            end = y-length*rng.uniform(.32, 1)
            patch([(x, edge), (x, y), (x+step, y), (x+step, end)],
                  rng.choice((0x6E6949, 0x877954, 0xA59168)), depth)
            for offset in (-16, -4):
                kit.colours[offset:offset+3] = bytes.fromhex('CEBC94')
            edge = end

    # A broken band beneath the floor slab, clear of glazing and shade hoods.
    for bay in range(4):
        x = (bay-1.5)*3.75
        runoff(x-1.875, 3.198, 3.75, .40, .012)
        if level < 2:
            sill = .51 if side == 0 else .71
            runoff(x-1.16, sill, 2.32, sill-.19, .016)
            if (bay+side+variant)%3 != 1:
                # Delaminated render on a pier. A mortar-coloured rim
                # separates the exposed brick from the painted surface.
                sign = -1 if (variant+side+bay)%2 else 1
                # A separate seed keeps the break in the same place when
                # distant runoff strips merge. Use a fan for the jagged rim.
                damage = random.Random(717+side*4+variant*16+bay)
                cx, cy = x+sign*1.38, damage.uniform(.90, 2.00)
                w, h = damage.uniform(.14, .23), damage.uniform(.20, .46)
                outline = []
                for j in range(16):
                    angle = -math.tau*j/16
                    r = damage.uniform(.48, 1.14)
                    outline.append((w*r*math.cos(angle), h*r*math.sin(angle)))
                for scale, depth, colour, tag in ((1.18,.022,0xA58E70,72), (.84,.032,0xA3583A,76)):
                    rim = [(cx+dx*scale, cy+dy*scale) for dx,dy in outline]
                    for a, b in zip(rim, rim[1:]+rim[:1]):
                        patch([(cx, cy), a, b], colour, depth, tag)
                if level == 0:
                    # A hairline crack follows the pier down from the break.
                    a, b = cx, cy-.1
                    for j in range(5):
                        end = cx+damage.uniform(-.12, .12)
                        patch([(a-.012, b), (a+.012, b), (end+.01, b-.105),
                               (end-.01, b-.105)], 0x877554, .019)
                        a, b = end, b-.105
        # A dark tide line against the course below. Keep the light slab visible.
        if level == 0:
            runoff(x-1.875, .158, 3.75, .147, .068)
    if side in (0, 2) and level < 2:
        # Continuous downpipe with socket collar and two wall straps.
        runoff(-7.49, 3.19, .53, 2.95, .017)
        runoff(-7.46, .65, .46, .46, .020)
        x, z = rotate(-7.28, -7.78, side)
        kit.tube((x, 0, z), (x, 3.2, z), .081, 0x676557, 8)
        kit.tube((x, .36, z), (x, .56, z), .105, 0x868577, 8)
        for y in (.64, 2.48):
            kit.box(x, y, z+.13*(1-side), .21, .065, .48, (0x734D35, 71))


def modules(load):
    parts = {name: load(name) for name in ['Slab', 'Return', 'Clerestory', 'Curtain']}
    yield 881, 'Setback', parts['Slab']
    for index, (family, swatches) in enumerate(FAMILIES.items()):
        bay, roof = family+'FloorBay', family+'Roof'
        parts[bay], parts[roof] = load(bay), load(roof)
        for level, start in enumerate(ROOFS):
            yield start+index, roof, assemble(parts, [(roof, 0, 0, 0, 1)], level*2)
        for variant in range(4):
            wall, trim = FINISHES[family][variant % 2]
            # Continue the street colours around the corner to lane-facing walls.
            paint = {src.to_bytes(3,'big'): dst.to_bytes(3,'big')
                     for src, dst in zip((*swatches[2:4], 0xC8B79D, 0x6E665B), (wall, trim, wall, trim))}
            for level, start in enumerate(ROWS):
                yield start+index*4+variant, family+str(variant), assemble(
                    parts, course(family, variant), level, paint)
    for variant in range(3):
        for level in range(3):
            yield row_id(40, level, variant), 'Construction', construction_row(level, variant)
            yield row_id(41, level, variant), 'Weathered', weathered_row(parts, level, variant)
    for level in (0, 2):
        far = level == 2
        yield roof_detail(40, level), 'OpenDeck', rooftops.construction(far)
        yield roof_detail(41, level), 'WashLine', rooftops.residential(False, far)
        yield roof_detail(PLANTED, level), 'TerraceTank', rooftops.residential(True, far)
