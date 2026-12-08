# Offline Detour flood fill of map 3004 (dev-tools/nav-links reader): the navmesh component of each named point and the nearest polygons between them. python3 -I navmesh-components.py
import sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/nav-links')
from navlinks.mesh import MapMesh, recast_to_world
m = MapMesh('/home/accoleon/wowmidnight/data/mmaps', 3004)
def comp(pt):
    a = m.anchor(pt)
    if not a: return None
    start=(a.tile.x,a.tile.y,a.poly_index); seen={start}; fr=[start]
    while fr:
        c=fr.pop()
        t=m.tile(c[0],c[1])
        for n in m._neighbours(t,c[2]):
            if n not in seen: seen.add(n); fr.append(n)
    return seen
pts = {'camp':(696.4,452.7,451.7),'entr':(679.85,116.85,468.45),'sszorak':(388.6,405.6,528.2),'ledge':(696.4,378.7,451.5)}
comps={k:comp(v) for k,v in pts.items()}
for k,c in comps.items():
    if not c: print(k,'no anchor'); continue
    ws=[recast_to_world(m.poly_centre((m.tile(x,y),p))) for x,y,p in c]
    xs=[w[0] for w in ws]; ys=[w[1] for w in ws]; zs=[w[2] for w in ws]
    print(k,len(c),'x',round(min(xs)),round(max(xs)),'y',round(min(ys)),round(max(ys)),'z',round(min(zs)),round(max(zs)), {k2: bool(comps[k2] and next(iter(comps[k2])) in c) for k2 in comps})
import math
def cents(c): return [recast_to_world(m.poly_centre((m.tile(x,y),p))) for x,y,p in c]
main=cents(comps['entr'])
for k in ('camp','sszorak'):
    isl=cents(comps[k])
    best=sorted(((math.dist(a,b),a,b) for a in isl for b in main))[:6]
    for d,a,b in best: print(k, round(d,1), tuple(round(v,1) for v in a), '->', tuple(round(v,1) for v in b))
    # nearest in 2D with z within 6
    best2=sorted(((math.dist(a[:2],b[:2]),a,b) for a in isl for b in main if abs(a[2]-b[2])<6))[:4]
    for d,a,b in best2: print(k,'2d', round(d,1), tuple(round(v,1) for v in a), '->', tuple(round(v,1) for v in b))
