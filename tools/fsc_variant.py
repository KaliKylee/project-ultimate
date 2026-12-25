#!/usr/bin/env python3
"""fsc_variant.py fscientist.mdl - adds skin 1 to the female scientist: another look for her
"Scarlet" head (body 3): a magenta shirt with a dark striped tie, and long dark-brown hair
instead of the dark blue. The other textures (coat, face, hands, legs) are shared.

The model's textures are copied for skin 1 where they change (front of the coat with the
shirt, collar, hair, the face texture's hair edges) and a second skin family is written
that points at them. In place. scientist.cpp picks it (Ult_FscVariant)."""
import struct, sys, colorsys
import numpy as np
from PIL import Image

path = sys.argv[1]
d = bytearray(open(path, 'rb').read())
numtex, texindex, texdataindex, numskinref, numfam, skinindex = struct.unpack_from('<6i', d, 180)
if numfam != 1:
    sys.exit('already has %d skin families' % numfam)

texs = []
for i in range(numtex):
    o = texindex + i * 80
    nm = bytes(d[o:o + 64]); fl, w, h, ix = struct.unpack_from('<iiii', d, o + 64)
    texs.append([nm, fl, w, h, bytes(d[ix:ix + w * h + 768])])
names = [t[0].split(b'\0')[0].decode('latin1').lower() for t in texs]
fam0 = list(struct.unpack_from('<%dh' % numskinref, d, skinindex))


def get(i):
    nm, fl, w, h, data = texs[i]
    idx = np.frombuffer(data, np.uint8, w * h).reshape(h, w)
    pal = np.frombuffer(data, np.uint8, 768, w * h).reshape(256, 3)
    return pal[idx].astype(np.float32)


def hsv(rgb):
    r, g, b = [rgb[..., k] / 255.0 for k in range(3)]
    mx = np.maximum(np.maximum(r, g), b); mn = np.minimum(np.minimum(r, g), b); df = mx - mn + 1e-6
    hh = np.where(mx == r, ((g - b) / df) % 6, np.where(mx == g, (b - r) / df + 2, (r - g) / df + 4)) * 60
    return hh, np.where(mx > 0, (mx - mn) / (mx + 1e-6), 0), mx


def from_hsv(hh, s, v):
    c = v * s; x = c * (1 - np.abs((hh / 60) % 2 - 1)); m = v - c
    k = (hh // 60).astype(int) % 6
    r = np.choose(k, [c, x, 0 * c, 0 * c, x, c]); g = np.choose(k, [x, c, c, x, 0 * c, 0 * c]); b = np.choose(k, [0 * c, 0 * c, x, c, c, x])
    return np.stack([r + m, g + m, b + m], -1) * 255


def recolor(rgb, sel, hue, sat_mul, sat_min, val_mul):
    hh, s, v = hsv(rgb)
    out = from_hsv(np.full_like(hh, hue), np.clip(np.maximum(s * sat_mul, sat_min), 0, 1), np.clip(v * val_mul, 0, 1))
    return np.where(sel[..., None], out, rgb)


def put(i, rgb):
    """a copy of texture i with new pixels; returns its index"""
    nm, fl, w, h, _ = texs[i]
    img = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)).quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
    pal = (img.getpalette() + [0] * 768)[:768]
    base = names[i].replace('.bmp', '')[:50]
    texs.append([(base + '_v2.bmp').encode().ljust(64, b'\0'), fl, w, h, np.asarray(img, np.uint8).tobytes() + bytes(pal)])
    return len(texs) - 1


fam1 = list(fam0)

def swap(name, fn):
    i = names.index(name)
    j = put(i, fn(get(i)))
    fam1[:] = [j if r == i else r for r in fam1]

blue = lambda rgb: (lambda hh, s, v: (hh > 185) & (hh < 250) & (s > 0.12))(*hsv(rgb))


def front(rgb):
    # the blue shirt -> magenta
    out = recolor(rgb, blue(rgb), 322, 1.5, 0.42, 1.0)
    # a dark grey tie with lighter diagonal stripes, from the collar down to the belt
    h, w = rgb.shape[:2]
    sx = w / 200.0; sy = h / 200.0
    cx = 54 * sx
    for y in range(int(14 * sy), int(93 * sy)):
        t = (y - 14 * sy) / (79 * sy)
        half = (1.6 + 2.2 * t) * sx if t < 0.92 else (3.8 * (1 - (t - 0.92) / 0.08 * 0.8)) * sx
        if y < 18 * sy:
            half = 2.6 * sx	# the knot
        for x in range(int(cx - half - 1), int(cx + half + 2)):
            if 0 <= x < w and abs(x - cx) <= half + 0.5:
                stripe = ((x + y) // max(2, int(3 * sx))) % 3 == 0
                shade = 0.85 + 0.15 * (1 - abs(x - cx) / (half + 0.5))
                c = (np.array([88, 90, 98]) if stripe else np.array([46, 47, 54])) * shade
                if y < 18 * sy: c = np.array([58, 59, 66])
                out[y, x] = c
    return out


def collar(rgb):
    return recolor(rgb, blue(rgb), 322, 1.5, 0.42, 1.0)


def hair(rgb):
    hh, s, v = hsv(rgb)
    return recolor(rgb, (s > 0.08) | (v < 0.5), 22, 0.9, 0.55, 1.15)


def face(rgb):
    hh, s, v = hsv(rgb)
    sel = (hh > 200) & (hh < 270) & (s > 0.2)	# the dark blue hair at the edges, not the skin
    return recolor(rgb, sel, 22, 0.9, 0.55, 1.15)


swap('w_full_front.bmp', front)
swap('w_sci_collar1.bmp', collar)
swap('scarlet_hair.bmp', hair)
swap('scarlet_face.bmp', face)

# write: texture headers, skin table, then the pixels last
while len(d) % 4: d.append(0)
hdr_at = len(d); d.extend(b'\0' * (80 * len(texs)))
skin_at = len(d)
for row in (fam0, fam1):
    d.extend(struct.pack('<%dh' % numskinref, *row))
while len(d) % 4: d.append(0)
data_at = len(d)
for i, (nm, fl, w, h, data) in enumerate(texs):
    at = len(d); d.extend(data)
    struct.pack_into('<64siiii', d, hdr_at + i * 80, nm, fl, w, h, at)
struct.pack_into('<6i', d, 180, len(texs), hdr_at, data_at, numskinref, 2, skin_at)
struct.pack_into('<i', d, 72, len(d))
open(path, 'wb').write(d)
print('%s: skin 1 added (%d textures)' % (path, len(texs)))
