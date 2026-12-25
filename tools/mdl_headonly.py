#!/usr/bin/env python3
"""mdl_headonly.py IN.mdl OUT.mdl [--cap CAP.mdl] [--alien] - writes a copy of a Half-Life
studio model (v10) that draws only its head: every triangle whose three vertices are
attached to the head bone (a bone named "... Head") or a bone under it is kept, all others
are dropped. The skeleton, animations, textures and body groups stay as they are, so the
same "body" and "skin" values pick the same head.

--cap CAP.mdl: the hole under the head (where the neck was cut) is closed with a bloody
stump, textured with CAP.mdl's "headless.bmp" (the Delta Particles neck stump; --alien
tints it yellow-green). The cut is found exactly: the edges of the kept triangles that
were shared with a dropped triangle. Each such loop is filled (ear clipping on its best
fitting plane) facing outwards. The stump texture is added to the head model's own
texture list (a model with its textures in a separate ...T.mdl gets them copied in, so the
head is one self-contained file) and to every skin family.

--bloody: the mouth hangs open (the mouth bone controller held at 85%) and the face and
hair are covered in blood: painted into the head's own copies of its textures, soaked at
the bottom (jaw, chin, the hair at the neck) and splashed above (red; --alien: yellow).

--rebone NAME: in the sub-model NAME (Lora's head on the female scientist, which keeps her
neck and the hair below her nape on Spine3 so they stay with the coat when she turns her
head), the Spine3 vertices above z 56 (bind pose) are moved onto the head bone, so her neck
and hair come off with her head in one piece; only the neck itself is capped.

Used for the severed heads you can pick up and throw (dlls/ultimate_gore.cpp, gore_head).
Exits with 2 (and writes nothing) when the model has no head bone, or when the head is most
of the model (aliens whose "head" bone carries the body).
Run with -I (python3 -I) on files you didn't make."""
import math, os, struct, sys

args = [a for a in sys.argv[1:] if not a.startswith('--')]
src, dst = args[0], args[1]
cap_src = None
if '--cap' in sys.argv:
    cap_src = sys.argv[sys.argv.index('--cap') + 1]
    args.remove(cap_src) if cap_src in args else None
alien = '--alien' in sys.argv
bloody = '--bloody' in sys.argv

d = bytearray(open(src, 'rb').read())
if d[:4] != b'IDST' or struct.unpack_from('<i', d, 4)[0] != 10:
    sys.exit('not a studio model v10: ' + src)

numbones, boneindex = struct.unpack_from('<ii', d, 140)
names, parents, values = [], [], []
for b in range(numbones):
    o = boneindex + b * 112
    names.append(d[o:o + 32].split(b'\0')[0].decode('latin1'))
    parents.append(struct.unpack_from('<i', d, o + 32)[0])
    values.append(struct.unpack_from('<6f', d, o + 64))
heads = [b for b in range(numbones) if names[b].lower().endswith('head')]
if not heads:
    print('no head bone:', src); sys.exit(2)
headset = set()
for b in range(numbones):
    p = b
    while p >= 0:
        if p in heads:
            headset.add(b); break
        p = parents[p]


# bones in the reference pose (studio AngleQuaternion order: z * y * x)
def matmul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


