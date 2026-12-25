"""mdl_anim.py - read, pose and write Half-Life (studio v10) animations.

Model(path): decodes every sequence of a single-file model (all in group 0) into local bone
values (nframes x nbones x 6: x y z rx ry rz, the engine's Euler: R = Rz Ry Rx).
Pose helpers work on one frame (nbones x 6). add_sequence() queues a new one; save() writes
the model: channels whose range a new animation needs get a wider scale (and only the
sequences that animate those channels are re-encoded); the new sequences are appended."""
import struct, math, numpy as np

def euler_to_R(rx, ry, rz):
    cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
    return np.array([[cy * cz, sx * sy * cz - cx * sz, cx * sy * cz + sx * sz],
                     [cy * sz, sx * sy * sz + cx * cz, cx * sy * sz - sx * cz],
                     [-sy, sx * cy, cx * cy]])

def R_to_euler(R, near=None):
    ry = -math.asin(max(-1.0, min(1.0, R[2, 0])))
    if abs(math.cos(ry)) < 1e-6:
        rx = math.atan2(-R[1, 2], R[1, 1]); rz = 0.0
    else:
        rx = math.atan2(R[2, 1], R[2, 2]); rz = math.atan2(R[1, 0], R[0, 0])
    e = np.array([rx, ry, rz])
    if near is not None:                       # the equivalent angles closest to the old ones
        alt = np.array([rx + math.pi, math.pi - ry, rz + math.pi])
        best = None
        for c in (e, alt):
            c = c + np.round((np.asarray(near) - c) / (2 * math.pi)) * 2 * math.pi
            dist = np.abs(c - near).sum()
            if best is None or dist < best[0]: best = (dist, c)
        e = best[1]
    return e

def rot_between(a, b):
    a = a / np.linalg.norm(a); b = b / np.linalg.norm(b)
    v = np.cross(a, b); c = float(a @ b)
    if np.linalg.norm(v) < 1e-9:
        if c > 0: return np.eye(3)
        p = np.cross(a, [1, 0, 0]) if abs(a[0]) < 0.9 else np.cross(a, [0, 1, 0]); p /= np.linalg.norm(p)
        return 2 * np.outer(p, p) - np.eye(3)
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K * (1 / (1 + c))

def axis_angle(axis, ang):
    axis = np.asarray(axis, float); axis = axis / np.linalg.norm(axis)
    K = np.array([[0, -axis[2], axis[1]], [axis[2], 0, -axis[0]], [-axis[1], axis[0], 0]])
    return np.eye(3) + math.sin(ang) * K + (1 - math.cos(ang)) * K @ K

def slerpR(A, B, t):
    """rotation between A and B"""
    D = A.T @ B
    ang = math.acos(max(-1.0, min(1.0, (np.trace(D) - 1) / 2)))
    if ang < 1e-6: return A
    ax = np.array([D[2, 1] - D[1, 2], D[0, 2] - D[2, 0], D[1, 0] - D[0, 1]])
    if np.linalg.norm(ax) < 1e-9: return A if t < 0.5 else B
    return A @ axis_angle(ax, ang * t)


