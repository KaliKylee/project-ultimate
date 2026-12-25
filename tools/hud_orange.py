#!/usr/bin/env python3
"""Make the HUD and crosshair orange like Half-Life.
Delta Particles' HUD sprites are drawn in purple; the HUD tints sprites with
hud_color (orange), so purple came out red. Turn every coloured HUD sprite's
palette into a white/grey ramp (the tint then gives Half-Life orange) and
paint the crosshairs orange directly (they are drawn untinted).
usage: hud_orange.py SPRITES_DIR"""
import struct, sys, os, glob, re

def load_names(d):
    names = set()
    for t in glob.glob(os.path.join(d, '*.txt')):
        for line in open(t, errors='ignore'):
            parts = line.split()
            if len(parts) >= 3:
                names.add(parts[2].lower())
    return names

def recolor(path, fn):
    d = bytearray(open(path, 'rb').read())
    if d[:4] != b'IDSP' or struct.unpack_from('<i', d, 4)[0] != 2:
        return False
    n = struct.unpack_from('<h', d, 40)[0]
    for i in range(n):
        o = 42 + i * 3
        if i == n - 1 and n == 256 and d[o:o + 3] == b'\x00\x00\xff':
            continue        # transparent colour of indexalpha sprites
        d[o:o + 3] = bytes(fn(*d[o:o + 3]))
    open(path, 'wb').write(d)
    return True

def coloured(path):
    d = open(path, 'rb').read()
    n = struct.unpack_from('<h', d, 40)[0]
    sat = 0
    for i in range(n):
        r, g, b = d[42 + i * 3:45 + i * 3]
        sat += max(r, g, b) - min(r, g, b)
    return sat / max(n, 1) > 12

def main():
    sd = sys.argv[1]
    names = load_names(sd)
    for f in sorted(glob.glob(os.path.join(sd, '*.spr'))):
        base = os.path.basename(f)[:-4].lower()
        if base == 'crosshairs':
            recolor(f, lambda r, g, b: (lambda v: (v, v * 160 // 255, 0))(max(r, g, b)))
            print('crosshairs -> orange')
        elif base in names and coloured(f):
            recolor(f, lambda r, g, b: (int(255 * (max(r, g, b) / 255.0) ** 2.2),) * 3)
            print(base, '-> white (tinted orange by the HUD)')

main()
