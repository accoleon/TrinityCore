"""A* over the nav-links polygon graph, Detour-like (cost = centre distance, heuristic = straight line to the goal):
how many nodes until the goal is reached, and the corridor's first polygons' direction."""
import heapq, math, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/nav-links")
from navlinks.mesh import MapMesh

mesh = MapMesh("/home/accoleon/wowmidnight/data/mmaps", 2825)
def anchor(p):
    a = mesh.anchor(p, 7.0, True)
    assert a, p
    return a
def centre(key):
    t = mesh.tile(key[0], key[1]); return mesh.poly_centre((t, key[2]))
def run(sx, ex, label, door=None):
    s = anchor(sx); e = anchor(ex)
    sk = (s.tile.x, s.tile.y, s.poly_index); gk = (e.tile.x, e.tile.y, e.poly_index)
    goal = centre(gk)
    h = lambda c: math.dist(c, goal)
    openq = [(h(centre(sk)), 0.0, sk)]; g = {sk: 0.0}; parent = {}; closed = 0
    best = (h(centre(sk)), sk)
    while openq:
        f, gc, k = heapq.heappop(openq)
        if gc > g.get(k, 1e18): continue
        closed += 1
        hk = h(centre(k))
        if hk < best[0]: best = (hk, k)
        if k == gk: break
        t = mesh.tile(k[0], k[1])
        for n in mesh._neighbours(t, k[2]):
            c = gc + math.dist(centre(k), centre(n))
            if door and math.dist(centre(n), door) < 6: c += 10000
            if c < g.get(n, 1e18):
                g[n] = c; parent[n] = k; heapq.heappush(openq, (c + h(centre(n)), c, n))
    end = gk if gk in g else best[1]
    chain = [end]
    while chain[-1] != sk: chain.append(parent[chain[-1]])
    chain.reverse()
    print(label, "reached" if gk in g else "NOT reached", "closed nodes", closed, "touched", len(g),
          "polys", len(chain), "cost", round(g.get(end, 0)), "poly74 centre", [round(v) for v in centre(chain[min(73, len(chain)-1)])])
H = (4218.0, -5233.0, 109.0); S = (4587.8, -5210.6, 52.2)
run(H, S, "Hoardmonger->Sentinel plain")
run(H, S, "Hoardmonger->Sentinel cave door costed", door=(4524.8, -4906.1, 13.6))
