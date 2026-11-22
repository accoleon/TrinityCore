import struct, math, sys, collections
exec(open('/tmp/rawmodel.py').read())
B='/home/accoleon/wowmidnight/data/Buildings/'
f=open(B+'dir_bin/0033','rb').read(); o=0; spawns={}
while o < len(f):
    flags, adt, uid = struct.unpack_from('<BBI', f, o); o+=6
    pos=struct.unpack_from('<3f', f, o); o+=12
    rot=struct.unpack_from('<3f', f, o); o+=12
    scale,=struct.unpack_from('<f', f, o); o+=4
    bound=None
    if flags & 1: bound=struct.unpack_from('<6f', f, o); o+=24
    n,=struct.unpack_from('<I', f, o); o+=4
    name=f[o:o+n].decode(); o+=n
    spawns[(uid,name)]=(flags,pos,rot,scale,bound)
mid=0.5*64*533.33333333
box=(-186,-168,2164,2190,96,112)
cx,cy=mid-(-178),mid-2178
res=collections.defaultdict(lambda: collections.Counter())
for (uid,name),(flags,pos,rot,scale,bound) in spawns.items():
    if bound:
        if not (bound[0]-1<=cx<=bound[3]+1 and bound[1]-1<=cy<=bound[4]+1): continue
    elif abs(pos[0]-cx)>30 or abs(pos[1]-cy)>30: continue
    try: mflags, groups = read_raw(B+name)
    except Exception as e: print('skip',name,e); continue
    R=rotZYX(math.radians(rot[1]),math.radians(rot[0]),math.radians(rot[2]))
    det=(R[0][0]*(R[1][1]*R[2][2]-R[1][2]*R[2][1])-R[0][1]*(R[1][0]*R[2][2]-R[1][2]*R[2][0])+R[0][2]*(R[1][0]*R[2][1]-R[1][1]*R[2][0]))
    for gi,(mogp,gid,bb,idx,vs) in enumerate(groups):
        W=[]
        for v in vs:
            p=[sum(R[i][k]*v[k]*scale for k in range(3))+pos[i] for i in range(3)]
            W.append((mid-p[0], mid-p[1], p[2]))
        for t in range(0,len(idx),3):
            a,b,c=W[idx[t]],W[idx[t+1]],W[idx[t+2]]
            mx=(a[0]+b[0]+c[0])/3; my=(a[1]+b[1]+c[1])/3; mz=(a[2]+b[2]+c[2])/3
            if not (box[0]<mx<box[1] and box[2]<my<box[3] and box[4]<mz<box[5]): continue
            u=[b[k]-a[k] for k in range(3)]; w=[c[k]-a[k] for k in range(3)]
            nz=u[0]*w[1]-u[1]*w[0]; L=math.sqrt((u[1]*w[2]-u[2]*w[1])**2+(u[2]*w[0]-u[0]*w[2])**2+nz**2) or 1
            ang=math.degrees(math.acos(min(1,abs(nz)/L)))
            key=(name, uid, gi, hex(mogp), 'M2' if mflags&1 else 'WMO', round(det,2), tuple(round(x,1) for x in rot), round(scale,3))
            res[key]['gentle_'+('up' if nz>0 else 'down') if ang<56 else 'steep']+=1
for k,v in sorted(res.items(), key=lambda kv:-sum(kv[1].values())): print(k, dict(v))