def rot(ax, ay, az):
    cx, sx, cy, sy, cz, sz = math.cos(ax), math.sin(ax), math.cos(ay), math.sin(ay), math.cos(az), math.sin(az)
    rx = [[1, 0, 0], [0, cx, -sx], [0, sx, cx]]
    ry = [[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]
    rz = [[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]]
    return matmul(rz, matmul(ry, rx))


bone_r, bone_t = [None] * numbones, [None] * numbones
for b in range(numbones):  # parents come first in studio models
    v = values[b]
    r, t = rot(v[3], v[4], v[5]), list(v[:3])
    p = parents[b]
    if p >= 0:
        pr, pt = bone_r[p], bone_t[p]
        r = matmul(pr, r)
        t = [sum(pr[i][k] * v[k] for k in range(3)) + pt[i] for i in range(3)]
    bone_r[b], bone_t[b] = r, t


def world(bone, pos):
    r, t = bone_r[bone], bone_t[bone]
    return [sum(r[i][k] * pos[k] for k in range(3)) + t[i] for i in range(3)]


def read_tris(triindex):
    tris = []
    p = triindex
    while True:
        n = struct.unpack_from('<h', d, p)[0]; p += 2
        if n == 0:
            return tris
        fan = n < 0; n = abs(n)
        v = [struct.unpack_from('<4h', d, p + i * 8) for i in range(n)]
        p += n * 8
        for i in range(n - 2):
            if fan:
                tris.append((v[0], v[i + 1], v[i + 2]))
            elif i % 2 == 0:
                tris.append((v[i], v[i + 1], v[i + 2]))
            else:
                tris.append((v[i + 1], v[i], v[i + 2]))


numbodyparts, bodypartindex = struct.unpack_from('<ii', d, 204)
REBONE = sys.argv[sys.argv.index('--rebone') + 1] if '--rebone' in sys.argv else None
# --rebone-all Z: in every model of the "heads" body part, the Spine3 vertices above z Z (bind
# pose) go onto the head bone too - the female scientists' jaw line and the top of the neck
# are on Spine3, so their severed heads had no jaw line (the cut went through the chin)
REBONE_ALL = float(sys.argv[sys.argv.index('--rebone-all') + 1]) if '--rebone-all' in sys.argv else None
if REBONE_ALL is not None and str(sys.argv[sys.argv.index('--rebone-all') + 1]) in args: args.remove(sys.argv[sys.argv.index('--rebone-all') + 1])
rebone_models = set()
if REBONE in args: args.remove(REBONE)
_sp3 = [b for b in range(numbones) if names[b].lower().endswith('spine3')]
if ( REBONE or REBONE_ALL is not None ) and _sp3:	# models without a Spine3 (the male scientist's Bip02 rig): nothing to move
    sp3 = _sp3[0]
    hb = [b for b in heads if parents[b] not in heads][0]
    def inv_apply(bone, w):
        r, t = bone_r[bone], bone_t[bone]; q = [w[i] - t[i] for i in range(3)]
        return [sum(r[k][i] * q[k] for k in range(3)) for i in range(3)]
    for bp in range(numbodyparts):
        nm_, base_, mi_ = struct.unpack_from('<iii', d, bodypartindex + bp * 76 + 64)
        for m in range(nm_):
            mo = mi_ + m * 112
            mname = d[mo:mo + 64].split(b'\0')[0].decode('latin1')
            bpname = d[bodypartindex + bp * 76:bodypartindex + bp * 76 + 64].split(b'\0')[0].decode('latin1').lower()
            if mname == REBONE: zcut = 56.0
            elif REBONE_ALL is not None and bpname == 'heads': zcut = REBONE_ALL
            else: continue
            if mname == REBONE: rebone_models.add(mo)
            nmesh_, meshi_, nv_, vinfo_, vidx_, nn_, ninfo_, nidx_ = struct.unpack_from('<8i', d, mo + 72)
            moved = 0
            # Lora: her neck skin is the small skin patch of her head texture (u 150..166,
            # v 138..149); below the choker it stays on the body (it hung down like a box).
            neck_v = set()
            if mname == REBONE:
                for k_ in range(nmesh_):
                    for t_ in read_tris(struct.unpack_from('<i', d, meshi_ + k_ * 20 + 4)[0]):
                        if all(150 <= x[2] <= 166 and 138 <= x[3] <= 149 for x in t_):
                            neck_v.update(x[0] for x in t_)
            for i in range(nv_):
                if d[vinfo_ + i] != sp3: continue
                w = world(sp3, struct.unpack_from('<3f', d, vidx_ + i * 12))
                if w[2] < zcut: continue
                if i in neck_v and w[2] < 58.9: continue	# her own neck patch stays (a short neck is made below)
                # the patch of skin on the body's open neck (fsc_lora_head.py HOLE) stays on the body
                if any(abs(w[0] - hx) + abs(w[1] - hy) + abs(w[2] - hz) < 0.05 for hx, hy, hz in
                       ((1.70, -1.66, 56.45), (-1.64, -1.64, 56.43))): continue	# (the two at z 58 belong to her neck: with them her neck and jaw line come off whole)
                struct.pack_into('<3f', d, vidx_ + i * 12, *inv_apply(hb, w)); d[vinfo_ + i] = hb; moved += 1
            for i in range(nn_):
                if d[ninfo_ + i] != sp3: continue
                # the normal's vertex (same index in these models) moved: its normal too
                if i < nv_ and d[vinfo_ + i] == hb:
                    nw = [sum(bone_r[sp3][k][j] * struct.unpack_from('<3f', d, nidx_ + i * 12)[j] for j in range(3)) for k in range(3)]
                    struct.pack_into('<3f', d, nidx_ + i * 12, *[sum(bone_r[hb][k][j] * nw[k] for k in range(3)) for j in range(3)]); d[ninfo_ + i] = hb
            print('%s: %d vertices onto %s' % (REBONE, moved, names[hb]))
meshes = []   # (mesh offset, kept triangles)
models = []   # (model offset, all triangles, kept triangles, vertex info)
mesh_model = []  # (skinref, kept triangles, index in models)
kept_total = all_total = 0  # counted on each body group's first model (a body group can hold several heads)
for bp in range(numbodyparts):
    nummodels, base, modelindex = struct.unpack_from('<iii', d, bodypartindex + bp * 76 + 64)
    for m in range(nummodels):
        mo = modelindex + m * 112
        nummesh, meshindex, numverts, vertinfoindex, vertindex = struct.unpack_from('<iiiii', d, mo + 72)
        vbone = d[vertinfoindex:vertinfoindex + numverts]
        model_all, model_kept = [], []
        for k in range(nummesh):
            me = meshindex + k * 20
            numtris, triindex = struct.unpack_from('<ii', d, me)
            # Lora's neck band (fsc_lora_head.py) stays on the body
            _sr = struct.unpack_from('<i', d, me + 8)[0]
            _nt, _ti, _nsr, _nf, _si = struct.unpack_from('<5i', d, 180)[:1] + struct.unpack_from('<i', d, 184) + struct.unpack_from('<iii', d, 192)
            _tx = struct.unpack_from('<h', d, _si + _sr * 2)[0]
            drop_mesh = d[_ti + _tx * 80:_ti + _tx * 80 + 64].split(b'\0')[0].lower() == b'lora_neckband.bmp'
            tris = []
            for t in read_tris(triindex):
                model_all.append(t)
                if m == 0:
                    all_total += 1
                if all(vbone[x[0]] in headset for x in t) and not drop_mesh:
                    tris.append(t)
            if m == 0:
                kept_total += len(tris)
            model_kept += tris
            meshes.append((me, tris))
            mesh_model.append((struct.unpack_from('<i', d, me + 8)[0], tris, len(models)))
        verts = [world(vbone[i], struct.unpack_from('<3f', d, vertindex + i * 12)) for i in range(numverts)]
        models.append((mo, model_all, model_kept, verts))

if kept_total > all_total * 0.45 or not any(t for _, t in meshes):
    print('head is %d of %d triangles, skipped: %s' % (kept_total, all_total, src)); sys.exit(2)


# ---- the neck stump: loops of cut edges, filled -------------------------------------
def cut_loops(all_tris, kept, verts):
    # vertices at the same place are one (a model can split a vertex along a texture seam)
    # (a vertex of a kept triangle wins: its twin on a dropped bone - Spine3 under Lora's hair -
    # is drawn where the body was, and a cap corner on it made a long spike)
    canon, seen = {}, {}
    keptv = sorted({x[0] for t in kept for x in t})
    for i in keptv + [i for i in range(len(verts)) if i not in set(keptv)]:
        canon[i] = seen.setdefault(tuple(round(c * 8) for c in verts[i]), i)
    C = lambda t: tuple((canon[x[0]],) + tuple(x[1:]) for x in t)
    all_tris = [C(t) for t in all_tris]
    kept = [C(t) for t in kept]
    count = {}
    for t in all_tris:
        for a, b in ((t[0][0], t[1][0]), (t[1][0], t[2][0]), (t[2][0], t[0][0])):
            k = (min(a, b), max(a, b)); count[k] = count.get(k, 0) + 1
    kcount, directed, normal_of = {}, {}, {}
    for t in kept:
        for x in t:
            normal_of.setdefault(x[0], x[1])
        for a, b in ((t[0][0], t[1][0]), (t[1][0], t[2][0]), (t[2][0], t[0][0])):
            k = (min(a, b), max(a, b)); kcount[k] = kcount.get(k, 0) + 1
            directed[(a, b)] = True
    nxt = {}
    for (a, b) in directed:
        k = (min(a, b), max(a, b))
        if kcount[k] == 1 and a != b:  # open now: the cut, or a head that was always open at the neck
            nxt.setdefault(a, []).append(b)
    loops, used = [], set()
    for start in list(nxt):
        for first in nxt[start]:
            if (start, first) in used:
                continue
            loop, a, b = [start], start, first
            ok = False
            while True:
                used.add((a, b))
                if b == start:
                    ok = True; break
                if b in loop or len(loop) > 400:
                    break
                loop.append(b)
                cand = [c for c in nxt.get(b, []) if (b, c) not in used]
                if not cand:
                    break
                a, b = b, cand[0]
            if ok and len(loop) >= 3:
                loops.append(loop)
    # a loop that was open in the full model too (a separate head sub-model, e.g. the
    # soldiers' heads) is only closed when it is the neck: in the lower part of the head
    zs = [verts[x[0]][2] for t in kept for x in t]
    zlo, zhi = min(zs), max(zs)
    def was_cut(loop):
        return any(count.get((min(a, b), max(a, b)), 0) >= 2 for a, b in zip(loop, loop[1:] + loop[:1]))
    def low(loop):
        return sum(verts[i][2] for i in loop) / len(loop) < zlo + 0.4 * (zhi - zlo)
    loops = [l for l in loops if was_cut(l) or low(l)]
    return loops, normal_of


def sub(a, b): return [a[i] - b[i] for i in range(3)]
def dot(a, b): return sum(a[i] * b[i] for i in range(3))
def cross(a, b): return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]


