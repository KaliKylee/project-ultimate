#!/usr/bin/env python3
"""Time-of-day skies ult_tod_{day,evening,night,sunrise} (drawn by skybox_fp.glsl).
usage: make_tod_sky.py OUT_GFX_ENV_DIR
Writes small placeholder faces (the shader paints the sky) and one seamless
puffy cloud noise texture per sky (<name>clouds.tga, loaded by gl_sky.cpp)."""
import os, sys
import numpy as np
from PIL import Image
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
rng = np.random.default_rng(7)
N = 512
def tile_noise(cells):
    # periodic value noise, smooth (cosine) interpolation
    g = rng.random((cells, cells))
    x = np.arange(N) / N * cells
    i0 = np.floor(x).astype(int); f = x - i0; i1 = (i0 + 1) % cells
    f = (1 - np.cos(f * np.pi)) / 2
    a = g[i0][:, i0]; b = g[i0][:, i1]; c = g[i1][:, i0]; d = g[i1][:, i1]
    fx = f[None, :]; fy = f[:, None]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy
n = sum(tile_noise(c) * w for c, w in ((4, .5), (8, .25), (16, .13), (32, .07), (64, .05)))
n = (n - n.min()) / (n.max() - n.min())
img = Image.fromarray((n * 255).astype(np.uint8)).convert('RGB')
face = Image.new('RGB', (16, 16), (90, 110, 150))
for t in ('day', 'evening', 'night', 'sunrise'):
    name = 'ult_tod_' + t
    img.save(os.path.join(out, name + 'clouds.tga'))
    for f in ('rt', 'bk', 'lf', 'ft', 'up', 'dn'):
        face.save(os.path.join(out, name + f + '.tga'))
print('time-of-day skies written')
