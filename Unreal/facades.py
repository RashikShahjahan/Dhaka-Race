"""Add close-range fittings to the stock building shells in DHK2 local axes."""
import math
import struct


def dress(name, arrays):
    """Keep the kit's footprint and let the normal LOD pass discard small fittings."""
    xyz, normals, colors, uv, _, indices, _, _ = arrays
    style, _, variant = name.partition('_')
    if style not in ('old', 'suburb', 'luxury', 'office', 'mill') or not uv:
        return
    front, lintel = {'old': (-7.5, 3.6), 'suburb': (-6.7, 3.65), 'luxury': (-6.45, 3.65),
                     'office': (-6.7, 4.75), 'mill': (-6.9, 4.2)}[style]
    # Replacement GLBs can have a different layout. Require the stock shop
    # opening, including its full-width corners, before attaching anything.
    points = list(struct.iter_unpack('<3f', xyz))
    corners = {(round(x, 2), round(y, 2), round(z, 2)) for x, y, z in points}
    if not all((x, y, front) in corners for x in (-7.44, 7.44) for y in (0, lintel)):
        return
    edge = min(p[2] for p in points)
    roof = max(y for x, y, z in points if abs(x) > 7.4 and abs(z - front) < .01)
    if roof < lintel + 2 or edge > front - .48:
        return
    side = -1 if int(variant) % 2 else 1
    # Finish tags distinguish painted steel, cement, vent grilles and brass.
    steel, cement, grille, brass = 71, 72, 73, 74

    def quad(vertices, normal, rgb, finish):
        start = len(xyz) // 12
        for p, st in zip(vertices, ((0, 0), (1, 0), (1, 1), (0, 1))):
            xyz.extend(struct.pack('<3f', *p))
            normals.extend(struct.pack('<3f', *normal))
            colors.extend((*rgb.to_bytes(3, 'big'), finish))
            # U below -1 selects vertex colour. Retain a unit square for
            # the vent material without adding another UV stream.
            uv.extend(struct.pack('<2f', st[0] - 3, st[1]))
        indices.extend(struct.pack('<6I', start, start+1, start+2, start, start+2, start+3))

    def box(x, y, z, w, h, d, rgb, finish=steel):
        center = (x, y, z)
        size = (w, h, d)
        for axis in range(3):
            for sign in (-1, 1):
                n = [0, 0, 0]
                n[axis] = sign
                vertices = []
                for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    offset = [a, b, sign]
                    offset = offset[2-axis:] + offset[:2-axis]
                    vertices.append(tuple(c + s*k*.5 for c, s, k in zip(center, size, offset)))
                quad(vertices, n, rgb, finish)

    # Raised thresholds and tiled risers. Recess the top course under the door.
    reach = front - edge
    box(0, .085, front - .44*reach, 14.76, .17, .88*reach, 0x9C8873, cement)
    box(0, .21, front - .27*reach, 14.65, .09, .54*reach, 0xCEBBA3, cement)
    if style in ('office', 'luxury'):
        # Slim canopy with a bronze fascia and paired aluminium entrance stiles.
        box(0, 2.7, front - .42*reach, 6.1, .12, .84*reach, 0x293845)
        box(0, 2.71, front - .85*reach, 6.18, .085, .05, 0xD2A569, brass)
        for x in (-2.95, -1.48, 1.48, 2.95):
            box(x, 1.46, front - .08, .085, 2.46, .16, 0x667477)
        for x in (-2.6, 2.6):
            box(x, 3.04, front - .31, .045, .68, .045, 0x39414A)
    else:
        # Rainwater leader, stand-off collars and a wall-mounted service meter.
        x = side * 7.16
        top = min(roof, lintel + 6.1)
        box(x, top*.5, front - .16, .115, top-.1, .13, 0x526063)
        for i in range(1, math.ceil(top/1.55)):
            box(x, i*1.55, front - .13, .19, .065, .26, 0xB9A58A)
        box(x - side*.35, 1.56, front - .14, .47, .64, .24, 0x748379)
        box(x - side*.35, 1.66, front - .27, .32, .19, .04, 0x253337)
        box(x - side*.35, 1.33, front - .268, .34, .04, .03, 0xECAA52, brass)

    # Reveals cast real shadows along the shop corners and below upper floors.
    for x in (-7.33, 7.33):
        box(x, lintel*.5, front - .055, .19, lintel, .115, 0xBAA48D, cement)
    depth = min(.46, .7*reach)
    box(0, lintel+.13, front-depth*.5, 14.86, .14, depth, 0xD1BEA2, cement)
    if style in ('old', 'suburb', 'mill'):
        # Compressor on brackets. The grille has its own shader for concentric
        # rings and slats, so it costs only a single extra quad.
        x, y = -side * 5.82, lintel + .78
        box(x, y, front-.24, 1.24, .78, .48, 0xDCD5BC, cement)
        for dx in (-.43, .43):
            box(x+dx, y-.423, front-.28, .075, .08, .56, 0x594C43)
        z = front-.49
        quad([(x-.57,y-.33,z),(x+.57,y-.33,z),(x+.57,y+.33,z),(x-.57,y+.33,z)],
             (0,0,-1), 0x354449, grille)
