#!/usr/bin/env python3
"""List (or turn into sky) world faces that only face sealed-off parts of a map:
empty space that no player start, landmark, monster or item shares (flood fill
through empty/water space at 16 units, sky and solid block). Such fake rooms
and buildings are only ever hidden by Half-Life's VIS; a modern renderer that
draws more can show them hanging in the sky.

usage: bsp_sealed_faces.py in.bsp [out.bsp [tex1,tex2,...]]
  with out.bsp: those faces -> sky (only the listed textures, when given)
"""
import struct, sys, re, numpy as np
from scipy import ndimage
src = sys.argv[1]; d = bytearray(open(src, 'rb').read())
L = lambda i: struct.unpack_from('<2i', d, 4 + i * 8)
po, pl = L(1); P = np.array([struct.unpack_from('<4f', d, po + i * 20) for i in range(pl // 20)])
no, nl = L(5); N = np.array([struct.unpack_from('<i2h', d, no + i * 24) for i in range(nl // 24)])
lo, ll = L(10); LC = np.array([struct.unpack_from('<i', d, lo + i * 28)[0] for i in range(ll // 28)])
mo, ml = L(14); bmin = np.array(struct.unpack_from('<3f', d, mo)); bmax = np.array(struct.unpack_from('<3f', d, mo + 12))
def contents(pts):
    n = np.zeros(len(pts), np.int64); done = np.zeros(len(pts), bool); out = np.zeros(len(pts), np.int64)
    while not done.all():
        a = ~done; nn = n[a]
        pl_ = P[N[nn, 0]]
        side = (pts[a] * pl_[:, :3]).sum(1) - pl_[:, 3] >= 0
        nxt = np.where(side, N[nn, 1], N[nn, 2])
        n[a] = nxt
        leaf = nxt < 0
        idx = np.where(a)[0][leaf]
        out[idx] = LC[-nxt[leaf] - 1]; done[idx] = True
    return out
G = 16
xs, ys, zs = [np.arange(bmin[i] - 8, bmax[i] + 8, G) for i in range(3)]
X, Y, Z = np.meshgrid(xs, ys, zs, indexing='ij')
pts = np.stack([X.ravel(), Y.ravel(), Z.ravel()], 1)
c = contents(pts).reshape(X.shape)
free = (c != -2) & (c != -6)            # empty, water, slime, lava
lab, n = ndimage.label(free)
o, l = L(0); ents = d[o:o + l].decode('latin1')
keep = set()
for e in re.findall(r'\{[^}]*\}', ents):
    kv = dict(re.findall(r'"([^"]*)" "([^"]*)"', e))
    if not re.match(r'(info_player|info_landmark|info_teleport_destination|monster_|item_|weapon_|ammo_)', kv.get('classname', '')) or 'origin' not in kv: continue
    p = np.array(list(map(float, kv['origin'].split()[:3])))
    i = np.clip(np.round((p - [xs[0], ys[0], zs[0]]) / G).astype(int), 0, np.array(X.shape) - 1)
    best = None
    for dz in range(0, 6):                 # origins sit on floors: look a bit up
        j = i + [0, 0, dz]
        if j[2] < X.shape[2] and lab[tuple(j)]: best = lab[tuple(j)]; break
    if best: keep.add(best)
to, tl = L(2); nt = struct.unpack_from('<i', d, to)[0]; offs = struct.unpack_from('<%di' % nt, d, to + 4)
names = [bytes(d[to + o2:to + o2 + 16]).split(b'\0')[0].decode('latin1').lower() if o2 >= 0 else '' for o2 in offs]
vo, vl = L(3); V = np.array([struct.unpack_from('<3f', d, vo + i * 12) for i in range(vl // 12)])
eo, el = L(12); E = np.array([struct.unpack_from('<2H', d, eo + i * 4) for i in range(el // 4)])
so, sl = L(13); SE = np.array(struct.unpack_from('<%di' % (sl // 4), d, so))
xo, xl = L(6); ntex = xl // 40; tinfo = [struct.unpack_from('<i', d, xo + i * 40 + 32)[0] for i in range(ntex)]
sky = [i for i in range(ntex) if names[tinfo[i]].startswith('sky')]
fo, fl = L(7); ff, nf = struct.unpack_from('<2i', d, mo + 56)
hidden = []
for f in range(ff, ff + nf):
    pn, side, fe, ne, ti = struct.unpack_from('<HHiHH', d, fo + f * 20)
    if names[tinfo[ti]].startswith('sky') or names[tinfo[ti]].startswith('!'): continue
    s = SE[fe:fe + ne]; vs = V[np.where(s >= 0, E[np.abs(s), 0], E[np.abs(s), 1])]
    nrm = P[pn, :3] * (-1 if side else 1)
    samp = np.vstack([vs.mean(0), vs * 0.7 + vs.mean(0) * 0.3]) + nrm * 6
    i = np.clip(np.round((samp - [xs[0], ys[0], zs[0]]) / G).astype(int), 0, np.array(X.shape) - 1)
    labs = {lab[tuple(j)] for j in i} - {0}
    if labs and not (labs & keep):
        hidden.append((f, names[tinfo[ti]], vs.min(0).round(), vs.max(0).round()))
print('%d regions, %d with players/monsters/items; %d faces face sealed-off space' % (n, len(keep), len(hidden)))
from collections import Counter
print(Counter(h[1] for h in hidden).most_common(20))
if len(sys.argv) > 2 and sky:
    only = set(sys.argv[3].lower().split(',')) if len(sys.argv) > 3 else None
    for f, tex, *_ in hidden:
        if only and tex not in only: continue
        struct.pack_into('<H', d, fo + f * 20 + 10, sky[0])
    open(sys.argv[2], 'wb').write(d)