def norm(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return [x / l for x in a]


def fill(loop, verts):
    """ear clipping on the loop's plane; triangles wound against the loop (the loop runs
    the way the kept triangles do, the cap faces the other way)"""
    pts = [verts[i] for i in loop]
    n = [0.0, 0.0, 0.0]  # Newell's normal
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        n[0] += (a[1] - b[1]) * (a[2] + b[2]); n[1] += (a[2] - b[2]) * (a[0] + b[0]); n[2] += (a[0] - b[0]) * (a[1] + b[1])
    n = norm(n)
    u = norm(cross(n, [0, 0, 1] if abs(n[2]) < 0.9 else [1, 0, 0]))
    v = cross(n, u)
    p2 = [(dot(p, u), dot(p, v)) for p in pts]
    idx = list(range(len(loop)))[::-1]  # the cap's own winding
    area = sum(p2[idx[i]][0] * p2[idx[(i + 1) % len(idx)]][1] - p2[idx[(i + 1) % len(idx)]][0] * p2[idx[i]][1] for i in range(len(idx)))
    sgn = 1 if area > 0 else -1

    def cr(o, a, b): return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])

    tris, guard = [], 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        for i in range(len(idx)):
            a, b, c = idx[i - 1], idx[i], idx[(i + 1) % len(idx)]
            if cr(p2[a], p2[b], p2[c]) * sgn <= 1e-9:
                continue
            if any(cr(p2[a], p2[b], p2[o]) * sgn > 0 and cr(p2[b], p2[c], p2[o]) * sgn > 0 and cr(p2[c], p2[a], p2[o]) * sgn > 0
                   for o in idx if o not in (a, b, c)):
                continue
            tris.append((a, b, c)); idx.pop(i); break
        else:
            a, b, c = idx[-1], idx[0], idx[1]  # not simple: clip anyway
            tris.append((a, b, c)); idx.pop(0)
    if len(idx) == 3:
        tris.append(tuple(idx))
    return [tuple(loop[k] for k in t) for t in tris], p2


