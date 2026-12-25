# Lora (static T-pose OBJ) -> the female scientist's skeleton, in its bind pose (arms down).
# Output fit.npz: bind-pose vertex positions, one bone per vertex, normals, uv, faces.
import sys, numpy as np
sys.path.insert(0, '/home/claude/lora')
import studio

SCI = '/home/claude/game/Half Life Ultimate Xash 3D/ultimate/models/fscientist.mdl'
d = open(SCI, 'rb').read()
BN = studio.bones(d)
B = studio.bind_world(d)                     # scientist bind pose, world
names = [b[0] for b in BN]; par = [b[1] for b in BN]
idx = {n: i for i, n in enumerate(names)}

# ---- Lora's mesh in the scientist's frame (z up, facing -y, her left at +x) and size
V = []; T = []; F = []; mat = 0
for l in open('/home/claude/lora/in/MDL_twinS00.obj'):
    p = l.split()
    if not p: continue
    if p[0] == 'v': V.append([float(x) for x in p[1:4]])
    elif p[0] == 'vt': T.append([float(x) for x in p[1:3]])
    elif p[0] == 'usemtl': mat = 0 if 'twins00a' in p[1] else 1
    elif p[0] == 'f':
        ix = [(int(a.split('/')[0]) - 1, int(a.split('/')[1]) - 1) for a in p[1:]]
        for k in range(1, len(ix) - 1): F.append((mat, ix[0], ix[k], ix[k + 1]))
V = np.array(V); T = np.array(T)
S = 70.4 / V[:, 1].max()
P = np.stack([-V[:, 0], V[:, 2], V[:, 1]], 1) * S          # her T-pose, scientist frame

# ---- her T-pose skeleton: the scientist's, with the arms swung up to her horizontal arms
L = B.copy()
def rot_between(a, b):
    a = a / np.linalg.norm(a); b = b / np.linalg.norm(b)
    v = np.cross(a, b); c = a @ b
    if np.linalg.norm(v) < 1e-8: return np.eye(3)
    K = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + K + K @ K * (1 / (1 + c))
def descendants(b):
    out = [b]
    for i, p in enumerate(par):
        if p in out and i not in out: out.append(i)
    # again for deeper levels
    changed = True
    while changed:
        changed = False
        for i, p in enumerate(par):
            if p in out and i not in out: out.append(i); changed = True
    return out
ARM = {}
for side, sgn in (('L', 1), ('R', -1)):
    ua, hand = idx['Bip01 %s UpperArm' % side], idx['Bip01 %s Hand' % side]
    sh = B[ua][:3, 3]
    tip_sci = B[idx['Bip01 %s Finger21' % side]][:3, 3]
    sci_dir = tip_sci - sh
    her_sh = np.array([sh[0], 1.5, 57.2])                    # her shoulder (arms out at z 57)
    her_tip = np.array([sgn * 32.0, 1.5, 57.2])
    her_dir = her_tip - her_sh
    R = rot_between(sci_dir, her_dir)
    k = np.linalg.norm(her_dir) / np.linalg.norm(sci_dir)   # her arm is a little longer
    M = np.eye(4); M[:3, :3] = R
    for b in descendants(ua):
        Lb = B[b].copy()
        Lb[:3, :3] = R @ B[b][:3, :3]
        Lb[:3, 3] = her_sh + k * (R @ (B[b][:3, 3] - sh))
        L[b] = Lb
    ARM[side] = descendants(ua)

# ---- soft weights (distance to her bone segments), for the pose change
REAL = [i for i, n in enumerate(names) if n.startswith('Bip01') and 'Toe' not in n or n in ('Bip01 L Toe0', 'Bip01 R Toe0')]
REAL = [i for i in REAL if names[i] != 'Bip01']
def child_of(b):
    kids = [i for i, p in enumerate(par) if p == b and names[i].startswith('Bip01')]
    if names[b] == 'Bip01 Pelvis': return None
    if names[b] == 'Bip01 Neck': return idx['Bip01 Head']
    return kids[0] if kids else None
