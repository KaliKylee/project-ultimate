#!/usr/bin/env python3
"""Tiny software renderer for GoldSrc studio models (.mdl v10), used to make
promo art from the game's own models. Renders one frame of a sequence with
lighting, supersampled, onto a transparent RGBA image.

Weapon models (p_*.mdl) can be merged onto a character: their bones take the
transforms of the character's bones with the same name, like the engine does.
"""
import struct, math
import numpy as np

class MDL:
    def __init__(self, path):
        self.path = path
        self.d = open(path, 'rb').read()
        d = self.d
        self.nb, self.bi = struct.unpack_from('<2i', d, 0x8c)
        self.nseq, self.si = struct.unpack_from('<2i', d, 0xa4)
        self.ntex, self.ti, self.tdi = struct.unpack_from('<3i', d, 0xb4)
        self.nskinref, self.nskinfam, self.skini = struct.unpack_from('<3i', d, 0xc0)
        self.nbp, self.bpi = struct.unpack_from('<2i', d, 0xcc)
        self.bones = []
        for i in range(self.nb):
            o = self.bi + i * 112
            name = d[o:o + 32].split(b'\0')[0].decode()
            parent = struct.unpack_from('<i', d, o + 32)[0]
            value = struct.unpack_from('<6f', d, o + 64)
            scale = struct.unpack_from('<6f', d, o + 88)
            self.bones.append((name, parent, value, scale))
        self.tex_src = self
        if self.ntex == 0:
            import os
            for c in (path[:-4] + 't.mdl', path[:-4] + 'T.mdl'):
                if os.path.exists(c):
                    self.tex_src = MDL(c)
                    break
        self.textures = []
        self.texmask = []
        ts = self.tex_src
        for i in range(ts.ntex):
            o = ts.ti + i * 80
            name = ts.d[o:o + 64].split(b'\0')[0].decode()
            flags, w, h, idx = struct.unpack_from('<4i', ts.d, o + 64)
            px = np.frombuffer(ts.d, np.uint8, w * h, idx).reshape(h, w)
            pal = np.frombuffer(ts.d, np.uint8, 768, idx + w * h).reshape(256, 3)
            self.textures.append((name, flags, w, h, pal[px]))
            self.texmask.append(px == 255)

    def seq_index(self, name):
        for s in range(self.nseq):
            o = self.si + s * 176
            if self.d[o:o + 32].split(b'\0')[0].decode().lower() == name.lower():
                return s
        raise KeyError(name)

    def _animval(self, base, off, frame):
        d = self.d
        p = base + off
        k = frame
        while True:
            valid, total = d[p], d[p + 1]
            if total == 0:
                return 0
            if k < total:
                idx = k if k < valid else valid - 1
                return struct.unpack_from('<h', d, p + 2 + 2 * idx)[0]
            k -= total
            p += 2 + 2 * valid

    def local_pose(self, seq, frame, blend=None):
        """blend: 0..1 between the sequence's two blends (aim pitch)"""
        o = self.si + seq * 176
        nblends = struct.unpack_from('<i', self.d, o + 120)[0]
        if blend is not None and nblends > 1:
            a = self.local_pose_k(seq, frame, 0)
            b = self.local_pose_k(seq, frame, 1)
            out = []
            for va, vb in zip(a, b):
                qa, qb = np.array(quat(va[3:6])), np.array(quat(vb[3:6]))
                if qa @ qb < 0:
                    qb = -qb
                q = qa * (1 - blend) + qb * blend
                q /= np.linalg.norm(q)
                pos = [va[i] * (1 - blend) + vb[i] * blend for i in range(3)]
                out.append(pos + [('Q', tuple(q))])
            return out
        return self.local_pose_k(seq, frame, 0)

    def local_pose_k(self, seq, frame, k):
        o = self.si + seq * 176
        anim = struct.unpack_from('<i', self.d, o + 124)[0] + k * self.nb * 12
        nframes = struct.unpack_from('<i', self.d, o + 56)[0]
        frame = max(0, min(nframes - 1, frame))
        out = []
        for b, (name, parent, value, scale) in enumerate(self.bones):
            a = anim + b * 12
            v = []
            for c in range(6):
                off = struct.unpack_from('<H', self.d, a + 2 * c)[0]
                x = value[c]
                if off:
                    x += self._animval(a, off, frame) * scale[c]
                v.append(x)
            out.append(v)
        return out

