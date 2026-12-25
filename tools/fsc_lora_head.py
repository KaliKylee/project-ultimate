#!/usr/bin/env python3
"""fsc_lora_head.py fscientist.mdl DATA_DIR - adds Lora's head (face, hair, headpiece, choker,
neck) to the female scientist as head 6 of the "heads" body part (after the headless one, so
the other heads keep their numbers), on the normal female scientist body (shirt, collar, coat),
with her own skin family (hands and legs in her skin colour). DATA_DIR holds lora_fit.npz (her
mesh fitted to the female scientist's bind pose, one bone per vertex, with the inside of her
mouth: lora_src/fit.py) and lora_a.png (her face/hair texture, alpha = see-through hair).
In place. scientist.cpp: look 4 = body 5, skin 4."""
import sys, os, struct, math, numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fsc_mouth

path, data = sys.argv[1], sys.argv[2]
d = bytearray(open(path, 'rb').read())

# ---- the female scientist's bind pose
def bone_mat(v):
    x, y, z, rx, ry, rz = v[:6]
    cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
    R = np.array([[cy * cz, sx * sy * cz - cx * sz, cx * sy * cz + sx * sz], [cy * sz, sx * sy * sz + cx * cz, cx * sy * sz - sx * cz], [-sy, sx * cy, cx * cy]])
    M = np.eye(4); M[:3, :3] = R; M[:3, 3] = [x, y, z]; return M
nb, bi = struct.unpack_from('<2i', d, 0x8c)
names, B = [], []
for b in range(nb):
    o = bi + b * 112
    names.append(d[o:o + 32].split(b'\0')[0].decode()); par = struct.unpack_from('<i', d, o + 32)[0]
    M = bone_mat(struct.unpack_from('<6f', d, o + 64)); B.append(B[par] @ M if par >= 0 else M)
B = np.array(B); si = {n: i for i, n in enumerate(names)}

# ---- her head and neck (down into the coat collar)
f = np.load(os.path.join(data, 'lora_fit.npz'))
LX, Lvb, LT, LF = f['X'], f['vb'], f['T'].copy(), f['F']
Lsel = f['vsel'] if 'vsel' in f.files else Lvb     # the first fit's bones pick her head; vb are the bones used
for m in (0, 1):
    ti = np.concatenate([LF[LF[:, 0] == m][:, k] for k in (2, 4, 6)])
    LT[ti] -= np.floor(LT[ti].min(0) + 1e-6)
HEADB = {si['Bip01 Head'], si['Bone01'], si['Bone02'], si['Bip01 Neck']}
# her bones here: head and jaw; the neck on Spine3 (with the coat collar, like the female
# scientist's own heads), so turning her head leaves no gap
OWN = {si['Bip01 Head'], si['Bone01'], si['Bone02'], si['Bip01 Spine3']}
bone_of = lambda i: Lvb[i] if Lvb[i] in OWN else si['Bip01 Spine3']
take = {}
for i in range(len(LX)):
    neck = np.hypot(LX[i][0], LX[i][1] - 1.2) < 3.6 and LX[i][2] > 54.5
    if Lsel[i] in HEADB or neck:
        take[i] = bone_of(i)
# her long hair down her back: hair-texture triangles behind her
A_ = np.asarray(Image.open(os.path.join(data, 'lora_a.png')).convert('RGBA'))
def hairtri(ta, tb, tc):
    pts = [LT[t] for t in (ta, tb, tc)]; pts.append(np.mean(pts, 0))
    for u in pts:
        x, y = int(np.clip(u[0] * 256, 0, 255)), int(np.clip((1 - u[1]) * 256, 0, 255))
        px = A_[y, x]
        if not (px[3] < 128 or px[:3].astype(int).sum() < 220): return False
    return True
for m, a, ta, b, tb, c, tc in LF:
    if m != 0: continue
    if all(LX[v][2] > 46 and LX[v][1] > 0.8 for v in (a, b, c)) and hairtri(ta, tb, tc):
        for v in (a, b, c):
            if v not in take: take[v] = bone_of(v)
