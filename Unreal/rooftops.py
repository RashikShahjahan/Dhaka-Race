"""Roof fittings for the three pinned facade types, in local building metres."""
import math
import random

from streetscape import CONCRETE, IRON, WOOD, StreetKit, roof


def construction(far):
    """Unfinished deck in place of the Frame family's finished parapet."""
    kit = StreetKit()
    box, tube = kit.box, kit.tube
    cement, steel = (0xAFA291, CONCRETE), (0x6E3826, 71)
    box(0, .11, 0, 15.12, .22, 15.12, cement)
    # The far row of columns has been poured and stripped. The near edge
    # still has tied starter bars projecting out of short column stubs.
    for i, x in enumerate((-6.9, -2.3, 2.3, 6.9)):
        for z in (-6.53, 6.53):
            h = 3.12 if z < 0 or i == 3 else (.86, .42, .58)[i]
            box(x, .22+h/2, z, .46, h, .46, cement)
            for dx in (-.14, .14):
                for dz in ((0,) if far else (-.14, .14)):
                    length = (1.11 if h > 2 else 1.91) + .7*dx + .49*dz
                    box(x+dx, .22+h+length/2, z+dz, .041, length, .041, steel)
            if not far:
                for rise in (.32, .78):
                    y = .22+h+rise
                    for sign in (-1, 1):
                        box(x, y, z+sign*.16, .35, .029, .029, steel)
                        box(x+sign*.16, y, z, .029, .029, .35, steel)
    box(0, 3.14, -6.53, 14.27, .40, .48, cement)
    box(6.9, 3.14, 0, .46, .40, 12.60, cement)
    # Brick deliveries stacked in courses on the open side.
    for i, (x, z, count) in enumerate(((-4.4, 4.6, 6), (-4.4, 3.3, 4), (3.9, 5, 3))):
        if far:
            box(x, .22+.072*count, z, 2.16, count*.144, 1.06, (0xA4472A, 76))
            continue
        for row in range(count):
            for j in range(6-int(row == count-1)):
                for k in range(6):
                    if row < count-2 and 0 < j < 5 and 0 < k < 5:
                        continue  # Buried in the stack.
                    if row == count-1 and (j+2*k+i)%5 == 0:
                        continue
                    tint = (0xBD5331, 0x9D4128, 0xCC7348, 0xB35A3E)[(row*3+i+j+2*k)%4]
                    box(x-.9+j*.36, .29+.144*row, z+(k-2.5)*.18+.02*math.sin(j+row), .35, .136, .171, tint)
    # Tied blue sheet sagging between four bamboo posts over the work area.
    def shade(i, j):
        return (-6+i*1.03, 2.76-.085*i-.13*j-.31*math.sin(i*math.pi/5), -5+j*1.38)
    for i in (0, 5):
        for j in (0, 3):
            x, y, z = shade(i, j)
            tube((x, .22, z), (x, y+.15, z), .066, 0xB58249)
    for i in range(5):
        for j in range(3):
            kit.panel([shade(i, j), shade(i, j+1), shade(i+1, j+1), shade(i+1, j)],
                      (0x22688A, 0x287AA1, 0x236F98)[(i+j)%3])
    if not far:
        # Ladder on the inner face of the last shuttered column.
        for dx in (-.42, .42):
            tube((5.63+dx, .22, -4.93), (5.63+dx, 3.9, -6.42), .063, WOOD)
        for rung in range(10):
            box(5.63, .52+.34*rung, -5.05-.138*rung, .92, .09, .11, 0xB8804D)
        for i in range(5):
            a, b = shade(i, 3), shade(i+1, 3)
            kit.panel([a, (a[0], a[1]-.24, a[2]), (b[0], b[1]-.24, b[2]), b], 0x185675)
        for i in range(7):
            box(4.58, .27+i*.104, -2.44, .69, .10, 4.28, WOOD if i%2 else 0xA67A50)
    return kit.arrays()


def dish(kit, x, z, far):
    """A shallow concave reflector tilted skyward on a braced mast."""
    kit.box(x, .12, z, .88, .24, .88, 0x887767)
    kit.tube((x, .23, z), (x, 1.71, z), .072, IRON)
    def ring(r):
        points = []
        for i in range(16):
            u, v = r*math.cos(i*math.tau/16), r*math.sin(i*math.tau/16)
            d = .24*r*r
            points.append((x+u, 1.71+.8*v+.6*d, z-.6*v+.8*d))
        return points
    rim = ring(1)
    for i, a in enumerate(rim):
        kit.panel([(x, 1.71, z), a, rim[(i+1)%16]], (0xDFD8C6, 74))
    if not far:
        for i, a in enumerate(rim):
            kit.tube(a, rim[(i+1)%16], .027, 0x82796E, 4)
        feed = (x, 2.29, z+.82)
        for i in (10, 14):
            kit.tube(rim[i], feed, .026, IRON, 4)
        kit.tube(feed, (x, 2.38, z+.94), .10, 0x476070)


def residential(garden, far):
    """The stair head occupies the back right. Leave its door at z=.48 clear."""
    kit = StreetKit()
    x, z = (-4.6, 3.91) if garden else (4.65, -3.54)
    if far:
        kit.box(x, .285, z, 2.61, .57, 2.61, 0xAC9C89)
        kit.tube((x, .57, z), (x, 2.78, z), 1.13, 0x263344, 10)
        kit.tube((x, 2.78, z), (x, 3.08, z), .54, 0x344454, 8)
    else:
        kit.module(roof(False).arrays(), x, 0, z)
    if garden:
        dish(kit, -4.67, -.75, far)
        if not far:
            for i in range(3):
                kit.box(-2.51, .035, .37+i*1.19, .9, .07, 1.04, 0xAA9479)
    else:
        # Reuse the folded laundry and sag of the street clothesline at
        # a lower height. Its arms project from the freestanding posts.
        for px in (-5.8, -.6):
            kit.box(px, 1.26, -2.3, .1, 2.52, .1, IRON)
        wash = StreetKit()
        wash.washing(0, random.Random(117))
        kit.module(wash.arrays(), -3.2, -3.55, -2.3)
        for i in range(4):
            px, pz = -5.54, 1.29+i*1.31
            kit.tube((px, 0, pz), (px, .77, pz), .52, 0xA24A2F, 8)
            kit.tube((px, .74, pz), (px, .88, pz), .58, 0xC77149, 8)
            for j in range(7):
                a = j*2.4
                dx, dz = math.cos(a), math.sin(a)
                h = (1.41, 2.04, 1.55, 1.83)[i]+.33*math.sin(i*2+j)
                kit.panel([(px, .88, pz), (px+.55*dx-.24*dz, h-.46, pz+.55*dz+.24*dx),
                           (px+.73*dx, h, pz+.73*dz), (px+.55*dx+.24*dz, h-.46, pz+.55*dz-.24*dx)],
                          (0x466333, 0x76943F, 0x537633)[j%3])
    return kit.arrays()
