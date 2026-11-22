import math, collections, sys
exec(open('/tmp/rawmodel.py').read())
mid=0.5*64*533.33333333
pos=(17300.80859375, 14972.1865234375, 77.33799743652344); rot=(0.0,68.5,0.0)
R=rotZYX(math.radians(rot[1]),math.radians(rot[0]),math.radians(rot[2]))
def W(v):
    p=[sum(R[i][k]*v[k] for k in range(3))+pos[i] for i in range(3)]
    return (mid-p[0], mid-p[1], p[2])
mode=sys.argv[2]   # coll | all | collup (coll, as recast sees: up only)
maxang=float(sys.argv[3]); climb=float(sys.argv[4])
tris=[]
for line in open(sys.argv[1]):
    if not line.startswith('T '): continue
    a=line.split(); f1=int(a[3],16)
    v=[tuple(map(float,a[5+3*k:8+3*k])) for k in range(3)]
    w=[W(x) for x in v]
    if not all(-205<q[0]<-100 and 2145<q[1]<2205 and 90<q[2]<140 for q in w): continue
    render=(f1&0x20) and not (f1&0x04); coll=bool(f1&0x08) or bool(render)
    u=[w[1][k]-w[0][k] for k in range(3)]; t=[w[2][k]-w[0][k] for k in range(3)]
    n=(u[1]*t[2]-u[2]*t[1], u[2]*t[0]-u[0]*t[2], u[0]*t[1]-u[1]*t[0]); L=math.sqrt(sum(x*x for x in n)) or 1
    nz=n[2]/L
    if mode.startswith('coll') and not mode.startswith('collup') and not coll: continue
    if mode.startswith('collup') and (not coll or nz<=0): continue
    if math.degrees(math.acos(min(1,abs(nz))))>maxang: continue
    tris.append(w)
# appended: add M2 doodad collision (raw files) of map 33 near the stair, any winding
import struct
Bd='/home/accoleon/wowmidnight/stacks/active/slice-i1160/vmaps-work/ex1/Buildings/'
fb=open(Bd+'dir_bin/0033','rb').read(); o=0; m2=[]
while o < len(fb):
    fl, adt, uid = struct.unpack_from('<BBI', fb, o); o+=6
    ps=struct.unpack_from('<3f', fb, o); o+=12
    rt=struct.unpack_from('<3f', fb, o); o+=12
    sc,=struct.unpack_from('<f', fb, o); o+=4
    bd=None
    if fl & 1: bd=struct.unpack_from('<6f', fb, o); o+=24
    nn,=struct.unpack_from('<I', fb, o); o+=4
    nm=fb[o:o+nn].decode(); o+=nn
    if bd is None and abs(ps[0]-(mid+160))<60 and abs(ps[1]-(mid-2178))<40: m2.append((uid,nm,ps,rt,sc))
print("m2 near", len(m2))

if 'm2' in mode:
    seen=set()
    for uid,nm,ps,rt,sc in m2:
        if uid in seen: continue
        seen.add(uid)
        try: mf, gs = read_raw(Bd+nm)
        except Exception as e: continue
        RR=rotZYX(math.radians(rt[1]),math.radians(rt[0]),math.radians(rt[2]))
        for (mogp,gid,bb,ix,vs) in gs:
            WW=[]
            for v in vs:
                p=[sum(RR[i][k]*v[k]*sc for k in range(3))+ps[i] for i in range(3)]
                WW.append((mid-p[0], mid-p[1], p[2]))
            for t in range(0,len(ix),3):
                w=[WW[ix[t]],WW[ix[t+1]],WW[ix[t+2]]]
                u=[w[1][k]-w[0][k] for k in range(3)]; tt=[w[2][k]-w[0][k] for k in range(3)]
                n=(u[1]*tt[2]-u[2]*tt[1], u[2]*tt[0]-u[0]*tt[2], u[0]*tt[1]-u[1]*tt[0]); L=math.sqrt(sum(x*x for x in n)) or 1
                if math.degrees(math.acos(min(1,abs(n[2]/L))))<=maxang: tris.append(w)
cs=0.2666; cells=collections.defaultdict(list)
def zat(p,x,y):
    (x1,y1,z1),(x2,y2,z2),(x3,y3,z3)=p
    d=(y2-y3)*(x1-x3)+(x3-x2)*(y1-y3)
    if abs(d)<1e-9: return None
    a=((y2-y3)*(x-x3)+(x3-x2)*(y-y3))/d; b=((y3-y1)*(x-x3)+(x1-x3)*(y-y3))/d; c=1-a-b
    if a<-1e-4 or b<-1e-4 or c<-1e-4: return None
    return a*z1+b*z2+c*z3
for p in tris:
    xs=[q[0] for q in p]; ys=[q[1] for q in p]
    for i in range(int(min(xs)/cs)-1,int(max(xs)/cs)+2):
        for j in range(int(min(ys)/cs)-1,int(max(ys)/cs)+2):
            z=zat(p,(i+0.5)*cs,(j+0.5)*cs)
            if z is not None: cells[(i,j)].append(z)
