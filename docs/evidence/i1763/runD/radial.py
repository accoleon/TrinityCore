import sys, math
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks import mesh
m = mesh.MapMesh("/home/accoleon/wowmidnight/data/mmaps", 3004)
WELL = (205.824, -0.182379)
def layers(x, y):
    rc = mesh.world_to_recast((x, y, 0))
    out = set()
    for ref in m.tiles_for_point(rc):
        t = m.tile(ref.x, ref.y)
        if t is None: continue
        for i, (pv, _n, area, pt) in enumerate(t.polys):
            if pt != 0 or len(pv) < 3: continue
            p = [t.verts[k] for k in pv]
            if mesh._point_in_poly(rc[0], rc[2], p):
                h = mesh._surface_height(rc[0], rc[2], p)
                out.add(round(h if h is not None else sum(q[1] for q in p)/len(p), 1))
    return sorted(z for z in out if 510 < z < 545)
for x, y in [tuple(map(float, a.split(','))) for a in sys.argv[1:]]:
    d = math.hypot(x-WELL[0], y-WELL[1]); ux, uy = (WELL[0]-x)/d, (WELL[1]-y)/d
    print(f"== ({x},{y}) d={d:.1f}")
    prev = None
    for s in range(0, 40):
        t = s*0.75
        px, py = x+ux*t, y+uy*t
        L = layers(px, py)
        if L != prev: print(f"  r={d-t:5.1f} ({px:6.1f},{py:6.1f}) {L}")
        prev = L
