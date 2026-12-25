#!/usr/bin/env python3
"""gman_case.py gman.mdl gman_case.mdl - the G-Man's briefcase as an object of its own.
1. gman.mdl gets a second option in its body part 0, "gman_nocase": his body without the
   briefcase (the meshes textured GMan_Case1 / inside_1 / inside_2). The game switches to it
   when he dies and drops the case (dlls/gman.cpp). In place.
2. gman_case.mdl: only the briefcase, posed as he holds it (sequence 0, frame 0), put on the
   root bone and centred on the model origin, so the case entity (ult_gman_case) turns
   about its middle as a physics object.
Run before make_headless.py (its headless body is made from "gman_nocase")."""
import sys, os, struct, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdlrender

src, case_out = sys.argv[1], sys.argv[2]
d = bytearray(open(src, 'rb').read())
CASE_TEX = {'gman_case1.bmp', 'inside_1.bmp', 'inside_2.bmp'}

numtex, texindex, texdataindex, numskinref, numfam, skinindex = struct.unpack_from('<6i', d, 180)
fam0 = struct.unpack_from('<%dh' % numskinref, d, skinindex)
def texname(skinref):
    t = fam0[skinref]
    return d[texindex + t * 80:texindex + t * 80 + 64].split(b'\0')[0].decode('latin1').lower()

nbp, bpi = struct.unpack_from('<2i', d, 0xcc)
nmod, base, mi = struct.unpack_from('<3i', d, bpi + 64)
if nmod != 1:
    sys.exit('%s: body part 0 already has %d options' % (src, nmod))
m0 = bytes(d[mi:mi + 112])
nmesh, meshi = struct.unpack_from('<2i', m0, 72)
meshes = [bytes(d[meshi + k * 20:meshi + k * 20 + 20]) for k in range(nmesh)]
is_case = [texname(struct.unpack_from('<i', m, 8)[0]) in CASE_TEX for m in meshes]
assert any(is_case), 'no briefcase meshes'

def align():
    while len(d) % 4: d.append(0)

# ---- 1. the body without the case
align(); body_meshes = len(d)
for m, c in zip(meshes, is_case):
    if not c: d.extend(m)
align(); models_at = len(d)
d.extend(m0)
nc = bytearray(m0)
nm = b'gman_nocase'
nc[0:64] = nm + b'\0' * (64 - len(nm))
struct.pack_into('<2i', nc, 72, sum(1 for c in is_case if not c), body_meshes)
d.extend(nc)
struct.pack_into('<3i', d, bpi + 64, 2, base, models_at)
prod = 1
for i in range(nbp):
    n_, b_, m_ = struct.unpack_from('<3i', d, bpi + i * 76 + 64)
    struct.pack_into('<i', d, bpi + i * 76 + 68, prod); prod *= n_
struct.pack_into('<i', d, 72, len(d))
open(src, 'wb').write(d)
print('%s: body option "gman_nocase" (%d of %d meshes)' % (src, sum(1 for c in is_case if not c), nmesh))

# ---- 2. the case on its own
c = bytearray(open(src, 'rb').read())
m = mdlrender.MDL(src)
M = np.array(mdlrender.bone_matrices(m, 0, 0))[:, :3, :4]  # (nb, 3, 4) world, sequence 0 frame 0
nbp, bpi = struct.unpack_from('<2i', c, 0xcc)
nmod, base, mi = struct.unpack_from('<3i', c, bpi + 64)
mo = mi                                                   # option 0: the full body, shares its arrays
nmesh, meshi, nv, vinfo, vidx, nn, ninfo, nidx = struct.unpack_from('<8i', c, mo + 72)
vb = np.frombuffer(bytes(c[vinfo:vinfo + nv]), np.uint8)
V = np.frombuffer(bytes(c[vidx:vidx + nv * 12]), np.float32).reshape(-1, 3)
nb_ = np.frombuffer(bytes(c[ninfo:ninfo + nn]), np.uint8)
N = np.frombuffer(bytes(c[nidx:nidx + nn * 12]), np.float32).reshape(-1, 3)
W = np.einsum('nij,nj->ni', M[vb][:, :, :3], V) + M[vb][:, :, 3]
WN = np.einsum('nij,nj->ni', M[nb_][:, :, :3], N)
# which vertices the case uses
used = set()
for k in range(nmesh):
    numtris, tri, skin, _, _ = struct.unpack_from('<5i', c, meshi + k * 20)
    if texname(skin) not in CASE_TEX: continue
    p = tri
    while True:
        n = struct.unpack_from('<h', c, p)[0]; p += 2
        if n == 0: break
        for i in range(abs(n)):
            used.add(struct.unpack_from('<h', c, p)[0]); p += 8
P = W[sorted(used)]
lo, hi = P.min(0), P.max(0)
centre = (lo + hi) / 2
c[vidx:vidx + nv * 12] = (W - centre).astype(np.float32).tobytes()
c[vinfo:vinfo + nv] = bytes(nv)                           # all on the root bone
c[nidx:nidx + nn * 12] = WN.astype(np.float32).tobytes()
c[ninfo:ninfo + nn] = bytes(nn)
# only the case meshes in option 0; body option 1 and the heads part: nothing drawn
keep = [bytes(c[meshi + k * 20:meshi + k * 20 + 20]) for k in range(nmesh) if texname(struct.unpack_from('<i', c, meshi + k * 20 + 8)[0]) in CASE_TEX]
for k, mm in enumerate(keep): c[meshi + k * 20:meshi + k * 20 + 20] = mm
struct.pack_into('<i', c, mo + 72, len(keep))
struct.pack_into('<i', c, mo + 112 + 72, 0)
for b in range(1, nbp):
    nm_, b_, mi_ = struct.unpack_from('<3i', c, bpi + b * 76 + 64)
    for j in range(nm_): struct.pack_into('<i', c, mi_ + j * 112 + 72, 0)
# root bone: no rest offset, no animation; one sequence; no bone controllers
nbn, bi = struct.unpack_from('<2i', c, 0x8c)
struct.pack_into('<6f', c, bi + 64, 0, 0, 0, 0, 0, 0)
struct.pack_into('<6i', c, bi + 40, -1, -1, -1, -1, -1, -1)
struct.pack_into('<i', c, 148, 0)
numseq, seqindex = struct.unpack_from('<2i', c, 164)
struct.pack_into('<i', c, 164, 1)
numblends, animindex = struct.unpack_from('<2i', c, seqindex + 120)
for bl in range(numblends):
    struct.pack_into('<6H', c, animindex + bl * nbn * 12, 0, 0, 0, 0, 0, 0)
r = float(np.linalg.norm(hi - lo) / 2)
struct.pack_into('<6f', c, seqindex + 96, *(lo - centre), *(hi - centre))
struct.pack_into('<12f', c, 88, *(lo - centre), *(hi - centre), *(lo - centre), *(hi - centre))
nm = b'models/gman_case.mdl'
c[8:72] = nm + b'\0' * (64 - len(nm))
open(case_out, 'wb').write(c)
print('%s: the briefcase, %.1f x %.1f x %.1f, radius %.1f' % (case_out, *(hi - lo), r))