verts = list(take.keys()); vidx = {v: k for k, v in enumerate(verts)}
vb = [int(take[v]) for v in verts]
P = [LX[v].copy() for v in verts]
tris = []; hair_tris = []
MDROP = set(f['mouth_drop'].tolist()) if 'mouth_drop' in f.files else set()
PATCH = (152, 138)          # a plain patch of her skin on the face texture, for the neck
for k_, (m, a, ta, b, tb, c, tc) in enumerate(LF):
    if k_ in MDROP or not (a in take and b in take and c in take): continue
    if max(np.linalg.norm(LX[a] - LX[b]), np.linalg.norm(LX[b] - LX[c]), np.linalg.norm(LX[c] - LX[a])) > 4.5 and \
       any(Lsel[v] not in HEADB for v in (a, b, c)) and not (m == 0 and min(LX[v][1] for v in (a, b, c)) > 0.8): continue      # long slivers to the collar
    ishair_ = m == 0 and hairtri(ta, tb, tc)
    if not ishair_:
        # her neck skin only where the shirt collar covers its end: nothing below z 58.3 (it showed
        # in the shirt's V), and no nape skin out beside the collar (flaps behind the choker)
        zmin_ = min(LX[v][2] for v in (a, b, c)); rmax_ = max(np.hypot(LX[v][0], LX[v][1] - 0.25) for v in (a, b, c))
        if zmin_ < 58.3 or (zmin_ < 60.2 and rmax_ > 2.6): continue
    if m == 1 or (any(Lsel[v] not in HEADB for v in (a, b, c)) and not ishair_):
        # her neck: wrapped round, on plain skin
        uv = []
        for v in (a, c, b):
            ang = (np.arctan2(LX[v][1] - 1.2, LX[v][0]) + np.pi) / (2 * np.pi)
            uv.append((vidx[v], PATCH[0] + 1 + ang * 10, PATCH[1] + 1 + np.clip((61.5 - LX[v][2]) * 1.4, 0, 10)))
        tris.append(uv)
    else:
        tris.append([(vidx[v], LT[t][0] * 256, (1 - LT[t][1]) * 256) for v, t in ((a, ta), (c, tc), (b, tb))])
        if m == 0 and hairtri(ta, tb, tc): hair_tris.append(len(tris) - 1)
# her hair: all on the head bone, with points of its own (not shared with her neck), so it turns
# with her head as one piece
dup = {}
for ti_ in hair_tris:
    t_ = tris[ti_]
    for k_, (vi, s_, tt_) in enumerate(t_):
        if vb[vi] not in (si['Bip01 Head'], si['Bone01']):
            if vi not in dup:
                dup[vi] = len(P); P.append(P[vi].copy()); vb.append(si['Bip01 Head'])
            t_[k_] = (dup[vi], s_, tt_)

# ---- the female scientist's teeth and tongue (Esther's sci_mouth mesh: upper teeth on the head,
# lower teeth and tongue on the jaw) at Lora's mouth, and Esther's ID badge
extra = []                     # (skinref or 'id', triangles of (vertex index in P, s, t))
for texname, place in (('sci_mouth.bmp', fsc_mouth.lora_place), ('id_esther.bmp', lambda w: w)):
    sr_, tex_, EW, Evb, Etris = fsc_mouth.esther_mesh(d, B, texname)
    base_ = len(P)
    for k in range(len(EW)): P.append(place(EW[k])); vb.append(int(Evb[k]))
    extra.append(('id' if texname.startswith('id_') else sr_, [[(base_ + v, s_, t_) for v, s_, t_ in t] for t in Etris]))

# her neck from inside the choker down into the shirt collar: a short tube in her skin, the
# shape of her neck where the choker ends (her kept skin sliced at z 59.25, 96% of it), down to
# z 57.6 inside the collar, on Spine3 (moves with her chest, never stretches)
ZT, CY, NC = 59.25, 0.25, 16
segs = []
for t_ in tris:
    q_ = [np.array(P[x[0]]) for x in t_]
    if any(np.hypot(q[0], q[1] - CY) > 3.0 for q in q_): continue
    for i_ in range(3):
        a_, b_ = q_[i_], q_[(i_ + 1) % 3]
        if (a_[2] - ZT) * (b_[2] - ZT) < 0: segs.append(a_ + (b_ - a_) * (ZT - a_[2]) / (b_[2] - a_[2]))
segs = np.array(segs); sa = np.arctan2(segs[:, 1] - CY, segs[:, 0]); sr = np.hypot(segs[:, 0], segs[:, 1] - CY)
ths = np.linspace(-np.pi, np.pi, NC, endpoint=False)
rr = [(sr[np.abs((sa - th + np.pi) % (2 * np.pi) - np.pi) < 0.45].min() if (np.abs((sa - th + np.pi) % (2 * np.pi) - np.pi) < 0.45).any() else sr.min()) * 0.96 for th in ths]
print('neck tube radius %.2f..%.2f' % (min(rr), max(rr)))
for side in (0, 1):
    top_ = []; bot_ = []
    for th, r_ in zip(ths, rr):
        top_.append(len(P)); P.append(np.array([r_ * np.cos(th), CY + r_ * np.sin(th), ZT + 0.15])); vb.append(si['Bip01 Spine3'])
        bot_.append(len(P)); P.append(np.array([r_ * np.cos(th), CY + r_ * np.sin(th), 57.6])); vb.append(si['Bip01 Spine3'])
    for k in range(NC):
        k2 = (k + 1) % NC
        u0, u1 = PATCH[0] + 1 + k * 0.6, PATCH[0] + 1 + (k + 1) * 0.6
        for tri_ in (((top_[k], u0, PATCH[1] + 2), (bot_[k], u0, PATCH[1] + 9), (top_[k2], u1, PATCH[1] + 2)),
                     ((top_[k2], u1, PATCH[1] + 2), (bot_[k], u0, PATCH[1] + 9), (bot_[k2], u1, PATCH[1] + 9))):
            A_, B_, C_ = (np.array(P[x[0]]) for x in tri_)
            out_ = np.append((A_ + B_ + C_)[:2] / 3 - np.array([0, CY]), 0.0)
            tri_ = list(tri_)
            if (np.cross(C_ - A_, B_ - A_) @ out_ < 0) != bool(side): tri_ = [tri_[0], tri_[2], tri_[1]]
            tris.append(tri_)