seg = []
for b in REAL:
    a = L[b][:3, 3]; c = child_of(b)
    e = L[c][:3, 3] if c is not None else a + (L[b][:3, :3] @ np.array([3.0, 0, 0]))
    if names[b] == 'Bip01 Head': e = a + np.array([0, 0, 8.0])
    if names[b] == 'Bip01 Pelvis': e = a
    seg.append((b, a, e))
def segdist(p, a, e):
    ab = e - a; t = np.clip(((p - a) @ ab) / max(ab @ ab, 1e-9), 0, 1)
    return np.linalg.norm(p - (a + t[:, None] * ab), axis=1)
D = np.stack([segdist(P, a, e) for b, a, e in seg], 1)
bones_of = np.array([b for b, a, e in seg])
# limbs stay on their own side; hands/arms only where her arms are
side = np.sign(P[:, 0])
for j, b in enumerate(bones_of):
    n = names[b]
    if ' L ' in n and not 'Clavicle' in n: D[side < 0, j] += 100
    if ' R ' in n and not 'Clavicle' in n: D[side > 0, j] += 100
    if ('UpperArm' in n or 'Forearm' in n or 'Hand' in n or 'Finger' in n):
        D[np.abs(P[:, 0]) < 6.0, j] += 100                    # the torso is not arm
W = 1.0 / (D ** 4 + 1e-3)
top = np.argsort(D, 1)[:, :3]
mask = np.zeros_like(W); np.put_along_axis(mask, top, 1, 1)
W *= mask; W /= W.sum(1, keepdims=True)

# ---- her mesh in the scientist's bind pose: blend of B_b L_b^-1
X = np.zeros_like(P)
Ph = np.c_[P, np.ones(len(P))]
for j, b in enumerate(bones_of):
    M = B[b] @ np.linalg.inv(L[b])
    X += W[:, j:j + 1] * (Ph @ M.T)[:, :3]
# one bone per vertex (Half-Life skins rigidly): the strongest
vb = bones_of[np.argmax(W, 1)]

# the jaw (Bone01, opened by the mouth controller): the chin under the mouth
head = idx['Bip01 Head']; jaw = idx['Bone01']
hp = B[head][:3, 3]
# her lower lip, chin and the lower half of the mouth inside: the front of her face below the
# line between her lips (z 62.75), down to under the chin
MOUTH = 62.75
onhead = (vb == head) | (vb == jaw) | (vb == idx['Bip01 Neck'])
vb[vb == jaw] = head
chin = onhead & (X[:, 2] < MOUTH) & (X[:, 2] > 59.8) & (X[:, 1] < -1.0) & (np.abs(X[:, 0]) < 3.1 - np.clip(60.8 - X[:, 2], 0, 2) * 0.6)
vb[chin] = jaw
print('jaw verts', chin.sum())

# head turning (bone controller 0 turns Bip01 Head up to 70 degrees): like the female scientist's
# own heads, her neck and the hair below the nape go on Spine3 (with the coat collar), everything
# above on the head, so the hair turns as one piece and nothing on the Neck bone is left behind
vsel = vb.copy()                                  # the first fit, which picks her head for fsc_lora_head
from PIL import Image
TA = np.asarray(Image.open('/home/claude/lora/in/0_GFX_twins00a.png').convert('RGBA'))
Tn = T.copy()
for m_ in (0, 1):
    ti_ = np.concatenate([np.array([f_[k][1] for f_ in F if f_[0] == m_]) for k in (1, 2, 3)])
    Tn[ti_] -= np.floor(Tn[ti_].min(0) + 1e-6)
def is_hair(t):
    x, y = int(np.clip(Tn[t][0] * 256, 0, 255)), int(np.clip((1 - Tn[t][1]) * 256, 0, 255))
    px = TA[y, x]; return px[3] < 128 or int(px[:3].astype(int).sum()) < 220
