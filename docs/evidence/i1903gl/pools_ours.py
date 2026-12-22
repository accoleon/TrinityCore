"""pools_ours.py: what a member did about the pool that ticked on it: hazard moves (avoid/hazard rows) in the 3 s before the tick, and the yards it covered in the 1.2 s before."""
from common import *
c, ex, yd = collections.Counter(), [], collections.defaultdict(list)
for r in [ours(n) for n in P20 + P24]:
    T = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS); av = collections.defaultdict(list); last = {}
    for t, g, k, x, y, p in r.d["ev"]:
        if k == "avoid/hazard" and g: av[g].append((t, p))
    for h in r.hits:
        if h[2] != GROUND or h[1] == r.tank or not (h[6] + h[7]): continue
        t, g = h[0], h[1]; stay = t - last.get(g, -9) < 1.6; last[g] = t; th = [x for x in T if x[1] == h[3] and x[0] <= t]; own = bool(th) and th[-1][2] == g and t - th[-1][0] < 2.2
        a = [p for u, p in av[g] if t - 3 < u <= t + .05]; f = [x for x in r.feet[g] if t - 1.2 <= x[0] <= t]; d = ((f[0][1] - f[-1][1]) ** 2 + (f[0][2] - f[-1][2]) ** 2) ** .5 if len(f) > 1 else 0
        kind = "later tick of a stay" if stay else "own throw's pool" if own else "another's pool " + ("<3 s old" if th and t - th[-1][0] < 3 else "3-20 s old"); w = "hazard move" if a else "no hazard move"
        c[kind, w] += 1; yd[kind, w].append(d); ex += [(r.n, round(t, 1), r.role[g], a[-1])] if a and own and len(ex) < 3 else []
for k, v in sorted(c.items()): print(k, v, "yards", q(yd[k]))
for e in ex: print(str(e)[:600])
