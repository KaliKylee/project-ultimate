# build2.py NYMPHO.mdl LORA_NUDE.mdl OUT.mdl
# The new nympho body (CS player model, recoloured to the skin of Lora's face) with the head of
# lora_nude.mdl (face, hair, choker, mouth with teeth and tongue, jaw), on the female
# scientist's skeleton with all of her sequences (taken from lora_nude.mdl, which is the
# scientist's model file). The skeleton keeps the scientist's bone rotations (her animations
# play as they are) but takes nympho's joint positions (nympho's body fits without stretching).
# Lora's head and neck are moved as one piece onto nympho's neck (optionally scaled, HS) and
# the lower edge of her neck is sewn onto the opening at the top of nympho's body.
import sys, os, struct, numpy as np
from collections import Counter, defaultdict
from PIL import Image
sys.path.insert(0, '/home/claude/nym'); sys.path.insert(0, '/home/claude/lora')
sys.path.insert(0, '/home/claude/ultimate/tools')
import readmdl, studio, mdlrender

NYM, LORA, out = sys.argv[1:4]
HS = float(os.environ.get('HS', '1.0'))           # head scale
NECKCUT = float(os.environ.get('NECKCUT', '57.3'))   # her neck skin kept above this (her space)
NR = float(os.environ.get('NR', '2.9'))
DZ = float(os.environ.get('DZ', '0.0'))           # extra lift of her head
TONE = float(os.environ.get('TONE', '0.86'))
SEW = int(os.environ.get('SEW', '0'))
EXT = float(os.environ.get('EXT', '1.2'))
TAPER = float(os.environ.get('TAPER', '0.85'))
TUCK = int(os.environ.get('TUCK', '0'))
EXTF = float(os.environ.get('EXTF', '1.2'))
HAIRGAP = float(os.environ.get('HAIRGAP', '0.35'))
TONE_L = np.array([float(os.environ.get('TONE_LIGHT', '0.8')), 1.0, 1.0])

d = bytearray(open(LORA, 'rb').read())
L = bytes(d)
SB = studio.bones(L); B = studio.bind_world(L)
sn = [b[0] for b in SB]; si = {n: i for i, n in enumerate(sn)}

N = open(NYM, 'rb').read()
NBn = studio.bones(N); NW = studio.bind_world(N); nn = [b[0] for b in NBn]
nv_, nvb, _, _, ntris = readmdl.read_mesh(N)
K = 37.0 / NW[nn.index('Bip01 Pelvis')][2, 3]
NWX = np.array([NW[b][:3, :3] @ p + NW[b][:3, 3] for b, p in zip(nvb, nv_)])   # nympho's own bind (unscaled)

MAP = {n: n for n in nn if n in si}
for s_ in 'LR':
    MAP['Bip01 %s Forearm_Sub' % s_] = 'Bip01 %s Forearm' % s_
    MAP['%s Calf_Sub' % s_] = 'Bip01 %s Calf' % s_
MAP['CSO_C4BAG'] = 'Bip01 Spine2'
MAP['Bip01 Neck'] = 'Bip01 Spine3'   # no skin on the neck bone in the scientist's rig
# Both are Character Studio bipeds: every bone's local x runs along the bone. Each body vertex is
# taken in its bone's frame in nympho, scaled (K), stretched along the bone to the scientist's
# bone length, and put in the same bone's frame of the female scientist's own skeleton - the
# skeleton is not changed at all, so she has exactly the other Loras' height, joints and animations.
STRETCH = ['Bip01 L Clavicle', 'Bip01 R Clavicle',
           'Bip01 L UpperArm', 'Bip01 R UpperArm', 'Bip01 L Forearm', 'Bip01 R Forearm',
           'Bip01 L Thigh', 'Bip01 R Thigh', 'Bip01 L Calf', 'Bip01 R Calf']
