"""dp_gather_textures.py OUT.pkl - every world texture the campaign's and the mod's maps use:
name -> (rgb HxWx3 uint8, palette index HxW uint8), from the map itself (embedded) or
the WADs (mod WADs first, then Half-Life's)."""
import struct, sys, glob, pickle
import numpy as np

def miptex(d, base):
    w, h = struct.unpack_from('<II', d, base + 16)
    o0, o1, o2, o3 = struct.unpack_from('<IIII', d, base + 24)
    if not w or not h or not o0 or w > 4096 or h > 4096 or w % 16 or h % 16:
        return None
    idx = np.frombuffer(d, np.uint8, w * h, base + o0).reshape(h, w)
    pal = np.frombuffer(d, np.uint8, 768, base + o3 + (w // 8) * (h // 8) + 2).reshape(256, 3)
    return pal[idx].copy(), idx.copy()

def wad(path):
    d = open(path, 'rb').read(); n, off = struct.unpack_from('<4xii', d, 0); out = {}
    for i in range(n):
        fp, _, _, typ, comp = struct.unpack_from('<iiiBB', d, off + i * 32)
        nm = d[off + i * 32 + 16:off + i * 32 + 32].split(b'\0')[0].decode('latin1').lower()
        if typ == 0x43 and not comp:
            t = miptex(d, fp)
            if t: out[nm] = t
    return out

def bsp(path):
    d = open(path, 'rb').read(); used, emb = set(), {}
    if struct.unpack_from('<i', d, 0)[0] != 30: return used, emb
    off, ln = struct.unpack_from('<ii', d, 4 + 16)
    n = struct.unpack_from('<i', d, off)[0]
    for i in range(n):
        mo = struct.unpack_from('<i', d, off + 4 + 4 * i)[0]
        if mo < 0: continue
        b = off + mo; nm = d[b:b + 16].split(b'\0')[0].decode('latin1').lower()
        used.add(nm)
        if struct.unpack_from('<I', d, b + 24)[0]:
            t = miptex(d, b)
            if t: emb.setdefault(nm, t)
    return used, emb

if __name__ == '__main__':
    # dp_gather_textures.py OUT.pkl GAME_DIR VALVE_DIR   (or: --wads OUT.pkl WAD... for Delta Particles' WADs)
    if sys.argv[1] == '--wads':
        dp = {}
        for w in sys.argv[3:]: dp.update(wad(w))
        pickle.dump(dp, open(sys.argv[2], 'wb')); print(len(dp), 'textures'); sys.exit(0) - the game's maps (a map in GAME_DIR wins over
    # Half-Life's of the same name) and their textures (embedded, game WADs, Half-Life WADs)
    out, game, valve = sys.argv[1], sys.argv[2], sys.argv[3]
    import os
    maps = {}
    for m in glob.glob(valve + '/maps/*.bsp') + glob.glob(game + '/maps/*.bsp'):
        maps[os.path.basename(m).lower()] = m
    wads = {}
    for w in glob.glob(game + '/*.wad') + [valve + '/halflife.wad', valve + '/liquids.wad', valve + '/xeno.wad']:
        if os.path.basename(w).lower() in ('decals.wad', 'tempdecal.wad'): continue
        for k, v in wad(w).items(): wads.setdefault(k, v)
    used, emb, where = set(), {}, {}
    for name, m in sorted(maps.items()):
        u, e = bsp(m); used |= u
        for t in u: where.setdefault(t, []).append(name[:-4])
        for k, v in e.items(): emb.setdefault(k, v)
    tex, missing = {}, []
    for n in sorted(used):
        t = emb.get(n) or wads.get(n)
        if t is None: missing.append(n); continue
        tex[n] = t
    print(len(maps), 'maps,', len(used), 'textures used,', len(tex), 'found,', len(missing), 'missing:', missing[:20])
    pickle.dump(tex, open(out, 'wb'))
    pickle.dump(where, open(out.replace('.pkl', '_where.pkl'), 'wb'))
