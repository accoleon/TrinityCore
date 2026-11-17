exec(open(__file__.replace("chain.py","gaps.py")).read().split("size={}")[0])
import heapq
size={}
for k,c in comp.items(): size[c]=size.get(c,0)+1
# grid-bucket points for speed
from collections import defaultdict
B=4.0
buck=defaultdict(list)
for c,L in pts.items():
    for p in L: buck[(int(p[0]//B),int(p[1]//B))].append((c,p))
best={}
for (bx,by),L in buck.items():
    for dx in (-1,0,1):
        for dy in (-1,0,1):
            for c1,p in L:
                for c2,q in buck.get((bx+dx,by+dy),()):
                    if c1>=c2: continue
                    dh=math.hypot(p[0]-q[0],p[1]-q[1]); dz=abs(p[2]-q[2])
                    if dh<=4 and dz<=6:
                        s=dh+1.5*dz
                        if (c1,c2) not in best or s<best[(c1,c2)][0]: best[(c1,c2)]=(s,dh,dz,p,q)
adj=defaultdict(list)
for (a,b),v in best.items(): adj[a].append((b,v,False)); adj[b].append((a,v,True))
src,dst=named["ground"],named["terrace"]
dist={src:0};prev={};h=[(0,src)]
while h:
    d,u=heapq.heappop(h)
    if d>dist[u]: continue
    for v,e,rev in adj[u]:
        nd=d+e[0]
        if nd<dist.get(v,1e9): dist[v]=nd;prev[v]=(u,e,rev);heapq.heappush(h,(nd,v))
for t in (dst,named["pocket"],named["landing"]):
  print("target",t,"reachable",t in dist)
  if t in dist:
    u=t;chain=[]
    while u!=src:
        p,e,rev=prev[u];a,b=(e[4],e[3]) if rev else (e[3],e[4]);chain.append((p,u,e[1],e[2],a,b));u=p
    for p,u,dh,dz,a,b in reversed(chain):
        print(f"  comp{p}(n={size[p]}) -> comp{u}(n={size[u]}) dh {dh:.1f} dz {dz:.1f} ({a[0]:.1f},{a[1]:.1f},{a[2]:.1f}) -> ({b[0]:.1f},{b[1]:.1f},{b[2]:.1f})")