ratio = {}
for n in STRETCH:
    ni, sj = nn.index(n), si[n]
    nk = [k for k, b in enumerate(NBn) if b[1] == ni and b[0] in si][0]
    sk = si[nn[nk]]
    Ln = np.linalg.norm(NW[nk][:3, 3] - NW[ni][:3, 3]) * K
    Ls = np.linalg.norm(B[sk][:3, 3] - B[sj][:3, 3])
    ratio[n] = (Ln, Ls)
# the torso (pelvis..neck) is longer on the scientist: stretch it evenly along the chain, so the
# chest, shoulders and the neck opening come up to where her shoulders and neck are
CHAIN = ['Bip01 Pelvis', 'Bip01 Spine', 'Bip01 Spine1', 'Bip01 Spine2', 'Bip01 Spine3', 'Bip01 Neck']
cum_n, cum_s = {}, {}
a_n = a_s = 0.0
for k, n in enumerate(CHAIN):
    cum_n[n], cum_s[n] = a_n, a_s
    if k + 1 < len(CHAIN):
        a_n += np.linalg.norm(NW[nn.index(CHAIN[k + 1])][:3, 3] - NW[nn.index(n)][:3, 3]) * K
        a_s += np.linalg.norm(B[si[CHAIN[k + 1]]][:3, 3] - B[si[n]][:3, 3])
TORSO = a_s / a_n
print('torso stretch %.3f' % TORSO)
vbone = []
NX = []
for i in range(len(nv_)):
    tgt = MAP[nn[nvb[i]]]
    l = (np.linalg.inv(NW[nn.index(tgt)]) @ np.r_[NWX[i], 1])[:3] * K
    if tgt in ratio:
        Ln, Ls = ratio[tgt]
        if l[0] > Ln: l[0] += Ls - Ln
        elif l[0] > 0: l[0] *= Ls / Ln
    if tgt in CHAIN[:5]:
        cpos = cum_n[tgt] + l[0]
        if cpos > 0: l[0] = cpos * TORSO - cum_s[tgt]
        else: l[0] = cpos - cum_s[tgt]
    vbone.append(si[tgt])
    NX.append(B[si[tgt]][:3, :3] @ l + B[si[tgt]][:3, 3])
NX = np.array(NX)
# her soles on the ground like the scientist's (nympho's feet sit lower under the ankle); the
# lower half of the calves follows so the ankles don't stretch
feet = [si[n] for n in ('Bip01 L Foot', 'Bip01 R Foot', 'Bip01 L Toe0', 'Bip01 R Toe0')]
isfoot = np.array([b in feet for b in vbone])
lift = max(0.0, -NX[isfoot][:, 2].min())
for i in range(len(NX)):
    if isfoot[i]: NX[i][2] += lift
    elif sn[vbone[i]] in ('Bip01 L Calf', 'Bip01 R Calf'):
        a = B[vbone[i]][:3, 3][2]; f = B[si[sn[vbone[i]].replace('Calf', 'Foot')]][:3, 3][2]
        NX[i][2] += lift * float(np.clip((a - NX[i][2]) / (a - f), 0, 1)) ** 2
print('feet lifted %.2f' % lift)
JOINT = {}

# ---- nympho's body without its head; the opening at the top of the body
headn = np.array([nn[b] == 'Bip01 Head' for b in nvb])
ec = Counter()
for s_, a, b, c in ntris:
    ids = [a[0], b[0], c[0]]
    if any(headn[i] for i in ids): continue
    for k in range(3): ec[tuple(sorted((ids[k], ids[(k + 1) % 3])))] += 1
ring = sorted({i for e, c in ec.items() if c == 1 for i in e if NX[i][2] > 50})
RING = NX[ring]; rc = RING.mean(0)

# ---- her head and neck (lora_nude's own mesh)
lv, lvb, _, _, ltris = readmdl.read_mesh(L)
LX = np.array([B[b][:3, :3] @ p + B[b][:3, 3] for b, p in zip(lvb, lv)])
HEADB = {si['Bip01 Head'], si['Bone01'], si['Bone02']}
sp3 = si['Bip01 Spine3']
NECKB = {sp3, si['Bip01 L Clavicle'], si['Bip01 R Clavicle']}
nax = LX[[i for i in range(len(LX)) if lvb[i] == sp3 and LX[i][2] > 57.5]][:, :2].mean(0)
hair_or_band = set()
for t, a, b, c in ltris:
    if t == 0:
        for p in (a, b, c): hair_or_band.add(p[0])