# the V of the shirt below her neck: the female scientist's body is open there (her own heads'
# necks fill it); closed with her skin, both sides with their own points (Spine3)
HOLE = [(1.70, -1.66, 56.45), (0.70, -1.00, 58.03), (-0.67, -0.95, 58.02), (-1.64, -1.64, 56.43)]
for side in (0, 1):
    hv = []
    for q_ in HOLE: hv.append(len(P)); P.append(np.array(q_)); vb.append(si['Bip01 Spine3'])
    for a_, b_, c_ in ((0, 1, 2), (0, 2, 3)):
        if side: b_, c_ = c_, b_
        tris.append([(hv[a_], PATCH[0] + 2 + a_ * 2, PATCH[1] + 4), (hv[b_], PATCH[0] + 2 + b_ * 2, PATCH[1] + 4), (hv[c_], PATCH[0] + 2 + c_ * 2, PATCH[1] + 4)])
P = np.array(P); vb = np.array(vb)
NRM = np.zeros_like(P)
for t in tris + [t_ for _, ts_ in extra for t_ in ts_]:
    a, b, c = t[0][0], t[1][0], t[2][0]
    n = np.cross(P[c] - P[a], P[b] - P[a]); NRM[a] += n; NRM[b] += n; NRM[c] += n
_ln = np.linalg.norm(NRM, axis=1)
NRM[_ln < 1e-6] = (0.0, 0.0, 1.0)              # points no triangle uses: a valid normal anyway
NRM /= np.linalg.norm(NRM, axis=1, keepdims=True)
inv = np.linalg.inv(B)
loc = np.array([inv[vb[i]][:3, :3] @ P[i] + inv[vb[i]][:3, 3] for i in range(len(P))], np.float32)
nloc = np.array([inv[vb[i]][:3, :3] @ NRM[i] for i in range(len(P))], np.float32)
order = np.argsort(vb, kind='stable'); remap = np.empty(len(P), int); remap[order] = np.arange(len(P))

# ---- textures
def align(n=4):
    while len(d) % n: d.append(0)
im = np.asarray(Image.open(os.path.join(data, 'lora_a.png')).convert('RGBA'))
q = Image.fromarray(im[..., :3]).quantize(255, method=Image.MEDIANCUT, dither=Image.NONE)
idx = np.asarray(q, np.uint8).copy(); pal = (q.getpalette() + [0] * 768)[:768]
idx[im[..., 3] < 128] = 255; pal[765:768] = [0, 0, 255]           # masked: palette 255 = see-through
numtex, texindex, texdataindex, numskinref, numfam, skinindex = struct.unpack_from('<6i', d, 180)
texs = [bytes(d[texindex + i * 80:texindex + i * 80 + 80]) for i in range(numtex)]
fams = [list(struct.unpack_from('<%dh' % numskinref, d, skinindex + f_ * numskinref * 2)) for f_ in range(numfam)]
align()
pix = len(d); d.extend(idx.tobytes() + bytes(pal)); align()
newtex = len(texs)
texs.append(struct.pack('<64siiii', b'lora_head.bmp'.ljust(64, b'\0'), 0x40, 256, 256, pix))
# her own skin family: family 0 with the hands and legs in her skin colour (her face texture's skin)
skin_l = np.asarray(Image.open(os.path.join(data, 'lora_a.png')).convert('RGB'), np.float32)[138:150, 152:164].reshape(-1, 3).mean(0)
tnames = [t[:64].split(b'\0')[0].decode().lower() for t in texs]
fam_l = list(fams[0])
for nm in ('w_hand-btm1.bmp', 'w_hand-top1.bmp', 'w_legs.bmp'):
    i = tnames.index(nm)
    _, fl, w, h, ix = struct.unpack_from('<64siiii', texs[i])
    idx0 = np.frombuffer(bytes(d[ix:ix + w * h]), np.uint8).reshape(h, w)
    pal0 = np.frombuffer(bytes(d[ix + w * h:ix + w * h + 768]), np.uint8).reshape(256, 3).astype(np.float32)
    rgb = pal0[idx0]
    sk = (rgb.sum(2) > 150) & (rgb[..., 0] >= rgb[..., 2])
    out = np.where(sk[..., None], np.clip(rgb * (skin_l / rgb[sk].mean(0)), 0, 255), rgb)
    q2 = Image.fromarray(out.astype(np.uint8)).quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
    align(); at = len(d); d.extend(np.asarray(q2, np.uint8).tobytes() + bytes((q2.getpalette() + [0] * 768)[:768])); align()
    texs.append(struct.pack('<64siiii', (nm[:-4] + '_lora.bmp').encode().ljust(64, b'\0'), fl, w, h, at))
    fam_l = [len(texs) - 1 if r == i else r for r in fam_l]
