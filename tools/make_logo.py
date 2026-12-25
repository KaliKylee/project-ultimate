#!/usr/bin/env python3
"""ModDB art for Project: Ultimate: Gordon (Half-Life's third-person player.mdl)
holding the crossbow, rendered from the game files, on an original background."""
import sys; sys.path.insert(0, '/home/claude/ultimate/tools')
from mdlrender import *
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import numpy as np, random

V = '/home/claude/winx/valve/models/'
G = MDL(V + 'player.mdl'); X = MDL(V + 'p_crossbow.mdl')
s = G.seq_index('ref_aim_bow')
mats = bone_matrices(G, s, 0, blend=0.3)
xm = bone_matrices(X, 0, 0, {G.bones[i][0]: mats[i] for i in range(G.nb)})
SS = 3
W0, H0 = 300, 420
img = render([(G, triangles(G, mats, body=0)), (X, triangles(X, xm))], W0 * SS, H0 * SS,
             np.array((95, 45, -5), float), (0, 0, 6), fov=44,
             light_dir=(0.5, 0.7, 0.6), ambient=0.32, rim=(1.0, 0.55, 0.15))
gordon = Image.fromarray((img * 255).astype(np.uint8), 'RGBA').resize((W0, H0), Image.LANCZOS)
gordon = gordon.crop(gordon.getbbox())

BON = '/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyrebonum-bold.otf'
ADV = '/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyreadventor-bold.otf'

def background(w, h, seed=3, gc=(0.27, 0.48)):
    rnd = np.random.default_rng(seed)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    base = np.zeros((h, w, 3), np.float32)
    g = 1 - y / h
    base += np.stack([0.06 + 0.05 * g, 0.05 + 0.03 * g, 0.045 + 0.02 * g], -1)
    # concrete panels
    pw = 77
    seam = ((x % pw) < 2) | ((y % 88) < 2)
    base[seam] *= 0.55
    base *= (0.85 + 0.3 * rnd.random((h, w, 1))).astype(np.float32)
    # warm glow behind the hero
    cx, cy = w * gc[0], h * gc[1]
    d = np.sqrt(((x - cx) / (w * 0.35)) ** 2 + ((y - cy) / (h * 0.6)) ** 2)
    glow = np.clip(1 - d, 0, 1) ** 2
    base += glow[..., None] * np.array([0.75, 0.33, 0.06])
    # vignette
    v = np.sqrt(((x - w / 2) / (w * 0.7)) ** 2 + ((y - h / 2) / (h * 0.75)) ** 2)
    base *= np.clip(1.25 - v, 0.25, 1)[..., None]
    return Image.fromarray((np.clip(base, 0, 1) * 255).astype(np.uint8)).convert('RGBA')

def hazard(w, h):
    im = Image.new('RGBA', (w, h), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    for i in range(-h, w + h, 18):
        d.polygon([(i, h), (i + 9, h), (i + 9 + h, 0), (i + h, 0)], fill=(230, 140, 20, 255))
    return im

def gold_text(text, font, size, fill_top=(255, 214, 120), fill_bot=(190, 100, 20), stroke=2):
    f = ImageFont.truetype(font, size)
    bb = f.getbbox(text, stroke_width=stroke)
    w, h = bb[2] - bb[0] + 8, bb[3] - bb[1] + 8
    mask = Image.new('L', (w, h)); ImageDraw.Draw(mask).text((4 - bb[0], 4 - bb[1]), text, font=f, fill=255)
    outl = Image.new('L', (w, h)); ImageDraw.Draw(outl).text((4 - bb[0], 4 - bb[1]), text, font=f, fill=255, stroke_width=stroke, stroke_fill=255)
    grad = np.linspace(0, 1, h)[:, None, None]
    col = np.array(fill_top) * (1 - grad) + np.array(fill_bot) * grad
    col = np.broadcast_to(col, (h, w, 3)).astype(np.uint8)
    out = Image.new('RGBA', (w, h), (20, 10, 4, 0))
    out.putalpha(outl)
    face = Image.fromarray(col).convert('RGBA'); face.putalpha(mask)
    out = Image.alpha_composite(Image.composite(Image.new('RGBA', (w, h), (25, 12, 4, 255)), Image.new('RGBA', (w, h), (0, 0, 0, 0)), outl), face)
    return out

def shadowed(layer, canvas, pos, blur=6, off=(3, 4), alpha=200):
    sh = Image.new('RGBA', layer.size, (0, 0, 0, 0))
    a = layer.split()[3].point(lambda v: v * alpha // 255)
    sh.putalpha(a)
    pad = blur * 3
    big = Image.new('RGBA', (layer.width + 2 * pad, layer.height + 2 * pad), (0, 0, 0, 0))
    big.alpha_composite(sh, (pad, pad)); big = big.filter(ImageFilter.GaussianBlur(blur))
    canvas.alpha_composite(big, (pos[0] + off[0] - pad, pos[1] + off[1] - pad))
    canvas.alpha_composite(layer, pos)

def header(w=616, h=353):
    c = background(w, h)
    gh = int(h * 0.98)
    g = gordon.resize((int(gordon.width * gh / gordon.height), gh), Image.LANCZOS)
    shadowed(g, c, (int(w * 0.04), h - gh + 6), blur=8, off=(6, 2), alpha=170)
    # title block on the right
    t1 = gold_text('PROJECT:', ADV, int(h * 0.085), (235, 235, 235), (160, 160, 160), 2)
    t2 = gold_text('ULTIMATE', BON, int(h * 0.15))
    tx = int(w * 0.42)
    shadowed(t1, c, (tx + 4, int(h * 0.30)))
    shadowed(t2, c, (tx, int(h * 0.30) + t1.height + 2))
    yb = int(h * 0.30) + t1.height + t2.height + 12
    hz = hazard(t2.width, max(6, h // 59)); c.alpha_composite(hz, (tx, yb))
    sub = ImageFont.truetype(ADV, int(h * 0.037))
    d = ImageDraw.Draw(c)
    d.text((tx + 2, yb + int(h * 0.04)), 'A HALF-LIFE MOD FOR XASH3D FWGS', font=sub, fill=(220, 200, 170, 255))
    return c.convert('RGB')

def square(s=512):
    c = background(s, s, seed=7, gc=(0.55, 0.38))
    gh = int(s * 0.80)
    g = gordon.resize((int(gordon.width * gh / gordon.height), gh), Image.LANCZOS)
    shadowed(g, c, ((s - g.width) // 2 + 10, 8), blur=8, off=(5, 2), alpha=170)
    band = Image.new('RGBA', (s, int(s * 0.27)), (12, 8, 6, 225))
    c.alpha_composite(band, (0, s - band.height))
    c.alpha_composite(hazard(s, 6), (0, s - band.height))
    t1 = gold_text('PROJECT:', ADV, 26, (235, 235, 235), (160, 160, 160), 2)
    t2 = gold_text('ULTIMATE', BON, 66)
    y0 = s - band.height + 14
    shadowed(t1, c, ((s - t1.width) // 2, y0))
    shadowed(t2, c, ((s - t2.width) // 2, y0 + t1.height))
    return c.convert('RGB')

out = '/home/claude/out/moddb/'
header().save(out + 'project_ultimate_header.png')
header(1232, 706).save(out + 'project_ultimate_header_2x.png')
sq = square(); sq.save(out + 'project_ultimate_logo_512.png')
sq.resize((256, 256), Image.LANCZOS).save(out + 'project_ultimate_logo_256.png')
print('ok')