def wanted(i):
    if lvb[i] in HEADB: return True
    if lvb[i] not in NECKB: return False
    if i in hair_or_band: return True
    return LX[i][2] > NECKCUT and np.hypot(*(LX[i][:2] - nax)) < NR
sel = np.array([wanted(i) for i in range(len(LX))])
LT = [(t, a, b, c) for t, a, b, c in ltris if sel[a[0]] and sel[b[0]] and sel[c[0]]]
used = {p[0] for t, a, b, c in LT for p in (a, b, c)}
# the lower edge of her neck skin (texture 1 = her body skin)
ec = Counter()
for t, a, b, c in LT:
    ids = [a[0], b[0], c[0]]
    for k in range(3): ec[tuple(sorted((ids[k], ids[(k + 1) % 3])))] += 1
lring = sorted({i for e, c in ec.items() if c == 1 for i in e
                if lvb[i] in NECKB and i not in hair_or_band and LX[i][2] < NECKCUT + 1.0})
c0 = np.r_[nax, LX[lring][:, 2].mean()]
cN = np.r_[rc[:2], rc[2] + DZ]
G = lambda p: p
print('body opening: %d verts, centre %s; her neck edge: %d verts, centre %s' % (len(ring), rc.round(2), len(lring), c0.round(2)))

# ---- the new skeleton
H = np.zeros_like(B)
newval = [list(v) for _, _, v in SB]
for i, (name, par, val) in enumerate(SB):
    if par < 0:
        H[i] = B[i]; continue
    if name in JOINT:
        newval[i][0:3] = list(np.linalg.inv(H[par][:3, :3]) @ (JOINT[name] - H[par][:3, 3]))
    elif par in HEADB or i in HEADB:
        newval[i][0:3] = list(np.array(val[0:3]) * HS)
    H[i] = H[par] @ studio.bone_mat(newval[i])
bone_at = struct.unpack_from('<i', d, 0x90)[0]
for i in range(len(SB)):
    struct.pack_into('<3f', d, bone_at + i * 112 + 64, *newval[i][0:3])

verts = []    # (bone, local xyz)
def add_world(bone, xw):
    verts.append((bone, (np.linalg.inv(H[bone]) @ np.r_[xw, 1])[:3])); return len(verts) - 1
TRIS = []     # (texture, [(vi, s, t)] x3)
nmap = {}
for i in range(len(NX)):
    if not headn[i]: nmap[i] = add_world(vbone[i], NX[i])
NT0 = 3
for skin, a, b, c in ntris:
    if all(p[0] in nmap for p in (a, b, c)):
        TRIS.append((NT0 + skin, [(nmap[p[0]], p[2], p[3]) for p in (a, b, c)]))
lmap = {}
for i in sorted(used):
    if lvb[i] in HEADB:
        verts.append((lvb[i], np.array(lv[i]) * HS))
    else:
        bb = lvb[i] if i in hair_or_band else sp3   # her neck skin rides on the chest bone like the body's opening
        verts.append((bb, (np.linalg.inv(H[bb]) @ np.r_[G(LX[i]), 1])[:3]))
    lmap[i] = len(verts) - 1
for t, a, b, c in LT:
    TRIS.append((t, [(lmap[p[0]], p[2], p[3]) for p in (a, b, c)]))

