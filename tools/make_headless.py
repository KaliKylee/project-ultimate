#!/usr/bin/env python3
"""Add a "<name>_headless" option to body part 0 of a GoldSrc studio model:
the same mesh with every triangle that touches the head bone (or any bone
below it) removed. Used for Half-Life's own barney.mdl so his head can come
off like the Delta Particles NPCs.

usage: make_headless.py in.mdl out.mdl [headbone=Bip01 Head] [bodypart=0] [captex.mdl texname]

With captex, the neck is closed with that texture (copied from captex.mdl,
e.g. the Delta Particles scientist's bloody "headless.bmp") instead of the
texture around the hole, planar-mapped across the opening.
"""
import struct, sys

cap_meshes = []   # (tris, skinref, numnorms, normindex) closing the neck with the cap texture

def add_cap_texture(d, out, here, captex, neck, nverts, vinfo, vidx, nnorms, ninfo, nidx, mesh_tris):
    """copy captex's texture into the model (new texture + new skin column) and
    build a bloody stump: a small dome on the neck bone where the head was.
    Returns the headless model's new vertex/normal arrays."""
    src = bytearray(open(captex[0], 'rb').read())
    sn, si = struct.unpack_from('<2i', src, 180)
    tex = None
    for i in range(sn):
        o = si + i * 80
        if src[o:o + 64].split(b'\0')[0].decode('latin1').lower() == captex[1].lower():
            flags, w, h, idx = struct.unpack_from('<4i', src, o + 64)
            tex = (src[o:o + 64], flags, w, h, bytes(src[idx:idx + w * h + 768]))
    assert tex, 'no texture %s in %s' % captex
    name, flags, w, h, pix = tex

    numtex, texidx, texdata, numskinref, numfam, skinidx = struct.unpack_from('<6i', d, 180)
    while len(out) % 4:
        out += b'\0'
    pix_off = here(); out += pix
    while len(out) % 4:
        out += b'\0'
    tex_off = here()
    out += d[texidx:texidx + numtex * 80]
    out += bytes(name) + struct.pack('<4i', flags, w, h, pix_off)
    while len(out) % 4:
        out += b'\0'
    skin_off = here()
    for f in range(numfam):
        row = list(struct.unpack_from('<%dh' % numskinref, d, skinidx + f * numskinref * 2))
        out += struct.pack('<%dh' % (numskinref + 1), *(row + [numtex]))
    struct.pack_into('<6i', d, 180, numtex + 1, tex_off, texdata, numskinref + 1, numfam, skin_off)

    # the stump, in the neck bone's space (biped bones run along +x)
    import math
    R, X0, X1, SEG = STUMP_RADIUS, STUMP_BASE, STUMP_TOP, 10
    verts = [(X1, 0.0, 0.0)]
    norms = [(1.0, 0.0, 0.0)]
    for i in range(SEG):
        a = 2 * math.pi * i / SEG
        verts.append((X0, R * math.cos(a), R * math.sin(a)))
        norms.append((0.4, 0.92 * math.cos(a), 0.92 * math.sin(a)))
    vb = bytearray(d[vinfo:vinfo + nverts]) + bytes([neck]) * len(verts)
    vp = bytearray(d[vidx:vidx + nverts * 12])
    for v in verts:
        vp += struct.pack('<3f', *v)
    nbn = bytearray(d[ninfo:ninfo + nnorms]) + bytes([neck]) * len(norms)
    npz = bytearray(d[nidx:nidx + nnorms * 12])
    for n in norms:
        npz += struct.pack('<3f', *n)
    arrays = []
    for blob in (vb, vp, nbn, npz):
        while len(out) % 4:
            out += b'\0'
        arrays.append(here())
        out += blob

    def st(v):
        return (int(round((v[1] / (2 * R) + 0.5) * (w - 1))), int(round((v[2] / (2 * R) + 0.5) * (h - 1))))
    tris = []
    for i in range(SEG):
        a, b = 1 + i, 1 + (i + 1) % SEG
        c = (nverts, nnorms) + st(verts[0])
        va = (nverts + a, nnorms + a) + st(verts[a])
        vb_ = (nverts + b, nnorms + b) + st(verts[b])
        tris.append((c, va, vb_))
        tris.append((c, vb_, va))
    cap_meshes.append((tris, numskinref, len(norms), nnorms))
    return (nverts + len(verts), arrays[0], arrays[1], nnorms + len(norms), arrays[2], arrays[3])

