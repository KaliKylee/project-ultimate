# lora_mdl.py OUT.mdl - the female scientist's model file (skeleton, all sequences, events,
# hitboxes, controllers, attachments) with Lora's mesh and textures as its only body.
import sys, struct, numpy as np
from PIL import Image
sys.path.insert(0, '/home/claude/lora')
import studio

SCI = '/home/claude/game/Half Life Ultimate Xash 3D/ultimate/models/fscientist.mdl'
out = sys.argv[1]
d = bytearray(open(SCI, 'rb').read())
B = studio.bind_world(bytes(d))
f = np.load('/home/claude/lora/fit.npz')
X, vb, T, F = f['X'], f['vb'], f['T'], f['F']

# ---- textures: 8-bit, the hair/lace one masked (palette index 255 = see-through)
def tex8(path, masked):
    im = Image.open(path).convert('RGBA'); w, h = im.size
    a = np.asarray(im)
    rgb = Image.fromarray(a[..., :3])
    q = rgb.quantize(255 if masked else 256, method=Image.MEDIANCUT, dither=Image.NONE)
    idx = np.asarray(q, np.uint8).copy()
    pal = (q.getpalette() + [0] * 768)[:768]
    if masked:
        idx[a[..., 3] < 128] = 255
        pal[765:768] = [0, 0, 255]
    return w, h, idx.tobytes() + bytes(pal)
import os
DROP = set(np.load('/home/claude/lora/skirt_tris.npy').tolist()) if os.environ.get('NUDE') else set()
DROP |= set(f['mouth_drop'].tolist())          # between her lips: the mouth opens onto the teeth
TEXB = os.environ.get('TEXB', '/home/claude/lora/in/0_GFX_twins00b.png')
# the female scientist's teeth and tongue (upper teeth on the head, lower teeth and tongue on the jaw)
sys.path.insert(0, '/home/claude/ultimate/tools')
import fsc_mouth
_, mtex, MW, Mvb, Mtris = fsc_mouth.esther_mesh(bytes(d), B, 'sci_mouth.bmp')
X = np.vstack([f["X"], fsc_mouth.lora_place(MW)]); vb = np.concatenate([f['vb'], Mvb])
TEX = [('lora_a.bmp', 0x40) + tex8(os.environ.get('TEXA', '/home/claude/lora/in/0_GFX_twins00a.png'), True),
       ('lora_b.bmp', 0) + tex8(TEXB, False),
       ('sci_mouth.bmp', 0, mtex[2], mtex[3], mtex[4])]

# ---- vertices/normals in their bone's space
inv = np.linalg.inv(B)
nv = len(X)
nrm = np.zeros_like(X)
for m, a, ta, b, tb, c, tc in F:
    n = np.cross(X[b] - X[a], X[c] - X[a])
    nrm[a] += n; nrm[b] += n; nrm[c] += n
NB = len(f['X'])
for t in Mtris:                       # stored in the engine's order (a, b, c)
    a, b, c = (NB + v for v, _, _ in t)
    n = np.cross(X[c] - X[a], X[b] - X[a]); nrm[a] += n; nrm[b] += n; nrm[c] += n
_ln = np.linalg.norm(nrm, axis=1)
nrm[_ln < 1e-6] = (0.0, 0.0, 1.0)          # points no triangle uses: a valid normal anyway
nrm /= np.linalg.norm(nrm, axis=1, keepdims=True)
loc = np.array([inv[vb[i]][:3, :3] @ X[i] + inv[vb[i]][:3, 3] for i in range(nv)], np.float32)
nloc = np.array([inv[vb[i]][:3, :3] @ nrm[i] for i in range(nv)], np.float32)
# vertices are stored grouped by bone in Half-Life models (the engine expects sorted vertinfo)
order = np.argsort(vb, kind='stable'); remap = np.empty(nv, int); remap[order] = np.arange(nv)

def align(n=4):
    while len(d) % n: d.append(0)

align()
# texture headers + skins + pixels (new, at the end)
tex_hdr = len(d); d.extend(b'\0' * 80 * len(TEX))
skin_at = len(d); d.extend(struct.pack('<3h', 0, 1, 2)); align()
tex_data = len(d)
for i, (name, flags, w, h, data) in enumerate(TEX):
    at = len(d); d.extend(data); align()
    struct.pack_into('<64siiii', d, tex_hdr + i * 80, name.encode().ljust(64, b'\0'), flags, w, h, at)
struct.pack_into('<6i', d, 180, len(TEX), tex_hdr, tex_data, 3, 1, skin_at)

# geometry
vert_info = len(d); d.extend(bytes(vb[order].astype(np.uint8))); align()
vert_at = len(d); d.extend(loc[order].tobytes())
norm_info = len(d); d.extend(bytes(vb[order].astype(np.uint8))); align()
norm_at = len(d); d.extend(nloc[order].tobytes())
# the OBJ's uv are shifted by whole tiles (u 3..4, v 3..4): back into 0..1
T = T.copy()
for m in (0, 1):
    ti = np.concatenate([F[F[:, 0] == m][:, k] for k in (2, 4, 6)])
    T[ti] -= np.floor(T[ti].min(0) + 1e-6)
meshes = []
for m in (0, 1):
    w, h = TEX[m][2], TEX[m][3]
    tri_at = len(d); ntri = 0
    for ti_, (mm, a, ta, b, tb, c, tc) in enumerate(F):
        if mm != m or ti_ in DROP: continue
        d.extend(struct.pack('<h', 3))
        for vi, ti in ((a, ta), (c, tc), (b, tb)):       # Half-Life winding
            s = int(round(T[ti][0] * w)); t = int(round((1 - T[ti][1]) * h))
            d.extend(struct.pack('<4h', remap[vi], remap[vi], s, t))
        ntri += 1
    d.extend(struct.pack('<h', 0)); align()
    meshes.append((ntri, tri_at, m, nv, norm_at))
tri_at = len(d)
for t in Mtris:
    d.extend(struct.pack('<h', 3))
    for v, s_, t_ in t: d.extend(struct.pack('<4h', remap[NB + v], remap[NB + v], s_, t_))
d.extend(struct.pack('<h', 0)); align()
meshes.append((len(Mtris), tri_at, 2, nv, norm_at))
mesh_at = len(d)
for ntri, tri_at, m, nn, na in meshes:
    d.extend(struct.pack('<5i', ntri, tri_at, m, 0, 0))
model_at = len(d)
radius = float(np.linalg.norm(X - X.mean(0), axis=1).max())
d.extend(struct.pack('<64sif10i', b'lora'.ljust(64, b'\0'), 0, radius, len(meshes), mesh_at,
                     nv, vert_info, vert_at, nv, norm_info, norm_at, 0, 0))
bp_at = len(d)
d.extend(struct.pack('<64s3i', b'studio'.ljust(64, b'\0'), 1, 1, model_at))
struct.pack_into('<2i', d, 0xcc, 1, bp_at)
struct.pack_into('<64s', d, 8, b'lora.mdl'.ljust(64, b'\0'))
struct.pack_into('<i', d, 72, len(d))
open(out, 'wb').write(d)
print(out, len(d), 'bytes,', nv, 'verts,', sum(m[0] for m in meshes), 'tris')
