#!/usr/bin/env python3
"""Overcast sky "ult_rainy" from Delta Particles' sky_rainy.mdl cloud textures.

usage: make_rainy_sky.py sky_rainy.mdl OUT_GFX_ENV_DIR [NAME DARKNESS [BASE_SKY_PREFIX]]

Also makes darker storm skies: NAME with DARKNESS (1 = ult_rainy, 0.7 = 30%
darker clouds and haze); with BASE_SKY_PREFIX (e.g. .../gfx/env/cliff) the
faces are that skybox (its canyon walls) darkened and greyed into the storm.

  ult_rainy{rt,bk,lf,ft,up,dn}.tga  the haze behind the clouds: grey, a little
                                     lighter at the horizon, no shapes, so the
                                     faces can't show seams
  ult_rainyclouds.tga                a seamless cloud texture; the skybox shader
                                     draws it as a moving cloud layer overhead
                                     (gl_sky.cpp R_SkyClouds, skybox_fp.glsl)
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl

HAZE_TOP = (70, 73, 78)      # haze high up (mostly hidden by the clouds)
HAZE_HORIZON = (104, 108, 113)

src, out = sys.argv[1], sys.argv[2]
NAME = sys.argv[3] if len(sys.argv) > 3 else 'ult_rainy'
DARK = float(sys.argv[4]) if len(sys.argv) > 4 else 1.0
BASE = sys.argv[5] if len(sys.argv) > 5 else None
os.makedirs(out, exist_ok=True)
d, tex = mdl.texfile(src)
imgs = {}
for t in tex:
    px, pal = mdl.texpixels(d, t)
    im = Image.frombytes('P', (t['w'], t['h']), px); im.putpalette(pal)
    imgs[t['name'].lower()] = np.asarray(im.convert('RGB'), np.float32)

def save(a, name):
    Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(os.path.join(out, name))

# haze faces: brightness by elevation only (top row of a side face = up)
N = 256
top, hor = np.array(HAZE_TOP, np.float32) * DARK, np.array(HAZE_HORIZON, np.float32) * DARK
y = np.linspace(0, 1, N)[:, None, None]
k = np.clip(y / 0.5, 0, 1)                   # 0 at the top edge, 1 at the horizon
side = top * (1 - k) + hor * k
side = np.broadcast_to(side, (N, N, 3)).copy()
def load_base(face):
    for ext in ('.tga', '.bmp'):
        for f in (BASE + face + ext, BASE + face.upper() + ext):
            if os.path.exists(f):
                return np.asarray(Image.open(f).convert('RGB').resize((N, N), Image.BICUBIC), np.float32)
    return None
for f in ('rt', 'bk', 'lf', 'ft'):
    face = side
    b = load_base(f) if BASE else None
    if b is not None:
        # the base skybox's land (lower half) stays, darkened and greyed;
        # its sky (upper half) turns into the haze
        grey = b.mean(2, keepdims=True)
        land = (b * 0.4 + grey * 0.6) * 0.7 * DARK
        mask = np.clip((y - 0.30) / 0.25, 0, 1)
        face = side * (1 - mask) + land * mask
    save(face, '%s%s.tga' % (NAME, f))
save(np.broadcast_to(top, (N, N, 3)).copy(), '%sup.tga' % NAME)
dn = load_base('dn') if BASE else None
save((dn.mean(2, keepdims=True) * 0.5 * DARK).repeat(3, 2) if dn is not None else np.broadcast_to(hor, (N, N, 3)).copy(), '%sdn.tga' % NAME)

# clouds: DP's sky_rainy02 made seamless against its own half-shifted copy
# (cross-fade far from the edges); two octaves in the shader hide the repeat
def seamless(a):
    # horizontally, then vertically: blend with a copy shifted by half, the
    # original wins in the middle (where the copy has its seam), the copy at
    # the edges (where it wraps continuously)
    for axis in (1, 0):
        n = a.shape[axis]
        m = np.sin(np.pi * (np.arange(n) + 0.5) / n) ** 0.6
        m = m[None, :, None] if axis == 1 else m[:, None, None]
        a = a * m + np.roll(a, n // 2, axis) * (1 - m)
    return a

big = imgs['sky_rainy02.bmp']
big = np.asarray(Image.fromarray(big.astype(np.uint8)).resize((1024, 1024), Image.BICUBIC), np.float32)
big = seamless(big) * DARK
save(big, '%sclouds.tga' % NAME)
print(NAME, 'sky written')
