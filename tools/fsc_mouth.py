"""fsc_mouth.py - the female scientist's teeth and tongue (Esther's sci_mouth mesh), for Lora's
models. mouth(d, B, shift) -> (texture (name, flags, w, h, pixels+palette), world positions,
bones, triangles [(vertex, s, t) x3]); shift moves it from Esther's mouth to Lora's."""
import struct, numpy as np

# Esther's lips meet at z 61.85, their front at y -4.3; Lora's at z 62.75, y -3.43 (the mouth
# goes 0.1 further in so her closed lips cover it)
LORA_SHIFT = np.array([0.0, -3.43 - (-4.3) + 0.55, 62.75 - 61.85])
# ... and back behind her lower lip (whose top is set further back than Esther's), and as wide
# as her mouth (x +-1.2 against Esther's +-0.9)
LORA_SCALE = np.array([1.5, 1.0, 1.0])
def lora_place(W):
    return W * LORA_SCALE + LORA_SHIFT

def esther_mesh(d, B, texname):
    nt0, ti0 = struct.unpack_from('<2i', d, 180)
    tn = [bytes(d[ti0 + i * 80:ti0 + i * 80 + 64]).split(b'\0')[0].decode().lower() for i in range(nt0)]
    nsr0, nf0, si0 = struct.unpack_from('<3i', d, 0xc0)
    fam0 = struct.unpack_from('<%dh' % nsr0, d, si0)
    nbp, bpi = struct.unpack_from('<2i', d, 0xcc)
    hp = [i for i in range(nbp) if bytes(d[bpi + i * 76:bpi + i * 76 + 64]).split(b'\0')[0] == b'heads'][0]
    emi = struct.unpack_from('<3i', d, bpi + hp * 76 + 64)[2]            # heads model 0 = Esther
    nmesh, meshi, nv, vinfo, vidx = struct.unpack_from('<5i', d, emi + 72)
    vb = np.frombuffer(bytes(d[vinfo:vinfo + nv]), np.uint8)
    vs = np.frombuffer(bytes(d[vidx:vidx + nv * 12]), np.float32).reshape(-1, 3)
    for q in range(nmesh):
        n_, tri, sr, _, _ = struct.unpack_from('<5i', d, meshi + q * 20)
        if tn[fam0[sr]] != texname: continue
        tris, p = [], tri
        while True:
            c = struct.unpack_from('<h', d, p)[0]; p += 2
            if c == 0: break
            fan = c < 0; c = abs(c)
            vv = [struct.unpack_from('<4h', d, p + k * 8) for k in range(c)]; p += c * 8
            for k in range(c - 2):
                t = (vv[0], vv[k + 1], vv[k + 2]) if fan else ((vv[k], vv[k + 1], vv[k + 2]) if k % 2 == 0 else (vv[k + 1], vv[k], vv[k + 2]))
                tris.append([(a[0], a[2], a[3]) for a in t])
        used = sorted({v for t in tris for v, _, _ in t}); m = {v: i for i, v in enumerate(used)}
        W = np.array([(B[vb[v]] @ np.append(vs[v], 1))[:3] for v in used])
        o = ti0 + fam0[sr] * 80
        fl, w, h, ix = struct.unpack_from('<4i', d, o + 64)
        tex = (tn[fam0[sr]], fl, w, h, bytes(d[ix:ix + w * h + 768]))
        return sr, tex, W, np.array([vb[v] for v in used]), [[(m[v], s, t_) for v, s, t_ in t] for t in tris]
    raise KeyError(texname)
