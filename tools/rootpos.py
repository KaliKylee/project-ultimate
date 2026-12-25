#!/usr/bin/env python3
"""Root-bone (bone 0) position at frame 0 of each sequence of a studio model.
usage: rootpos.py A.mdl [B.mdl] [seq ...]  -> compare two models' poses"""
import struct, sys

def load(path):
    return bytearray(open(path, 'rb').read())

def decode(d, a, off, frame):
    """value of one anim channel at frame (mstudioanimvalue_t RLE)"""
    p = a + off
    k = frame
    while True:
        valid, total = d[p], d[p + 1]
        if total == 0:
            return 0
        if k < total:
            idx = k if k < valid else valid - 1
            return struct.unpack_from('<h', d, p + 2 + 2 * idx)[0]
        k -= total
        p += 2 + 2 * valid

def rootpos(d, frame=0, path=None):
    nb, bi = struct.unpack_from('<2i', d, 0x8c)
    nseq, si = struct.unpack_from('<2i', d, 0xa4)
    val = struct.unpack_from('<6f', d, bi + 64)
    scale = struct.unpack_from('<6f', d, bi + 88)
    out = {}
    for s in range(nseq):
        b = si + s * 176
        name = d[b:b+32].split(b'\0')[0].decode('latin1').lower()
        anim, = struct.unpack_from('<i', d, b + 124)
        group, = struct.unpack_from('<i', d, b + 156)
        src = d
        if group != 0:
            if not path:
                continue
            try:
                src = load('%s%02d.mdl' % (path[:-4], group))
            except OSError:
                continue
        pos = []
        for c in range(3):
            off, = struct.unpack_from('<H', src, anim + 2 * c)
            v = val[c]
            if off:
                v += decode(src, anim, off, frame) * scale[c]
            pos.append(round(v, 1))
        out[name] = pos
    return out

if __name__ == '__main__':
    a = rootpos(load(sys.argv[1]), path=sys.argv[1])
    b = rootpos(load(sys.argv[2]), path=sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].endswith('.mdl') else None
    names = [n.lower() for n in sys.argv[3 if b is not None else 2:]] or sorted(a)
    for n in names:
        if n in a:
            print('%-22s %-24s %s' % (n, a[n], b.get(n) if b else ''))