cap_tex = None
if cap_src:
    c = open(cap_src, 'rb').read()
    n, ti = struct.unpack_from('<ii', c, 180)
    for i in range(n):
        o = ti + i * 80
        if c[o:o + 64].split(b'\0')[0].decode('latin1').lower() == 'headless.bmp':
            fl, w, h, ix = struct.unpack_from('<iiii', c, o + 64)
            px, pal = bytes(c[ix:ix + w * h]), bytearray(c[ix + w * h:ix + w * h + 768])
            if alien:  # blood of aliens: yellow-green
                for k in range(256):
                    r, g, b = pal[k * 3:k * 3 + 3]
                    l = max(r, g, b)
                    pal[k * 3:k * 3 + 3] = bytes((min(255, int(l * 0.85)), min(255, int(l * 0.8)), int(l * 0.15)))
            cap_tex = (w, h, px, bytes(pal))
    if not cap_tex:
        sys.exit('no headless.bmp in ' + cap_src)

extra_meshes = []  # (model offset, triangles, skinref): Lora's made neck
new_world, new_norm, new_verts = {}, {}, {}   # (model, index) -> world pos / normal index; model -> [(bone, local)]
LORA_SKINREF = None
def add_vertex(mo, bone, w):
    """a new vertex (and its normal, pointing out of the neck) on 'bone' at world position w"""
    nv0, vi0, vx0, nn0 = struct.unpack_from('<iiii', d, mo + 80)
    lst = new_verts.setdefault(mo, [])
    idx = nv0 + len(lst)
    r, t = bone_r[bone], bone_t[bone]; q = [w[i] - t[i] for i in range(3)]
    loc = [sum(r[k][i] * q[k] for k in range(3)) for i in range(3)]
    lst.append((bone, loc))
    new_world[(mo, idx)] = w
    new_norm[(mo, idx)] = nn0 + len(lst) - 1
    return idx
def lora_skinref(mo):
    nmesh, mi = struct.unpack_from('<ii', d, mo + 72)
    nt_, ti_ = struct.unpack_from('<ii', d, 180); nsr_, nf_, si_ = struct.unpack_from('<iii', d, 192)
    for k in range(nmesh):
        sr = struct.unpack_from('<i', d, mi + k * 20 + 8)[0]
        tx = struct.unpack_from('<h', d, si_ + sr * 2)[0]
        if d[ti_ + tx * 80:ti_ + tx * 80 + 64].split(b'\0')[0].lower() == b'lora_head.bmp':
            return sr
    return 0
def face_out(t, P, C=(0.0, 1.0, 63.0)):
    """studio front faces have cross(b-a, c-a) pointing into the model: turn t so that its
    front faces away from C (the middle of her head) - seen from below and behind"""
    a, b, c = P(t[0]), P(t[1]), P(t[2])
    n_ = cross(sub(b, a), sub(c, a)); m_ = [(a[i] + b[i] + c[i]) / 3 for i in range(3)]
    return t if dot(n_, sub(list(C), m_)) > 0 else (t[0], t[2], t[1])
