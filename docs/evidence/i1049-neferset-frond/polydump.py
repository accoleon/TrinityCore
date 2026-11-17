import sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks.mesh import MapMesh, recast_to_world, world_to_recast
X0, X1, Y0, Y1 = [float(v) for v in sys.argv[1:5]]
ZMIN = float(sys.argv[5]) if len(sys.argv) > 5 else -1e9
mesh = MapMesh("/home/accoleon/wowmidnight/data/mmaps", 1)
# tiles touching box
keys=set()
for x in (X0, X1, (X0+X1)/2):
    for y in (Y0, Y1, (Y0+Y1)/2):
        for ref in mesh.tiles_for_point(world_to_recast((x, y, 0))):
            keys.add((ref.x, ref.y))
def inbox(c, m=0):
    return X0-m <= c[0] <= X1+m and Y0-m <= c[1] <= Y1+m
polys = {}
for k in keys:
    t = mesh.tile(*k)
    for i,(pv,neis,area,pt) in enumerate(t.polys):
        if pt != 0: continue
        c = recast_to_world(mesh.poly_centre((t,i)))
        if inbox(c, 40):
            ws=[recast_to_world(t.verts[j]) for j in pv]
            polys[(k[0],k[1],i)] = (c, ws, area)
# components within the region (polys in box+40)
comp = {}
n=0
for key in polys:
    if key in comp: continue
    n+=1; stack=[key]; comp[key]=n
    while stack:
        cur=stack.pop()
        t=mesh.tile(cur[0],cur[1])
        for nb in mesh._neighbours(t, cur[2]):
            if nb in polys and nb not in comp:
                comp[nb]=n; stack.append(nb)
sizes={}
for k,c in comp.items(): sizes[c]=sizes.get(c,0)+1
for key,(c,ws,area) in sorted(polys.items(), key=lambda kv:(comp[kv[0]],kv[1][0][2])):
    if not inbox(c) or c[2] < ZMIN: continue
    zs=[w[2] for w in ws]
    print(f"comp{comp[key]:>3}(n={sizes[comp[key]]:>4}) poly {key[2]:>5} area {area:>2} centre ({c[0]:.1f},{c[1]:.1f},{c[2]:.1f}) z {min(zs):.1f}..{max(zs):.1f} verts " + " ".join(f"({w[0]:.1f},{w[1]:.1f},{w[2]:.1f})" for w in ws))
