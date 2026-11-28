"""Item 1266: the Nalorakk arena's walkable floor from data/mmaps (map 2825). A flood fill over the navmesh polygons
from Nalorakk's spawn (246404, 5015.96, -4846.00, -23.41), kept to polygons whose centre is within 3 yd of the arena
floor and 70 yd of the spawn; a 1 yd grid of points inside those polygons is the floor. For each candidate centre
(a 1 yd grid over the floor) the largest radius whose whole disc is floor; the best centre and radius are printed,
with the floor extent and the distances of the Nalorakk and Zul'jarra spawns to that centre."""
import math, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks.mesh import MapMesh

mesh = MapMesh("/home/accoleon/wowmidnight/data/mmaps", 2825)
spawn = (5015.96, -4846.00, -23.41)
zuljarra = (4957.34, -4844.57)
a = mesh.anchor(spawn, 7.0, True)
start = (a.tile.x, a.tile.y, a.poly_index)
def poly(k):
    t = mesh.tile(k[0], k[1])
    return [(t.verts[i][2], t.verts[i][0], t.verts[i][1]) for i in t.polys[k[2]][0]]   # Recast (y, z, x) -> world
def centre(k):
    p = poly(k); return tuple(sum(v[j] for v in p) / len(p) for j in range(3))
seen = {start}; todo = [start]; polys = []
while todo:
    k = todo.pop(); polys.append(poly(k))
    for n in mesh._neighbours(mesh.tile(k[0], k[1]), k[2]):
        if n in seen: continue
        cn = centre(n)
        if abs(cn[2] - spawn[2]) <= 3.0 and math.dist(cn[:2], spawn[:2]) <= 70.0:
            seen.add(n); todo.append(n)
def inside(px, py, pts):
    c = False; j = len(pts) - 1
    for i in range(len(pts)):
        xi, yi = pts[i][0], pts[i][1]; xj, yj = pts[j][0], pts[j][1]
        if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi: c = not c
        j = i
    return c
xs = [v[0] for p in polys for v in p]; ys = [v[1] for p in polys for v in p]
floor = set()
for gx in range(int(min(xs)), int(max(xs)) + 1):
    for gy in range(int(min(ys)), int(max(ys)) + 1):
        if any(inside(gx, gy, p) for p in polys): floor.add((gx, gy))
print(f"polygons {len(polys)}, floor points {len(floor)}, x {min(xs):.1f}..{max(xs):.1f}, y {min(ys):.1f}..{max(ys):.1f}")
def disc(cx, cy):
    r = 0
    while all((cx + dx, cy + dy) in floor for dx in range(-r - 1, r + 2) for dy in range(-r - 1, r + 2) if dx * dx + dy * dy <= (r + 1) ** 2):
        r += 1
    return r
best = max(((disc(x, y), x, y) for (x, y) in floor), key=lambda t: (t[0], -math.dist((t[1], t[2]), spawn[:2])))
r, cx, cy = best
print(f"largest floor disc: centre ({cx}, {cy}) radius {r} yd; Nalorakk spawn {math.dist((cx, cy), spawn[:2]):.1f} yd, Zul'jarra {math.dist((cx, cy), zuljarra):.1f} yd from it")
for c in [(round((min(xs) + max(xs)) / 2), round((min(ys) + max(ys)) / 2)), (round(spawn[0]), round(spawn[1]))]:
    print(f"disc at {c}: {disc(*c)} yd")
