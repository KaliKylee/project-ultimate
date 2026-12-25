#!/usr/bin/env python3
"""Turn world faces into sky (they disappear: the sky shows where they were).

usage: bsp_hide_faces.py in.bsp out.bsp TEXTURE:minx,miny,minz,maxx,maxy,maxz [...]

Every world (model 0) face with that texture lying fully inside the box gets
the map's sky texinfo. Used for fake far-away buildings that Half-Life's VIS
hides but a modern renderer shows hanging in the sky (c2a2g, c2a2h).
"""
import struct, sys

src, dst = sys.argv[1], sys.argv[2]
rules = []
for a in sys.argv[3:]:
    tex, box = a.split(':')
    b = [float(x) for x in box.split(',')]
    rules.append((tex.lower(), b[:3], b[3:]))

d = bytearray(open(src, 'rb').read())
L = lambda i: struct.unpack_from('<2i', d, 4 + i * 8)
to, tl = L(2); n = struct.unpack_from('<i', d, to)[0]; offs = struct.unpack_from('<%di' % n, d, to + 4)
names = [bytes(d[to + o:to + o + 16]).split(b'\0')[0].decode('latin1').lower() for o in offs]
vo, vl = L(3); verts = [struct.unpack_from('<3f', d, vo + i * 12) for i in range(vl // 12)]
eo, el = L(12); edges = [struct.unpack_from('<2H', d, eo + i * 4) for i in range(el // 4)]
so, sl = L(13); se = struct.unpack_from('<%di' % (sl // 4), d, so)
xo, xl = L(6); ntex = xl // 40
tinfo = [struct.unpack_from('<i', d, xo + i * 40 + 32)[0] for i in range(ntex)]
sky = [i for i in range(ntex) if names[tinfo[i]].startswith('sky')]
assert sky, 'map has no sky texinfo'
sky = sky[0]
fo, fl = L(7); mo, ml = L(14); ff, nf = struct.unpack_from('<2i', d, mo + 56)
changed = 0
for f in range(ff, ff + nf):
    o = fo + f * 20
    pl, side, fe, ne, ti = struct.unpack_from('<HHiHH', d, o)
    nm = names[tinfo[ti]]
    vs = [verts[edges[abs(se[fe + k])][0 if se[fe + k] >= 0 else 1]] for k in range(ne)]
    for tex, mn, mx in rules:
        if nm == tex and all(mn[i] - 1 <= v[i] <= mx[i] + 1 for v in vs for i in range(3)):
            struct.pack_into('<H', d, o + 10, sky)
            changed += 1
            break
open(dst, 'wb').write(d)
print('%s: %d faces turned into sky' % (dst, changed))
