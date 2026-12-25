#!/usr/bin/env python3
"""PrimeXT draws decals from gfx/decals/<name>.tga with groups listed in
gfx/decals/decalinfo.txt. Convert every decal of the given GoldSrc decal WADs
(later WADs override earlier ones) into an RGBA TGA and add one group per
decal, named like the WAD entry without '{' in lower case ("{BLOOD1" ->
"blood1"), keeping PrimeXT's own groups (shot, scorch...) first.

GoldSrc decal: colour = palette entry 255, pixel index = opacity.
usage: make_pxt_decals.py <primext decalinfo.txt> <out game dir> wad [wad...]
"""
import struct, sys, os
import numpy as np

def read_wad(path):
    d = open(path, 'rb').read()
    n, o = struct.unpack_from('<4x2i', d, 0)
    out = {}
    for i in range(n):
        fo, dsz, sz, typ = struct.unpack_from('<3ib', d, o + i * 32)
        name = d[o + i * 32 + 16:o + i * 32 + 32].split(b'\0')[0].decode('latin1')
        if typ != 0x43 or not name.startswith('{'):
            continue
        w, h = struct.unpack_from('<2I', d, fo + 16)
        off0 = struct.unpack_from('<I', d, fo + 24)[0]
        if not w or not h or w > 512 or h > 512:
            continue
        px = np.frombuffer(d, np.uint8, w * h, fo + off0).reshape(h, w)
        pal_off = fo + off0 + w * h + (w * h) // 4 + (w * h) // 16 + (w * h) // 64 + 2
        pal = np.frombuffer(d, np.uint8, 768, pal_off).reshape(256, 3)
        out[name[1:].lower()] = (w, h, px, pal)
    return out

def write_tga(path, rgba):
    h, w = rgba.shape[:2]
    hdr = struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, w, h, 32, 8 | 0x20)
    bgra = rgba[:, :, [2, 1, 0, 3]]
    open(path, 'wb').write(hdr + bgra.tobytes())

def main():
    base, out = sys.argv[1], sys.argv[2]
    decals = {}
    for wad in sys.argv[3:]:
        if os.path.exists(wad):
            decals.update(read_wad(wad))
    os.makedirs(os.path.join(out, 'gfx', 'decals'), exist_ok=True)
    text = open(base).read()
    import re
    have = set(t.lower() for t in re.findall(r'^\s*([^\s{}]+)\s*$', text, re.M))
    extra = []
    for name, (w, h, px, pal) in sorted(decals.items()):
        if len(name) > 16:
            continue
        rgba = np.zeros((h, w, 4), np.uint8)
        rgba[:, :, :3] = pal[255]
        rgba[:, :, 3] = px
        write_tga(os.path.join(out, 'gfx', 'decals', name + '.tga'), rgba)
        if name not in have:
            extra.append('%s\n{\n\t%s\t\t%d\t%d\t0.5\n}\n' % (name, name, w, h))
    with open(os.path.join(out, 'gfx', 'decals', 'decalinfo.txt'), 'w') as f:
        f.write(text.rstrip() + '\n\n// Half-Life / Project: Ultimate decals (one group per WAD decal)\n' + '\n'.join(extra))
    print('decals: %d textures, %d new groups' % (len(decals), len(extra)))

main()
