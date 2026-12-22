"""The widest way (yards from the creatures) past the packs of route pulls 23 to 26 in the Heart of Rage on the navmesh. usage: python3 heart_clear.py"""
import sys,math,heapq,collections
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks import mesh
import glob
C=1.0; X0,X1,Y0,Y1=4500,4960,-4945,-4825
cells={}
def zp(P,x,y):
    best=None
    for i in range(1,len(P)-1):
        a,b,c=P[0],P[i],P[i+1]; d=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if abs(d)<1e-6: continue
        u=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/d; v=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/d; w=1-u-v
        z=u*a[2]+v*b[2]+w*c[2]; m=min(u,v,w)
        if best is None or m>best[0]: best=(m,z)
    return best[1] if best else P[0][2]
for f in glob.glob('/home/accoleon/wowmidnight/data/mmaps/2825_*.mmtile'):
    h,_=mesh.read_tile(f)
    a=mesh.recast_to_world(h['bmin']); b=mesh.recast_to_world(h['bmax'])
    if max(a[0],b[0])<X0 or min(a[0],b[0])>X1 or max(a[1],b[1])<Y0 or min(a[1],b[1])>Y1: continue
    h,p=mesh.read_tile(f,keep_payload=True); t=mesh._decode_tile(h,p,None)
    for vs,n,ar,ty in t.polys:
        if ty: continue
        P=[mesh.recast_to_world(t.verts[v]) for v in vs]
        z=sum(q[2] for q in P)/len(P)
        for cx in range(int(max(X0,min(q[0] for q in P))),int(min(X1,max(q[0] for q in P)))+1):
            for cy in range(int(max(Y0,min(q[1] for q in P)))-1,int(min(Y1,max(q[1] for q in P)))+1):
                s=[(P[(i+1)%len(P)][0]-P[i][0])*(cy-P[i][1])-(P[(i+1)%len(P)][1]-P[i][1])*(cx-P[i][0]) for i in range(len(P))]
                if all(v>=0 for v in s) or all(v<=0 for v in s): cells.setdefault((cx,cy),[]).append(zp(P,cx,cy))
import pickle,math,heapq,sys
P={23:[(4617,-4894),(4618.7,-4888.3),(4620,-4899)],24:[(4671,-4889)],25:[(4740,-4879),(4740,-4882),(4739,-4875),(4741,-4886)],26:[(4818,-4869),(4813,-4865),(4812,-4862),(4815,-4874),(4814,-4876)]}
def run(avoid,s,g):
    pts=[p for n in avoid for p in P[n]]
    cl=lambda c: min(math.dist(c,p) for p in pts)
    st=min(((c,z) for c,zs in cells.items() for z in zs if math.dist(c,s[:2])<3),key=lambda q:abs(q[1]-s[2])); 
    best={st:cl(st[0])}; prev={}; h=[(-best[st],0,st)]; done=set()
    # widest first
    while h:
        w,l,n=heapq.heappop(h)
        if n in done: continue
        done.add(n)
        if math.dist(n[0],g[:2])<3 and abs(n[1]-g[2])<6: break
        for dx in(-1,0,1):
            for dy in(-1,0,1):
                c=(n[0][0]+dx,n[0][1]+dy)
                for z in cells.get(c,()):
                    if abs(z-n[1])<=3.0 and (c,z)not in done:
                        nw=min(-w,cl(c)); 
                        if nw>best.get((c,z),-1): best[(c,z)]=nw; prev[(c,z)]=n; heapq.heappush(h,(-nw,l+1,(c,z)))
    else: print(avoid,'no path'); return
    print(avoid,'widest clearance %.1f yd'%best[n]); w0=best[n]
    # shortest with that clearance less 1
    for need in (w0-.5, min(w0-.5,17), min(w0-.5,14)):
        D={st:0};pv={};h=[(0,st)]
        while h:
            d,n=heapq.heappop(h)
            if d>D[n]: continue
            if math.dist(n[0],g[:2])<3 and abs(n[1]-g[2])<6: break
            for dx in(-1,0,1):
                for dy in(-1,0,1):
                    c=(n[0][0]+dx,n[0][1]+dy)
                    for z in cells.get(c,()):
                        if abs(z-n[1])<=3 and (cl(c)>=need or math.dist(c,s[:2])<5):
                            nd=d+math.hypot(dx,dy)
                            if nd<D.get((c,z),1e9): D[(c,z)]=nd; pv[(c,z)]=n; heapq.heappush(h,(nd,(c,z)))
        path=[n]
        while path[-1] in pv: path.append(pv[path[-1]])
        path=path[::-1]; print('   at %.1f yd: %.0f yd long'%(need,D[n]),[(c[0],c[1],round(z)) for c,z in path[::18]])
S=(4574.7,-4898.7,-7.28)
run([23],S,(4650,-4895,-23)); run([23,24],S,(4705,-4880,-26)); run([23,24,25],S,(4775,-4870,-41)); run([25],(4705,-4880,-26),(4775,-4870,-41)); run([26],(4775,-4870,-41),(4850,-4862,-54))
