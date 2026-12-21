"""Shared Blender kit layout and deterministic recipes for the city baker."""
import hashlib
import math
import struct

from palette import paint as P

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
GROUND = {'old': (-7.5, 3.6), 'suburb': (-6.7, 3.65), 'office': (-6.7, 4.75),
          'luxury': (-6.45, 3.65), 'mill': (-6.9, 4.2)}


def district(name, rule):
    primary, secondary = rule.get('architecture', PROFILES.get(rule['profile'], PROFILES['suburb']))
    # Keep a neighbourhood's character stable across rerolls of the world seed.
    a, b, c, d = hashlib.blake2s(name.encode(), digest_size=4).digest()
    return dict(primary=primary, secondary=secondary, mix=12+a%24, rhythm=b%4,
                recess=1+c%3, crown=15+d%45)


def plans(name, rule, sites):
    """One four-byte record per building in site order, including manual lots."""
    spec = district(name, rule)
    profile = rule['profile']
    front = FRONTS.index(profile) if profile in FRONTS else 0
    prefix = struct.pack('<I', rule['seed']) + name.encode()
    primary, secondary = (list(FAMILIES).index(spec[k]) for k in ('primary', 'secondary'))
    result = bytearray()
    for x, z, yaw, width, height, depth, model in sites:
        if model > 16:
            continue
        key = prefix + struct.pack('<3f', x, z, yaw)
        a, b, c, d, e, f = hashlib.blake2s(key, digest_size=6).digest()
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
        result.extend((overlay, family*4+rhythm, roof+16*setback, floors))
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
