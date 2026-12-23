"""lane.py: the widest and the shortest lanes past packs of the Heart of Rage on the navmesh (1 yd raster), without passing nearer than R to the given spawns."""
import sys, math, heapq
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks.mesh import MapMesh, world_to_recast, recast_to_world, _point_in_poly
M = MapMesh("/home/accoleon/wowmidnight/data/mmaps", 2825)
PK = {"k23": [(4618.7,-4888.3),(4617.3,-4894.1),(4619.6,-4899.1)], "30": [(4670.7,-4888.6)],
 "31": [(4740.8,-4886),(4740.2,-4882.5),(4738.8,-4874.9),(4740.4,-4879.3)],
 "35": [(4817.9,-4869.3),(4813.2,-4865.4),(4811.6,-4862.2),(4814.6,-4873.7),(4813.9,-4875.9)],
 "32": [(4859.1,-4864.5),(4854.1,-4862.6),(4853.5,-4865.8),(4853.1,-4859),(4854.6,-4868.3)]}
X0, X1, Y0, Y1 = 4560, 4860, -4935, -4835
ZMAX = 20
def raster():
    g = {}
    for ref in list(M.index.values()):
        t = M.tile(ref.x, ref.y)
        for poly in t.polys:
            vs = [t.verts[i] for i in poly[0]]
            w = [recast_to_world(v) for v in vs]
            if len(w) < 3 or max(p[0] for p in w) < X0 or min(p[0] for p in w) > X1 or max(p[1] for p in w) < Y0 or min(p[1] for p in w) > Y1: continue
            if ZMAX and sum(p[2] for p in w) / len(w) > ZMAX: continue
            for ix in range(math.ceil(min(p[0] for p in w)), math.floor(max(p[0] for p in w)) + 1):
                for iy in range(math.ceil(min(p[1] for p in w)), math.floor(max(p[1] for p in w)) + 1):
                    if _point_in_poly(iy, ix, vs):
                        d = [(1 / (0.1 + (p[0]-ix)**2 + (p[1]-iy)**2), p[2]) for p in w]
                        g.setdefault((ix, iy), []).append(sum(a*b for a, b in d) / sum(a for a, b in d))
    return g

G = raster()
def d(p, spawns): return min(math.hypot(p[0]-x, p[1]-y) for x, y in spawns)
def search(a, b, avoid, r, zmax=1.6):
    """shortest 8-connected walk a -> b, r yd clear of avoid; states carry the layer's height"""
    sa = min(((math.hypot(k[0]-a[0], k[1]-a[1]) + abs(z-a[2]), k, z) for k, v in G.items() for z in v if abs(k[0]-a[0]) < 5 and abs(k[1]-a[1]) < 5), default=None)
    if not sa: return None
    q = [(0, sa[1], sa[2], None)]; seen = {}
    while q:
        c, k, z, par = heapq.heappop(q); key = (k, round(z))
        if key in seen: continue
        seen[key] = par
        if math.hypot(k[0]-b[0], k[1]-b[1]) <= 1.5 and abs(z-b[2]) < 5:
            out = [(k, z)]; p = par
            while p: out.append((p[0], p[2])); p = seen[p[1]]
            return c, out[::-1]
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if dx or dy:
                    n = (k[0]+dx, k[1]+dy)
                    for nz in G.get(n, ()):
                        st = math.hypot(dx, dy)
                        if abs(nz-z) <= zmax*st and d(n, avoid) >= r and (n, round(nz)) not in seen:
                            heapq.heappush(q, (c + math.sqrt(dx*dx+dy*dy+(nz-z)**2), n, nz, (k, key, z)))
if __name__ == "__main__":
    print("cells", len(G))
    for name, a, b, pk in (("past 30", (4643,-4914,-24.4), (4708,-4880,-26.5), ["30"]), ("past 31", (4708,-4880,-26.5), (4775,-4868,-40), ["31"]),
                           ("past 35", (4780,-4868,-42), (4836,-4861.5,-54.3), ["35"])):
        av = [s for p in pk for s in PK[p]]; best = None
        for r in range(0, 30):
            w = search(a, b, av, r)
            if not w: break
            best = (r, w)
        if best: print(name, "widest", best[0], "yd, length", round(best[1][0], 1), "|", " ".join(f"{p[0]},{p[1]},{z:.0f}" for p, z in best[1][1][::4]))
        else: print(name, "no way")
    for y in range(-4845, -4925, -3):
        print(y, "".join("#" if (x, y) in G else "." for x in range(4640, 4850, 2)))
