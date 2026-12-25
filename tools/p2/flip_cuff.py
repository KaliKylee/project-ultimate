#!/usr/bin/env python3
"""flip_cuff.py <ref.smd> - close the sleeve over the wrist of Paradise Lost's flip-the-bird arm.
The sleeve ends in a lip that turns in towards the wrist (the cuff), but its faces point into the
sleeve: GoldSrc draws only front faces, so from the player's view the cuff was missing and you
looked down an open tube at the glove's cut end. Every sleeve triangle (left half of the
texture) at the wrist end of the forearm - within 1.6 units of the hand bone along the arm - gets
a copy facing the other way, so the cuff and the inside of the opening are drawn from both sides.
In place (run after psk2smd.py, before studiomdl)."""
import sys, math
import numpy as np

p = sys.argv[1]
L = open(p).read().split('\n')
nodes = L[L.index('nodes') + 1:L.index('end')]
name = {int(n.split('"')[0]): n.split('"')[1] for n in nodes}
par = {int(n.split('"')[0]): int(n.split()[-1]) for n in nodes}
ids = {v: k for k, v in name.items()}

def R(rx, ry, rz):
    cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
    return np.array([[cy * cz, sx * sy * cz - cx * sz, cx * sy * cz + sx * sz], [cy * sz, sx * sy * sz + cx * cz, cx * sy * sz - sx * cz], [-sy, sx * cy, cx * cy]])

i = L.index('skeleton') + 2; W = {}
while L[i] != 'end':
    f = L[i].split(); b = int(f[0]); M = np.eye(4); M[:3, :3] = R(*map(float, f[4:7])); M[:3, 3] = list(map(float, f[1:4]))
    W[b] = W[par[b]] @ M if par[b] >= 0 else M; i += 1

arms = []
for s in 'LR':
    h, fa = ids['Bip01 %s Hand' % s], ids['Bip01 %s Forearm' % s]
    wr, el = W[h][:3, 3], W[fa][:3, 3]
    arms.append((h, fa, wr, (wr - el) / np.linalg.norm(wr - el)))

ti = L.index('triangles') + 1
end = ti
while L[end] != 'end': end += 4

# 1. taper the sleeve's last 5 units onto the wrist: the sleeve ended ~2 units wider than the
#    glove, and seen from above that gap was an open tube. Across the arm (a, b: the two axes
#    perpendicular to it) every sleeve vertex is pulled towards the glove's centre so that at the
#    wrist the sleeve is just 0.3 wider than the glove on every side.
TAPER = 5.0
for h, fa, wr, ax in arms:
    a = np.cross(ax, [0, 0, 1.0]); a /= np.linalg.norm(a); b = np.cross(ax, a)
    glove, sleeve = [], []
    for t in range(ti, end, 4):
        for k in range(3):
            f = L[t + 1 + k].split()
            if int(f[0]) not in (h, fa): continue
            q = np.array(list(map(float, f[1:4]))) - wr
            d = q @ ax
            if -1.0 <= d <= 1.0:
                ( glove if float(f[7]) >= 0.5 else sleeve ).append(q)
    G = np.array(glove); S = np.array(sleeve)
    c = G.mean(0); c = c - ( c @ ax ) * ax
    ext = lambda P, e: ((( P - c ) @ e ).min(), (( P - c ) @ e ).max())
    scale = []
    for e in (a, b):
        g0, g1 = ext(G, e); s0, s1 = ext(S, e)
        scale.append((( g1 - g0 ) + 0.6 ) / max( s1 - s0, 1e-3 ))
    scale = [min(1.0, x) for x in scale]
    n = 0
    for t in range(ti, end, 4):
        for k in range(3):
            f = L[t + 1 + k].split()
            if int(f[0]) not in (h, fa) or float(f[7]) >= 0.5: continue
            q = np.array(list(map(float, f[1:4]))) - wr
            d = q @ ax
            if d < -TAPER: continue
            w = min(1.0, ( d + TAPER ) / TAPER ) ** 1.5
            r = q - d * ax - c
            ra, rb = r @ a, r @ b
            r2 = ra * ( 1 + ( scale[0] - 1 ) * w ) * a + rb * ( 1 + ( scale[1] - 1 ) * w ) * b
            q2 = d * ax + c + r2 + wr
            f[1:4] = ['%f' % x for x in q2]
            L[t + 1 + k] = ' '.join(f); n += 1
    print('%s: sleeve tapered onto the wrist (scale %.2f x %.2f, %d vertices)' % (name[h], scale[0], scale[1], n))