class Model:
    def __init__(self, path):
        self.path = path; self._groups = {}
        self.d = bytearray(open(path, 'rb').read())
        d = self.d
        self.nb, self.bi = struct.unpack_from('<2i', d, 0x8c)
        self.ns, self.si = struct.unpack_from('<2i', d, 0xa4)
        self.names, self.parent, self.value, self.scale = [], [], [], []
        for b in range(self.nb):
            o = self.bi + b * 112
            self.names.append(d[o:o + 32].split(b'\0')[0].decode())
            self.parent.append(struct.unpack_from('<i', d, o + 32)[0])
            self.value.append(np.array(struct.unpack_from('<6f', d, o + 64)))
            self.scale.append(np.array(struct.unpack_from('<6f', d, o + 88)))
        self.value = np.array(self.value); self.scale = np.array(self.scale)
        self.idx = {n: i for i, n in enumerate(self.names)}
        self.seqnames = [d[self.si + s * 176:self.si + s * 176 + 32].split(b'\0')[0].decode() for s in range(self.ns)]
        self.new = []

    def seq(self, name):
        return self.seqnames.index(name) if isinstance(name, str) else name

    # ---- decoding
    def _group(self, g):
        """sequence group g's file (models/barney01.mdl...), next to the model"""
        if g not in self._groups:
            import os
            o = struct.unpack_from('<i', self.d, 0xb0)[0] + g * 104
            name = self.d[o + 32:o + 96].split(b'\0')[0].decode()
            self._groups[g] = bytes(open(os.path.join(os.path.dirname(self.path), os.path.basename(name.replace('\\', '/'))), 'rb').read())
        return self._groups[g]

    def _stream(self, p, nf, d=None):
        d = self.d if d is None else d; out = np.zeros(nf, np.int32); k = 0
        while k < nf:
            valid, total = d[p], d[p + 1]
            if total == 0: break
            vals = struct.unpack_from('<%dh' % valid, d, p + 2)
            for j in range(total):
                if k >= nf: break
                out[k] = vals[min(j, valid - 1)]; k += 1
            p += 2 + 2 * valid
        if k < nf and k > 0: out[k:] = out[k - 1]
        return out

    def raw(self, s, blend=0):
        """int16 deltas (nf, nb, 6) and the 'animated' mask (nb, 6)"""
        o = self.si + s * 176
        nf = struct.unpack_from('<i', self.d, o + 56)[0]
        g = struct.unpack_from('<i', self.d, o + 156)[0]
        buf = self.d if g == 0 else self._group(g)     # external sequence group: offsets are in that file
        anim = struct.unpack_from('<i', self.d, o + 124)[0] + blend * self.nb * 12
        R = np.zeros((nf, self.nb, 6), np.int32); used = np.zeros((self.nb, 6), bool)
        for b in range(self.nb):
            a = anim + b * 12
            for c in range(6):
                off = struct.unpack_from('<H', buf, a + 2 * c)[0]
                if off:
                    used[b, c] = True; R[:, b, c] = self._stream(a + off, nf, buf)
        return R, used

    def frames(self, s, blend=0):
        R, _ = self.raw(self.seq(s), blend)
        return self.value[None] + R * self.scale[None]

    # ---- forward kinematics
    def world(self, pose):
        W = []
        for b in range(self.nb):
            M = np.eye(4); M[:3, :3] = euler_to_R(*pose[b][3:6]); M[:3, 3] = pose[b][:3]
            W.append(W[self.parent[b]] @ M if self.parent[b] >= 0 else M)
        return np.array(W)

    def set_world_rot(self, pose, b, Rw):
        W = self.world(pose)
        Rp = W[self.parent[b]][:3, :3] if self.parent[b] >= 0 else np.eye(3)
        pose[b][3:6] = R_to_euler(Rp.T @ Rw, near=pose[b][3:6])

    def rotate_world(self, pose, b, Q):
        """turn bone b (and so everything under it) by Q in world space"""
        W = self.world(pose)
        self.set_world_rot(pose, b, Q @ W[b][:3, :3])

    def aim(self, pose, b, child, target):
        W = self.world(pose)
        cur = W[child][:3, 3] - W[b][:3, 3]
        want = np.asarray(target) - W[b][:3, 3]
        self.set_world_rot(pose, b, rot_between(cur, want) @ W[b][:3, :3])

    def ik2(self, pose, upper, lower, end, target, pole):
        """two-bone IK: upper aims so that lower's joint lands on the bend (towards pole), lower aims at target"""
        W = self.world(pose)
        S = W[upper][:3, 3]; a = np.linalg.norm(W[lower][:3, 3] - S); l2 = np.linalg.norm(W[end][:3, 3] - W[lower][:3, 3])
        T = np.asarray(target, float); dv = T - S; dist = np.linalg.norm(dv)
        dist = min(max(dist, abs(a - l2) + 1e-3), a + l2 - 1e-3); dn = dv / np.linalg.norm(dv); T = S + dn * dist
        x = (a * a - l2 * l2 + dist * dist) / (2 * dist); h = math.sqrt(max(a * a - x * x, 0))
        p = np.asarray(pole, float) - S; p = p - dn * (p @ dn); p /= np.linalg.norm(p) + 1e-9
        E = S + dn * x + p * h
        self.aim(pose, upper, lower, E)
        self.aim(pose, lower, end, T)

    def keep_world(self, pose, b, Rw):
        self.set_world_rot(pose, b, Rw)

    # ---- writing
    def add_sequence(self, name, frames, fps=10.0, loop=True, like='idle1', linear=None, activity=0):
        self.new.append(dict(name=name, frames=np.array(frames), fps=fps, loop=loop, like=self.seq(like), linear=linear, act=activity))

    @staticmethod
    def _encode(vals):
        """RLE: runs of distinct values (valid) followed by repeats of the last one"""
        out = bytearray(); n = len(vals); i = 0
        while i < n:
            j = i; distinct = [vals[i]]; j = i + 1
            while j < n and len(distinct) < 255 and (j - i) < 255:
                if vals[j] == vals[j - 1] and (j + 1 >= n or vals[j + 1] == vals[j]):
                    break
                distinct.append(vals[j]); j += 1
            total = len(distinct)
            while j < n and total < 255 and vals[j] == distinct[-1]:
                total += 1; j += 1
            out += struct.pack('<BB', len(distinct), total) + struct.pack('<%dh' % len(distinct), *distinct)
            i = j
        return out

    def save(self, path):
        d = self.d
        # 1. scales wide enough for the new sequences
        newscale = self.scale.copy(); changed = np.zeros((self.nb, 6), bool)
        for q in self.new:
            dv = np.abs(q['frames'] - self.value[None]).max(0)
            need = dv / 32000.0
            grow = need > newscale + 1e-12
            newscale[grow] = need[grow] * 1.02; changed |= grow
        # 2. which sequences need re-encoding
        def block(nf, deltas_per_blend):
            nbl = len(deltas_per_blend)
            hdr = bytearray(self.nb * 12 * nbl); data = []
            for k, (D, used) in enumerate(deltas_per_blend):
                for b in range(self.nb):
                    for c in range(6):
                        if not used[b, c] or not np.any(D[:, b, c]):
                            continue
                        data.append((k, b, c, self._encode([int(x) for x in D[:, b, c]])))
            # data for each bone right after the headers, in order: offsets from each bone's struct
            out = bytearray(hdr); cur = len(out)
            for k, b, c, blob in data:
                off = cur - (k * self.nb * 12 + b * 12)
                if off > 65535: raise ValueError('animation data too long for one sequence')
                struct.pack_into('<H', out, k * self.nb * 12 + b * 12 + 2 * c, off)
                out += blob; cur += len(blob)
            return out
        def align():
            while len(d) % 4: d.append(0)
        rewrite = {}
        for s in range(self.ns):
            o = self.si + s * 176
            nbl = struct.unpack_from('<i', d, o + 120)[0]
            nf = struct.unpack_from('<i', d, o + 56)[0]
            blends = [self.raw(s, k) for k in range(nbl)]
            if not any((used & changed).any() for _, used in blends): continue
            parts = []
            for R, used in blends:
                vals = self.value[None] + R * self.scale[None]
                D = np.round((vals - self.value[None]) / np.where(newscale > 0, newscale, 1)).astype(np.int32)
                D[:, ~used] = 0
                parts.append((np.clip(D, -32767, 32767), used))
            rewrite[s] = block(nf, parts)
        for s, blob in rewrite.items():
            align(); at = len(d); d.extend(blob)
            struct.pack_into('<i', d, self.si + s * 176 + 124, at)
            struct.pack_into('<i', d, self.si + s * 176 + 156, 0)    # re-encoded: now in this file
        for b in range(self.nb):
            struct.pack_into('<6f', d, self.bi + b * 112 + 88, *newscale[b])
        # 3. new sequences
        descs = bytearray(d[self.si:self.si + self.ns * 176])
        for q in self.new:
            F = q['frames']; nf = len(F)
            D = np.round((F - self.value[None]) / np.where(newscale > 0, newscale, 1)).astype(np.int32)
            used = np.abs(D).max(0) > 0
            align(); at = len(d); d.extend(block(nf, [(np.clip(D, -32767, 32767), used)]))
            desc = bytearray(d[self.si + q['like'] * 176:self.si + q['like'] * 176 + 176])
            struct.pack_into('<32s', desc, 0, q['name'].encode().ljust(32, b'\0'))
            struct.pack_into('<f', desc, 32, q['fps'])
            struct.pack_into('<i', desc, 36, 1 if q['loop'] else 0)
            struct.pack_into('<2i', desc, 40, q['act'], 1 if q['act'] else 0)
            struct.pack_into('<2i', desc, 48, 0, 0)                  # no events
            struct.pack_into('<i', desc, 56, nf)
            struct.pack_into('<2i', desc, 60, 0, 0)                  # no pivots
            if q['linear'] is not None:
                struct.pack_into('<2i', desc, 68, 0x1, 0)            # STUDIO_X
                struct.pack_into('<3f', desc, 76, q['linear'], 0, 0)
            else:
                struct.pack_into('<2i', desc, 68, 0, 0)
                struct.pack_into('<3f', desc, 76, 0, 0, 0)
            struct.pack_into('<2i', desc, 88, 0, 0)
            # bbox from the frames
            pts = np.array([self.world(F[i])[:, :3, 3] for i in range(0, nf, max(1, nf // 8))]).reshape(-1, 3)
            struct.pack_into('<6f', desc, 96, *(pts.min(0) - 8), *(pts.max(0) + 8))
            struct.pack_into('<i', desc, 120, 1)
            struct.pack_into('<i', desc, 124, at)
            struct.pack_into('<i', desc, 156, 0)                     # seqgroup 0
            struct.pack_into('<4i', desc, 160, 0, 0, 0, 0)           # no transitions
            descs += desc
        align(); at = len(d); d.extend(descs)
        struct.pack_into('<2i', d, 0xa4, self.ns + len(self.new), at)
        struct.pack_into('<i', d, 72, len(d))
        open(path, 'wb').write(d)
        return changed.sum(), len(rewrite)
