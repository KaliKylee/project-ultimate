#!/usr/bin/env python3
"""psk2smd.py MESH.psk ANIM.psa TEX.tga OUTDIR NAME [--offset x y z] [--scale s] [--seq ueName:smdName ...]

Postal 2 first-person meshes (UE Viewer .psk/.psa exports) -> GoldSrc studiomdl input:
OUTDIR/NAME_ref.smd, one SMD per sequence, OUTDIR/NAME.bmp (8-bit, 256x256).
Coordinates: Postal 2's first-person meshes look down -Y with Z up and the right hand at -X;
GoldSrc view models look down +X with +Y left, i.e. (-y, x, z); studiomdl itself turns SMDs 90
degrees about Z, so the SMD keeps the UE coordinates as they are (times scale, plus offset).
Bones: PSK/PSA rotations are conjugated for every bone but the root. Each vertex goes to its
heaviest bone (GoldSrc has no blending)."""
import sys, os, struct, math, numpy as np
from PIL import Image

def chunks(p):
    d = open(p, 'rb').read(); o = 0; out = {}
    while o < len(d):
        cid = d[o:o + 20].split(b'\0')[0].decode(); _, sz, n = struct.unpack_from('<3i', d, o + 20); o += 32
        out[cid] = (sz, n, d[o:o + sz * n]); o += sz * n
    return out

def qmat(q):
    x, y, z, w = q; n = math.sqrt(x*x + y*y + z*z + w*w); x, y, z, w = x/n, y/n, z/n, w/n
    return np.array([[1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)], [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)], [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]])

def world(parents, qs, ps):
    W = []
    for i in range(len(parents)):
        q = list(qs[i])
        if i: q = [-q[0], -q[1], -q[2], q[3]]
        M = np.eye(4); M[:3, :3] = qmat(q); M[:3, 3] = ps[i]
        W.append(M if i == 0 else W[parents[i]] @ M)
    return W

def euler(R):	# R = Rz Ry Rx -> (x, y, z)
    sy = -R[2, 0]; sy = max(-1.0, min(1.0, sy)); y = math.asin(sy)
    if abs(sy) < 0.99999:
        x = math.atan2(R[2, 1], R[2, 2]); z = math.atan2(R[1, 0], R[0, 0])
    else:
        x = math.atan2(-R[1, 2], R[1, 1]); z = 0.0
    return x, y, z

args = sys.argv[1:]
MESH, ANIM, TEX, OUT, NAME = args[:5]
scale = 1.0; offset = np.zeros(3); seqmap = []
i = 5
while i < len(args):
    if args[i] == '--offset': offset = np.array([float(v) for v in args[i+1:i+4]]); i += 4
    elif args[i] == '--scale': scale = float(args[i+1]); i += 2
    elif args[i] == '--seq': i += 1
    else: seqmap.append(args[i].split(':')); i += 1
os.makedirs(OUT, exist_ok=True)
T = np.eye(3)
def conv(M):	# a UE world matrix -> GoldSrc
    G = np.eye(4); G[:3, :3] = T @ M[:3, :3] @ T.T; G[:3, 3] = T @ M[:3, 3] * scale + offset; return G

c = chunks(MESH)
sz, n, b = c['PNTS0000']; pts = np.frombuffer(b, '<f4').reshape(n, 3).astype(float)
sz, n, b = c['VTXW0000']; wedges = []
for k in range(n):
    if sz == 16: pi, u, v, m, r, pad = struct.unpack_from('<IffBBH', b, k * sz)
    else: pi, pad0, u, v, m, r, pad = struct.unpack_from('<HHffBBH', b, k * sz)
    wedges.append((pi, u, v))
sz, n, b = c['FACE0000']; faces = [struct.unpack_from('<3H', b, k * sz) for k in range(n)]
sz, n, b = c['REFSKELT']; bones = []
for k in range(n):
    o = k * sz; nm = b[o:o + 64].split(b'\0')[0].decode().strip(); fl, nch, par = struct.unpack_from('<3i', b, o + 64)
    bones.append((nm, par if k else -1, struct.unpack_from('<4f', b, o + 76), struct.unpack_from('<3f', b, o + 92)))
