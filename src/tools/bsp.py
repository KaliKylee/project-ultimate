import struct, re
class BSP:
    def __init__(s, f):
        d = s.d = open(f, 'rb').read()
        s.l = [struct.unpack_from('<2i', d, 4+i*8) for i in range(15)]
    def lump(s, i): o, l = s.l[i]; return s.d[o:o+l]
    def entities(s):
        txt = s.lump(0).split(b'\0')[0].decode('latin1')
        ents = []
        for blk in re.findall(r'\{([^}]*)\}', txt):
            ents.append(dict(re.findall(r'"([^"]*)"\s*"([^"]*)"', blk)))
        return ents
    def texnames(s):
        o, l = s.l[2]; d = s.d; n, = struct.unpack_from('<i', d, o)
        return [d[o+off:o+off+16].split(b'\0')[0].decode('latin1') if off >= 0 else '' for off in struct.unpack_from('<%di' % n, d, o+4)]
    def faces(s):
        """yield (texname, center, normal, verts) for every face"""
        d = s.d
        verts = [struct.unpack_from('<3f', d, s.l[3][0]+i*12) for i in range(s.l[3][1]//12)]
        planes = [struct.unpack_from('<4fi', d, s.l[1][0]+i*20) for i in range(s.l[1][1]//20)]
        edges = [struct.unpack_from('<2H', d, s.l[12][0]+i*4) for i in range(s.l[12][1]//4)]
        sedges = struct.unpack_from('<%di' % (s.l[13][1]//4), d, s.l[13][0])
        texinfo = [struct.unpack_from('<8f2i', d, s.l[6][0]+i*40) for i in range(s.l[6][1]//40)]
        names = s.texnames()
        for i in range(s.l[7][1]//20):
            pl, side, fe, ne, ti = struct.unpack_from('<HhiHh', d, s.l[7][0]+i*20)
            vs = []
            for k in range(ne):
                e = sedges[fe+k]
                vs.append(verts[edges[e][0]] if e >= 0 else verts[edges[-e][1]])
            c = tuple(sum(v[j] for v in vs)/len(vs) for j in range(3))
            n = planes[pl][:3]
            if side: n = tuple(-x for x in n)
            yield names[texinfo[ti][8]].lower(), c, n, vs, texinfo[ti]

def point_contents(b, p):
    d=b.d
    if not hasattr(b,'_nodes'):
        b._planes=[struct.unpack_from('<4fi',d,b.l[1][0]+i*20) for i in range(b.l[1][1]//20)]
        b._nodes=[struct.unpack_from('<i2h6h2H',d,b.l[5][0]+i*24) for i in range(b.l[5][1]//24)]
        b._leafs=[struct.unpack_from('<i',d,b.l[10][0]+i*28)[0] for i in range(b.l[10][1]//28)]
    n=0
    while n>=0:
        nd=b._nodes[n]; pl=b._planes[nd[0]]
        dist=pl[0]*p[0]+pl[1]*p[1]+pl[2]*p[2]-pl[3]
        n=nd[1] if dist>=0 else nd[2]
    return b._leafs[-n-1]

def sees_sky(b, p):
    for z in range(int(p[2])+4, int(p[2])+8192, 16):
        c=point_contents(b,(p[0],p[1],z))
        if c==-6: return True
        if c==-2: return False
    return False
