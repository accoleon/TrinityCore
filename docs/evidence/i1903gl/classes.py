"""classes.py: Rotten Ground ticks a throw on the four non-tanks, by the age of the pool and whose throw it was; 'one' = ours counted with one pool at a time on a member (the corrected server)."""
from common import *
def cls(r, one):
    T = sorted((h[0], h[3], h[1]) for h in r.hits if h[2] == RS); c = collections.Counter(); last, tick = {}, {}
    for h in r.hits:
        if h[2] != GROUND or h[1] == r.tank or not (h[6] + h[7]): continue
        if one and h[0] - tick.get(h[1], -9) < .9: continue
        tick[h[1]] = h[0]; th = [x for x in T if x[1] == h[3] and x[0] <= h[0]]; stay = h[0] - last.get(h[1], -9) < 1.6; last[h[1]] = h[0]; age = h[0] - th[-1][0] if th else 99
        c["later tick of a stay" if stay else "own, first" if th and th[-1][2] == h[1] and age < 3.2 else "another's, young" if age < 3.2 else "older pool"] += 1
    return len(T), c
for lab, rs, one in (("logs", [ref(s) for s in REFS], 0), ("ours", [ours(n) for n in P20 + P24], 0), ("ours, one", [ours(n) for n in P20 + P24], 1)):
    n, c = 0, collections.Counter()
    for r in rs: a, b = cls(r, one); n += a; c += b
    print(f"{lab:10s} throws {n}: " + ", ".join(f"{k} {v / n:.3f}" for k, v in sorted(c.items())), f"all {sum(c.values()) / n:.3f}")
