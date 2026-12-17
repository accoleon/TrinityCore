import sys, math
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks.mesh import MapMesh, recast_to_world
m = MapMesh("/home/accoleon/wowmidnight/data/mmaps", 3004)
def flood(pt, limit=3000):
    a = m.anchor(pt, 7.0, True)
    if not a: return None
    start = (a.tile.x, a.tile.y, a.poly_index)
    seen = {start}; q=[start]
    while q and len(seen) < limit:
        tx, ty, p = q.pop()
        t = m.tile(tx, ty)
        for n in m._neighbours(t, p):
            if n not in seen: seen.add(n); q.append(n)
    return seen
def edges(seen):
    """boundary edges (neis==0) in world coords"""
    out=[]
    for tx,ty,p in seen:
        t=m.tile(tx,ty); pv,neis,_,_=t.polys[p]
        for e in range(len(pv)):
            if neis[e]==0:
                a=recast_to_world(t.verts[pv[e]]); b=recast_to_world(t.verts[pv[(e+1)%len(pv)]])
                out.append((a,b))
    return out
for name, pt in [("island", (377.3, 36.1, 530.4)), ("island2", (361.4, 40.9, 534.1)), ("pocket", (345.3, 28.7, 502.6)), ("floor", (358.4, 6.7, 516.4))]:
    s = flood(pt)
    if s is None: print(name, "no anchor"); continue
    vs=[recast_to_world(m.tile(tx,ty).verts[i]) for tx,ty,p in s for i in m.tile(tx,ty).polys[p][0]]
    print(name, "polys", len(s), "x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f" % (min(v[0] for v in vs),max(v[0] for v in vs),min(v[1] for v in vs),max(v[1] for v in vs),min(v[2] for v in vs),max(v[2] for v in vs)))
    globals()[name]=s
import pickle
pickle.dump({k:globals().get(k) for k in ("island","island2","pocket","floor")}, open("/tmp/i1823st/islands.pkl","wb"))
for name, pt in [("pocketA",(344.7,30.0,503.3)),("pocketB",(370,30,501.8)),("lower",(345.3,28.7,472.6))]:
    s=flood(pt)
    if s is None: print(name,"none"); continue
    vs=[recast_to_world(m.tile(tx,ty).verts[i]) for tx,ty,p in s for i in m.tile(tx,ty).polys[p][0]]
    print(name, "polys", len(s), "x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f" % (min(v[0] for v in vs),max(v[0] for v in vs),min(v[1] for v in vs),max(v[1] for v in vs),min(v[2] for v in vs),max(v[2] for v in vs)), "same as floor:", bool(s & floor), "as island:", bool(s & island))