# her ID badge: Esther's, with Lora's photo (data/lora/lora_id_face.png) in it
i = tnames.index('id_esther.bmp')
_, fl, w, h, ix = struct.unpack_from('<64siiii', texs[i])
pal0 = np.frombuffer(bytes(d[ix + w * h:ix + w * h + 768]), np.uint8).reshape(256, 3)
rgb = pal0[np.frombuffer(bytes(d[ix:ix + w * h]), np.uint8).reshape(h, w)].copy()
rgb[14:27, 4:12] = np.asarray(Image.open(os.path.join(data, 'lora_id_face.png')).convert('RGB').resize((8, 13), Image.LANCZOS))
q3 = Image.fromarray(rgb).quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
align(); at = len(d); d.extend(np.asarray(q3, np.uint8).tobytes() + bytes((q3.getpalette() + [0] * 768)[:768])); align()
texs.append(struct.pack('<64siiii', b'id_Lora.bmp'.ljust(64, b'\0'), fl, w, h, at)); idtex = len(texs) - 1
hdr = len(d)
for t in texs: d.extend(t)
newref = numskinref; idref = numskinref + 1
skin_at = len(d)
for row in fams + [fam_l]: d.extend(struct.pack('<%dh' % (numskinref + 2), *(row + [newtex, idtex])))
align()
struct.pack_into('<6i', d, 180, len(texs), hdr, texdataindex, numskinref + 2, numfam + 1, skin_at)
print('Lora skin = skin family %d' % numfam)

# ---- the model
vinfo = len(d); d.extend(bytes(vb[order].astype(np.uint8))); align()
vat = len(d); d.extend(loc[order].tobytes())
ninfo = len(d); d.extend(bytes(vb[order].astype(np.uint8))); align()
nat = len(d); d.extend(nloc[order].tobytes())
meshes = []
for ref, ts_ in [(newref, tris)] + [(idref if r_ == 'id' else r_, t_) for r_, t_ in extra]:
    tri_at = len(d)
    for t in ts_:
        d.extend(struct.pack('<h', 3))
        for vi, s, tt in t: d.extend(struct.pack('<4h', remap[vi], remap[vi], int(round(s)), int(round(tt))))
    d.extend(struct.pack('<h', 0)); align()
    meshes.append((len(ts_), tri_at, ref))
mesh_at = len(d)
for n_, at_, ref in meshes: d.extend(struct.pack('<5i', n_, at_, ref, len(P), 0))
nbp, bpi = struct.unpack_from('<2i', d, 0xcc)
heads = [i for i in range(nbp) if d[bpi + i * 76:bpi + i * 76 + 64].split(b'\0')[0] == b'heads'][0]
nmod, base, mi = struct.unpack_from('<3i', d, bpi + heads * 76 + 64)
models_at = len(d)
d.extend(d[mi:mi + nmod * 112])
radius = float(np.linalg.norm(P - P.mean(0), axis=1).max())
d.extend(struct.pack('<64sif10i', b'LoraHead'.ljust(64, b'\0'), 0, radius, len(meshes), mesh_at, len(P), vinfo, vat, len(P), ninfo, nat, 0, 0))
struct.pack_into('<3i', d, bpi + heads * 76 + 64, nmod + 1, base, models_at)
# the body parts after it: their base grows (base = product of the models before them)
prod = 1
for i in range(nbp):
    n_, b_, m_ = struct.unpack_from('<3i', d, bpi + i * 76 + 64)
    struct.pack_into('<i', d, bpi + i * 76 + 68, prod); prod *= n_
struct.pack_into('<i', d, 72, len(d))
open(path, 'wb').write(d)
print('%s: Lora head = head %d (%d verts, %d tris)' % (path, nmod, len(P), len(tris)))
