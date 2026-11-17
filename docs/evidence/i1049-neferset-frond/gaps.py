import sys, math
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks.mesh import MapMesh, recast_to_world, world_to_recast
X0,X1,Y0,Y1=-11040,-10870,-1450,-1220
mesh = MapMesh("/home/accoleon/wowmidnight/data/mmaps", 1)
keys=set()
for x in (X0,X1,(X0+X1)/2):
    for y in (Y0,Y1,(Y0+Y1)/2):
        for ref in mesh.tiles_for_point(world_to_recast((x,y,0))): keys.add((ref.x,ref.y))
polys={}
for k in keys:
    t=mesh.tile(*k)
    for i,(pv,neis,area,pt) in enumerate(t.polys):
        if pt!=0: continue
        c=recast_to_world(mesh.poly_centre((t,i)))
        if X0<=c[0]<=X1 and Y0<=c[1]<=Y1:
            polys[(k[0],k[1],i)]=([recast_to_world(t.verts[j]) for j in pv],area)
comp={};n=0
for key in polys:
    if key in comp: continue
    n+=1;st=[key];comp[key]=n
    while st:
        cur=st.pop();t=mesh.tile(cur[0],cur[1])
        for nb in mesh._neighbours(t,cur[2]):
            if nb in polys and nb not in comp: comp[nb]=n;st.append(nb)
def compof(pt):
    a=mesh.anchor(pt)
    return comp.get((a.tile.x,a.tile.y,a.poly_index)) if a else None
named={"ground":compof((-11000.0,-1255.0,13.3)),"terrace":compof((-10965.4,-1380.5,35.53)),"landing":compof((-10934.4,-1326.8,29.1)),"pocket":compof((-10965.4,-1380.5,10.81))}
print(named)
# sample points: verts + edge midpoints + centres, per comp
pts={}
for key,(ws,area) in polys.items():
    if area!=11: continue
    c=comp[key]; L=pts.setdefault(c,[])
    for i in range(len(ws)):
        a=ws[i];b=ws[(i+1)%len(ws)]
        L.append(a);L.append(((a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2))
size={}
for k,c in comp.items(): size[c]=size.get(c,0)+1
targets=[c for c in named.values()]
for name,c in named.items():
    best=[]
    for c2,L2 in pts.items():
        if c2==c: continue
        bd=None
        for p in pts[c]:
            for q in L2:
                dh=math.hypot(p[0]-q[0],p[1]-q[1]); dz=abs(p[2]-q[2])
                if dh<6 and dz<8:
                    score=dh+dz
                    if bd is None or score<bd[0]: bd=(score,dh,dz,p,q)
        if bd: best.append((bd,c2))
    best.sort()
    print(f"== {name} comp{c} size {size[c]}")
    for bd,c2 in best[:14]:
        tag=[k for k,v in named.items() if v==c2]
        print(f"  -> comp{c2}{tag} size {size[c2]} dh {bd[1]:.1f} dz {bd[2]:.1f} from ({bd[3][0]:.1f},{bd[3][1]:.1f},{bd[3][2]:.1f}) to ({bd[4][0]:.1f},{bd[4][1]:.1f},{bd[4][2]:.1f})")
