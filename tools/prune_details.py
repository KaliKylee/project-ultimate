#!/usr/bin/env python3
"""Keep only the entries of each maps/<map>_detail.txt whose texture is used by
that map: the renderer loads at most 1024 entries, and the shared lists ran to
3400+, so most textures past the first 1024 lost their detail texture."""
import sys, os, glob
sys.path.insert(0, os.path.dirname(__file__)); from bsp import BSP
mapsdir, basemaps = sys.argv[1], sys.argv[2]
for f in sorted(glob.glob(os.path.join(mapsdir, '*_detail.txt'))):
    name = os.path.basename(f)[:-len('_detail.txt')]
    bsp = os.path.join(mapsdir, name + '.bsp')
    if not os.path.exists(bsp):
        bsp = os.path.join(basemaps, name + '.bsp')
    if not os.path.exists(bsp):
        continue
    used = {t.lower() for t in BSP(bsp).texnames() if t}
    keep, seen = [], set()
    for ln in open(f, encoding='latin1'):
        p = ln.split()
        if len(p) < 4 or ln.lstrip().startswith('//'):
            continue
        t = p[0].lower()
        if t in used and t not in seen:
            seen.add(t); keep.append(ln.rstrip('\r\n'))
    open(f, 'w', encoding='latin1', newline='\r\n').write('\n'.join(keep) + '\n')
    print(name, len(keep), 'of', len(used), 'textures')