def quat(ang):
    sy, cy = math.sin(ang[2] * .5), math.cos(ang[2] * .5)
    sp, cp = math.sin(ang[1] * .5), math.cos(ang[1] * .5)
    sr, cr = math.sin(ang[0] * .5), math.cos(ang[0] * .5)
    return (sr * cp * cy - cr * sp * sy, cr * sp * cy + sr * cp * sy,
            cr * cp * sy - sr * sp * cy, cr * cp * cy + sr * sp * sy)

def qmat(q, pos):
    x, y, z, w = q
    m = np.eye(4)
    m[0, 0] = 1 - 2 * y * y - 2 * z * z; m[1, 0] = 2 * x * y + 2 * w * z; m[2, 0] = 2 * x * z - 2 * w * y
    m[0, 1] = 2 * x * y - 2 * w * z; m[1, 1] = 1 - 2 * x * x - 2 * z * z; m[2, 1] = 2 * y * z + 2 * w * x
    m[0, 2] = 2 * x * z + 2 * w * y; m[1, 2] = 2 * y * z - 2 * w * x; m[2, 2] = 1 - 2 * x * x - 2 * y * y
    m[0:3, 3] = pos
    return m

def bone_matrices(mdl, seq, frame, override=None, blend=None):
    pose = mdl.local_pose(seq, frame, blend)
    mats = []
    for b, (name, parent, value, scale) in enumerate(mdl.bones):
        if override and name in override:
            mats.append(override[name])
            continue
        v = pose[b]
        if len(v) == 4 and isinstance(v[3], tuple):
            m = qmat(v[3][1], v[0:3])
        else:
            m = qmat(quat(v[3:6]), v[0:3])
        if parent >= 0:
            m = mats[parent] @ m
        mats.append(m)
    return mats

