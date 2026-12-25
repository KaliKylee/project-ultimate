"""bake_front.py lora_nude.mdl OUT.png - Lora's own skin seen straight from the front (bind pose,
unlit, orthographic): 576x576 px, x -12..12 left to right, z 65..41 top to bottom (24 px a
unit). Her nipples are painted out with the skin round them. Used by fsc_lora_head.py /
fsc_lora_body.py for the skin of her female scientist look (her neck, collarbones, chest)."""
import sys, os, math, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import mdlrender as R
from PIL import Image
m = R.MDL(sys.argv[1])
mats = []
for b, (name, parent, value, scale) in enumerate(m.bones):
    M = R.qmat(R.quat(value[3:6]), value[0:3]); mats.append(mats[parent] @ M if parent >= 0 else M)
tr = R.triangles(m, mats, body=0, skin=0)
# her body's own texture only (lora_b: no hair, face or choker in front of her skin)
tr = [t for t in tr if m.textures[t[0]][0].lower().startswith('lora_b')]
D, span, N, zc = 3000.0, 24.0, 576, 53.0
img = R.render([(m, tr)], N, N, (0, -D, zc), (0, 0, zc), fov=math.degrees(2 * math.atan(span / 2 / D)), cull=True, ambient=1.0, rim=(0, 0, 0))
a = (np.clip(img, 0, 1) * 255).astype(np.uint8)
rgb = a[..., :3].astype(np.float32)
# nipples: the dark spots on her breasts, filled with the skin round them
yy, xx = np.mgrid[0:N, 0:N]
for sx in (-1, 1):
    win = (np.abs(xx - (288 + sx * 3.6 * 24)) < 40) & (np.abs(yy - 290) < 40)
    lum = rgb.mean(2)
    ring_ = win & (lum > np.percentile(lum[win], 55))
    cy, cx = np.mean(yy[win & (lum < np.percentile(lum[win], 12))]), np.mean(xx[win & (lum < np.percentile(lum[win], 12))])
    disc = np.hypot(yy - cy, xx - cx) < 22
    near = (np.hypot(yy - cy, xx - cx) < 34) & ~disc
    rgb[disc] = np.median(rgb[near], 0)
out = np.dstack([np.clip(rgb, 0, 255).astype(np.uint8), a[..., 3]])
Image.fromarray(out, 'RGBA').save(sys.argv[2])
print(sys.argv[2], 'baked')
