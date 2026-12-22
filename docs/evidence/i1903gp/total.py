"""total.py: the worst drop of a member other than the tank by ALL that hits it, per fight and number of creatures standing (before the first death), against the largest creature's drop plus the part c of every other
standing creature's: least squares for c on each half, and the values side by side by size."""
from model import *
V = NEW["drop"]
def worst(f):
    """[(creatures standing, entries standing, worst total drop)] per fight: one row for each number standing"""
    end = f["deaths"][0][0] + .01 if f["deaths"] else 1e9; by = collections.defaultdict(list); out = {}
    for t in f["taken"]:
        if t[1] != f["tank"] and t[0] <= end: by[t[1]].append((t[0], 0, t))
    for h in f["heals"]:
        if h[2] != f["tank"]: by[h[2]].append((h[0], 1, h))
    for m, ev in by.items():
        ev.sort(key=lambda e: e[:2]); last = -9
        for i, (s0, k, r) in enumerate(ev):
            if k or r[5] + r[6] <= 0 or s0 - last < 1: continue
            last = s0; own = heal = d = 0.0
            for s, k, x in ev[i:]:
                if s - s0 >= W: break
                if k: heal += x[3]
                else: own += x[5]; d = max(d, own - heal)
            st_ = tuple(sorted(l[2] for l in f["life"].values() if l[2] in V and l[0] <= s0 <= l[1]))
            if st_ and d > out.get(len(st_), (0, 0))[0]: out[len(st_)] = (d, st_)
    return [(n, s, d) for n, (d, s) in out.items()]
def parts(s, k):
    # one entry's creatures count as WindowDrop does; every other entry's by c
    best = max(set(s), key=lambda e: V[e] * (1 + .17 * (s.count(e) - 1))); a = V[best] * (1 + .17 * (s.count(best) - 1)); return a * k, sum(V[e] for e in s if e != best) * k
if __name__ == "__main__":
    J = collections.defaultdict(list)
    for f, c in CASES:
        for n, s, d in worst(f): J[f["half"]].append((n, s, d, *parts(s, c["k"]), f["level"]))
    for h in (0, 1): print(f"half {h}: c {sum((d - a) * b for n, s, d, a, b, l in J[h]) / sum(b * b for n, s, d, a, b, l in J[h]):.3f} of {len(J[h])}; from 8 standing on {sum((d - a) * b for n, s, d, a, b, l in J[h] if n >= 8) / sum(b * b for n, s, d, a, b, l in J[h] if n >= 8):.3f}")
    A = J[0] + J[1]
    for l in (24, 20):
        for sp in (True, False):
            for lo, hi in ((1, 3), (4, 7), (8, 11), (12, 40)):
                x = [r for r in A if r[5] == l and lo <= r[0] <= hi and (245855 in r[1]) == sp]
                if len(x) < 4: continue
                g = lambda v: round(st.mean(v) / 1e3)
                print(f"+{l} {'with' if sp else 'without'} a Spirit, {lo}-{hi} standing, n {len(x):3d}: worst total drop, k: mean {g([r[2] for r in x])}, as LearnDrop weighs {round(asym([r[2] for r in x]) / 1e3)}, 50/80/90% " + "/".join(str(round(y / 1e3)) for y in q([r[2] for r in x], .5, .8, .9)) + f" | largest entry {g([r[3] for r in x])}; with c .05 / .10 / .17 " + " / ".join(str(g([r[3] + c * r[4] for r in x])) for c in (.05, .1, .17)))
