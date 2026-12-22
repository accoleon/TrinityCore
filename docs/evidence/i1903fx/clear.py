"""Which packs of the route the party can leave standing: for a pack left out, every walk of the pulls round it - pack to pack in route order, each pack to the stand, the
party's way on - on the navmesh (1 yd cells) with 20 yd kept from its creatures. The aggro radius is about 15 yd plus both reaches (16.5). usage: uv run ... clear.py"""
import glob, heapq, math, sys
ROOT = '/home/accoleon/wowmidnight'; sys.path.insert(0, ROOT + '/dev-tools/nav-links')
from navlinks import mesh
import simlib as Z, forces as F
S = Z.S; X0, X1, Y0, Y1 = 4080, 4620, -5720, -4950; cells = {}
def zp(P, x, y):
    best = None
    for i in range(1, len(P) - 1):
        a, b, c = P[0], P[i], P[i + 1]; d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
        if abs(d) < 1e-6: continue
        u = ((b[1] - c[1]) * (x - c[0]) + (c[0] - b[0]) * (y - c[1])) / d; v = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / d; w = 1 - u - v; m = min(u, v, w)
        if best is None or m > best[0]: best = (m, u * a[2] + v * b[2] + w * c[2])
    return best[1] if best else P[0][2]
for f in glob.glob(ROOT + '/data/mmaps/2825_*.mmtile'):
    h, _ = mesh.read_tile(f); a, b = mesh.recast_to_world(h['bmin']), mesh.recast_to_world(h['bmax'])
    if max(a[0], b[0]) < X0 or min(a[0], b[0]) > X1 or max(a[1], b[1]) < Y0 or min(a[1], b[1]) > Y1: continue
    h, p = mesh.read_tile(f, keep_payload=True); t = mesh._decode_tile(h, p, None)
    for vs, n, ar, ty in t.polys:
        if ty: continue
        P = [mesh.recast_to_world(t.verts[v]) for v in vs]; k = len(P)
        for cx in range(int(max(X0, min(q[0] for q in P))), int(min(X1, max(q[0] for q in P))) + 1):
            for cy in range(int(max(Y0, min(q[1] for q in P))) - 1, int(min(Y1, max(q[1] for q in P))) + 1):
                s = [(P[(i + 1) % k][0] - P[i][0]) * (cy - P[i][1]) - (P[(i + 1) % k][1] - P[i][1]) * (cx - P[i][0]) for i in range(k)]
                if all(v >= 0 for v in s) or all(v <= 0 for v in s): cells.setdefault((cx, cy), []).append(zp(P, cx, cy))
def widest(pts, s, g):
    cl = lambda c: min(math.dist(c, p) for p in pts); near = lambda p: min(((c, z) for c, zs in cells.items() for z in zs if math.dist(c, p[:2]) < 4), key=lambda q: abs(q[1] - p[2]))
    a, b = near(s), near(g); best = {a: cl(a[0])}; h = [(-best[a], a)]; done = set()
    while h:
        w, n = heapq.heappop(h)
        if n in done: continue
        done.add(n)
        if n == b: return -w
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                c = (n[0][0] + dx, n[0][1] + dy)
                for z in cells.get(c, ()):
                    if abs(z - n[1]) <= 3 and (c, z) not in done:
                        v = min(-w, cl(c))
                        if v > best.get((c, z), -1): best[(c, z)] = v; heapq.heappush(h, (-v, (c, z)))
def shortest(pts, s, g, need):
    """The shortest way that keeps `need` yards from pts: (yards, points), None for none."""
    cl = lambda c: min((math.dist(c, p) for p in pts), default=99); near = lambda p: min(((c, z) for c, zs in cells.items() for z in zs if math.dist(c, p[:2]) < 4), key=lambda q: abs(q[1] - p[2]))
    a, b = near(s), near(g); D = {a: 0}; pv = {}; h = [(0, a)]
    while h:
        d, n = heapq.heappop(h)
        if d > D[n]: continue
        if n == b:
            path = [n]
            while path[-1] in pv: path.append(pv[path[-1]])
            return d, path[::-1]
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                c = (n[0][0] + dx, n[0][1] + dy)
                for z in cells.get(c, ()):
                    if abs(z - n[1]) <= 1.6 and cl(c) >= need and d + math.hypot(dx, dy) < D.get((c, z), 1e9): D[(c, z)] = d + math.hypot(dx, dy); pv[(c, z)] = n; heapq.heappush(h, (D[(c, z)], (c, z)))