STUMP_RADIUS, STUMP_BASE, STUMP_TOP = 2.6, 0.5, 2.2

def main():
    src, dst = sys.argv[1], sys.argv[2]
    headname = sys.argv[3] if len(sys.argv) > 3 else 'Bip01 Head'
    bp = int(sys.argv[4]) if len(sys.argv) > 4 else 0
    captex = (sys.argv[5], sys.argv[6]) if len(sys.argv) > 6 else None
    d = bytearray(open(src, 'rb').read())

    nb, bi = struct.unpack_from('<2i', d, 0x8c)
    names = [d[bi + i * 112:bi + i * 112 + 32].split(b'\0')[0].decode() for i in range(nb)]
    parents = [struct.unpack_from('<i', d, bi + i * 112 + 32)[0] for i in range(nb)]
    head = names.index(headname)
    drop = set()
    for i in range(nb):
        j = i
        while j >= 0:
            if j == head:
                drop.add(i)
                break
            j = parents[j]

    nbp, bpi = struct.unpack_from('<2i', d, 0xcc)
    bpo = bpi + bp * 76
    nmodels, base, mi = struct.unpack_from('<3i', d, bpo + 64)
    # HEADLESS_SRC_MODEL=N: make it from option N of that body part (default 0)
    import os
    m0 = bytes(d[mi + int(os.environ.get('HEADLESS_SRC_MODEL', '0')) * 112:][:112])
    (mtype, rad, nmesh, meshidx, nverts, vinfo, vidx, nnorms, ninfo, nidx, ngroups, gidx) = struct.unpack_from('<i f 10i', m0, 64)
    vbone = d[vinfo:vinfo + nverts]

    out = bytearray()          # data appended at the end of the file
    def here():
        return len(d) + len(out)

    new_meshes = []
    mesh_tris = []
    kept = removed = 0
    for k in range(nmesh):
        numtris, triidx, skinref, mnorms, mnormidx = struct.unpack_from('<5i', d, meshidx + k * 20)
        tris = []
        p = triidx
        while True:
            n = struct.unpack_from('<h', d, p)[0]; p += 2
            if n == 0:
                break
            fan = n < 0
            n = abs(n)
            vs = [struct.unpack_from('<4h', d, p + i * 8) for i in range(n)]
            p += n * 8
            for i in range(n - 2):
                if fan:
                    t = (vs[0], vs[i + 1], vs[i + 2])
                elif i % 2 == 0:
                    t = (vs[i], vs[i + 1], vs[i + 2])
                else:
                    t = (vs[i + 1], vs[i], vs[i + 2])
                tris.append(t)
        keep = [t for t in tris if not any(vbone[v[0]] in drop for v in t)]
        gone = [t for t in tris if any(vbone[v[0]] in drop for v in t)]
        # a mesh that was mostly head (hair, face) goes completely: its few
        # neck-weighted leftovers would float over the stump
        if tris and len(gone) > 0.6 * len(tris):
            gone, keep = tris, []
        kept += len(keep); removed += len(gone)
        mesh_tris.append([list(keep), gone, (skinref, mnorms, mnormidx)])

    # close the neck: edges a kept triangle shared with a removed one form
    # the rim of the hole; fill each rim loop with a fan (both windings)
    from collections import defaultdict
    def edges(t):
        return [(t[0][0], t[1][0]), (t[1][0], t[2][0]), (t[2][0], t[0][0])]
    gone_edges = set()
    for keep, gone, _ in mesh_tris:
        for t in gone:
            for a, b in edges(t):
                gone_edges.add((min(a, b), max(a, b)))
    rim = {}
    corner = {}
    for mi_, (keep, gone, _) in enumerate(mesh_tris):
        for t in keep:
            for v in t:
                corner.setdefault(v[0], (mi_, v))
            for a, b in edges(t):
                k = (min(a, b), max(a, b))
                if k in gone_edges:
                    rim[(a, b)] = mi_
    nxt = defaultdict(list)
    for a, b in rim:
        nxt[a].append(b)
    used = set(); caps = 0; cap_loops = []
    for start in list(nxt):
        if start in used:
            continue
        loop = [start]; used.add(start); cur = start
        while True:
            cands = [x for x in nxt[cur] if x not in used]
            if not cands:
                break
            cur = cands[0]; loop.append(cur); used.add(cur)
        if len(loop) < 3:
            continue
        mi_ = rim.get((loop[0], loop[1]), corner[loop[0]][0])
        cv = [corner[v][1] for v in loop]
        for i in range(1, len(cv) - 1):
            mesh_tris[mi_][0].append((cv[0], cv[i + 1], cv[i]))
            mesh_tris[mi_][0].append((cv[0], cv[i], cv[i + 1]))
            caps += 1
    if captex:
        stump = add_cap_texture(d, out, here, captex, parents[head], nverts, vinfo, vidx, nnorms, ninfo, nidx, mesh_tris)
    print('neck cap: %d triangles' % caps)

    for keep, gone, (skinref, mnorms, mnormidx) in mesh_tris:
        cmds = bytearray()
        for t in keep:
            cmds += struct.pack('<h', -3)
            for v in t:
                cmds += struct.pack('<4h', *v)
        cmds += struct.pack('<h', 0)
        while len(out) % 4:
            out += b'\0'
        off = here()
        out += cmds
        new_meshes.append((len(keep), off, skinref, mnorms, mnormidx))

    for tris, skinref, mnorms, mnormidx in cap_meshes:
        cmds = bytearray()
        for t in tris:
            cmds += struct.pack('<h', -3)
            for v in t:
                cmds += struct.pack('<4h', *v)
        cmds += struct.pack('<h', 0)
        while len(out) % 4:
            out += b'\0'
        off = here()
        out += cmds
        new_meshes.append((len(tris), off, skinref, mnorms, mnormidx))

    while len(out) % 4:
        out += b'\0'
    mesh_off = here()
    for m in new_meshes:
        out += struct.pack('<5i', *m)

    models_off = here()
    for j in range(nmodels):
        out += d[mi + j * 112:mi + j * 112 + 112]
    hl = bytearray(m0)
    nm = (m0[:64].split(b'\0')[0].decode() + '_headless')[:63].encode()
    hl[0:64] = nm + b'\0' * (64 - len(nm))
    struct.pack_into('<i', hl, 72, len(new_meshes))
    struct.pack_into('<i', hl, 76, mesh_off)
    if captex:
        struct.pack_into('<6i', hl, 80, *stump)
    out += hl

    # body part 0 now has one more option: later parts' base multiplies
    struct.pack_into('<3i', d, bpo + 64, nmodels + 1, base, models_off)
    mult = 1
    for i in range(nbp):
        o = bpi + i * 76
        n, b, m = struct.unpack_from('<3i', d, o + 64)
        struct.pack_into('<i', d, o + 68, mult)
        mult *= n

    d += out
    struct.pack_into('<i', d, 0x48, len(d))
    open(dst, 'wb').write(d)
    print('%s: headless body "%s" (%d triangles kept, %d removed with the head)' % (dst, nm.decode(), kept, removed))

main()
