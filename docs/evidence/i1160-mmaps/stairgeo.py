import math, collections, sys
# Item 1160: the spiral stair's collision triangles (generator --debugOutput map0033_32_27.obj), voxelised at cell 0.2666 with
# any winding, slope <= argv1, climb argv2: which surfaces join. Run in <out>/meshes.
R=[];T=[]
for line in open('map0033_32_27.obj'):
    if line.startswith('v '):
        a=line.split(); R.append((float(a[3]),float(a[1]),float(a[2])))  # world x,y,z
    elif line.startswith('f '):
        a=line.split()[1:4]; T.append(tuple(int(x.split('/')[0])-1 for x in a))
maxang=float(sys.argv[1]) if len(sys.argv)>1 else 60
# rasterize walkable tris (abs normal) into a 0.27 grid of surface heights
cs=0.2666
cells=collections.defaultdict(list)
def zat(p,x,y):
    (x1,y1,z1),(x2,y2,z2),(x3,y3,z3)=p
    d=(y2-y3)*(x1-x3)+(x3-x2)*(y1-y3)
    if abs(d)<1e-9: return None
    a=((y2-y3)*(x-x3)+(x3-x2)*(y-y3))/d; b=((y3-y1)*(x-x3)+(x1-x3)*(y-y3))/d; c=1-a-b
    if a<-1e-4 or b<-1e-4 or c<-1e-4: return None
    return a*z1+b*z2+c*z3
for t in T:
    p=[R[i] for i in t]
    if not all(-200<q[0]<-155 and 2150<q[1]<2200 and 95<q[2]<132 for q in p): continue
    u=[p[1][k]-p[0][k] for k in range(3)]; w=[p[2][k]-p[0][k] for k in range(3)]
    n=(u[1]*w[2]-u[2]*w[1], u[2]*w[0]-u[0]*w[2], u[0]*w[1]-u[1]*w[0]); L=math.sqrt(sum(c*c for c in n)) or 1
    if math.degrees(math.acos(min(1,abs(n[2])/L)))>maxang: continue
    xs=[q[0] for q in p]; ys=[q[1] for q in p]
    for i in range(int(min(xs)/cs)-1,int(max(xs)/cs)+2):
        for j in range(int(min(ys)/cs)-1,int(max(ys)/cs)+2):
            z=zat(p,(i+0.5)*cs,(j+0.5)*cs)
            if z is not None: cells[(i,j)].append(z)
# nodes: (i,j,z) ; connect 4-neighbours with |dz|<=climb
climb=float(sys.argv[2]) if len(sys.argv)>2 else 1.6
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
a=comp(-181.1,2185.1,98.6); b=comp(-177.9,2173.9,109.3); c=comp(-181.9,2185.4,114.7); d=comp(-142.0,2184.0,128.8)
print(f"maxang {maxang}: foot {a} floor109 {b} stair114 {c} walden {d} foot==floor109 {a==b} foot==stair114 {a==c}")
for p in [(-179.2,2184.5,104.74),(-180.9,2181.1,105.5),(-183.4,2167.6,108.6),(-176.6,2184.1,106.6),(-173.2,2181.2,109.9),(-168.8,2179.7,100.9)]:
    k=comp(*p); print(p, k, 'foot' if k==a else 'floor109' if k==b else '-')