nodes=[(i,j,z) for (i,j),zs in cells.items() for z in sorted(set(round(z,2) for z in zs))]
idx={}
for k,(i,j,z) in enumerate(nodes): idx.setdefault((i,j),[]).append((z,k))
par=list(range(len(nodes)))
def f(a):
    while par[a]!=a: par[a]=par[par[a]]; a=par[a]
    return a
for k,(i,j,z) in enumerate(nodes):
    for di,dj in ((1,0),(0,1)):
        for z2,k2 in idx.get((i+di,j+dj),[]):
            if abs(z2-z)<=climb: par[f(k)]=f(k2)
def comp(x,y,z):
    i,j=int(x/cs),int(y/cs); best=None
    for di in range(-2,3):
        for dj in range(-2,3):
            for z2,k in idx.get((i+di,j+dj),[]):
                if abs(z2-z)<1.0 and (best is None or abs(z2-z)<best[0]): best=(abs(z2-z),k)
    return f(best[1]) if best else None
a=comp(-181.1,2185.1,98.6); b=comp(-177.9,2173.9,109.3); c=comp(-181.9,2185.4,114.7)
print(f"{mode} slope<={maxang} climb {climb}: foot->floor109 {a is not None and a==b}  foot->stair114 {a is not None and a==c}  (tris {len(tris)})")
# closest approach between the foot and floor109 components
if a is not None and b is not None and a!=b:
    A=[(i,j,z) for k,(i,j,z) in enumerate(nodes) if f(k)==a]
    Bn=[(i,j,z) for k,(i,j,z) in enumerate(nodes) if f(k)==b]
    print(" foot comp bbox", min(x for x,_,_ in A)*cs, max(x for x,_,_ in A)*cs, min(y for _,y,_ in A)*cs, max(y for _,y,_ in A)*cs, min(z for *_,z in A), max(z for *_,z in A))
    print(" f109 comp bbox", min(x for x,_,_ in Bn)*cs, max(x for x,_,_ in Bn)*cs, min(y for _,y,_ in Bn)*cs, max(y for _,y,_ in Bn)*cs, min(z for *_,z in Bn), max(z for *_,z in Bn))
    bi=collections.defaultdict(list)
    for (i,j,z) in Bn: bi[(i,j)].append(z)
    best=[]
    for (i,j,z) in A:
        for di in range(-3,4):
            for dj in range(-3,4):
                for z2 in bi.get((i+di,j+dj),[]):
                    best.append((abs(z2-z)+0.27*math.hypot(di,dj), round(i*cs,1), round(j*cs,1), z, z2))
    best.sort(); print(" closest (cost, x, y, zA, zB):", best[:5])
if a is not None and b is not None and a!=b:
    low=sorted([(z, round(i*cs,1), round(j*cs,1)) for (i,j,z) in Bn if z<104])
    print(" f109 lowest:", low[:8], len(low))
    # foot comp nodes within 4 yd horizontally of those
    near=[]
    for z,x,y in low[:40]:
        for (i,j,zA) in A:
            d=math.hypot(i*cs-x, j*cs-y)
            if d<4: near.append((round(zA,2), round(i*cs,1), round(j*cs,1), z, x, y, round(d,1)))
    near.sort(key=lambda r: -r[0]); print(" foot nodes near the f109 base (zA,xA,yA,zB,xB,yB,d):", near[:6])
if len(sys.argv)>5 and sys.argv[5]=='path':
    import heapq
    s=comp.__defaults__ if False else None
    def nearest(x,y,z):
        i,j=int(x/cs),int(y/cs); best=None
        for di in range(-2,3):
            for dj in range(-2,3):
                for z2,k in idx.get((i+di,j+dj),[]):
                    if abs(z2-z)<1.0 and (best is None or abs(z2-z)<best[0]): best=(abs(z2-z),k)
        return best[1]
    st=nearest(*map(float,sys.argv[6:9])); en=nearest(*map(float,sys.argv[9:12]))
    prev={st:None}; q=[st]
    while q:
        nq=[]
        for k in q:
            if k==en: break
            i,j,z=nodes[k]
            for di,dj in ((1,0),(-1,0),(0,1),(0,-1)):
                for z2,k2 in idx.get((i+di,j+dj),[]):
                    if abs(z2-z)<=climb and k2 not in prev: prev[k2]=k; nq.append(k2)
        q=nq
    if en in prev:
        p=[]; k=en
        while k is not None: p.append(nodes[k]); k=prev[k]
        p=p[::-1]; print(" path", len(p), [ (round(i*cs,1),round(j*cs,1),z) for (i,j,z) in p[::8]])
    else: print(" no path")
la=comp(-134.4,2182.9,113.1); wa=comp(-142.0,2184.0,128.8)
print(f" landing->walden {la is not None and la==wa}  landing==foot {la==a}  walden==floor109 {wa==b}")