hairv = np.zeros(len(X), bool)
for m_, a, b, c in F:
    if m_ == 0 and all(X[v][2] > 46 and X[v][1] > 0.8 for v in (a[0], b[0], c[0])) and all(is_hair(t) for t in (a[1], b[1], c[1])):
        hairv[[a[0], b[0], c[0]]] = True
UP = {head, jaw, idx['Bone02'], idx['Bip01 Neck']}
sp3 = idx['Bip01 Spine3']
for i in range(len(X)):
    if vb[i] == jaw: continue
    if hairv[i] or vb[i] in UP:
        top = -1e9 if hairv[i] else 59.5            # all her hair on the head: it turns as one piece
        if X[i][2] >= top: vb[i] = head
        elif vb[i] in UP or vb[i] == sp3: vb[i] = sp3
print('hair verts', hairv.sum(), 'on Spine3', ((vb == sp3) & hairv).sum(), 'neck bone left', (vb == idx['Bip01 Neck']).sum())

# her mouth: triangles between the lips (one corner on the jaw, one on the head) stretch into a
# sheet when the jaw opens; they go, so the mouth opens onto the teeth and tongue behind
mouth_drop = []
for k, f_ in enumerate(F):
    vs = [f_[1][0], f_[2][0], f_[3][0]]
    J = [vb[v] == jaw for v in vs]
    cen = X[vs].mean(0)
    uvu = np.mean([Tn[f_[k_][1]][0] for k_ in (1, 2, 3)]) * 256
    if abs(cen[0]) < 2.0 and 61.5 < cen[2] < 63.5 and cen[1] < -1.0 and uvu < 140:   # inside the mouth (her own painted teeth too: she gets the female scientist's)
        mouth_drop.append(k)
print('mouth triangles dropped', len(mouth_drop))
# her mouth at rest: closed, not smiling. Her model has her lips parted in a smile (a slit
# z 62.63..62.8 showing her teeth); the top of her lower lip goes up to meet her upper lip
UPPER = [(-1.2, 62.90), (-1.0, 62.83), (-0.5, 62.80), (0.0, 62.80), (0.5, 62.80), (1.0, 62.83), (1.2, 62.90)]
ux, uz = np.array(UPPER).T
nmoved = 0
for i in range(len(X)):
    x_, y_, z_ = X[i]
    if vb[i] == jaw and abs(x_) < 1.2 and z_ > 62.5 and y_ < -2.0:
        zt = np.interp(x_, ux, uz) + 0.06             # a little up behind her upper lip: no slit
        w = np.clip((z_ - 62.5) / 0.13, 0, 1)          # the lip edge all the way, the lip below less
        if zt > z_: X[i][2] = z_ + (zt - z_) * w; nmoved += 1
print('lower lip vertices closed', nmoved)
# ... and the corners of her mouth down a little (her model smiles: the corners turn up)
ncorner = 0
for i in range(len(X)):
    x_, y_, z_ = X[i]
    if y_ < -1.5 and 0.7 < abs(x_) < 2.0 and 62.2 < z_ < 63.4:
        r = np.hypot(abs(x_) - 1.2, z_ - 62.9)
        k = np.clip((abs(x_) - 0.7) / 0.5, 0, 1) * np.clip(1 - r / 0.75, 0, 1)
        if k > 0: X[i][2] -= 0.16 * k; ncorner += 1
print('mouth corner vertices lowered', ncorner)
# ---- small cracks in her face (by the corners of her mouth, on her cheeks; open in her own
# model): each closed with her own skin (each corner keeps its texture coordinate), both sides
from collections import Counter as _C0
kid0 = {}; pk0 = {}
for i in range(len(X)): kid0[i] = pk0.setdefault(tuple(np.round(X[i], 3)), i)
ec0 = _C0(); tex_of = {}
dset = set(mouth_drop)
for k, f_ in enumerate(F):
    if k in dset: continue
    ks = [kid0[f_[j][0]] for j in (1, 2, 3)]
    for j in (1, 2, 3): tex_of.setdefault(kid0[f_[j][0]], f_[j][1])
    for e in ((ks[0], ks[1]), (ks[1], ks[2]), (ks[2], ks[0])): ec0[tuple(sorted(e))] += 1