P = np.array([H[b][:3, :3] @ l + H[b][:3, 3] for b, l in verts])
# sew: each point of her neck's lower edge onto the body opening (by angle around the neck),
# the neck skin above it follows less and less up to 1.5 units
ang = lambda q, c: np.arctan2(q[..., 1] - c[1], q[..., 0] - c[0])
rang = ang(RING, rc); ringr = np.hypot(RING[:, 0] - rc[0], RING[:, 1] - rc[1])
order_r = np.argsort(rang); ra = rang[order_r]; RP = RING[order_r]
def ring_at(a):
    ra2 = np.r_[ra[-1] - 2 * np.pi, ra, ra[0] + 2 * np.pi]; RP2 = np.r_[RP[-1:], RP, RP[:1]]
    j = np.searchsorted(ra2, a); j = min(max(j, 1), len(ra2) - 1)
    w = (a - ra2[j - 1]) / (ra2[j] - ra2[j - 1] + 1e-9)
    return RP2[j - 1] * (1 - w) + RP2[j] * w
edge = [lmap[i] for i in lring]
if not SEW and TUCK:
    # the body's little neck stub (its rim was hidden in nympho's own neck) is pulled in, so
    # no tip of it pokes out through the front of her neck
    nc0 = P[edge].mean(0)
    for i in ring:
        pass
    rpts = NX[ring]
    for i, vi in nmap.items():
        dmin = np.linalg.norm(rpts - NX[i], axis=1).min()
        if dmin < 1.5:
            k = 0.7 + 0.3 * dmin / 1.5
            q = P[vi].copy(); q[:2] = nc0[:2] + (q[:2] - nc0[:2]) * k; q[2] -= (1.5 - dmin) * 0.4
            P[vi] = q
            verts[vi] = (verts[vi][0], (np.linalg.inv(H[verts[vi][0]]) @ np.r_[q, 1])[:3])
ez = P[edge][:, 2].mean()
nc = P[edge].mean(0)
neck_skin = [lmap[i] for i in used if lvb[i] in NECKB and i not in hair_or_band]
# her neck skin from its lower edge (ez) up to the choker (cz0) is spread evenly between the
# body's opening and the choker - no folds, the choker and everything above stay where they are
cz0 = min(LX[i][2] for i in used if i in hair_or_band and lvb[i] in NECKB and np.hypot(*(LX[i][:2] - nax)) < 3.2 and LX[i][2] > 56)
print('choker bottom %.2f, her neck edge %.2f, body opening %.2f' % (cz0, ez, RING[:, 2].mean()))
wsew = {}
for vi in neck_skin:
    q = P[vi].copy()
    if q[2] >= cz0: continue
    t = 0.0 if vi in edge else float(np.clip((q[2] - ez) / (cz0 - ez), 0, 1))
    if SEW:
        tgt = ring_at(ang(q, nc))
        P[vi][:2] = tgt[:2] * (1 - t) + q[:2] * t
        P[vi][2] = tgt[2] + t * (cz0 - tgt[2])
        wsew[vi] = 1 - t
    else:
        # her neck goes on down into the shoulders like a real neck (the body's
        # little neck stub stays hidden inside it)
        fr = float(np.clip(-(q[1] - nc[1]) / 1.5, 0, 1))   # 1 at the front of her neck (she faces -y)
        z0 = ez - EXT - EXTF * fr
        P[vi][2] = z0 + (q[2] - ez) * (cz0 - z0) / (cz0 - ez)
        tt = (P[vi][2] - z0) / (cz0 - z0)       # 0 at the bottom .. 1 at the choker
        sc = TAPER + (1 - TAPER) * tt
        P[vi][:2] = nc[:2] + (q[:2] - nc[:2]) * sc
    verts[vi] = (verts[vi][0], (np.linalg.inv(H[verts[vi][0]]) @ np.r_[P[vi], 1])[:3])

