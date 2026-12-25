#!/usr/bin/env python3
"""flip_sleeve_uv.py <ref.smd> <HEV sleeve image> [angle offset] - the HEV sleeve on Paradise Lost's
flip-the-bird arm the way our own HEV viewmodel arms wear it (the long curved groove with the
row of vents down the back of the forearm).
Paradise Lost's sleeve UVs give most of the forearm you see to the jacket's cuff, a plain patch.
Here every sleeve triangle (left half of the arm texture) away from the wrist is moved to its own
texture, hev_sleeve.bmp (our HEV sleeve: wrapped round the arm, wrist at the top, as on our
v_*.mdl arms), with new cylindrical UVs: u = the angle round the arm (0.25 = the side facing
the view, plus the offset), v = the distance from the wrist along the forearm (26 units = the
whole texture). The lip and cap at the wrist (within 0.6 units) keep the cuff orange.
Run after flip_cuff.py, before studiomdl. In place; writes hev_sleeve.bmp next to the SMD."""
import sys, os, math
import numpy as np
from PIL import Image

p, sleeve_img = sys.argv[1], sys.argv[2]
off = float(sys.argv[3]) if len(sys.argv) > 3 else 0.0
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

ti = L.index('triangles') + 1
end = ti
while L[end] != 'end': end += 4
tex = L[ti]
SLEEVE_LEN = 26.0
n = 0
for s in 'LR':
    h, fa, ua = ids['Bip01 %s Hand' % s], ids['Bip01 %s Forearm' % s], ids['Bip01 %s UpperArm' % s]
    wr, el = W[h][:3, 3], W[fa][:3, 3]
    ax = ( wr - el ) / np.linalg.norm( wr - el )
    # reference direction round the arm: towards the view (the camera is at the origin)
    mid = ( wr + el ) / 2
    toward = -mid; toward = toward - ( toward @ ax ) * ax; toward /= np.linalg.norm( toward )
    side = np.cross( ax, toward )
    if s == 'R': side = -side          # mirror the left arm's wrap on the right arm
    for t in range( ti, end, 4 ):
        if L[t] != tex: continue
        vs = [L[t + 1 + k].split() for k in range(3)]
        if any( float( v[7] ) >= 0.5 for v in vs ): continue
        if not { int( v[0] ) for v in vs } <= { h, fa, ua }: continue
        P = [np.array( list( map( float, v[1:4] ))) for v in vs]
        d = [( q - wr ) @ ax for q in P]
        if max( d ) > -0.6: continue            # the lip / cap at the wrist
        us, vv = [], []
        for q, dd in zip( P, d ):
            r = q - wr - dd * ax
            ang = math.atan2( r @ side, r @ toward )
            us.append(( 0.25 + off + ang / ( 2 * math.pi )) % 1.0 )
            vv.append( min( 0.995, max( 0.005, -dd / SLEEVE_LEN )))
        if max( us ) - min( us ) > 0.5:          # across the seam (under the arm): keep it on one side
            us = [u if u > 0.5 else 0.995 for u in us]
        for k, v in enumerate( vs ):
            v[7] = '%f' % min( 0.995, max( 0.005, us[k] )); v[8] = '%f' % ( 1.0 - vv[k] )   # SMD v: 1 = top (wrist)
            L[t + 1 + k] = ' '.join( v )
        L[t] = 'hev_sleeve.bmp'; n += 1
open( p, 'w' ).write( '\n'.join( L ))
Image.open( sleeve_img ).convert( 'RGB' ).resize(( 256, 256 )).quantize( colors=256, method=Image.MEDIANCUT ).save( os.path.join( os.path.dirname( p ), 'hev_sleeve.bmp' ))
print( '%s: %d sleeve triangles on hev_sleeve.bmp' % ( p, n ))