Zs = {int(l.split('\t')[0]): float(l.split('\t')[5]) for l in open(Z.EV / 'i1903d/spawns-2825.tsv') if l[0].isdigit()}
import re
RT = {int(m[1]): [int(x) for x in m[2].split(',')] for l in open(Z.EV / 'i1903ea/guides/den-of-nalorakk.guide') if (m := re.match(r'route keystone (\d+) spawn (\S+)', l))}
for p in Z.OUT: RT[p] = list(S.ROUTE[p])   # the route before the change
STAND = [((4303, -5033, 100.3), range(1, 9)), ((4130, -5124, None), range(9, 13)), ((4258, -5450, None), (16, 17)), ((4405, -5532, None), (18, 19, 20)), ((4518, -5298, None), (21,))]
ROAD = [(4246.8, -5452.5, 75.85), (4297.6, -5627.8, 73.31), (4410.9, -5557.9, 94.64), (4462.3, -5453.7, 97.38), (4503.0, -5367.7, 84.43), (4503.0, -5336.4, 80.65)]
KEEP = 20
def at(i): return (S.SP[i][1], S.SP[i][2], Zs[i])
def spot(p):
    if p[2] is not None: return p
    return (p[0], p[1], min((z for c, zs in cells.items() for z in zs if math.dist(c, p[:2]) < 2), key=lambda z: abs(z - at(min(S.SP, key=lambda i: math.dist(S.SP[i][1:3], p[:2])))[2])))
if __name__ == '__main__':
    print(f'cells {len(cells)}\n| route pull | creatures | forces | spawns | nearest creature of another pack, yd | nearest stand spot, yd | walks that {KEEP} yd make impossible or 10 yd longer |\n|' + '---|' * 7)
    U = [(p, ids) for p in RT if p <= 12 or 16 <= p <= 21 for ids in S.packs(RT[p])]
    for p, ids in U:
        f = sum(F.FC[S.SP[i][0]] for i in ids)
        if not 0 < f <= 39: continue
        pts = [S.SP[i][1:3] for i in ids]; far = lambda q: min(math.dist(q[:2], a) for a in pts); bad = []; near = min(far(S.SP[i][1:3]) for q, o in U if o != ids for i in o); stands = min(far(s) for s, r in STAND)
        for s, r in STAND:
            if p not in r and not (p in (18, 19) and 20 in r): continue
            s = spot(s); seq = [(q, o) for q, o in U if q in r and o != ids]; legs = [(f'{a[0]}>{b[0]}', at(a[1][0]), at(b[1][0])) for a, b in zip(seq, seq[1:])] + [(f'{q}>stand', at(o[0]), s) for q, o in seq]
            if p > 15: legs += [('road', a, b) for a, b in zip(ROAD, ROAD[1:])]
            for name, a, b in legs:
                if math.dist(a[:2], b[:2]) < 5: continue
                free = shortest([], a, b, 0); r2 = shortest(pts, a, b, KEEP) if min(far(a), far(b)) >= KEEP + 2 else None
                if free and (not r2 or r2[0] > free[0] + 10): bad.append(name + (' close' if min(far(a), far(b)) < KEEP + 2 else f' +{r2[0] - free[0]:.0f}' if r2 else ' none'))
        print(f"| {p} | {' '.join(str(S.SP[i][0]) for i in ids)} | {f} | {ids[0]}..{str(ids[-1])[-3:]} | {near:.0f} | {stands:.0f} | {', '.join(sorted(set(bad))) or 'none'} |", flush=True)
