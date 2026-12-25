#!/usr/bin/env python3
"""hd_textures.py OUTDIR SOURCE... - high resolution versions of the game's textures.

Every texture in the given WADs and BSPs (embedded textures) is upscaled with
Real-ESRGAN's realesr-general-x4v3 model (BSD-3, run with ONNX Runtime; tools/hd/) and
written as OUTDIR/textures/<name>.dds with mipmaps. PrimeXT's renderer loads
textures/<name> in place of the map's own texture of that name (gl_world_new.cpp), so
the maps stay as they are; the texture keeps its size in the world, it just has 2-4x the
pixels: textures up to 64 pixels get 4x, larger ones 2x.

Left out: water ('!' - the mod's water look stays), sky, tool textures, and any name that
two sources have with different pixels (a replacement goes by name, it would be wrong in
one of them).

Run with -I (python3 -I) on files you didn't make. Takes a while (~0.2 s a texture)."""
import os, struct, sys, hashlib, time
import numpy as np
from PIL import Image, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'hd'))
import dds_write  # noqa: E402

SKIP_EXACT = {'aaatrigger', 'clip', 'origin', 'null', 'hint', 'skip', 'bevel', 'solidhint', 'noclip', 'black_hidden', 'sky'}


def miptex(d, base):
    w, h = struct.unpack_from('<II', d, base + 16)
    o0, o1, o2, o3 = struct.unpack_from('<IIII', d, base + 24)
    if not w or not h or not o0 or w > 4096 or h > 4096 or w % 16 or h % 16:
        return None
    idx = np.frombuffer(d, np.uint8, w * h, base + o0).reshape(h, w)
    pal = np.frombuffer(d, np.uint8, 768, base + o3 + (w // 8) * (h // 8) + 2).reshape(256, 3)
    return pal[idx], idx


def from_wad(path):
    d = open(path, 'rb').read()
    n, off = struct.unpack_from('<4xii', d, 0)
    for i in range(n):
        filepos, _, _, typ, comp = struct.unpack_from('<iiiBB', d, off + i * 32)
        name = d[off + i * 32 + 16: off + i * 32 + 32].split(b'\0')[0].decode('latin1')
        if typ == 0x43 and not comp:
            t = miptex(d, filepos)
            if t:
                yield name, t


def from_bsp(path):
    d = open(path, 'rb').read()
    if struct.unpack_from('<i', d, 0)[0] != 30:
        return
    off, ln = struct.unpack_from('<ii', d, 4 + 2 * 8)  # lump 2: textures
    if ln < 4:
        return
    n = struct.unpack_from('<i', d, off)[0]
    for i in range(n):
        mo = struct.unpack_from('<i', d, off + 4 + 4 * i)[0]
        if mo < 0:
            continue
        base = off + mo
        name = d[base:base + 16].split(b'\0')[0].decode('latin1')
        if struct.unpack_from('<I', d, base + 24)[0] == 0:
            continue  # texture in a wad
        t = miptex(d, base)
        if t:
            yield name, t


def wanted(name):
    n = name.lower()
    return not (n.startswith('!') or n.startswith('*') or n.startswith('sky') or n in SKIP_EXACT)


def upscale(rgb, scale):
    import upscale_onnx
    u = upscale_onnx.up4(rgb)
    if scale != 4:
        h, w = rgb.shape[:2]
        u = np.asarray(Image.fromarray(u).resize((w * scale, h * scale), Image.LANCZOS))
    return u


def masked(rgb, idx, scale):
    """'{' textures: palette index 255 is see-through. Colours under the mask take their
    neighbours' (no blue fringe), the mask is scaled up smooth and cut again."""
    mask = idx == 255
    rgb = rgb.copy()
    if mask.any() and (~mask).any():
        img = Image.fromarray(rgb)
        for _ in range(4):
            blur = np.asarray(img.filter(ImageFilter.BoxBlur(1)))
            cov = np.asarray(Image.fromarray((~mask).astype(np.uint8) * 255).filter(ImageFilter.BoxBlur(1))).astype(np.float32) / 255
            fill = np.where(cov[..., None] > 0, blur / np.maximum(cov[..., None], 1e-3), 0)
            rgb = np.where(mask[..., None] & (cov[..., None] > 0), np.clip(fill, 0, 255), rgb).astype(np.uint8)
            img = Image.fromarray(rgb)
    u = upscale(rgb, scale)
    a = Image.fromarray((~mask).astype(np.uint8) * 255).resize((u.shape[1], u.shape[0]), Image.BILINEAR)
    a = np.where(np.asarray(a.filter(ImageFilter.GaussianBlur(scale * 0.4))) >= 128, 255, 0).astype(np.uint8)
    return np.dstack([u, a])


def main():
    out = sys.argv[1]
    os.makedirs(os.path.join(out, 'textures'), exist_ok=True)
    seen, conflict = {}, set()
    for src in sys.argv[2:]:
        it = from_wad(src) if src.lower().endswith('.wad') else from_bsp(src)
        for name, (rgb, idx) in it:
            if not wanted(name):
                continue
            key = name.lower()
            hsh = hashlib.md5(rgb.tobytes()).hexdigest()
            if key in seen and seen[key][0] != hsh:
                conflict.add(key)
                continue
            seen.setdefault(key, (hsh, name, rgb, idx))
    todo = [v for k, v in seen.items() if k not in conflict]
    print('%d textures, %d left out (same name, different pixels)' % (len(todo), len(conflict)), flush=True)
    t0 = time.time()
    for i, (_, name, rgb, idx) in enumerate(todo):
        path = os.path.join(out, 'textures', name.lower() + '.dds')
        if os.path.exists(path):
            continue
        h, w = rgb.shape[:2]
        scale = 4 if max(w, h) <= 64 else 2
        if name.startswith('{'):
            dds_write.write_rgba(path, masked(rgb, idx, scale))
        else:
            dds_write.write_dxt1(path, upscale(rgb, scale))
        if i % 200 == 0:
            print('%d/%d %.0fs' % (i, len(todo), time.time() - t0), flush=True)
    with open(os.path.join(out, 'textures', 'left_out.txt'), 'w') as f:
        f.write('# textures with the same name and different pixels in two sources (not replaced)\n')
        f.write('\n'.join(sorted(conflict)) + '\n')
    print('done', len(todo))


if __name__ == '__main__':
    main()
