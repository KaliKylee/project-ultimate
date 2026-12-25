import struct,os
HDR='<i i 64s i 3f 3f 3f 3f 3f i 22i'
def load(p):
    d=bytearray(open(p,'rb').read())
    return d
def hdr(d):
    # offsets: id(0) ver(4) name(8..72) length(72) eye(76) min(88) max(100) bbmin(112) bbmax(124) flags(136)
    f=struct.unpack_from('<22i',d,140)
    keys=['numbones','boneindex','numbonecontrollers','bonecontrollerindex','numhitboxes','hitboxindex','numseq','seqindex','numseqgroups','seqgroupindex','numtextures','textureindex','texturedataindex','numskinref','numskinfamilies','skinindex','numbodyparts','bodypartindex','numattachments','attachmentindex','soundtable','soundindex']
    return dict(zip(keys,f))
def textures(d):
    h=hdr(d); out=[]
    for i in range(h['numtextures']):
        o=h['textureindex']+i*80
        name=d[o:o+64].split(b'\0')[0].decode('latin1')
        flags,w,hh,idx=struct.unpack_from('<4i',d,o+64)
        out.append(dict(i=i,off=o,name=name,flags=flags,w=w,h=hh,index=idx))
    return out
def texfile(p):
    """return (bytes, texturelist) from the model holding textures (X.mdl or XT.mdl)"""
    d=load(p); t=textures(d)
    if not t:
        b=p[:-4]
        for c in (b+'t.mdl',b+'T.mdl'):
            if os.path.exists(c): d=load(c); t=textures(d); break
    return d,t
def bodyparts(d):
    h=hdr(d); out=[]
    for i in range(h['numbodyparts']):
        o=h['bodypartindex']+i*76
        name=d[o:o+64].split(b'\0')[0].decode('latin1'); nm,base,mi=struct.unpack_from('<3i',d,o+64)
        out.append((name,nm))
    return out
def texpixels(d,t):
    n=t['w']*t['h']; o=t['index']
    return bytes(d[o:o+n]), bytes(d[o+n:o+n+768])
def topng(d,t,path):
    from PIL import Image
    px,pal=texpixels(d,t); im=Image.frombytes('P',(t['w'],t['h']),px); im.putpalette(pal); im.convert('RGB').save(path)
