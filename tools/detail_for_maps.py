#!/usr/bin/env python3
"""Write maps/<map>_detail.txt for maps that lack one (or extend existing ones),
using the texture->detail rules already present in the other detail files."""
import sys, os, glob
sys.path.insert(0, os.path.dirname(__file__)); from bsp import BSP
mapsdir, bsps = sys.argv[1], sys.argv[2:]
rules = {}
for f in glob.glob(os.path.join(mapsdir, '*_detail.txt')):
    for ln in open(f, encoding='latin1'):
        p = ln.split()
        if len(p) >= 2 and not ln.lstrip().startswith('//'):
            rules.setdefault(p[0].lower(), ln.rstrip('\r\n'))
for bsp in bsps:
    name = os.path.basename(bsp)[:-4]
    out = os.path.join(mapsdir, name + '_detail.txt')
    have = set()
    lines = []
    if os.path.exists(out):
        lines = [l.rstrip('\r\n') for l in open(out, encoding='latin1')]
        have = {l.split()[0].lower() for l in lines if l.split() and not l.lstrip().startswith('//')}
    add = [rules[t] for t in sorted({t.lower() for t in BSP(bsp).texnames() if t}) if t in rules and t not in have]
    if add:
        lines += ['', '// added for this map'] + add
        open(out, 'w', encoding='latin1', newline='\r\n').write('\n'.join(lines) + '\n')
    print(name, len(add))
