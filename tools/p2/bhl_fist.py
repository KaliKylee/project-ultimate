#!/usr/bin/env python3
"""bhl_fist.py <smd dir> <name> <LS_hands_dude.tga> <bhl texture dir>
Brutal Half-Life's HEV fist on Paradise Lost's flip-the-bird arm (run after psk2smd.py, before
studiomdl). BHL's HEV arms (models/v_crowbar.mdl, refs/hevarms) are: the hand in
rubbergloveCHROME (a chrome texture - the engine maps it from the view, so it shines and needs
no UVs), the cuff ring gordon_glove_mlto (orange) and the sleeve defsleve (bronze, vents).
  * every triangle of the hand (right half of the arm's texture) gets glove_chrome.bmp - the
    'chrome' in the name makes studiomdl flag it as chrome, like BHL's - except the glove's cut
    end inside the sleeve (x, y >= 72%), which stays on the arm texture
  * the arm texture <name>.bmp is redrawn: sleeve half = defsleve, the cuff band (y >= 78%)
    and the cut end = the orange ring of gordon_glove_mlto
In place: <smd dir>/<name>_ref.smd, <name>.bmp, glove_chrome.bmp."""
import sys, os
from PIL import Image

smd, name, ls, bhl = sys.argv[1:5]
W, H = Image.open(ls).size

def bmp8(im, path, size):
    im.convert('RGB').resize(size, Image.LANCZOS).quantize(colors=256, method=Image.MEDIANCUT).save(path)

# --- the arm texture (the same 512 layout as LS_hands_dude, saved 256x256 like psk2smd does)
sleeve = Image.open(os.path.join(bhl, 'bhl_defsleve.png')).convert('RGB')
ring = Image.open(os.path.join(bhl, 'bhl_gordon_glove_mlto.png')).convert('RGB')
rw, rh = ring.size
ring = ring.crop((int(rw * 0.25), int(rh * 0.05), int(rw * 0.95), int(rh * 0.45)))   # the upper ring, no black
arm = Image.open(ls).convert('RGB')
# the sleeve is wrapped round the arm (u = around it): BHL's front view and its mirror for the
# back, so the back of the arm has the same detail (one copy stretched round it was a smear),
# twice along its length
from PIL import ImageOps, ImageEnhance
sh_ = int(H * 0.78)
tile = Image.new('RGB', (W // 2, sh_ // 2))
half = sleeve.resize((W // 4, sh_ // 2), Image.LANCZOS)
tile.paste(half, (0, 0)); tile.paste(ImageOps.mirror(half), (W // 4, 0))
tile = ImageEnhance.Contrast(tile).enhance(1.25)
arm.paste(tile, (0, 0)); arm.paste(tile, (0, sh_ // 2))
band_h = H - int(H * 0.78)
# the cuff band is most of the forearm you see: BHL's sleeve detail there too (vents and ribs),
# with the orange ring along its top edge
band = Image.new('RGB', (W // 2, band_h))
bh = sleeve.resize((W // 4, band_h), Image.LANCZOS)
band.paste(bh, (0, 0)); band.paste(ImageOps.mirror(bh), (W // 4, 0))
band = ImageEnhance.Contrast(band).enhance(1.25)
band.paste(ring.resize((W // 2, max(4, band_h // 6)), Image.LANCZOS), (0, 0))
arm.paste(band, (0, int(H * 0.78)))
x0, y0 = int(W * 0.72), int(H * 0.72)
arm.paste(ring.resize((W - x0, H - y0), Image.LANCZOS), (x0, y0))
arm.paste(ring.resize((W // 2, H // 3), Image.LANCZOS), (W // 2, 0))                 # the jacket cuff strip
bmp8(arm, os.path.join(smd, name + '.bmp'), (256, 256))
bmp8(Image.open(os.path.join(bhl, 'rubbergloveCHROME.png')), os.path.join(smd, 'glove_chrome.bmp'), (64, 64))

# --- the hand's triangles -> the chrome glove
p = os.path.join(smd, name + '_ref.smd')
L = open(p).read().split('\n')
i = L.index('triangles') + 1
n = 0
while L[i] != 'end':
    uv = [tuple(map(float, L[i + 1 + k].split()[7:9])) for k in range(3)]
    u = sum(a for a, b in uv) / 3; v = 1 - sum(b for a, b in uv) / 3          # image coordinates
    if u >= 0.5 and not ( u >= 0.72 and v >= 0.72 ) and v >= 0.30:
        L[i] = 'glove_chrome.bmp'; n += 1
    i += 4
open(p, 'w').write('\n'.join(L))
print('%s: %d hand triangles on the chrome glove' % (name, n))
