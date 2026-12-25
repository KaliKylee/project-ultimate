"""Find Half-Life's snack machines (texture generic89a, 64x96) in the valve maps
and write features/snack_machines.cfg, one line per machine:
   <map> <light x y z> <tray x y z> <out normal x y z>
The green light (texel 52,27) and the delivery slot (texel 26,80) are located by
solving the face's texture projection."""
import sys, os, glob, math
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
from bsp import BSP
TW, TH = 64, 96
def solve(n, d, s, t, u, v):
    A = np.array([n, s[:3], t[:3]]); b = np.array([d, u - s[3], v - t[3]])
    return np.linalg.solve(A, b)
def find_texel(face, tu, tv):
    c, n, vs, ti = face
    s = ti[0:4]; t = ti[4:8]
    d = sum(n[i]*vs[0][i] for i in range(3))
    us = [sum(v[i]*s[i] for i in range(3)) + s[3] for v in vs]
    vv = [sum(v[i]*t[i] for i in range(3)) + t[3] for v in vs]
    for ku in range(math.floor(min(us)/TW)-1, math.ceil(max(us)/TW)+1):
        for kv in range(math.floor(min(vv)/TH)-1, math.ceil(max(vv)/TH)+1):
            U = tu + ku*TW; V = tv + kv*TH
            if min(us)-1 <= U <= max(us)+1 and min(vv)-1 <= V <= max(vv)+1:
                return solve(n, d, s, t, U, V)
    return None
# usage: snack_machines.py GAMEDIR [OVERLAY_GAMEDIR ...] OUT  (later dirs override maps)
dirs, out = sys.argv[1:-1], sys.argv[-1]
lines = ['// map  light_xyz  tray_xyz  normal_xyz   (generated from generic89a faces)']
mapfiles = {}
for dd in dirs:
    for f in glob.glob(os.path.join(dd, 'maps', '*.bsp')):
        mapfiles[os.path.basename(f).lower()] = f
for f in [mapfiles[k] for k in sorted(mapfiles)]:
    b = BSP(f)
    if 'generic89a' not in [x.lower() for x in b.texnames()]:
        continue
    faces = [(c, n, vs, ti) for tex, c, n, vs, ti in b.faces() if tex == 'generic89a']
    # front-most faces per machine (cluster by distance)
    groups = []
    for fc in faces:
        for g in groups:
            if math.dist(g[0][0], fc[0]) < 80 and g[0][1] == fc[1]:
                g.append(fc); break
        else:
            groups.append([fc])
    for g in groups:
        n = g[0][1]
        front = max(sum(v[i]*n[i] for i in range(3)) for fc in g for v in fc[2])
        light = tray = None
        for fc in g:
            p = find_texel(fc, 52.5, 27.5)
            if p is not None and light is None: light = p
            q = find_texel(fc, 26, 80)
            if q is not None and tray is None: tray = q
        if light is None or tray is None:
            print('skip', f, n); continue
        # move both onto the outer front plane
        light = light + np.array(n) * (front - np.dot(light, n) + 1.0)
        tray = tray + np.array(n) * (front - np.dot(tray, n) + 2.0)
        lines.append('%s %.0f %.0f %.0f %.0f %.0f %.0f %.2f %.2f %.2f' % (os.path.basename(f)[:-4], *light, *tray, *n))
open(out, 'w').write('\n'.join(lines) + '\n')
print('\n'.join(lines))
