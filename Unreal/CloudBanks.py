"""Bake a wraparound strip of cumulus silhouettes and their interior paint into an RGB texture."""
import math
import random
import struct


def cloud_banks(path):
    width, height = 2048, 512
    pixels = bytearray(width * height * 3)
    rng = random.Random(2251)

    def dab(cx, cy, rx, ry, value):
        # Heights run up from the horizon. Lay the sunlit shoulder over
        # the last dab, keeping a separate soft mask for swelling in rain.
        for y in range(max(0, int(cy - ry)), min(height, math.ceil(cy + ry))):
            v = (y - cy) / ry
            for x in range(int(cx - rx), math.ceil(cx + rx)):
                u = (x - cx) / rx
                inside = 1 - u*u - v*v
                if inside <= 0:
                    continue
                i = (y * width + x % width) * 3
                # BGR. Blue carries warm thin edges, green the broad planes.
                light = value + .38*v - .13*u
                rim = min(1, max(0, (v - .51) * 3.4))
                alpha = min(1, inside * 7)
                for j, tone in enumerate((rim, light)):
                    pixels[i+j] += round((max(0, min(1, tone))*255 - pixels[i+j])*alpha)
                pixels[i+2] = max(pixels[i+2], round(255 * min(1, inside*2.4)))

    # (bearing along the strip, base height, span, rise). Leave broad
    # openings between the towers and smaller detached wisps above them.
    for x, y, w, h in [(20, 67, 350, 103), (260, 121, 165, 46), (462, 62, 360, 143),
                       (771, 88, 200, 54), (1013, 64, 294, 97), (1305, 134, 230, 75),
                       (1521, 66, 380, 164), (1810, 85, 141, 42)]:
        dab(x, y, .53*w, .14*h, .39)
        for t, rise, size in [(-.33,.18,.20), (-.16,.39,.31), (.03,.54,.46),
                              (.23,.31,.30), (.37,.14,.17), (.12,.19,.24), (-.09,.14,.22)]:
            r = h*size
            cx, cy = x+w*t, y+h*rise
            dab(cx, cy, r*1.22, r, .56)
            for _ in range(5):
                a = rng.uniform(.05, math.pi)
                cr = r*rng.uniform(.15, .47)
                dab(cx+r*math.cos(a), cy+.74*r*math.sin(a), cr*1.32, cr, rng.uniform(.48,.72))
        for _ in range(12):
            dab(x+w*rng.uniform(-.55,.55), y+h*rng.uniform(-.17,.11),
                w*rng.uniform(.04,.25), h*rng.uniform(.013,.09), rng.uniform(.23,.5))
    for _ in range(46):
        dab(rng.randrange(width), rng.randrange(130, 390), rng.randrange(20, 116),
            rng.uniform(1.5, 6), .7)
    path.write_bytes(struct.pack('<BBB9xHHBB', 0, 0, 2, width, height, 24, 32) + pixels)
