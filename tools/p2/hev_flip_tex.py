#!/usr/bin/env python3
"""hev_flip_tex.py <LS_hands_dude.tga> <HEV sleeve image> <out.tga>
Paradise Lost's flip-the-bird arm in the HEV suit: the leather sleeve (left half of the texture,
wrapped round the arm, wrist at the top - the same way as our HEV sleeve) becomes the HEV sleeve;
the bare hand (right half, under the cuff strip) becomes the suit's black rubber glove, keeping the hand's detail."""
import sys
from PIL import Image, ImageOps, ImageEnhance
src = Image.open(sys.argv[1]).convert('RGB'); W, H = src.size
sleeve = Image.open(sys.argv[2]).convert('RGB')
out = src.copy()
out.paste(sleeve.resize((W // 2, H), Image.LANCZOS), (0, 0))
hand = src.crop((W // 2, 0, W, H))
g = ImageOps.grayscale(hand)
g = ImageEnhance.Contrast(g).enhance(1.6)
glove = Image.merge('RGB', [g.point(lambda v: int(10 + v * 0.24)), g.point(lambda v: int(11 + v * 0.25)), g.point(lambda v: int(13 + v * 0.27))])
out.paste(glove, (W // 2, 0))
# the top of the right half (y < 1/3) was the jacket's cuff: the ring that closes the sleeve over
# the wrist (it showed as a black hole) - now the HEV sleeve's orange, like the sleeve it closes
cuff = sleeve.resize((W // 2, H // 3), Image.LANCZOS)
out.paste(ImageEnhance.Brightness(cuff).enhance(0.8), (W // 2, 0))
# the bottom of the sleeve half (below the seam at 4/5 of the height) is the jacket cuff that
# closes the sleeve around the wrist - the oval seen from above; it took the HEV sleeve's dark
# lower edge and looked like a hole: plain HEV orange (a clean patch of the sleeve, tiled)
sw, sh = sleeve.size
patch = sleeve.crop((int(sw * 0.40), int(sh * 0.25), int(sw * 0.60), int(sh * 0.55)))
band = patch.resize((W // 2, H - int(H * 0.78)), Image.LANCZOS)	# one piece: no tiling seams
# (no plain band any more: the forearm you see keeps the HEV sleeve's black grooves)
# the bottom right corner of the hand half (x, y >= 72%) is where the glove ends inside the
# sleeve - the wrist's cut end, seen through the sleeve opening as a dark disk: the HEV suit's
# orange wrist unit (its hand pack) instead
# (the end of the glove inside the sleeve - what shows through the sleeve opening in game, where
# the inside of the sleeve isn't drawn): the same orange, in shadow, so the sleeve looks closed
x0, y0 = int(W * 0.72), int(H * 0.72)
out.paste(ImageEnhance.Brightness(patch.resize((W - x0, H - y0), Image.LANCZOS)).enhance(0.72), (x0, y0))
out.save(sys.argv[3])
