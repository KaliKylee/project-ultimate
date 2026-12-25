#!/usr/bin/env python3
"""Additive sprites whose frames are cut off by the frame border (bright fire
touching the edge, e.g. MMod's 128px muzzle flashes): fade every frame to black
over the outer EDGE pixels, so no square outline shows (PrimeXT's HDR/bloom made
the cut edges stand out as a red/orange box).

usage: spr_fade_edges.py [--check] file.spr [...]   (in place)
"""
import struct, sys, numpy as np
EDGE = 0.28   # share of the frame size the fade covers
def frames(d):
    ver, typ, tf, rad, w, h, nf, beam, sync = struct.unpack_from('<iiifiiifi', d, 4)
    o = 40; n = struct.unpack_from('<h', d, o)[0]
    pal = np.frombuffer(d[o + 2:o + 2 + n * 3], np.uint8).reshape(-1, 3).astype(float); o += 2 + n * 3
    out = []
    for i in range(nf):
        g = struct.unpack_from('<i', d, o)[0]; o += 4
        cnt = 1
        if g:
            cnt = struct.unpack_from('<i', d, o)[0]; o += 4 + 4 * cnt
        for k in range(cnt):
            fw, fh = struct.unpack_from('<ii', d, o + 8); o += 16
            out.append((o, fw, fh)); o += fw * fh
    return tf, pal, out
check = sys.argv[1] == '--check'
for f in sys.argv[2 if check else 1:]:
    d = bytearray(open(f, 'rb').read())
    if d[:4] != b'IDSP' or struct.unpack_from('<i', d, 4)[0] != 2: continue
    tf, pal, fr = frames(d)
    if tf != 1: continue
    lum = pal.max(1)
    worst = 0
    for o, w, h in fr:
        px = np.frombuffer(bytes(d[o:o + w * h]), np.uint8).reshape(h, w)
        e = np.concatenate([px[:6].ravel(), px[-6:].ravel(), px[:, :6].ravel(), px[:, -6:].ravel()])
        worst = max(worst, lum[e].max())
    if check:
        print('%-40s edge max %3d' % (f, worst)); continue
    if worst < 12: continue
    # nearest palette entry for every (index, fade level)
    levels = np.linspace(0, 1, 17)
    lut = np.zeros((17, len(pal)), np.uint8)
    for li, s in enumerate(levels):
        t = pal * s
        lut[li] = ((t[:, None, :] - pal[None, :, :]) ** 2).sum(-1).argmin(1)
    for o, w, h in fr:
        px = np.frombuffer(bytes(d[o:o + w * h]), np.uint8).reshape(h, w)
        y = np.minimum(np.arange(h), np.arange(h)[::-1])[:, None] / (EDGE * h)
        x = np.minimum(np.arange(w), np.arange(w)[::-1])[None, :] / (EDGE * w)
        sm = lambda t: (lambda c: c * c * (3 - 2 * c))(np.clip(t, 0, 1))
        fade = sm(x) * sm(y)          # soft, rounded corners: no square outline
        li = np.round(fade * 16).astype(int)
        d[o:o + w * h] = lut[li, px].astype(np.uint8).tobytes()
    open(f, 'wb').write(d)
    print('faded', f, 'edge max was', int(worst))
