"""Ground floor joinery for the Blender building library."""
import math

from streetscape import StreetKit


class Facade(StreetKit):
    def box(self, x, y, z, w, h, d, rgb, finish=71):
        super().box(x, y, z, w, h, d, (rgb, finish))


def lobby(kit, style, variant, front, lintel):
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
    if not office:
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



def valance(kit, left, right, z, count, trim):
    # Scalloped cloth with a stitched hem, below the stock striped awning.
    for i in range(count):
        top, seam, hem = [], [], []
        for k in range(7):
            x = left+(right-left)*(i+k/6)/count
            y = 2.04-.113*math.sin(math.pi*k/6)
            top.append((x, 2.09, z))
            seam.append((x, y, z-.014))
            hem.append((x, y-.022, z-.018))
        kit.strip(top, seam, [(trim, 255)]*6)
        kit.strip(seam, hem, [(0xF5D89E, 255)]*6)


def display_stand(kit, x, z, height, jewellery):
    # Turned necklace stands and lidded sweet jars share an elliptical profile.
    if jewellery:
        rows = [(0, .21), (.1, .21), (.52, .31), (.75, .26), (.85, .135), (1, .135)]
        finishes = [0xA27142, 0x27212F, 0x332537, 0x38283A, 0x241E27]
    else:
        rows = [(0, .14), (.08, .182), (.73, .182), (.83, .145), (.93, .165), (1, .05)]
        finishes = [0x673931, 0xB9682F, 0xE9BC6F, 0x89352A, 0xD19649]
    last = None
    for i, (h, r) in enumerate(rows):
        ring = [(x+r*math.cos(k*math.pi/6), 1.001+h*height,
                 z+r*(.55 if jewellery else 1)*math.sin(k*math.pi/6)) for k in range(12)]
        if last:
            kit.strip(last+last[:1], ring+ring[:1], [finishes[i-1]]*12)
        last = ring
    kit.panel(last[::-1], finishes[-1])
    if jewellery:
        for side in (-1, 1):
            chain = [(x+side*dx, 1+h*height, z+dz) for dx, h, dz in
                     ((.146, .88, 0), (.173, .70, -.139), (.10, .44, -.175), (0, .35, -.175))]
            for a, b in zip(chain, chain[1:]):
                kit.tube(a, b, .017, (0xFFCE54, 74))
        kit.box(x, 1+.31*height, z-.174, .085, .105, .032, 0xFFBF42, 74)
    else:
        kit.box(x, 1+.42*height, z-.176, .17, .115, .018, 0xFFE8BA, 255)


def retail(kit, old, variant):
    # Match each counter to the trade painted on its original sign atlas.
    z = -8.24 if old else -7.48
    trim = ((0x94262A, 0x163C70, 0x72302D, 0x16513B) if old else
            (0x127458, 0xA72D58, 0x2A4482))[variant]
    if old:
        if variant == 2:  # goldsmith's straight sun hood
            kit.box(-2.82, 2.46, -8.31, 9.02, .13, 1.3, trim)
            kit.box(-2.82, 2.42, -8.97, 9.08, .08, .04, 0xE7B451, 74)
        else:
            end, depth = {0: (2.43, -8.95), 1: (2.05, -8.70), 3: (2.49, -8.83)}[variant]
            valance(kit, -7.39, end, depth-.01, 18, trim)
            if variant == 1:
                valance(kit, 2.15, 7.39, -8.62, 10, trim)
    else:
        valance(kit, -7.43, 7.43, -7.51, 28, trim)
    for x in (-4.74, 4.46):
        # Fielded panels under the stone counters and concealed task lights.
        for j in (-1, 0, 1):
            kit.box(x+j*1.32, .56, z-.167, 1.22, .535, .043, trim)
            kit.box(x+j*1.32, .56, z-.195, 1.11, .42, .024, 0x693E2D, 255)
        kit.box(x, .84, z-.205, 4.08, .036, .032, 0xDCAC61, 74)
        kit.box(x, 2.19, z-.03, 3.88, .085, .19, 0x363535)
        kit.box(x, 2.14, z+.025, 3.52, .028, .066, 0xFFE6AD, 0)
        for dx in (-1.92, 1.92):
            kit.tube((x+dx, .99, z-.088), (x+dx, 2.69 if old else 2.44, z-.088), .038, (0xA98558, 74))
    if old and variant == 2:
        for j, h in enumerate((.55, .77, .63)):
            display_stand(kit, -5.62+.86*j, z, h, True)
    if (old and variant in (0, 2)) or (not old and variant == 0):
        for j, h in enumerate((.43, .51, .39)):
            display_stand(kit, (-5.43 if old and variant == 0 else 3.74)+.45*j, z, h, False)
    if old and variant == 3:
        # Printed cloth bolts, the fabric wrapped around an exposed paper core.
        for j, tint in enumerate((0xAD2647, 0x178875, 0xE89E25, 0x404680, 0xBD3625, 0xD07795)):
            x = -5.93+.43*j
            top = 1.51+.11*(j%3)
            kit.tube((x, 1, z), (x, top, z), .192, tint, 10)
            kit.tube((x, top-.105, z), (x, top-.062, z), .195, (0xF6CE74, 74), 10)
            kit.tube((x, top, z), (x, top+.047, z), .069, 0xBE9166, 8)
    if old and variant == 1:
        for j, tint in enumerate((0xAB5226, 0x28615F, 0x82422B)):
            x = -5.73+j*.98
            kit.box(x, 1.28, z, .87, .56, .35, tint, 255)
            kit.box(x, 1.58, z, .28, .088, .06, 0x3E2D25)
            for dx in (-.265, .265):
                kit.box(x+dx, 1.28, z, .072, .57, .36, 0xDEAC69, 74)
