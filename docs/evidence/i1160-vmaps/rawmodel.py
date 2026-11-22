import struct, math, sys
def read_raw(path):
    f=open(path,'rb').read(); o=0
    assert f[:8].startswith(b'VMAP'); o=8
    nvec, ngroups, root, flags = struct.unpack_from('<IIII', f, o); o+=16
    groups=[]
    for g in range(ngroups):
        mogp, gid = struct.unpack_from('<II', f, o); o+=8
        bb=struct.unpack_from('<6f', f, o); o+=24
        liq,=struct.unpack_from('<I', f, o); o+=4
        assert f[o:o+4]==b'GRP ', (path, g, f[o:o+4]); o+=4
        bs, branches = struct.unpack_from('<iI', f, o); o+=8
        o+=4*branches
        assert f[o:o+4]==b'INDX'; o+=4
        bs, n = struct.unpack_from('<iI', f, o); o+=8
        idx=struct.unpack_from('<%dI'%n, f, o); o+=4*n
        assert f[o:o+4]==b'VERT'; o+=4
        bs, nv = struct.unpack_from('<iI', f, o); o+=8
        vs=[struct.unpack_from('<3f', f, o+12*i) for i in range(nv)]; o+=12*nv
        if liq & 3:
            assert f[o:o+4]==b'LIQU'; o+=4
            bs,=struct.unpack_from('<i', f, o); o+=4+bs
        groups.append((mogp, gid, bb, idx, vs))
    return flags, groups
def rotZYX(z,y,x):
    cz,sz,cy,sy,cx,sx=math.cos(z),math.sin(z),math.cos(y),math.sin(y),math.cos(x),math.sin(x)
    Rz=[[cz,-sz,0],[sz,cz,0],[0,0,1]]; Ry=[[cy,0,sy],[0,1,0],[-sy,0,cy]]; Rx=[[1,0,0],[0,cx,-sx],[0,sx,cx]]
    mm=lambda A,B:[[sum(A[i][k]*B[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
    return mm(mm(Rz,Ry),Rx)
