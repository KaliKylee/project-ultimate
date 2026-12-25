#!/usr/bin/env python3
"""Append sentence names from OTHER that BASE doesn't define (BASE keeps its lines)."""
import sys
base, other = sys.argv[1], sys.argv[2]
txt = open(base, encoding='latin1').read()
names = {l.split()[0].upper() for l in txt.splitlines() if l.split() and not l.lstrip().startswith('//')}
add = [l.rstrip('\r\n') for l in open(other, encoding='latin1') if l.split() and not l.lstrip().startswith('//') and l.split()[0].upper() not in names]
if add:
    nl = '\r\n' if '\r\n' in txt else '\n'
    if not txt.endswith(('\n', '\r')): txt += nl
    txt += nl.join(['// Half-Life: Uplinked'] + add) + nl
    open(base, 'w', encoding='latin1', newline='').write(txt)
print(len(add), 'sentences added')
