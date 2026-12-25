#!/usr/bin/env python3
"""bsp_replace_texture.py IN.bsp OUT.bsp TEXNAME IMAGE [--rotate cw|ccw|180] [--frame N]
          [--crop x0,y0,x1,y1]
Replaces a texture stored in a map (same name, same size): IMAGE (cropped, rotated as the
map shows the texture) fills the texture, all four mip levels and the palette are made anew.
--frame N keeps the outer N pixels of the old texture (a picture frame). Used for c1a0d's
locker photo (picture12, data/media/locker_photo.png)."""
import sys, struct, argparse
from PIL import Image
ap = argparse.ArgumentParser()
ap.add_argument('inp'); ap.add_argument('out'); ap.add_argument('tex'); ap.add_argument('image')
ap.add_argument('--rotate', default=''); ap.add_argument('--frame', type=int, default=0)
ap.add_argument('--crop', default='')
a = ap.parse_args()
d = bytearray(open(a.inp, 'rb').read())
o, l = struct.unpack_from('<2i', d, 4 + 2 * 8)
n = struct.unpack_from('<i', d, o)[0]
offs = struct.unpack_from('<%di' % n, d, o + 4)
for k in offs:
    if k < 0: continue
    t = o + k
    if d[t:t + 16].split(b'\0')[0].decode().lower() != a.tex.lower(): continue
    w, h = struct.unpack_from('<2I', d, t + 16)
    mips = struct.unpack_from('<4I', d, t + 24)
    if not mips[0]: sys.exit('%s: %s is in a WAD, not in the map' % (a.inp, a.tex))
    pal_at = t + mips[3] + (w // 8) * (h // 8) + 2
    if struct.unpack_from('<H', d, pal_at - 2)[0] != 256: sys.exit('unexpected palette')
    old = Image.frombytes('P', (w, h), bytes(d[t + mips[0]:t + mips[0] + w * h]))
    old.putpalette(bytes(d[pal_at:pal_at + 768])); old = old.convert('RGB')
    im = Image.open(a.image).convert('RGB')
    if a.crop: im = im.crop(tuple(int(v) for v in a.crop.split(',')))
    rot = {'cw': Image.Transpose.ROTATE_270, 'ccw': Image.Transpose.ROTATE_90, '180': Image.Transpose.ROTATE_180}.get(a.rotate)
    if rot is not None: im = im.transpose(rot)
    f = a.frame
    new = old.copy()
    new.paste(im.resize((w - 2 * f, h - 2 * f), Image.LANCZOS), (f, f))
    q = new.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = bytes(q.getpalette()[:768]).ljust(768, b'\0')
    for lvl in range(4):
        s = 1 << lvl
        m = q if lvl == 0 else new.resize((w // s, h // s), Image.LANCZOS).quantize(palette=q, dither=Image.Dither.NONE)
        d[t + mips[lvl]:t + mips[lvl] + (w // s) * (h // s)] = m.tobytes()
    d[pal_at:pal_at + 768] = pal
    open(a.out, 'wb').write(d)
    print('%s: %s (%dx%d) replaced' % (a.out, a.tex, w, h))
    break
else:
    sys.exit('%s: no texture %s' % (a.inp, a.tex))
