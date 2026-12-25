#!/usr/bin/env python3
"""Convert an index-alpha GoldSrc sprite (texFormat 2: colour = palette[255],
pixel index = opacity) into an additive one (texFormat 1) whose palette is a
ramp from black to that colour - looks the same, but every renderer draws it
(PrimeXT ignores index alpha).   usage: spr_indexalpha_to_additive.py in.spr out.spr"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
ident, ver, typ, fmt = struct.unpack_from('<4s3i', d, 0)
if fmt != 2:
    print('%s: texFormat %d, nothing to do' % (sys.argv[1], fmt)); open(sys.argv[2], 'wb').write(d); sys.exit()
hdr = 40 if ver == 2 else 36
n = struct.unpack_from('<h', d, hdr)[0]
pal = hdr + 2
r, g, b = d[pal + 255 * 3:pal + 255 * 3 + 3]
for i in range(n):
    k = i / 255.0
    d[pal + i * 3:pal + i * 3 + 3] = bytes((int(r * k), int(g * k), int(b * k)))
struct.pack_into('<i', d, 12, 1)
open(sys.argv[2], 'wb').write(d)
print('%s -> additive (colour %d %d %d)' % (sys.argv[2], r, g, b))