# body triangles inside her neck (the rim of nympho's neck stub) are dropped - they poked
# through the front of her neck as a jagged edge (off: her neck skin is only a front shell)
if not SEW and int(os.environ.get('DROP', '0')):
    Pn = np.array([H[b][:3, :3] @ l + H[b][:3, 3] for b, l in verts])
    nsk = Pn[neck_skin]
    ncx = nsk.mean(0)
    er = np.hypot(nsk[:, 0] - ncx[0], nsk[:, 1] - ncx[1])
    rlim = float(np.median(er)) * 0.9; zlim = Pn[edge][:, 2].min()
    print('neck skin radii', np.round(np.percentile(er, [0, 25, 50, 75, 100]), 2), 'centre', ncx.round(2))
    bodyv = set(nmap.values()); keep = []; dropped = 0
    for t, vs in TRIS:
        ids = [v[0] for v in vs]
        if all(v in bodyv for v in ids):
            c = Pn[ids].mean(0)
            if c[2] > zlim and np.hypot(c[0] - ncx[0], c[1] - ncx[1]) < rlim:
                dropped += 1; continue
        keep.append((t, vs))
    TRIS = keep
    print('neck: tube radius %.2f from z %.2f, %d body triangles inside it dropped' % (rlim, zlim, dropped))
# bridge the small slivers left between her neck's edge (7 points) and the opening (12 points):
# a zipper strip of triangles in her neck texture
uv_of = {}
for t, vs in TRIS:
    if t == 1:
        for vi, s_, t_ in vs: uv_of[vi] = (s_, t_)
ringv0 = [nmap[i] for i in ring]
A = sorted(edge, key=lambda v: ang(P[v], nc)); Bl = sorted(ringv0, key=lambda v: ang(P[v], rc))
aa = [ang(P[v], nc) for v in A]; ba = [ang(P[v], rc) for v in Bl]
i = j = 0; nA, nB = len(A), len(Bl); bridge = 0
while SEW and (i < nA or j < nB):
    a0, b0 = A[i % nA], Bl[j % nB]
    na = aa[i % nA] + (2 * np.pi if i + 1 >= nA else 0) if i < nA else 1e9
    nxa = (aa[(i + 1) % nA] + (2 * np.pi if i + 1 >= nA else 0)) if i < nA else 1e9
    nxb = (ba[(j + 1) % nB] + (2 * np.pi if j + 1 >= nB else 0)) if j < nB else 1e9
    if nxa <= nxb:
        tri = [a0, A[(i + 1) % nA], b0]; i += 1
    else:
        tri = [a0, Bl[(j + 1) % nB], b0]; j += 1
    pa, pb, pc = P[tri[0]], P[tri[1]], P[tri[2]]
    n = np.cross(pc - pa, pb - pa); out_ = (pa + pb + pc) / 3 - np.r_[nc[:2], (pa[2] + pb[2] + pc[2]) / 3]
    if np.dot(n, out_) < 0: tri = [tri[0], tri[2], tri[1]]
    if np.linalg.norm(n) < 1e-6: continue
    near = lambda v: uv_of.get(v) or uv_of[min(A, key=lambda e: np.linalg.norm(P[e] - P[v]))]
    TRIS.append((1, [(v, *near(v)) for v in tri])); bridge += 1
print('neck bridge', bridge, 'triangles')

# ---- the back of her neck: the choker only goes round the front and her own nape skin
# stopped under the hair (the old body filled the rest) - close the gap between the lower edge
# of her head at the back and the top of the body with a strip of the body's skin
Pn = np.array([H[b][:3, :3] @ l + H[b][:3, 3] for b, l in verts])
ec = Counter()
for t, vs in TRIS:
    ids = [v[0] for v in vs]
    for k in range(3): ec[tuple(sorted((ids[k], ids[(k + 1) % 3])))] += 1
bnd = {i for e, c in ec.items() if c == 1 for i in e}
lset = set(lmap.values()); bset = set(nmap.values())
cc = np.r_[0.0, -0.21]
angd = lambda q: np.degrees(np.arctan2(q[1] - cc[1], q[0] - cc[0]))
def chain(cands):
    out = {}
    for vi in cands:
        q = Pn[vi]; a = angd(q)
        if 0 <= a <= 180 and np.hypot(q[0] - cc[0], q[1] - cc[1]) < 3.5 and 56 < q[2] < 62:
            out.setdefault(tuple(np.round(q, 2)), vi)
    return sorted(out.values(), key=lambda v: angd(Pn[v]))
