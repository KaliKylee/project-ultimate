#!/usr/bin/env python3
"""spr_black_level.py file.spr [...] - additive sprites: palette colours darker than
BLACK go to pure black, the rest is stretched back to full range (in place).

MMod's muzzle flash frames are drawn on (1,0,0), not (0,0,0); in an additive sprite that
adds nothing in GoldSrc, but PrimeXT's HDR/tonemapped output lifts it to a visible dark
red square around every flash. Run after spr_fade_edges.py."""
import struct, sys
BLACK = 6
for f in sys.argv[1:]:
    d = bytearray(open(f, 'rb').read())
    if d[:4] != b'IDSP' or struct.unpack_from('<i', d, 4)[0] != 2 or struct.unpack_from('<i', d, 12)[0] != 1:
        continue  # only version 2 additive sprites
    n = struct.unpack_from('<h', d, 40)[0]
    for i in range(n * 3):
        v = d[42 + i]
        d[42 + i] = 0 if v <= BLACK else min(255, round((v - BLACK) * 255 / (255 - BLACK)))
    open(f, 'wb').write(d)