def triangles(mdl, mats, body=0, skin=0):
    """yields (tex, [(pos, normal, s, t) x3])"""
    d = mdl.d
    tris = []
    skins = [struct.unpack_from('<h', mdl.tex_src.d, mdl.tex_src.skini + (skin * mdl.tex_src.nskinref + i) * 2)[0]
             for i in range(mdl.tex_src.nskinref)]
    for bp in range(mdl.nbp):
        o = mdl.bpi + bp * 76
        nmodels, base, mi = struct.unpack_from('<3i', d, o + 64)
        which = (body // base) % nmodels
        m = mi + which * 112
        nmesh, meshidx, nverts, vinfo, vidx, nnorms, ninfo, nidx = struct.unpack_from('<8i', d, m + 72)
        if nverts == 0:
            continue
        vb = np.frombuffer(d, np.uint8, nverts, vinfo)
        vs = np.frombuffer(d, np.float32, nverts * 3, vidx).reshape(-1, 3)
        nb = np.frombuffer(d, np.uint8, nnorms, ninfo)
        ns = np.frombuffer(d, np.float32, nnorms * 3, nidx).reshape(-1, 3)
        V = np.array([(mats[vb[i]] @ np.append(vs[i], 1))[:3] for i in range(nverts)])
        N = np.array([mats[nb[i]][:3, :3] @ ns[i] for i in range(nnorms)])
        for k in range(nmesh):
            numtris, triidx, skinref, mn, mni = struct.unpack_from('<5i', d, meshidx + k * 20)
            texi = skins[skinref]
            p = triidx
            while True:
                n = struct.unpack_from('<h', d, p)[0]; p += 2
                if n == 0:
                    break
                fan = n < 0; n = abs(n)
                vv = [struct.unpack_from('<4h', d, p + i * 8) for i in range(n)]
                p += n * 8
                for i in range(n - 2):
                    if fan:
                        t = (vv[0], vv[i + 1], vv[i + 2])
                    elif i % 2 == 0:
                        t = (vv[i], vv[i + 1], vv[i + 2])
                    else:
                        t = (vv[i + 1], vv[i], vv[i + 2])
                    tris.append((texi, [(V[a], N[b], s, tt) for a, b, s, tt in t]))
    return tris

def render(tris_by_model, W, H, cam_pos, cam_target, fov=30.0, light_dir=(0.4, -0.6, 0.7), ambient=0.35, rim=(1.0, 0.6, 0.2), cull=False):
    """tris_by_model: list of (mdl, tris). returns RGBA float image"""
    f = np.array(cam_target, float) - np.array(cam_pos, float); f /= np.linalg.norm(f)
    up = np.array([0, 0, 1.0])
    r = np.cross(f, up); r /= np.linalg.norm(r)
    u = np.cross(r, f)
    focal = (H / 2) / math.tan(math.radians(fov) / 2)
    img = np.zeros((H, W, 4), np.float32)
    zbuf = np.full((H, W), np.inf, np.float32)
    L = np.array(light_dir, float); L /= np.linalg.norm(L)
    for mdl, tris in tris_by_model:
        for texi, verts in tris:
            name, flags, tw, th, texrgb = mdl.textures[texi]
            P = []
            for pos, nrm, s, t in verts:
                rel = pos - cam_pos
                z = rel @ f
                if z <= 1:
                    break
                P.append(((rel @ r) / z * focal + W / 2, -(rel @ u) / z * focal + H / 2, z, nrm, s, t))
            if len(P) < 3:
                continue
            (x0, y0, z0, n0, s0, t0), (x1, y1, z1, n1, s1, t1), (x2, y2, z2, n2, s2, t2) = P
            area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
            if abs(area) < 1e-6:
                continue
            if cull and area < 0:
                continue
            minx, maxx = int(max(0, math.floor(min(x0, x1, x2)))), int(min(W - 1, math.ceil(max(x0, x1, x2))))
            miny, maxy = int(max(0, math.floor(min(y0, y1, y2)))), int(min(H - 1, math.ceil(max(y0, y1, y2))))
            if minx > maxx or miny > maxy:
                continue
            xs, ys = np.meshgrid(np.arange(minx, maxx + 1) + 0.5, np.arange(miny, maxy + 1) + 0.5)
            w0 = ((x1 - xs) * (y2 - ys) - (x2 - xs) * (y1 - ys)) / area
            w1 = ((x2 - xs) * (y0 - ys) - (x0 - xs) * (y2 - ys)) / area
            w2 = 1 - w0 - w1
            inside = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
            if not inside.any():
                continue
            # perspective-correct
            iz = w0 / z0 + w1 / z1 + w2 / z2
            z = 1 / iz
            s = (w0 * s0 / z0 + w1 * s1 / z1 + w2 * s2 / z2) * z
            t = (w0 * t0 / z0 + w1 * t1 / z1 + w2 * t2 / z2) * z
            yy, xx = np.nonzero(inside)
            gy, gx = yy + miny, xx + minx
            zz = z[yy, xx]
            if flags & 0x40 and getattr(mdl, 'texmask', None):
                keep = ~mdl.texmask[texi][np.clip(t[yy, xx].astype(int), 0, th - 1), np.clip(s[yy, xx].astype(int), 0, tw - 1)]
                gy, gx, yy, xx, zz = gy[keep], gx[keep], yy[keep], xx[keep], zz[keep]
            closer = zz < zbuf[gy, gx]
            if not closer.any():
                continue
            gy, gx, yy, xx, zz = gy[closer], gx[closer], yy[closer], xx[closer], zz[closer]
            si = np.clip(s[yy, xx].astype(int), 0, tw - 1)
            ti = np.clip(t[yy, xx].astype(int), 0, th - 1)
            col = texrgb[ti, si].astype(np.float32) / 255.0
            if flags & 0x40:   # masked: palette 255 transparent
                pass
            nrm = (w0[yy, xx][:, None] * n0 + w1[yy, xx][:, None] * n1 + w2[yy, xx][:, None] * n2)
            nrm /= np.linalg.norm(nrm, axis=1)[:, None] + 1e-6
            if flags & 0x2:    # chrome: fake it as bright metal
                col = col * 0.6 + 0.35
            diff = np.clip(nrm @ L, 0, 1)
            # rim light from behind-left (warm)
            viewv = -f
            rimt = np.clip(1 - np.abs(nrm @ viewv), 0, 1) ** 3
            shade = ambient + (1 - ambient) * diff
            c = col * shade[:, None] + rimt[:, None] * np.array(rim) * 0.6
            zbuf[gy, gx] = zz
            img[gy, gx, :3] = np.clip(c, 0, 1)
            img[gy, gx, 3] = 1
    return img
