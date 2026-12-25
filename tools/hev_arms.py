#!/usr/bin/env python3
"""
hev_arms.py - give Delta Particles viewmodels the original HEV arm look.

DP's viewmodels use the HEV arm mesh family but repaint it purple
("delta_suit_sleeve", "delta_suit_handpack", "GLOVED_knuckle"). This rewrites
those textures *in place* (same size, new pixels + palette) with the original
HEV art taken from a Half-Life-style viewmodel, so meshes, skeletons and
animations are untouched.

* hand pack / knuckle: same UV orientation in both meshes -> direct copy.
* sleeve: DP wraps the sleeve cylindrically (u = around the forearm, wrist at
  v=0), HEV projects a front view (wrist at v=1). The HEV sleeve is flipped and
  wrapped around (front + mirrored back) to fill DP's layout.

usage: hev_arms.py <source HEV model> <model.mdl> [...]
"""
import struct, sys
from PIL import Image, ImageOps

HDR = 0x8c

def read_textures(d):
    v = struct.unpack('<18i', d[HDR:HDR + 72])
    numtex, texidx = v[10], v[11]
    out = []
    for i in range(numtex):
        o = texidx + i * 80
        name = d[o:o + 64].split(b'\0')[0].decode('latin1')
        flags, w, h, idx = struct.unpack('<4i', d[o + 64:o + 80])
        out.append((name, flags, w, h, idx))
    return out

def to_image(d, w, h, idx):
    im = Image.frombytes('P', (w, h), bytes(d[idx:idx + w * h]))
    im.putpalette(bytes(d[idx + w * h:idx + w * h + 768]))
    return im.convert('RGB')

def write_image(d, w, h, idx, rgb):
    rgb = rgb.convert('RGB').resize((w, h), Image.LANCZOS)
    q = rgb.quantize(colors=256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG)
    pal = (q.getpalette() or [])[:768]
    pal += [0] * (768 - len(pal))
    d[idx:idx + w * h] = q.tobytes()
    d[idx + w * h:idx + w * h + 768] = bytes(pal)

def find(texs, *keys):
    for t in texs:
        if all(k in t[0].lower() for k in keys):
            return t
    return None

def load_hev(path):
    d = bytearray(open(path, 'rb').read())
    texs = read_textures(d)
    sleeve = find(texs, 'sleeve')
    pack = find(texs, 'handpak') or find(texs, 'handpack')
    knuckle = find(texs, 'knuckle')
    return {
        'sleeve': to_image(d, *sleeve[2:]),
        'pack': to_image(d, *pack[2:]),
        'knuckle': to_image(d, *knuckle[2:]),
    }

def wrapped_sleeve(hev_sleeve):
    """front view (wrist at bottom) -> cylindrical wrap (wrist at top)"""
    front = ImageOps.flip(hev_sleeve)
    w, h = front.size
    wrap = Image.new('RGB', (w * 2, h))
    wrap.paste(front, (0, 0))
    wrap.paste(ImageOps.mirror(front), (w, 0))  # back side, seamless at both joins
    return wrap

def patch(path, hev):
    d = bytearray(open(path, 'rb').read())
    if d[:4] != b'IDST':
        return []
    texs = read_textures(d)
    # only Delta Particles arms (Featureful/MMod models keep their own hands)
    if not any('delta_suit' in t[0].lower() for t in texs):
        return []
    done = []
    for name, flags, w, h, idx in texs:
        n = name.lower()
        if 'delta_suit_sleeve' in n:
            write_image(d, w, h, idx, wrapped_sleeve(hev['sleeve']))
        elif 'delta_suit_handpack' in n:
            write_image(d, w, h, idx, hev['pack'])
        elif n.startswith('gloved_knuckle'):
            write_image(d, w, h, idx, hev['knuckle'])
        else:
            continue
        done.append(name)
    if done:
        open(path, 'wb').write(d)
    return done

if __name__ == '__main__':
    hev = load_hev(sys.argv[1])
    for p in sys.argv[2:]:
        r = patch(p, hev)
        if r:
            print(f'{p.split("/")[-1]}: {", ".join(r)}')
