#!/usr/bin/env python3
"""bhl_kick_model.py <BHL v_crowbar.mdl> <out v_bhl_kick.mdl>
Brutal Half-Life's kick leg, as our own kick viewmodel: BHL's crowbar viewmodel holds the HEV
leg (bodypart "leg", refs/hevleg) and the kick/stomp sequences. Its "chrome" bodypart has the
blank model second (body index 1368 - more than the weapon-anim message's byte), so the two
models of that bodypart are swapped: blank first. Then body 41 = crowbar blank (1) + right arm
blank (2*2) + left arm blank (2*6) + HEV leg (1*24): only the leg is drawn."""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
nbp, bpi = struct.unpack_from('<2i', d, 0xcc)
for i in range(nbp):
    o = bpi + i * 76
    name = d[o:o + 64].split(b'\0')[0].decode()
    nmod, base, mi = struct.unpack_from('<3i', d, o + 64)
    mods = [d[mi + j * 112:mi + j * 112 + 64].split(b'\0')[0].decode() for j in range(nmod)]
    print(name, base, mods)
    if name == 'chrome' and mods[1] == 'blank':
        a = bytes(d[mi:mi + 112]); b = bytes(d[mi + 112:mi + 224])
        d[mi:mi + 112] = b; d[mi + 112:mi + 224] = a
        print('  chrome: blank first')
open(sys.argv[2], 'wb').write(d)