A = chain(bnd & lset); Bc = chain([nmap[i] for i in ring])
buv = {}
for t, vs in TRIS:
    if t >= NT0:
        for vi, s_, t_ in vs:
            if vi in bset: buv[vi] = (t, s_, t_)
btex = buv[Bc[0]][0]
uvA = lambda v: buv[min(Bc, key=lambda b: np.linalg.norm(Pn[b] - Pn[v]))][1:]
uvB = lambda v: buv[v][1:]
i = j = 0; nape = 0
while i < len(A) - 1 or j < len(Bc) - 1:
    adv_a = j >= len(Bc) - 1 or (i < len(A) - 1 and angd(Pn[A[i + 1]]) <= angd(Pn[Bc[j + 1]]))
    if adv_a: tri = [A[i], A[i + 1], Bc[j]]; i += 1
    else: tri = [A[i], Bc[j + 1], Bc[j]]; j += 1
    pa, pb, pc = Pn[tri[0]], Pn[tri[1]], Pn[tri[2]]
    n = np.cross(pc - pa, pb - pa)
    cen = (pa + pb + pc) / 3; outv = np.r_[cen[0] - cc[0], cen[1] - cc[1], 0]
    if np.linalg.norm(n) < 1e-6: continue
    if np.dot(n, outv) < 0: tri = [tri[0], tri[2], tri[1]]
    TRIS.append((btex, [(v, *(uvA(v) if v in lset else uvB(v))) for v in tri])); nape += 1
print('nape strip: %d triangles (%d head-edge points, %d body points)' % (nape, len(A), len(Bc)))

# ---- her hair hangs over the new body's back/shoulders: hair inside the body is pushed out
bodyv = sorted(bset)
BN = defaultdict(lambda: np.zeros(3))
for t, vs in TRIS:
    ids = [v[0] for v in vs]
    if all(v in bset for v in ids):
        n = np.cross(Pn[ids[2]] - Pn[ids[0]], Pn[ids[1]] - Pn[ids[0]])
        for v in ids: BN[v] += n
BP = Pn[bodyv]; BNa = np.array([BN[v] / (np.linalg.norm(BN[v]) + 1e-9) for v in bodyv])
hair = [lmap[i] for i in used if i in hair_or_band and LX[i][2] < 60.5
        and not (np.hypot(LX[i][0], LX[i][1] + 0.21) < 2.3 and LX[i][2] > 58.8)]   # not the choker
pushed = 0
for vi in hair:
    q = Pn[vi]
    k = int(np.argmin(np.linalg.norm(BP - q, axis=1)))
    dpt = np.dot(q - BP[k], BNa[k])
    if dpt < HAIRGAP and np.linalg.norm(BP[k] - q) < 3.0:
        q2 = q + BNa[k] * (HAIRGAP - dpt)
        verts[vi] = (verts[vi][0], (np.linalg.inv(H[verts[vi][0]]) @ np.r_[q2, 1])[:3]); pushed += 1
print('hair: %d of %d points pushed out of the body' % (pushed, len(hair)))

# ---- textures
def raw_textures(dd):
    nt, ti = struct.unpack_from('<2i', dd, 180)
    res = []
    for k in range(nt):
        name, flags, w, h, at = struct.unpack_from('<64siiii', dd, ti + k * 80)
        res.append((name.split(b'\0')[0].decode(), flags, w, h, dd[at:at + w * h + 768]))
    return res
LTEX = raw_textures(L)[:3]
# her face/hair texture from the dressed Lora (lora.mdl): the nude build's copy had the skin
# recolour run over the hair strands too - light strands showed as white bits in her hair
if len(sys.argv) > 4:
    LTEX[0] = raw_textures(open(sys.argv[4], 'rb').read())[0]
nm = mdlrender.MDL(NYM)
# her skin = the skin of her FACE as it is drawn: texels sampled inside the face triangles
# (Head-bone triangles of her face/hair texture, skin-coloured texels only - no hair, eyes, lips)
from skimage import color as skc
def tex_rgb(raw):
    name, flags, w, h, data = raw
    idx = np.frombuffer(data[:w * h], np.uint8).reshape(h, w); pal = np.frombuffer(data[w * h:w * h + 768], np.uint8).reshape(256, 3)
    return pal[idx].astype(np.float32)