extra = []
name_tex = L[ti]
# 2. the whole arm two-sided: Paradise Lost's first-person arms are only modelled on the sides
#    Unreal's camera sees - the backs of the sleeves are missing. From our view you saw into the
#    sleeves. Every triangle gets a copy facing the other way, so the inside shows where the back
#    is missing and the sleeve looks whole from every angle.
for t in range(ti, end, 4):
    vs = [L[t + 1 + k].split() for k in range(3)]
    rev = []
    for v in reversed(vs):
        rev.append(' '.join(v))	# same normal (studiomdl allows 2048 normals): lit like the outside
    extra.append([L[t]] + rev)
# 3. a cap over the end of the sleeve: the hand is bent back from the wrist, so from the player's
#    view the sleeve end is seen almost end-on and the glove only fills part of it - the rest was
#    an open tube. A disk across the sleeve's last ring (24 angles, the outermost vertex of each),
#    drawn from both sides, in the glove's dark rubber (like a glove cuff over the sleeve), bound to
#    the bone of the rim vertex it starts from; the glove comes out through it like out of a cuff.
CAPUV = (0.62, 0.50)		# u, v (SMD): the dark rubber glove - the glove's cuff pulled over the sleeve end
for h, fa, wr, ax in arms:
    a = np.cross(ax, [0, 0, 1.0]); a /= np.linalg.norm(a); b = np.cross(ax, a)
    pts = []
    for t in range(ti, end, 4):
        for k in range(3):
            f = L[t + 1 + k].split()
            if int(f[0]) not in (h, fa) or float(f[7]) >= 0.5: continue
            q = np.array(list(map(float, f[1:4])))
            pts.append((( q - wr ) @ ax, q, int(f[0])))
    dmax = max(p[0] for p in pts)
    rim = [p for p in pts if p[0] > dmax - 1.2]
    cen = np.mean([p[1] for p in rim], 0)
    bins = {}
    for d, q, bone in rim:
        r = q - cen; r = r - ( r @ ax ) * ax
        ang = math.atan2( r @ b, r @ a ); k = int(( ang + math.pi ) / ( 2 * math.pi ) * 24 ) % 24
        if k not in bins or np.linalg.norm(r) > bins[k][0]: bins[k] = ( np.linalg.norm(r), q, bone )
    ring = [bins[k] for k in sorted(bins)]
    cbone = h
    def vtx(bone, q, n):
        return '%d %f %f %f %f %f %f %f %f' % ( bone, q[0], q[1], q[2], n[0], n[1], n[2], CAPUV[0], CAPUV[1] )
    for i in range(len(ring)):
        _, q0, b0 = ring[i]; _, q1, b1 = ring[( i + 1 ) % len(ring)]
        extra.append([name_tex, vtx(cbone, cen, ax), vtx(b0, q0, ax), vtx(b1, q1, ax)])
        extra.append([name_tex, vtx(cbone, cen, -ax), vtx(b1, q1, -ax), vtx(b0, q0, -ax)])
    print('%s: sleeve end capped (%d rim points)' % (name[h], len(ring)))
out = L[:end] + [x for tri in extra for x in tri] + L[end:]
open(p, 'w').write('\n'.join(out))
print('%s: %d triangles in all (two-sided + caps)' % (p, len(extra)))
