#!/usr/bin/env python3
"""gman_hitgroups.py gman.mdl - the G-Man's hitboxes get Half-Life's hit groups (they were all 0,
"generic"): head and jaw 1, chest 2, belly and pelvis 3, arms 4/5, legs 6/7. Then a crowbar or a
bullet to the head counts as a head shot and takes his head off (ultimate_gore.cpp). In place."""
import sys, struct
p = sys.argv[1]
d = bytearray(open(p, 'rb').read())
nb, bi = struct.unpack_from('<2i', d, 0x8c)
names = [d[bi + i * 112:bi + i * 112 + 32].split(b'\0')[0].decode() for i in range(nb)]
def group(n):
    if n in ('Bip01 Head', 'Bone11', 'Bip01 Neck'): return 1
    if n in ('Bip01 Spine2', 'Bip01 Spine3'): return 2
    if n in ('Bip01 Pelvis', 'Bip01 Spine', 'Bip01 Spine1'): return 3
    if n.startswith('Bip01 L Arm') or n.startswith('Bip01 L Hand') or n.startswith('Bip01 L Finger'): return 4
    if n.startswith('Bip01 R Arm') or n.startswith('Bip01 R Hand') or n.startswith('Bip01 R Finger'): return 5
    if n.startswith('Bip01 L Leg') or n == 'Bip01 L Foot': return 6
    if n.startswith('Bip01 R Leg') or n == 'Bip01 R Foot': return 7
    return 0
nh, hi = struct.unpack_from('<2i', d, 0x9c)
out = []
for k in range(nh):
    b = struct.unpack_from('<i', d, hi + k * 32)[0]
    struct.pack_into('<i', d, hi + k * 32 + 4, group(names[b]))
    out.append('%s=%d' % (names[b], group(names[b])))
open(p, 'wb').write(d)
print('%s: hit groups %s' % (p, ' '.join(out)))
