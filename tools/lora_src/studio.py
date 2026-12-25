import struct, numpy as np, math
def bone_mat(v):
    x,y,z,rx,ry,rz=v[:6]
    cx,sx_,cy,sy,cz,sz=math.cos(rx),math.sin(rx),math.cos(ry),math.sin(ry),math.cos(rz),math.sin(rz)
    R=np.array([[cy*cz, sx_*sy*cz-cx*sz, cx*sy*cz+sx_*sz],[cy*sz, sx_*sy*sz+cx*cz, cx*sy*sz-sx_*cz],[-sy, sx_*cy, cx*cy]])
    M=np.eye(4); M[:3,:3]=R; M[:3,3]=[x,y,z]; return M
def bones(d):
    nb,bi=struct.unpack_from('<2i',d,0x8c); out=[]
    for b in range(nb):
        o=bi+b*112; name=d[o:o+32].split(b'\0')[0].decode(); par=struct.unpack_from('<i',d,o+32)[0]
        val=struct.unpack_from('<6f',d,o+64); out.append((name,par,val))
    return out
def bind_world(d):
    W=[]
    for name,par,val in bones(d):
        M=bone_mat(val); W.append(W[par]@M if par>=0 else M)
    return np.array(W)
def model_verts(d, bodypart=None):
    """world (bind) positions of all vertices of every model"""
    W=bind_world(d); nbp,bpi=struct.unpack_from('<2i',d,0xcc); res=[]
    for i in range(nbp):
        if bodypart is not None and i!=bodypart: continue
        o=bpi+i*76; nmod,base,mi=struct.unpack_from('<3i',d,o+64)
        for k in range(nmod):
            mo=mi+k*112; nv,vii,vi=struct.unpack_from('<3i',d,mo+80)
            if nv==0: continue
            bone=np.frombuffer(d,np.uint8,nv,vii); v=np.frombuffer(d,np.float32,nv*3,vi).reshape(-1,3)
            res.append(np.array([ (W[b][:3,:3]@p + W[b][:3,3]) for b,p in zip(bone,v)]))
    return np.concatenate(res)