caps = []  # (model offset, cap triangles as tricmd vertices)
pre_caps = {}  # model offset -> cap triangles made directly (Lora's neck bottom)
if cap_tex:
    w, h = cap_tex[0], cap_tex[1]
    for mo, all_tris, kept, verts in models:
        if not kept:
            continue
        loops, normal_of = cut_loops(all_tris, kept, verts)
        if os.environ.get('CAPDBG'): print('pre', [(len(l), [round(sum(verts[i][k] for i in l)/len(l),1) for k in range(3)], round(max(math.hypot(verts[i][0], verts[i][1] - 1.2) for i in l),1)) for l in loops], file=sys.stderr)
        if mo in rebone_models:     # her neck only (not the edges of her hair)
            loops = [l for l in loops if all(math.hypot(verts[i][0], verts[i][1] - 1.2) < 4.8 for i in l)]	# her neck: 4.5 now that it comes off whole; hair edges 5.2+
            # her neck loop runs under the choker and then down the inside of her long hair at
            # the back: capped whole that was a big slanted stump across her hair. Only the part
            # at the cut (z 58.5 and up) is capped - a flat stump under the jaw like the other
            # female scientists' heads; the inside of her hair stays hair
            loops = [[i for i in l if verts[i][2] >= 58.5] for l in loops]
            loops = [l for l in loops if len(l) >= 3]
            # a short neck under her choker, like the other female scientists' severed heads:
            # the ring under the choker is extruded down NECK units (slightly narrower), its
            # sides in her neck skin, and the stump closes the bottom of it
            if loops:
                hb_ = [b for b in heads if parents[b] not in heads][0]
                # a round neck inside her choker (centre 0, 0.4; 1.8 x 1.4 across) from just
                # above the choker's lower edge down to z 57.6
                N_ = 14
                top_ids, low_ids = [], []
                for k in range(N_):
                    an = 2 * math.pi * k / N_
                    x_, y_ = 1.8 * math.cos(an), 0.4 + 1.4 * math.sin(an)
                    top_ids.append(add_vertex(mo, hb_, [x_, y_, 59.5]))
                    low_ids.append(add_vertex(mo, hb_, [x_ * 0.93, 0.4 + (y_ - 0.4) * 0.93, 57.6]))
                W_ = lambda x: new_world[(mo, x)]
                side = []
                for k in range(N_):
                    a_, b_, c_, e_ = top_ids[k], top_ids[(k + 1) % N_], low_ids[(k + 1) % N_], low_ids[k]
                    u0 = 153 + k * 10 // N_; u1 = 153 + (k + 1) * 10 // N_
                    for t, uv in (((a_, b_, c_), ((u0, 141), (u1, 141), (u1, 147))), ((a_, c_, e_), ((u0, 141), (u1, 147), (u0, 147)))):
                        P = [W_(x) for x in t]
                        nrm = cross(sub(P[1], P[0]), sub(P[2], P[0]))
                        mid = [sum(p_[q] for p_ in P) / 3 for q in range(3)]
                        if dot(nrm, [mid[0], mid[1] - 0.4, 0]) > 0:   # studio triangles face the other way round
                            t = (t[0], t[2], t[1]); uv = (uv[0], uv[2], uv[1])
                        side.append(tuple((x, new_norm[(mo, x)], u, v) for x, (u, v) in zip(t, uv)))
                extra_meshes.append((mo, side, lora_skinref(mo)))
                verts = verts + [W_(x) for x in top_ids + low_ids]   # new indices follow the model's own
                for x in top_ids + low_ids: normal_of[x] = new_norm[(mo, x)]
                # the rest of the old cut (between the choker and the inside of her hair at the
                # back) is closed in her hair colour, not with the stump: the stump only goes
                # under her neck
                hair_tris = []
                for l in loops:
                    lt, p2 = fill(l, verts)
                    for t in lt:
                        t = face_out(t, lambda x: verts[x])
                        hair_tris.append(tuple((x, normal_of.get(x, 0), 50, 150) for x in t))	# one dark hair texel
                extra_meshes.append((mo, hair_tris, lora_skinref(mo)))
                # the bottom of her neck: a fan from its middle (a little domed), both sides, so
                # it is closed completely whatever the angle
                ctr = add_vertex(mo, hb_, [0.0, 0.4, 57.3])
                verts = verts + [W_(ctr)]; normal_of[ctr] = new_norm[(mo, ctr)]
                cw, ch = cap_tex[0], cap_tex[1]
                cuv = lambda k: (int(cw / 2 + (cw / 2 - 2) * math.cos(2 * math.pi * k / N_)), int(ch / 2 + (ch / 2 - 2) * math.sin(2 * math.pi * k / N_)))
                fan = []
                for k in range(N_):
                    t = (ctr, low_ids[k], low_ids[(k + 1) % N_])
                    uv = {ctr: (cw // 2, ch // 2), low_ids[k]: cuv(k), low_ids[(k + 1) % N_]: cuv(k + 1)}
                    for tt in (t, (t[0], t[2], t[1])):
                        fan.append(tuple((x, normal_of[x], uv[x][0], uv[x][1]) for x in tt))
                pre_caps[mo] = fan
                loops = []
        if os.environ.get('CAPDBG'): print('model', mo, 'kept', len(kept), 'loops', [len(l) for l in loops], file=sys.stderr)
        tris = list(pre_caps.get(mo, []))
        for loop in loops:
            if os.environ.get('CAPDBG') and mo in rebone_models: print('loop', [tuple(round(c, 1) for c in verts[i]) for i in loop], file=sys.stderr)
            lt, p2 = fill(loop, verts)
            us = [p[0] for p in p2]; vs = [p[1] for p in p2]
            su = (w - 2) / max(1e-3, max(us) - min(us)); sv = (h - 2) / max(1e-3, max(vs) - min(vs))
            uv = {loop[k]: (int(1 + (p2[k][0] - min(us)) * su), int(1 + (p2[k][1] - min(vs)) * sv)) for k in range(len(loop))}
            if mo in rebone_models:   # her made neck's bottom: facing down, seen from below
                lt = [face_out(t, lambda x: verts[x]) for t in lt]
            tris += [tuple((x, normal_of.get(x, 0), uv[x][0], uv[x][1]) for x in t) for t in lt]
        if tris:
            caps.append((mo, tris))

# ---- an open mouth: the mouth bone controller (index 4) held open ----------------------
# Half-Life opens the mouth by adding start..end (degrees) to the jaw bone's rotation while
# a character talks; a severed head keeps it hanging open: the default pose gets 85%.
if bloody:
    numbc, bcindex = struct.unpack_from('<ii', d, 148)
    for i in range(numbc):
        bone, typ, start, end, rest, index = struct.unpack_from('<iiffii', d, bcindex + i * 24)
        if index != 4:
            continue
        for axis, bit in enumerate((0x8, 0x10, 0x20)):  # XR YR ZR
            if typ & bit:
                o = boneindex + bone * 112 + 64 + ( 3 + axis ) * 4
                struct.pack_into('<f', d, o, struct.unpack_from('<f', d, o)[0] + math.radians(start + (end - start) * 0.85))


# ---- blood over the face and hair -----------------------------------------------------
def bleed_textures(texs, skins):
    """Paints blood into the textures the head's triangles use: every triangle is drawn in
    texture space with its height on the head, so the lower part (chin, jaw, the hair at the
    neck) is soaked and the rest gets splashes and runs (blobs of value noise)."""
    import numpy as np
    from PIL import Image
    rng = np.random.default_rng(7)
    allz = [models[mi][3][x[0]][2] for _, tris, mi in mesh_model for t in tris for x in t]
    if not allz:
        return
    zmin, zmax = min(allz), max(allz)
    users = {}  # texture index -> triangles (with heights)
    for skinref, tris, mi in mesh_model:
        verts = models[mi][3]
        for row in skins:
            if skinref < len(row):
                users.setdefault(row[skinref], []).extend((t, [verts[x[0]][2] for x in t]) for t in tris)
    blood = np.array((150, 140, 25) if alien else (105, 6, 4), float)
    dark = np.array((90, 80, 10) if alien else (45, 2, 2), float)
    for ti, tris in users.items():
        nm, fl, w, h, pixels = texs[ti]
        if fl & 0x02:  # chrome: leave it
            continue
        masked = bool(fl & 0x40)   # masked (Lora's head): palette index 255 is see-through and stays so
        idx = np.frombuffer(pixels[:w * h], np.uint8).reshape(h, w)
        pal = np.frombuffer(pixels[w * h:w * h + 768], np.uint8).reshape(256, 3).astype(float)
        rgb = pal[idx]
        hgt = np.full((h, w), np.nan)
        for t, zs in tris:
            P = np.array([[x[2], x[3]] for x in t], float)
            x0, y0 = np.floor(P.min(0)).astype(int); x1, y1 = np.ceil(P.max(0)).astype(int)
            x0, y0 = max(x0, 0), max(y0, 0); x1, y1 = min(x1, w - 1), min(y1, h - 1)
            if x1 < x0 or y1 < y0:
                continue
            ys, xs = np.mgrid[y0:y1 + 1, x0:x1 + 1]
            xs = xs + 0.5; ys = ys + 0.5
            (ax, ay), (bx, by), (cx, cy) = P
            den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
            if abs(den) < 1e-6:
                continue
            l1 = ((by - cy) * (xs - cx) + (cx - bx) * (ys - cy)) / den
            l2 = ((cy - ay) * (xs - cx) + (ax - cx) * (ys - cy)) / den
            l3 = 1 - l1 - l2
            inside = (l1 >= -0.02) & (l2 >= -0.02) & (l3 >= -0.02)
            z = l1 * zs[0] + l2 * zs[1] + l3 * zs[2]
            sub = hgt[y0:y1 + 1, x0:x1 + 1]
            sub[inside] = z[inside]
        cover = ~np.isnan(hgt)
        if not cover.any():
            continue
        hn = np.where(cover, (hgt - zmin) / max(1e-3, zmax - zmin), 1.0)
        # value noise, two octaves: splashes
        def noise(cell):
            g = rng.random((h // cell + 2, w // cell + 2))
            return np.asarray(Image.fromarray((g * 255).astype(np.uint8)).resize((w + cell, h + cell), Image.BICUBIC))[:h, :w] / 255.0
        n = noise(max(2, w // 10)) * 0.65 + noise(max(2, w // 28)) * 0.35
        soak = np.clip((0.42 - hn) / 0.25, 0, 1)                 # the lower part: soaked
        splash = np.clip((n - 0.56) / 0.12, 0, 1) * 0.9          # spots all over
        a = np.clip(soak * 0.9 + splash, 0, 0.92) * cover
        a = np.asarray(Image.fromarray((a * 255).astype(np.uint8)).filter(__import__('PIL.ImageFilter', fromlist=['x']).GaussianBlur(0.6))) / 255.0
        if masked:
            # Lora's head texture: blood only on her skin (face, chin), none on her hair - the
            # soaked lower hair showed as a bloody patch under the back of her hair
            lum = rgb.mean(2)
            skin = (rgb[..., 0] > rgb[..., 2] + 25) & (lum > 95) & (rgb[..., 0] > 120)
            a = a * np.asarray(Image.fromarray((skin * 255).astype(np.uint8)).filter(__import__('PIL.ImageFilter', fromlist=['x']).GaussianBlur(0.8))) / 255.0
        shade = rgb.mean(2, keepdims=True) / 255.0               # keeps the texture's shading
        col = dark + (blood - dark) * np.clip(shade * 1.6, 0, 1) * (0.75 + 0.5 * n[..., None])
        out = rgb * (1 - a[..., None]) + col * a[..., None]
        if masked:
            hole = idx == 255
            out[hole] = rgb[hole]
            img = Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).quantize(255, method=Image.MEDIANCUT, dither=Image.NONE)
            ix = np.asarray(img, np.uint8).copy(); ix[hole] = 255
            newpal = (img.getpalette() + [0] * 768)[:765] + list(pal[255].astype(int))
            texs[ti] = (nm, fl, w, h, bytes(ix.tobytes()) + bytes(newpal))
            continue
        img = Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
        newpal = (img.getpalette() + [0] * 768)[:768]
        texs[ti] = (nm, fl, w, h, bytes(np.asarray(img, np.uint8).tobytes()) + bytes(newpal))


# ---- re-rooted: the head bone at the model's origin -----------------------------------
# --gib: the head bone loses its parent and its animation and sits so that the middle of
# the head is at the model's origin, upright and facing forward. Then the entity's origin
# is the middle of the head and it can fly, spin and bounce like a Half-Life gib
# (MOVETYPE_BOUNCE: it turns about its origin). The jaw and other bones under the head keep
# animating relative to it.
if '--gib' in sys.argv:
    def anc(b):
        out = []; p = parents[b]
        while p >= 0: out.append(p); p = parents[p]
        return out
    h0 = [b for b in heads if not any(a in heads for a in anc(b))][0]
    pts = []
    for mo, all_tris, kept, verts in models:
        if mo in rebone_models: continue        # her hair: below the others' heads
        for t in kept:
            for x in t:
                pts.append(verts[x[0]])
    lo = [min(p[i] for p in pts) for i in range(3)]; hi = [max(p[i] for p in pts) for i in range(3)]
    # the origin goes under the middle of the head, at its lowest point: Half-Life moves a
    # gib by its origin alone (a point), so that is the point that touches the floor - the
    # head then lies on the floor instead of half in it
    c = [(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2]]
    R, tpos = bone_r[h0], bone_t[h0]
    ay = -math.asin(max(-1.0, min(1.0, R[2][0])))
    ax = math.atan2(R[2][1], R[2][2])
    az = math.atan2(R[1][0], R[0][0])
    chk = rot(ax, ay, az)
    assert max(abs(chk[i][j] - R[i][j]) for i in range(3) for j in range(3)) < 1e-3, 'euler'
    o = boneindex + h0 * 112
    struct.pack_into('<i', d, o + 32, -1)
    struct.pack_into('<6i', d, o + 40, -1, -1, -1, -1, -1, -1)	# no bone controller (head turn) on it (bone flags at +36 stay)
    # and out of the controller list: PrimeXT applies every listed controller to its bone
    # directly (the bone's own controller slots don't matter there), so the dead monster's
    # head-turn value turned the head about the model's x axis - the scientists' heads lay
    # upside down / on their side
    ncon, cidx = struct.unpack_from('<ii', d, 148)
    keep = [bytes(d[cidx + k * 24:cidx + k * 24 + 24]) for k in range(ncon) if struct.unpack_from('<i', d, cidx + k * 24)[0] != h0]
    for k, c in enumerate(keep): d[cidx + k * 24:cidx + k * 24 + 24] = c
    struct.pack_into('<i', d, 148, len(keep))
    struct.pack_into('<6f', d, o + 64, tpos[0] - c[0], tpos[1] - c[1], tpos[2] - c[2], ax, ay, az)
    numseq, seqindex = struct.unpack_from('<ii', d, 164)
    r = max(hi[i] - lo[i] for i in range(3)) / 2 + 4
    for sq in range(numseq):
        so = seqindex + sq * 176
        numblends, animindex = struct.unpack_from('<ii', d, so + 120)
        group = struct.unpack_from('<i', d, so + 156)[0]
        # the real box of the head around its new origin (the gib's floor box is read from it)
        struct.pack_into('<6f', d, so + 96, lo[0] - c[0], lo[1] - c[1], lo[2] - c[2], hi[0] - c[0], hi[1] - c[1], hi[2] - c[2])
        if group != 0:
            continue
        for bl in range(numblends):
            struct.pack_into('<6H', d, animindex + (bl * numbones + h0) * 12, 0, 0, 0, 0, 0, 0)
    # hull and clipping box (studiohdr min/max at 88, bbmin/bbmax at 112; flags at 136 must stay:
    # this used to start at 92 and wrote a float over the header flags - PrimeXT read garbage
    # flag bits from it and drew the male scientist's head upside down)
    struct.pack_into('<12f', d, 88, -r, -r, -r, r, r, 2 * r, -r, -r, -r, r, r, 2 * r)
    print('re-rooted at bone %s, head %.1f units across, %.1f high' % (names[h0], 2 * r - 8, hi[2] - lo[2]))


# ---- Lora's hair two-sided ---------------------------------------------------------
# her long hair is a single sheet: on the body its inside was hidden by her neck and back,
# on the severed head seen from below or behind you looked through it (half her hair gone).
# Her hair triangles (hair part of her head texture) and the hair fill get a back side too.
for skinref, tris, mi in mesh_model:
    if models[mi][0] not in rebone_models:
        continue
    hair_ = [t for t in tris if all(x[2] <= 100 and x[3] >= 110 for x in t)]
    tris.extend((t[0], t[2], t[1]) for t in hair_)
for k_, (mo, tris, sref) in enumerate(extra_meshes):
    if tris and all(x[2] == 50 and x[3] == 150 for x in tris[0]):   # the hair fill
        extra_meshes[k_] = (mo, tris + [(t[0], t[2], t[1]) for t in tris], sref)

# ---- write ---------------------------------------------------------------------------
def align():
    while len(d) % 4:
        d.append(0)


def strip_list(tris):
    start = len(d)
    for t in tris:
        d.extend(struct.pack('<h', 3))
        for x in t:
            d.extend(struct.pack('<4h', *x))
    d.extend(struct.pack('<h', 0))
    align()
    return start


align()
for me, tris in meshes:
    start = strip_list(tris)
    struct.pack_into('<ii', d, me, len(tris), start)

if caps or bloody:
    # textures: the model's own, or its ...T.mdl's, plus the stump
    numtex, texindex, texdataindex, numskinref, numfam, skinindex = struct.unpack_from('<6i', d, 180)
    td = d
    if numtex == 0:
        base = os.path.splitext(src)[0]
        tpath = next((p for p in (base + 't.mdl', base + 'T.mdl') if os.path.exists(p)), None)
        if not tpath:
            sys.exit('no texture model for ' + src)
        td = open(tpath, 'rb').read()
        numtex, texindex, texdataindex, numskinref, numfam, skinindex = struct.unpack_from('<6i', td, 180)
    texs = []
    for i in range(numtex):
        o = texindex + i * 80
        nm, (fl, w, h, ix) = td[o:o + 64], struct.unpack_from('<iiii', td, o + 64)
        texs.append((bytes(nm), fl, w, h, bytes(td[ix:ix + w * h + 768])))
    skins = [list(struct.unpack_from('<%dh' % numskinref, td, skinindex + f * numskinref * 2)) for f in range(numfam)]
    if bloody:
        bleed_textures(texs, skins)
    capref = numskinref
    if caps:
        w, h, px, pal = cap_tex
        texs.append((b'headless_cap.bmp'.ljust(64, b'\0'), 0, w, h, px + pal))
        for row in skins:
            row.append(len(texs) - 1)
    # the cap meshes
    for mo, tris in caps:
        nummesh, meshindex = struct.unpack_from('<ii', d, mo + 72)
        old = bytes(d[meshindex:meshindex + nummesh * 20])
        tri_at = strip_list(tris)
        new_meshes = len(d)
        d.extend(old)
        d.extend(struct.pack('<5i', len(tris), tri_at, capref, 0, 0))
        align()
        struct.pack_into('<ii', d, mo + 72, nummesh + 1, new_meshes)
    # Lora's made neck: its triangles (her own texture) and its new vertices and normals
    for mo, tris, sref in extra_meshes:
        nummesh, meshindex = struct.unpack_from('<ii', d, mo + 72)
        old = bytes(d[meshindex:meshindex + nummesh * 20])
        tri_at = strip_list(tris)
        new_meshes = len(d)
        d.extend(old)
        d.extend(struct.pack('<5i', len(tris), tri_at, sref, 0, 0))
        align()
        struct.pack_into('<ii', d, mo + 72, nummesh + 1, new_meshes)
    for mo, lst in new_verts.items():
        nv, vinfo, vidx, nn, ninfo, nidx = struct.unpack_from('<6i', d, mo + 80)
        bones_ = bytes(d[vinfo:vinfo + nv]) + bytes(b for b, _ in lst)
        pos_ = bytes(d[vidx:vidx + nv * 12]) + b''.join(struct.pack('<3f', *l) for _, l in lst)
        nb_ = bytes(d[ninfo:ninfo + nn]) + bytes(b for b, _ in lst)
        nrm_ = bytes(d[nidx:nidx + nn * 12])
        for b, l in lst:   # pointing out of the neck: the local direction from the bone's axis
            r = bone_r[b]
            ln = math.sqrt(l[1] * l[1] + l[2] * l[2]) or 1.0
            wd = [sum(r[i][k] * l[k] for k in range(3)) for i in range(3)]; wd[2] = 0.0
            wl = math.sqrt(wd[0] ** 2 + wd[1] ** 2) or 1.0; wd = [wd[0] / wl, wd[1] / wl, -0.3]
            nrm_ += struct.pack('<3f', *[sum(r[k][i] * wd[k] for k in range(3)) for i in range(3)])
        at = len(d); d.extend(bones_); align()
        at2 = len(d); d.extend(pos_)
        at3 = len(d); d.extend(nb_); align()
        at4 = len(d); d.extend(nrm_)
        struct.pack_into('<6i', d, mo + 80, nv + len(lst), at, at2, nn + len(lst), at3, at4)
    # texture headers, skin table, then the pixels last (the engine may keep the file only
    # up to texturedataindex once the textures are uploaded)
    hdr_at = len(d)
    d.extend(b'\0' * (80 * len(texs)))
    skin_at = len(d)
    for row in skins:
        d.extend(struct.pack('<%dh' % len(row), *row))
    align()
    data_at = len(d)
    for i, (nm, fl, w, h, pixels) in enumerate(texs):
        at = len(d)
        d.extend(pixels)
        struct.pack_into('<64siiii', d, hdr_at + i * 80, nm, fl, w, h, at)
    struct.pack_into('<6i', d, 180, len(texs), hdr_at, data_at, numskinref + (1 if caps else 0), numfam, skin_at)

struct.pack_into('<i', d, 72, len(d))  # header length
open(dst, 'wb').write(d)

# --gib: put the origin exactly under the head as the game draws it (sequence 0, frame 0:
# the jaw and the other small bones are posed, not in their bind pose)
if '--gib' in sys.argv:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import mdlrender
    m = mdlrender.MDL(dst)
    zs, xs, ys = [], [], []
    nbody = 1
    for body in range(8):
        try:
            tris = mdlrender.triangles(m, mdlrender.bone_matrices(m, 0, 0), body=body)
        except Exception as e:
            if body == 0: print('render failed:', repr(e))
            break
        if len(tris) < 30:
            continue	# a small bit (the soldiers' cut-off neck piece), not a head
        for t in tris:
            for v in t[1]:
                xs.append(v[0][0]); ys.append(v[0][1]); zs.append(v[0][2])
    if zs:
        dz = min(zs) - 0.5	# the jaw hangs open a little more in the game
        dx = (min(xs) + max(xs)) / 2; dy = (min(ys) + max(ys)) / 2
        o = boneindex + h0 * 112
        px, py, pz = struct.unpack_from('<3f', d, o + 64)
        struct.pack_into('<3f', d, o + 64, px - dx, py - dy, pz - dz)
        h = max(zs) - min(zs)
        for sq in range(numseq):
            so = seqindex + sq * 176
            struct.pack_into('<6f', d, so + 96, min(xs) - dx, min(ys) - dy, 0.0, max(xs) - dx, max(ys) - dy, h + 0.5)
        open(dst, 'wb').write(d)
        print('origin moved by %.1f %.1f %.1f, head %.1f high' % (-dx, -dy, -dz, h))
print('%s: head %d of %d triangles, stump %d triangles' % (dst, kept_total, all_total, sum(len(t) for _, t in caps)))
