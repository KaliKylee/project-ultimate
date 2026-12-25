#!/usr/bin/env python3
"""make_p2_fx.py <nathans texture export dir> <game dir>
Postal 2's own fluid look (nathans.utx: urinepour, UrinePuddle, pukesplat, drips1 - exported with
UE Viewer) for the Postal moves:
  sprites/p2_urine.spr   the stream: a beam sprite (additive) - urinepour's yellow blobs over a
                         soft yellow core, so the stream is continuous but blobby like Postal's
  sprites/p2_puke.spr    the same for vomit (pukesplat's orange-brown chunks)
  gfx/decals/p2urine1-3  urine puddles (PrimeXT decals, group "p2urine"): UrinePuddle's shape
  gfx/decals/p2drip1-2   small drops (group "p2drip") under people who were pissed on
  gfx/decals/p2puke1-2   vomit splats (group "p2puke"): the two halves of pukesplat
  gfx/decals/p2wet1      a wet patch on people (studio decal, group "p2wet")
The groups are added to gfx/decals/decalinfo.txt (once)."""
import sys, os, struct
import numpy as np
from PIL import Image, ImageFilter

src, game = sys.argv[1], sys.argv[2]
load = lambda n: Image.open(os.path.join(src, n + '.tga')).convert('RGBA')

def write_tga(path, im):
    a = np.array(im.convert('RGBA'))
    h, w = a.shape[:2]
    hdr = struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, w, h, 32, 8 | 0x20)
    open(path, 'wb').write(hdr + a[:, :, [2, 1, 0, 3]].tobytes())

def write_spr(path, rgb):
    """Half-Life sprite v2, one frame, additive, parallel-oriented (beam texture)"""
    q = rgb.convert('RGB').quantize(colors=255, method=Image.MEDIANCUT)
    pal = (q.getpalette() or [])[:765]; pal += [0] * (768 - len(pal))
    w, h = q.size
    d = bytearray(b'IDSP') + struct.pack('<iiifiiifi', 2, 2, 1, (w * w + h * h) ** 0.5 / 2, w, h, 1, 0.0, 0)
    d += struct.pack('<h', 256) + bytes(pal)
    d += struct.pack('<iiiii', 0, -w // 2, h // 2, w, h) + q.tobytes()
    open(path, 'wb').write(d)

def premul(im, gain=1.0):
    """additive sprite colour = colour * alpha (black = invisible)"""
    a = np.array(im).astype(float)
    rgb = a[..., :3] * (a[..., 3:4] / 255.0) * gain
    return Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8), 'RGB')

def stream(blobs, core_rgb, gain):
    W, H = 32, 64
    b = premul(blobs.resize((W, H), Image.LANCZOS), gain)
    x = np.arange(W) - (W - 1) / 2
    core = np.exp(-(x / 6.5) ** 2)[None, :, None] * np.array(core_rgb)[None, None, :] * np.ones((H, 1, 1))
    out = np.clip(np.array(b).astype(float) + core, 0, 255).astype(np.uint8)
    return Image.fromarray(out, 'RGB')

os.makedirs(os.path.join(game, 'sprites'), exist_ok=True)
dec = os.path.join(game, 'gfx', 'decals'); os.makedirs(dec, exist_ok=True)
write_spr(os.path.join(game, 'sprites', 'p2_urine.spr'), stream(load("urinepour"), (140, 115, 18), 3.0))
puke = load('pukesplat')
write_spr(os.path.join(game, 'sprites', 'p2_puke.spr'), stream(puke.crop((0, 0, 32, 32)).rotate(90), (200, 120, 30), 2.6))

# urine puddles: UrinePuddle's shape, yellow, three sizes / shapes
pud = np.array(load('UrinePuddle').resize((128, 128), Image.LANCZOS)).astype(float)
rng = np.random.default_rng(7)
for k in range(3):
    a = pud[..., 3] / 51.0                                   # 0..1
    noise = np.array(Image.fromarray((rng.random((8, 8)) * 255).astype(np.uint8)).resize((128, 128), Image.BICUBIC)).astype(float) / 255
    a = np.clip(a * (0.55 + 0.45 * noise) * 1.1, 0, 1)
    if k: a = np.array(Image.fromarray((a * 255).astype(np.uint8)).rotate(120 * k).transform((128, 128), Image.AFFINE, (1, 0.25 * k, -16 * k, 0, 1 + 0.2 * k, -12 * k))).astype(float) / 255
    rgb = np.zeros((128, 128, 3)); rgb[..., 0] = 205; rgb[..., 1] = 178; rgb[..., 2] = 40
    rgb = rgb * (0.85 + 0.3 * noise[..., None])
    im = np.dstack([np.clip(rgb, 0, 255), a * 135]).astype(np.uint8)
    write_tga(os.path.join(dec, 'p2urine%d.tga' % (k + 1)), Image.fromarray(im, 'RGBA').filter(ImageFilter.SMOOTH))
# drops
drips = load('drips1')
for k, box in enumerate(((0, 0, 16, 16), (0, 16, 16, 32))):
    a = np.array(drips.crop(box).resize((32, 32), Image.LANCZOS)).astype(float)
    im = np.zeros((32, 32, 4)); im[..., 0] = 210; im[..., 1] = 185; im[..., 2] = 45; im[..., 3] = np.clip(a[..., 3] * 0.9, 0, 255)
    write_tga(os.path.join(dec, 'p2drip%d.tga' % (k + 1)), Image.fromarray(im.astype(np.uint8), 'RGBA'))
# vomit splats
for k in range(2):
    half = puke.crop((0, 32 * k, 32, 32 * k + 32)).resize((64, 64), Image.LANCZOS)
    a = np.array(half).astype(float); a[..., 3] = np.clip(a[..., 3] * 1.4, 0, 255)
    write_tga(os.path.join(dec, 'p2puke%d.tga' % (k + 1)), Image.fromarray(a.astype(np.uint8), 'RGBA'))
# a wet patch on clothes
a = pud.copy(); w = np.zeros((128, 128, 4)); w[..., 0] = 170; w[..., 1] = 150; w[..., 2] = 40; w[..., 3] = np.clip(a[..., 3] / 51.0 * 150, 0, 255)
write_tga(os.path.join(dec, 'p2wet1.tga'), Image.fromarray(w.astype(np.uint8), 'RGBA').resize((64, 64), Image.LANCZOS))

info = os.path.join(dec, 'decalinfo.txt')
text = open(info).read() if os.path.exists(info) else ''
if 'p2urine' not in text:
    text += '''
// Project: Ultimate - Postal 2 fluids (tools/p2/make_p2_fx.py)
p2urine
{
	p2urine1	30	30	0.5
	p2urine2	26	26	0.5
	p2urine3	34	34	0.5
}

p2drip
{
	p2drip1		7	7	0.5
	p2drip2		6	6	0.5
}

p2puke
{
	p2puke1		26	26	0.5
	p2puke2		22	22	0.5
}

p2wet
{
	p2wet1		10	10	0.5
}
'''
    open(info, 'w').write(text)
print('postal fluids: sprites/p2_urine.spr, p2_puke.spr, decals p2urine/p2drip/p2puke/p2wet')
