#!/usr/bin/env python3
"""dds_write.py - writes DDS textures with a full mipmap chain (numpy only).

write_dxt1(path, rgb)   opaque textures, BC1 (4 bits per pixel)
write_rgba(path, rgba)  textures with alpha, uncompressed 32-bit (the few '{' textures)

The BC1 encoder fits each 4x4 block's colours along their main axis (range fit), which is
what simple compressors do; good enough for diffuse textures."""
import struct
import numpy as np
from PIL import Image

DDSD = 0x1 | 0x2 | 0x4 | 0x1000 | 0x20000  # caps, height, width, pixelformat, mipmapcount
DDSCAPS = 0x8 | 0x1000 | 0x400000          # complex, texture, mipmap


def _mips(img):
    levels = [img]
    w, h = img.size
    while w > 1 or h > 1:
        w, h = max(1, w // 2), max(1, h // 2)
        levels.append(img.resize((w, h), Image.LANCZOS if min(w, h) >= 4 else Image.BOX))
    return levels


def _to565(c):
    c = np.clip(c, 0, 255)
    return ((np.round(c[..., 0] * 31 / 255).astype(np.uint16) << 11) |
            (np.round(c[..., 1] * 63 / 255).astype(np.uint16) << 5) |
            np.round(c[..., 2] * 31 / 255).astype(np.uint16))


def _from565(v):
    r = ((v >> 11) & 31).astype(np.float32) * 255 / 31
    g = ((v >> 5) & 63).astype(np.float32) * 255 / 63
    b = (v & 31).astype(np.float32) * 255 / 31
    return np.stack([r, g, b], -1)


def _bc1(rgb):
    h, w = rgb.shape[:2]
    H, W = (h + 3) // 4 * 4, (w + 3) // 4 * 4
    if (H, W) != (h, w):
        rgb = np.pad(rgb, ((0, H - h), (0, W - w), (0, 0)), mode='edge')
    blocks = rgb.reshape(H // 4, 4, W // 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 3).astype(np.float32)
    mean = blocks.mean(1, keepdims=True)
    d = blocks - mean
    cov = np.einsum('bni,bnj->bij', d, d)
    axis = np.ones((len(blocks), 3), np.float32)
    for _ in range(8):  # power iteration for the main axis
        axis = np.einsum('bij,bj->bi', cov, axis)
        axis /= np.linalg.norm(axis, axis=1, keepdims=True) + 1e-8
    t = np.einsum('bni,bi->bn', d, axis)
    lo = mean[:, 0] + axis * t.min(1, keepdims=True)
    hi = mean[:, 0] + axis * t.max(1, keepdims=True)
    c0, c1 = _to565(hi), _to565(lo)
    swap = c0 < c1
    c0, c1 = np.where(swap, c1, c0), np.where(swap, c0, c1)
    same = c0 == c1  # flat block: all index 0
    p0, p1 = _from565(c0), _from565(c1)
    pal = np.stack([p0, p1, (2 * p0 + p1) / 3, (p0 + 2 * p1) / 3], 1)  # 4-colour mode (c0 > c1)
    dist = ((blocks[:, :, None, :] - pal[:, None, :, :]) ** 2).sum(-1)
    idx = dist.argmin(-1).astype(np.uint32)
    idx[same] = 0
    bits = np.zeros(len(blocks), np.uint32)
    for i in range(16):
        bits |= idx[:, i] << (2 * i)
    out = np.zeros((len(blocks), 8), np.uint8)
    out[:, 0:2] = c0.astype('<u2').view(np.uint8).reshape(-1, 2)
    out[:, 2:4] = c1.astype('<u2').view(np.uint8).reshape(-1, 2)
    out[:, 4:8] = bits.astype('<u4').view(np.uint8).reshape(-1, 4)
    return out.tobytes()


def _header(w, h, mips, pf, linear):
    pf_size = 32
    hdr = struct.pack('<4sIIIIIII', b'DDS ', 124, DDSD | (0x80000 if pf[0] == 'fourcc' else 0x8), h, w, linear, 0, mips)
    hdr += b'\0' * 44
    if pf[0] == 'fourcc':
        hdr += struct.pack('<II4sIIIII', pf_size, 0x4, pf[1], 0, 0, 0, 0, 0)
    else:  # 32-bit BGRA
        hdr += struct.pack('<IIIIIIII', pf_size, 0x41, 0, 32, 0x00ff0000, 0x0000ff00, 0x000000ff, 0xff000000)
    hdr += struct.pack('<IIIII', DDSCAPS, 0, 0, 0, 0)
    return hdr


def write_dxt1(path, rgb):
    img = Image.fromarray(np.ascontiguousarray(rgb[..., :3]))
    levels = _mips(img)
    data = b''.join(_bc1(np.asarray(l)) for l in levels)
    w, h = img.size
    with open(path, 'wb') as f:
        f.write(_header(w, h, len(levels), ('fourcc', b'DXT1'), max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * 8))
        f.write(data)


def write_rgba(path, rgba):
    img = Image.fromarray(np.ascontiguousarray(rgba), 'RGBA')
    levels = _mips(img)
    data = b''.join(np.asarray(l)[..., [2, 1, 0, 3]].tobytes() for l in levels)
    w, h = img.size
    with open(path, 'wb') as f:
        f.write(_header(w, h, len(levels), ('rgba',), w * 4))
        f.write(data)
