#!/usr/bin/env python3
"""Patch a GoldSrc BSP's entity lump.
usage: bsp_patch_ents.py IN.bsp OUT.bsp SPEC.json
SPEC: list of operations
  {"match": {k: v, ...}, "remove": true}        remove matching entities
  {"match": {k: v, ...}, "set": {k: v, ...}}    set/replace keys ("" removes a key)
  {"add": {k: v, ...}}                           append a new entity
The new lump is appended at the end of the file (header offset updated)."""
import sys, struct, re, json
src, dst, spec = sys.argv[1], sys.argv[2], json.load(open(sys.argv[3]))
d = bytearray(open(src, 'rb').read())
off, ln = struct.unpack_from('<2i', d, 4)
txt = bytes(d[off:off+ln]).split(b'\0')[0].decode('latin1')
ents = [re.findall(r'"([^"]*)"\s*"([^"]*)"', b) for b in re.findall(r'\{([^}]*)\}', txt)]
stats = []
for op in spec:
    if 'add' in op:
        ents.append(list(op['add'].items())); stats.append('add'); continue
    m = op['match']; n = 0; out = []
    for kv in ents:
        dd = dict(kv)
        if all(dd.get(k) == v for k, v in m.items()):
            n += 1
            if op.get('remove'):
                continue
            for k, v in op.get('set', {}).items():
                kv = [p for p in kv if p[0] != k]
                if v != '':
                    kv.append((k, v))
        out.append(kv)
    ents = out; stats.append(n)
if any(s == 0 for s in stats):
    sys.exit('patch op matched nothing: %s' % stats)
new = ''.join('{\n' + ''.join('"%s" "%s"\n' % p for p in kv) + '}\n' for kv in ents).encode('latin1') + b'\0'
while len(d) % 4: d.append(0)
newoff = len(d); d += new
struct.pack_into('<2i', d, 4, newoff, len(new))
open(dst, 'wb').write(d)
print('patched', stats)
