#!/usr/bin/env python3
"""make_rosenberg.py BSHIFT_MODELS_DIR OUT_MODELS_DIR - Dr. Rosenberg as his own model: Half-Life:
Blue Shift's whole scientist (scientist.mdl, scientistt.mdl, scientist01..11.mdl: body, heads and
animations, unchanged) copied as rosenberg*.mdl, with the sequence-group paths inside renamed
(models\\scientist01.mdl -> models\\rosenberg01.mdl, same length) so it never touches our own
scientist.mdl. Body 3 = his head ("dc_sci_(head_ROSENBERG)"). anticlimax3's "rosenberg" uses it."""
import sys, os
src, dst = sys.argv[1], sys.argv[2]
names = ['scientist.mdl', 'scientistt.mdl'] + ['scientist%02d.mdl' % i for i in range(1, 12)]
for n in names:
    p = os.path.join(src, n)
    if not os.path.exists(p):
        continue
    d = bytearray(open(p, 'rb').read())
    out = n.replace('scientist', 'rosenberg')
    if d[:4] == b'IDST' and n == 'scientist.mdl':
        nm = ('models/' + out).encode()
        d[8:72] = nm + b'\0' * (64 - len(nm))
    d = d.replace(b'models\\scientist', b'models\\rosenberg')
    open(os.path.join(dst, out), 'wb').write(d)
    print(out)
