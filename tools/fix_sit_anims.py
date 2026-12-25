#!/usr/bin/env python3
"""Delta Particles' scientist has its sitting animations authored with the
pelvis ~35 units higher than Half-Life's (HL puts the model origin at seat
height). Maps place sitting scientists for HL's convention, so DP scientists
float above their chairs. Shift the root bone's Z in the seated loops by DELTA so they line up with Half-Life.
usage: fix_sit_anims.py MODEL.mdl [delta]"""
import struct, sys
path = sys.argv[1]
delta = float(sys.argv[2]) if len(sys.argv) > 2 else -35.0
d = bytearray(open(path, 'rb').read())
nb, bi = struct.unpack_from('<2i', d, 0x8c)
nseq, si = struct.unpack_from('<2i', d, 0xa4)
val = struct.unpack_from('<6f', d, bi + 64)
scale = struct.unpack_from('<6f', d, bi + 88)
done = []
for s in range(nseq):
    b = si + s * 176
    name = d[b:b+32].split(b'\0')[0].decode()
    # only the seated loops differ from HL (sitidle/sitstand already match)
    if name.lower() not in ('sitting2', 'sitting3', 'sitscared', 'sitlookleft', 'sitlookright'):
        continue
    numframes, = struct.unpack_from('<i', d, b + 56)
    anim, = struct.unpack_from('<i', d, b + 124)
    group, = struct.unpack_from('<i', d, b + 156)
    numblends, = struct.unpack_from('<i', d, b + 120)
    if group != 0:
        continue
    for blend in range(max(1, numblends)):
        a = anim + blend * nb * 12          # mstudioanim_t is 6 ushorts per bone
        off, = struct.unpack_from('<H', d, a + 2 * 2)   # channel 2 = Z of bone 0
        if not off:
            continue                        # constant bone value shared by all sequences: can't shift per sequence
        p = a + off
        step = round(delta / scale[2])
        f = 0
        while f < numframes:
            valid, total = d[p], d[p + 1]
            for k in range(valid):
                q = p + 2 + 2 * k
                v, = struct.unpack_from('<h', d, q)
                struct.pack_into('<h', d, q, max(-32768, min(32767, v + step)))
            p += 2 + 2 * valid
            f += total
            if total == 0:
                break
        done.append(name)
open(path, 'wb').write(d)
print('shifted', sorted(set(done)))