la = tex_rgb(LTEX[0]); lb = tex_rgb(LTEX[1])
def skin_mask(p):
    s_ = p.sum(-1)
    return (s_ > 150) & (s_ < 640) & (p[..., 0] > p[..., 1] + 6) & (p[..., 1] > p[..., 2] - 6) & (p[..., 0] - p[..., 2] < 110)
samp = []
rng = np.random.default_rng(1)
for t, a_, b_, c_ in LT:
    if t != 0 or lvb[a_[0]] != si['Bip01 Head']: continue
    q = LX[a_[0]]
    if q[2] < 61.5 or q[2] > 68: continue          # face height, not hair below / crown
    uv = np.array([[a_[2], a_[3]], [b_[2], b_[3]], [c_[2], c_[3]]], np.float32)
    for w_ in rng.dirichlet((1, 1, 1), 6):
        u, v = (w_ @ uv).astype(int)
        samp.append(la[v % la.shape[0], u % la.shape[1]])
samp = np.array(samp); face = samp[skin_mask(samp)]
def lab(x): return skc.rgb2lab(np.clip(x, 0, 255)[None] / 255.0)[0]
def rgb(x): return skc.lab2rgb(x[None])[0] * 255.0
def stats(px):
    L_ = lab(px); med = L_.mean(0); sd = L_.std(0) + 1e-3
    return med, sd
fmed, fsd = stats(face)
print('face skin: %d texels, Lab median %s spread %s' % (len(face), fmed.round(1), fsd.round(1)))
def transfer(img, src_px):
    smed, ssd = stats(src_px)
    k = np.clip(fsd / ssd, 0.6, 1.0)
    k[1] = min(k[1], 0.6)   # flatten nympho's pink blush (her face has none)
    h_, w_ = img.shape[:2]
    L_ = skc.rgb2lab(np.clip(img, 0, 255) / 255.0)
    L_ = (L_ - smed) * k + fmed * TONE_L
    return np.clip(skc.lab2rgb(L_) * 255.0, 0, 255), smed, k
nm = mdlrender.MDL(NYM)
def quant(rgb_):
    q = Image.fromarray(np.clip(rgb_, 0, 255).astype(np.uint8)).quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
    return np.asarray(q, np.uint8).tobytes() + bytes((q.getpalette() + [0] * 768)[:768])
allp = np.concatenate([t_[4].astype(np.float32).reshape(-1, 3) for t_ in nm.textures[1:3]])
allp = allp[skin_mask(allp)]
NTEX = []
for k_, (name, flags, w, h, rgb_) in enumerate(nm.textures):
    f2, smed, kk = transfer(rgb_.astype(np.float32), allp)
    if k_ == 2: print('body skin Lab median %s -> face, spread x%s' % (smed.round(1), kk.round(2)))
    NTEX.append(('nym_' + name.lower().replace(' ', '').replace('-', ''), flags, w, h, quant(f2)))
# her neck skin (lora_b, only the neck uses it now) matched to her face the same way
neckpx = []
for t, a_, b_, c_ in LT:
    if t != 1: continue
    for p_ in (a_, b_, c_): neckpx.append(lb[int(p_[3]) % 256, int(p_[2]) % 256])
neckpx = np.array(neckpx); neckpx = neckpx[skin_mask(neckpx)]
lbr, _, _ = transfer(lb, neckpx)
LTEX[1] = (LTEX[1][0], LTEX[1][1], LTEX[1][2], LTEX[1][3], quant(lbr))
TEX = LTEX + NTEX
# drop textures no triangle uses
usedt = sorted({t for t, vs in TRIS}); tnew = {t: k for k, t in enumerate(usedt)}
TEX = [TEX[t] for t in usedt]; TRIS = [(tnew[t], vs) for t, vs in TRIS]
print('textures', [t[0] for t in TEX])

