#!/usr/bin/env python3
"""Open-air spots under the sky of a GoldSrc map.
usage: sky_spots.py map.bsp [step]  -> prints JSON [[x, y, floor_z, sky_z], ...] (one per area)"""
import struct, sys, json
d = open(sys.argv[1], 'rb').read()
step = int(sys.argv[2]) if len(sys.argv) > 2 else 96
L = lambda i: struct.unpack_from('<2i', d, 4 + i * 8)
po, pl = L(1); planes = [struct.unpack_from('<4fi', d, po + i * 20) for i in range(pl // 20)]
no, nl = L(5); nodes = [struct.unpack_from('<i2h', d, no + i * 24) for i in range(nl // 24)]
lo, ll = L(10); leafs = [struct.unpack_from('<i', d, lo + i * 28)[0] for i in range(ll // 28)]
mo, ml = L(14); mins = struct.unpack_from('<3f', d, mo); maxs = struct.unpack_from('<3f', d, mo + 12)
def contents(p):
    n = 0
    while n >= 0:
        pi, c0, c1 = nodes[n]; nx, ny, nz, dist, t = planes[pi]
        n = c0 if p[0] * nx + p[1] * ny + p[2] * nz - dist >= 0 else c1
    return leafs[-n - 1]
pts = []
for x in range(int(mins[0]), int(maxs[0]), step):
    for y in range(int(mins[1]), int(maxs[1]), step):
        z = int(maxs[2]); seen = False
        while z > mins[2]:
            c = contents((x, y, z))
            if c == -6: seen = True
            elif seen and c == -1:
                z2 = z
                while z2 > mins[2] and contents((x, y, z2)) == -1: z2 -= 16
                if z - z2 >= 96: pts.append((x, y, z2 + 16, z))
                break
            elif seen and c in (-2,): break
            z -= 16
cl = []
for p in pts:
    for c in cl:
        if abs(c[0] - p[0]) < 700 and abs(c[1] - p[1]) < 700 and abs(c[2] - p[2]) < 300: c[3].append(p); break
    else: cl.append([p[0], p[1], p[2], [p]])
out = []
for c in cl:
    ps = c[3]; cx = sum(p[0] for p in ps) / len(ps); cy = sum(p[1] for p in ps) / len(ps)
    out.append(list(min(ps, key=lambda p: (p[0] - cx) ** 2 + (p[1] - cy) ** 2)) + [len(ps)])
print(json.dumps(out))