be = [e for e, c in ec0.items() if c == 1 and all(abs(X[v][0]) < 4 and 60 < X[v][2] < 65 and X[v][1] < 0.5 for v in e)]
adj0 = {}
for a, b in be: adj0.setdefault(a, []).append(b); adj0.setdefault(b, []).append(a)
seen0 = set(); nfill = 0
for st in list(adj0):
    if st in seen0: continue
    comp = [st]; stack = [st]; seen0.add(st)
    while stack:
        v = stack.pop()
        for n in adj0[v]:
            if n not in seen0: seen0.add(n); comp.append(n); stack.append(n)
    if len(comp) > 6 or abs(np.mean([X[v][0] for v in comp])) < 1.0: continue
    Pc = X[comp]; c0 = Pc.mean(0); _, _, Vt = np.linalg.svd(Pc - c0); e1, e2 = Vt[0], Vt[1]
    order = sorted(comp, key=lambda v: np.arctan2((X[v] - c0) @ e2, (X[v] - c0) @ e1))
    for k in range(1, len(order) - 1):
        a, b, c = order[0], order[k], order[k + 1]
        for (p_, q_, r_) in ((a, b, c), (a, c, b)):
            F.append((0, (p_, tex_of[p_]), (q_, tex_of[q_]), (r_, tex_of[r_]))); nfill += 1
print('face: %d small cracks closed (%d triangles)' % (sum(1 for _ in [0]) if nfill else 0, nfill))
# ---- the inside of her mouth: a cavity sewn to the inner edge of her lips (upper half on the
# head, lower half on the jaw), going back into her head and closed at the back, in the dark
# red of her own painted mouth, so the open mouth shows the inside of a mouth (with the female
# scientist's teeth and tongue in it) instead of a hole
from collections import Counter as _C
drop_s = set(mouth_drop)
pk = {}; kid = {}
for i in range(len(X)): kid[i] = pk.setdefault(tuple(np.round(X[i], 3)), i)
ec = _C()
for k, f_ in enumerate(F):
    if k in drop_s or f_[0] != 0: continue
    ks = [kid[f_[j][0]] for j in (1, 2, 3)]
    for e in ((ks[0], ks[1]), (ks[1], ks[2]), (ks[2], ks[0])): ec[tuple(sorted(e))] += 1
me = [e for e, c in ec.items() if c == 1 and all(abs(X[v][0]) < 3.3 and 61.4 < X[v][2] < 63.6 and X[v][1] < -1.2 for v in e)]
adj = {}
for a, b in me: adj.setdefault(a, []).append(b); adj.setdefault(b, []).append(a)
loop = []
if adj:
    st = min(adj, key=lambda v: X[v][0]); loop = [st]; prev = None; cur = st
    while True:
        nx = [n for n in adj[cur] if n != prev and n not in loop[1:]]
        if not nx: break
        prev, cur = cur, nx[0]
        if cur == st: break
        loop.append(cur)
print('mouth: lip edge loop of %d points, closed %s, x %.2f..%.2f' % (len(loop), loop[0] in adj.get(loop[-1], []), min(X[v][0] for v in loop), max(X[v][0] for v in loop)))
# her mouth colour: the darkest red of her own painted mouth inside
TAimg = np.asarray(Image.open('/home/claude/lora/in/0_GFX_twins00a.png').convert('RGB')).astype(int)
cands = []
for k in mouth_drop:
    for j in (1, 2, 3):
        u_, v_ = Tn[F[k][j][1]]
        px = TAimg[int(np.clip((1 - v_) * 256, 0, 255)), int(np.clip(u_ * 256, 0, 255))]
        if px[0] > px[1] + 15: cands.append((px.sum(), u_, v_))
