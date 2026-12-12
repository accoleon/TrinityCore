import sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks import mesh
m = mesh.MapMesh("/home/accoleon/wowmidnight/data/mmaps", 3004)
def layers(x, y, lo, hi):
    rc = mesh.world_to_recast((x, y, 0))
    out = set()
    for ref in m.tiles_for_point(rc):
        t = m.tile(ref.x, ref.y)
        if t is None: continue
        for (pv, _n, area, pt) in t.polys:
            if pt != 0 or len(pv) < 3: continue
            p = [t.verts[k] for k in pv]
            if mesh._point_in_poly(rc[0], rc[2], p):
                h = mesh._surface_height(rc[0], rc[2], p)
                out.add(round(h if h is not None else sum(q[1] for q in p)/len(p), 1))
    return sorted(z for z in out if lo < z < hi)
x0, x1, step, lo, hi = map(float, sys.argv[1:6])
x = x0
while x <= x1:
    ys = [y/2 for y in range(-60, 61) if layers(x, y/2, lo, hi)]
    zs = layers(x, 0, lo, hi)
    print(f"x={x:6.1f} y[{min(ys) if ys else None}..{max(ys) if ys else None}] n={len(ys)} z@y0={zs}")
    x += step
