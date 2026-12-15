"""Add close-range fittings to the stock building shells in DHK2 local axes."""
import math
import struct

from streetscape import StreetKit


class Facade(StreetKit):
    def box(self, x, y, z, w, h, d, rgb, finish=71):
        super().box(x, y, z, w, h, d, (rgb, finish))


def lobby(kit, style, variant, front, lintel, roof):
    # Retain the original overhang immediately beneath each bilingual nameplate.
    # The office and apartment lintels differ by an entire metre.
    office = style == 'office'
    trim = (0xB6844F, 0x457677, 0x96603E)[variant]
    alloy, light = (trim, 74), (0xFFDC9C, 0)
    head = lintel - 1.38
    box = kit.box
    box(0, head-.033, front-.752, 6.28, .067, .06, trim, 74)
    box(0, head-.024, front-.56, 5.68, .036, .065, *light)
    # Recessed pairs of fluted posts, with uplights and raised kick plates.
    for sign in (-1, 1):
        x = sign*2.72
        box(x, head/2, front-.20, .51, head, .39, 0x303638)
        for i in range(-2, 3):
            box(x+i*.095, head/2, front-.43, .044, head, .11, trim, 74)
        box(x, .4, front-.27, .55, .29, .52, 0x303638)
        box(x, 1.65, front-.50, .16, .79, .10, 0x283033)
        box(x, 1.65, front-.56, .096, .61, .03, *light)
        for y in (.39, head-.11):
            box(sign*1.15, y, front-.107, 2.25, .061, .092, trim, 74)
        for k in (1.22, 2.3):
            box(sign*k, head/2, front-.075, .058, head, .15, 0x42535C)
        if not office:
            # Timber sun screens on the two solid walls beside the glass doors.
            for k in range(10):
                box(sign*(3.42+.35*k), 1.92, front-.108, .082, 3.18, .21, 0x844B30, 255)
        else:
            # Narrow louvres pick up the rhythm of the curtain wall.
            for k in range(1+variant, 6):
                box(sign*(3.77+.53*k), 2.18, front-.20, .085, 4.34, .39, trim, 74)
    if office:
        # Projecting mullions and horizontal sun shelves at the painted floor lines.
        floors = (12, 9, 10)[variant]
        for floor in range(1, floors):
            y = lintel + (roof-lintel)*floor/floors
            box(0, y, front-.26, 14.78, .085, .52, 0x394752)
            box(0, y+.01, front-.53, 14.79, .07, .04, trim, 74)
        for i in range(-5, 6, 2):
            box(i*1.24, (roof+lintel)/2, front-.088, .064, roof-lintel, .17, 0x495560)
    else:
        # Paired handrails at the entry.
        for sign in (-1, 1):
            x = sign*2.23
            kit.tube((x, .24, front-.72), (x, .94, front-.72), .032, alloy)
            kit.tube((x, .94, front-.72), (x, .94, front-.08), .032, alloy)


def loading_bay(kit, variant, front):
    box = kit.box
    trim = (0x8C3328, 0x22505E, 0x5D2731)[variant]
    # The back plate also reads as a closed door beyond the instancing range.
    box(0, 1.85, front-.042, 3.97, 3.22, .08, 0x526166)
    box(0, 3.59, front-.18, 4.18, .29, .35, trim)
    for sign in (-1, 1):
        x = 2.02*sign
        box(x, 1.87, front-.111, .18, 3.18, .22, trim)
        # Rubber dock guards and diagonal safety stripes on the jambs.
        box(x, .82, front-.19, .23, 1.15, .34, 0x252928)
        for i in range(4):
            y = .33+i*.256
            kit.panel([(x+dx, y+dy, front-.365) for dx, dy in
                       ((-.113, 0), (.113, .103), (.113, .229), (-.113, .126))], (0xEFAA33, 255))
        # Recessed banks of tilted vent blades below the striped awnings.
        x = sign*4.72
        box(x, 1.95, front-.049, 2.73, 1.26, .092, 0x162227)
        for k in range(7):
            y = 1.4+k*.17
            kit.panel([(x+dx, y+dy, front+dz) for dx, dy, dz in
                       ((-1.32, 0, -.19), (1.32, 0, -.19),
                        (1.32, .127, -.098), (-1.32, .127, -.098))], (0x516366, 71))
        for dx in (-1.36, 0, 1.36):
            box(x+dx, 1.95, front-.118, .068, 1.32, .19, trim)
        box(sign*1.45, 3.60, front-.365, .59, .093, .05, 0xFFE2AB, 0)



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
    cement, brass = 72, 74

    kit = Facade()
    box = kit.box

    # Raised thresholds and tiled risers. Recess the top course under the door.
    reach = front - edge
    box(0, .085, front - .44*reach, 14.76, .17, .88*reach, 0x9C8873, cement)
    box(0, .21, front - .27*reach, 14.65, .09, .54*reach, 0xCEBBA3, cement)
    if style in ('office', 'luxury'):
        lobby(kit, style, int(variant), front, lintel, roof)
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
        # Conduit behind the instanced condenser installed in World.cpp.
        x = -side * 6.56
        box(x, lintel+.88, front-.055, .095, 1.34, .1, 0xD3C8B2)
        box(x+side*.19, lintel+1.5, front-.055, .45, .1, .1, 0xD3C8B2)
    if style == 'mill':
        loading_bay(kit, int(variant), front)

    start = len(xyz) // 12
    xyz.extend(kit.xyz)
    normals.extend(kit.normals)
    colors.extend(kit.colours)
    uv.extend(kit.uv)
    indices.extend(b''.join(struct.pack('<I', start+i) for i, in struct.iter_unpack('<I', kit.faces)))