cands.sort()
uv_dark = cands[len(cands) // 4][1:] if cands else Tn[F[mouth_drop[0]][1][1]]
uv_lip = cands[-1][1:] if cands else uv_dark
# T is in the OBJ's tile (u 3..4): give the new uv the same whole-tile offset as her mouth's
off = T[F[mouth_drop[0]][1][1]] - Tn[F[mouth_drop[0]][1][1]]
T = np.vstack([T, [np.array(uv_lip) + off, np.array(uv_dark) + off]]); t_lip, t_dark = len(T) - 2, len(T) - 1
cen = X[loop].mean(0) if loop else np.array([0, -2.8, 62.8])
X = list(X); vb = list(vb); vsel = list(vsel)
rings = [[v for v in loop]]
# ring 1..3 going back (+y) and opening up/down; the upper half (head) up, the lower half (jaw) down
for depth, grow, wide in ((0.6, 0.35, 1.0), (1.4, 0.55, 0.95), (2.3, 0.45, 0.8)):
    r = []
    for v in loop:
        q = np.array(X[v], float).copy()
        up = vb[v] != jaw
        q[0] = cen[0] + (q[0] - cen[0]) * wide
        q[1] = cen[1] + depth
        q[2] = q[2] + (grow if up else -grow)
        r.append(len(X)); X.append(q); vb.append(head if up else jaw); vsel.append(head)
    rings.append(r)
# the back: a point on the head and one on the jaw
cb_up = len(X); X.append(cen + np.array([0, 2.8, 0.3])); vb.append(head); vsel.append(head)
cb_lo = len(X); X.append(cen + np.array([0, 2.8, -0.3])); vb.append(jaw); vsel.append(jaw)
X = np.array(X); vb = np.array(vb); vsel = np.array(vsel)
ncav = 0
def face_in(a, b, c, ta, tb, tc):
    global ncav
    n_ = np.cross(X[b] - X[a], X[c] - X[a]); toward = cen + np.array([0, 1.2, 0]) - X[[a, b, c]].mean(0)
    if n_ @ toward < 0: b, c, tb, tc = c, b, tc, tb
    F.append((0, (a, ta), (b, tb), (c, tc))); ncav += 1
    F.append((0, (a, ta), (c, tc), (b, tb)))          # both sides (the outer side is inside her head)
L_ = len(loop)
for ri in range(len(rings) - 1):
    r0, r1 = rings[ri], rings[ri + 1]
    t0 = t_lip if ri == 0 else t_dark
    for k in range(L_):
        a, b = r0[k], r0[(k + 1) % L_]; c, d = r1[k], r1[(k + 1) % L_]
        face_in(a, b, d, t0, t0, t_dark); face_in(a, d, c, t0, t_dark, t_dark)
for k in range(L_):
    a, b = rings[-1][k], rings[-1][(k + 1) % L_]
    cb = cb_up if (vb[a] != jaw or vb[b] != jaw) else cb_lo
    face_in(a, b, cb, t_dark, t_dark, t_dark)
# between the two back points: at both corners, where the edges change from the head's to the jaw's
kinds = [cb_up if (vb[rings[-1][k]] != jaw or vb[rings[-1][(k + 1) % L_]] != jaw) else cb_lo for k in range(L_)]
for k in range(L_):
    if kinds[k] != kinds[k - 1]: face_in(cb_up, cb_lo, rings[-1][k], t_dark, t_dark, t_dark)
print('mouth: cavity %d triangles' % ncav)
np.savez('/home/claude/lora/fit.npz', X=X, vb=vb, vsel=vsel, mouth_drop=np.array(mouth_drop, int), T=T, F=np.array([(m, a[0], a[1], b[0], b[1], c[0], c[1]) for m, a, b, c in F]), P=P, S=S)
from collections import Counter
print('verts', len(X), 'bind extent', X.min(0).round(1), X.max(0).round(1))
print('per bone', sorted(Counter(names[b] for b in vb).items(), key=lambda t: -t[1])[:30])