sz, n, b = c['RAWWEIGHTS']; best = {}
for k in range(n):
    w, pi, bi = struct.unpack_from('<fii', b, k * sz)
    if w > best.get(pi, (-1, 0))[0]: best[pi] = (w, bi)
parents = [p for _, p, _, _ in bones]
W0 = world(parents, [q for _, _, q, _ in bones], [p for _, _, _, p in bones])
G0 = [conv(M) for M in W0]

def skeleton_lines(G):
    out = []
    for k, M in enumerate(G):
        L = M if parents[k] < 0 else np.linalg.inv(G[parents[k]]) @ M
        x, y, z = euler(L[:3, :3])
        out.append('%d %.6f %.6f %.6f %.6f %.6f %.6f' % (k, L[0, 3], L[1, 3], L[2, 3], x, y, z))
    return out

def header():
    s = ['version 1', 'nodes']
    for k, (nm, par, _, _) in enumerate(bones): s.append('%d "%s" %d' % (k, nm, par))
    s.append('end')
    return s

# reference
s = header() + ['skeleton', 'time 0'] + skeleton_lines(G0) + ['end', 'triangles']
P = np.array([(T @ p) * scale + offset for p in pts])
# smooth normals per point (studiomdl has a limit on distinct normals)
VN = np.zeros_like(P)
for f in faces:
    a, b2, c2 = (wedges[f[0]][0], wedges[f[1]][0], wedges[f[2]][0])
    VN[[a, b2, c2]] += np.cross(P[b2] - P[a], P[c2] - P[a])
VN /= np.linalg.norm(VN, axis=1)[:, None] + 1e-9
for f in faces:
    s.append(NAME + '.bmp')
    vs = [wedges[f[0]], wedges[f[1]], wedges[f[2]]]
    for v in vs:
        p = P[v[0]]; bi = best.get(v[0], (0, 0))[1]; nrm = VN[v[0]]
        s.append('%d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f' % (bi, p[0], p[1], p[2], -nrm[0], -nrm[1], -nrm[2], v[1], 1 - v[2]))
s.append('end')
open(os.path.join(OUT, NAME + '_ref.smd'), 'w').write('\n'.join(s) + '\n')

# animations
c = chunks(ANIM)
sz, n, b = c['ANIMINFO']; infos = {}
for k in range(n):
    o = k * sz; nm = b[o:o + 64].split(b'\0')[0].decode()
    tb = struct.unpack_from('<i', b, o + 128)[0]; sb, ff, nf = struct.unpack_from('<3i', b, o + 156)
    infos[nm] = (tb, ff, nf)
sz, n, b = c['ANIMKEYS']; keys = np.frombuffer(b, dtype=np.dtype([('pos', '<3f'), ('rot', '<4f'), ('t', '<f4')]), count=n)
sz, n, b = c['BONENAMES']; anames = [b[k * sz:k * sz + 64].split(b'\0')[0].decode().strip() for k in range(n)]
idx = {nm: k for k, nm in enumerate(anames)}
for ue, smd in seqmap:
    tb, ff, nf = infos[ue]
    s = header() + ['skeleton']
    for fr in range(nf):
        kk = keys[(ff + fr) * tb:(ff + fr + 1) * tb]
        qs = []; ps = []
        for nm, par, q, p in bones:
            j = idx.get(nm)
            if j is None: qs.append(q); ps.append(p)
            else: qs.append(tuple(kk[j]['rot'])); ps.append(tuple(kk[j]['pos']))
        G = [conv(M) for M in world(parents, qs, ps)]
        s += ['time %d' % fr] + skeleton_lines(G)
    s.append('end')
    open(os.path.join(OUT, smd + '.smd'), 'w').write('\n'.join(s) + '\n')

# texture: 256x256, 8-bit
im = Image.open(TEX).convert('RGB').resize((256, 256), Image.LANCZOS).quantize(256, method=Image.MEDIANCUT)
im.save(os.path.join(OUT, NAME + '.bmp'))
print(NAME, len(faces), 'tris', len(bones), 'bones', [s for _, s in seqmap])