# ---- normals (smooth across uv seams: summed per position) and write
P = np.array([H[b][:3, :3] @ l + H[b][:3, 3] for b, l in verts])
key = [tuple(np.round(p, 2)) for p in P]
acc = defaultdict(lambda: np.zeros(3))
for t, vs in TRIS:
    a, b, c = vs[0][0], vs[1][0], vs[2][0]
    n = np.cross(P[c] - P[a], P[b] - P[a])
    for v in (a, b, c): acc[key[v]] += n
NRM = np.array([acc[k] for k in key]); NRM /= np.linalg.norm(NRM, axis=1, keepdims=True) + 1e-9
# her neck's lower edge takes the shading of the body's opening it is sewn to (no dark seam)
ringv = [nmap[i] for i in ring]
for vi in neck_skin:
    q = P[vi]
    w = wsew.get(vi, 0.0)
    if w <= 0: continue
    j = ringv[int(np.argmin(np.linalg.norm(P[ringv] - q, axis=1)))]
    n = NRM[vi] * (1 - w) + NRM[j] * w; NRM[vi] = n / (np.linalg.norm(n) + 1e-9)
vb = np.array([b for b, l in verts]); nv = len(verts)
loc = np.array([l for b, l in verts], np.float32)
nloc = np.array([np.linalg.inv(H[b][:3, :3]) @ NRM[i] for i, (b, l) in enumerate(verts)], np.float32)
order = np.argsort(vb, kind='stable'); remap = np.empty(nv, int); remap[order] = np.arange(nv)

def align(n=4):
    while len(d) % n: d.append(0)
align()
tex_hdr = len(d); d.extend(b'\0' * 80 * len(TEX))
skin_at = len(d); d.extend(struct.pack('<%dh' % len(TEX), *range(len(TEX)))); align()
tex_data = len(d)
for i, (name, flags, w, h, data) in enumerate(TEX):
    at = len(d); d.extend(data); align()
    struct.pack_into('<64siiii', d, tex_hdr + i * 80, name.encode().ljust(64, b'\0'), flags, w, h, at)
struct.pack_into('<6i', d, 180, len(TEX), tex_hdr, tex_data, len(TEX), 1, skin_at)
vert_info = len(d); d.extend(bytes(vb[order].astype(np.uint8))); align()
vert_at = len(d); d.extend(loc[order].tobytes())
norm_info = len(d); d.extend(bytes(vb[order].astype(np.uint8))); align()
norm_at = len(d); d.extend(nloc[order].tobytes())
meshes = []
for m in range(len(TEX)):
    tri_at = len(d); ntri = 0
    for t, vs in TRIS:
        if t != m: continue
        d.extend(struct.pack('<h', 3))
        for vi, s, tt in vs:
            d.extend(struct.pack('<4h', remap[vi], remap[vi], int(round(s)), int(round(tt))))
        ntri += 1
    d.extend(struct.pack('<h', 0)); align()
    meshes.append((ntri, tri_at, m))
mesh_at = len(d)
for ntri, tri_at, m in meshes: d.extend(struct.pack('<5i', ntri, tri_at, m, ntri * 3, 0))
model_at = len(d)
radius = float(np.linalg.norm(P - P.mean(0), axis=1).max())
d.extend(struct.pack('<64sif10i', b'lora_nude'.ljust(64, b'\0'), 0, radius, len(meshes), mesh_at,
                     nv, vert_info, vert_at, nv, norm_info, norm_at, 0, 0))
bp_at = len(d); d.extend(struct.pack('<64s3i', b'studio'.ljust(64, b'\0'), 1, 1, model_at))
struct.pack_into('<2i', d, 0xcc, 1, bp_at)
struct.pack_into('<64s', d, 8, b'lora_nude.mdl'.ljust(64, b'\0'))
struct.pack_into('<i', d, 72, len(d))
open(out, 'wb').write(d)
print(out, len(d), 'bytes', nv, 'verts', [m[0] for m in meshes], 'tris; body scale %.3f' % K)
