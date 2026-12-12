import sys, math
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks import mesh
m = mesh.MapMesh("/home/accoleon/wowmidnight/data/mmaps", 3004)
WELL = (205.824, -0.182379, 521.871)
pts = [(158.43,-25.60),(163.50,-32.00),(178.76,-44.99),(232.51,-46.26),(238.62,-41.28),
       (149.18,-49.46),(196.58,-74.79),(214.59,-75.27),(222.53,-75.34),(247.14,-63.02),(141.88,-43.80),
       (158.44,25.52),(163.60,32.46),(178.73,45.16),(231.95,46.41),(238.51,41.50),
       (148.96,49.45),(198.34,70.81),(213.49,70.81),(219.17,69.98),(244.62,60.48),(141.88,43.80)]
def layers(x, y):
    rc = mesh.world_to_recast((x, y, 0))
    out = []
    for ref in m.tiles_for_point(rc):
        t = m.tile(ref.x, ref.y)
        if t is None: continue
        for i, (pv, _n, area, pt) in enumerate(t.polys):
            if pt != 0 or len(pv) < 3: continue
            p = [t.verts[k] for k in pv]
            if mesh._point_in_poly(rc[0], rc[2], p):
                h = mesh._surface_height(rc[0], rc[2], p)
                out.append((round(h if h is not None else sum(q[1] for q in p)/len(p), 2), area))
    return sorted(set(out))
well = m.anchor(WELL, tolerance=5)
print("well anchor", well and well.vertical_distance)
for x, y in pts:
    L = [l for l in layers(x, y) if 515 < l[0] < 545]
    d = math.hypot(x-WELL[0], y-WELL[1])
    res = []
    for z, area in L:
        a = m.anchor((x, y, z), tolerance=1.0)
        v, n, path = m.find_path(a, well) if a and well else ("noanchor", 0, [])
        res.append(f"z={z:.2f} a{area} {v}/{n}")
    print(f"({x:7.2f},{y:7.2f}) d={d:5.1f} layers: {'; '.join(res) if res else 'NONE (nearest: ' + str(layers(x,y)[:4]) + ')'}")
