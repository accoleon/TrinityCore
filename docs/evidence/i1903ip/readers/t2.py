"""t2.py WORKDIR: healing answers: per member the healing and absorbs per 5 s by healer; the heaviest 6 s of each member and what answered them; the healer's mana, casts."""
import sys
from common import *
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
AB = R["abil"]
from names import N as DB2
nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s)
end = lambda P: min([1e9] + P.get("wipe", []) + [t for t, *_ in P.get("deaths", []) if t > 20])
bins = [(a, a + 10) for a in range(-10, 90, 10)]
def table(title, rows, sel, val):
    print("\n" + title + " (reference/ours), M a 10 s bin from -10"); row = []
    for a, b in bins:
        rv = sum(val(x) for x in R.get(rows, []) if a <= x[0] < b and sel(x)); ov = [sum(val(x) for x in P[rows] if a <= x[0] < b and sel(x)) for P in O.values() if end(P) >= b]
        row.append(f"{rv/1e6:4.1f}/" + (f"{med(ov)/1e6:4.1f}" if ov else "   -"))
    print(" ".join(row))
E3 = lambda x: x[3]
table("healing on the four others", "heal", lambda x: x[1] != "tank", E3)
table(" of it the healer's", "heal", lambda x: x[1] != "tank" and x[2] == "healer", E3)
table(" of it their own", "heal", lambda x: x[1] != "tank" and x[2] == x[1] != "healer", E3)
table("overheal, the healer's", "heal", lambda x: x[2] == "healer", lambda x: x[4])
def span(P, lo, hi, sel, key, val):
    c = C.Counter()
    for x in P: 
        if lo <= x[0] < hi and sel(x): c[key(x)] += val(x)
    return c
for lo, hi in ((0, 40), (40, 80)):
    print(f"\nhealing on the four others by spell and healer, {lo} to {hi} s, M in 40 s (ours scaled to the time before the first death)")
    rr = span(R["heal"], lo, hi, lambda x: x[1] != "tank", lambda x: (x[2], nm(x[5])), E3); oo = []
    for P in O.values():
        e = min(end(P), hi)
        if e - lo < 15: continue
        oo.append({k: v * 40 / (e - lo) for k, v in span(P["heal"], lo, e, lambda x: x[1] != "tank", lambda x: (x[2], nm(x[5])), E3).items()})
    ks = set(rr) | {k for o in oo for k in o}; rowz = [(k, rr[k], sum(o.get(k, 0) for o in oo) / len(oo)) for k in ks]
    for k, a, b in sorted(rowz, key=lambda x: -max(x[1], x[2]))[:26]: print(f"  {k[0]:7} {k[1]:28} {a/1e6:5.2f} / {b/1e6:5.2f}")
print("\nheaviest 6 s a member: removed+absorbed M, removed, healed, absorbed; * = dead within")
for name, P in [("ref", R)] + list(O.items()):
    e = end(P) if name != "ref" else 84; out = []
    for m in ORDER[1:]:
        ts = sorted(x[0] for x in P["taken"] if x[1] == m and 0 <= x[0] <= e + .1); best = max(ts, key=lambda t: sum(x[3] + x[4] for x in P["taken"] if x[1] == m and t - 6 < x[0] <= t), default=None)
        if best is None: continue
        rm = sum(x[3] for x in P["taken"] if x[1] == m and best - 6 < x[0] <= best); ab = sum(x[4] for x in P["taken"] if x[1] == m and best - 6 < x[0] <= best); h = sum(x[3] for x in P["heal"] if x[1] == m and best - 6 < x[0] <= best)
        n = sum(1 for m2 in [m] for t in ts if sum(x[3] + x[4] for x in P["taken"] if x[1] == m and t - 6 < x[0] <= t) > 1.3e6)
        out.append(f"{m} +{best:.0f} {(rm+ab)/1e6:.1f} ({rm/1e6:.1f}, {h/1e6:.1f}, {ab/1e6:.1f})" + ("*" if any(d[1] == m and best - .5 <= d[0] <= best + 2 for d in P.get("deaths", [])) else ""))
    print(f"  {name}: " + "; ".join(out))
print("\nhealer casts 0 to +60: a minute, reference / each party until its first death")
rc = C.Counter(nm(x[2]) for x in R["casts"] if x[1] == "healer" and 0 <= x[0] < 60)
oc = {k: (C.Counter(nm(x[2]) for x in P["casts"] if x[1] == "healer" and 0 <= x[0] < min(60, end(P))), min(60, end(P))) for k, P in O.items()}
for s in sorted(set(rc) | {s for c, _ in oc.values() for s in c}, key=lambda s: -max(rc[s], max(c[s] for c, _ in oc.values()))): print(f"  {s:30} {rc[s]:4} / " + " ".join(f"{c[s]*60/e:5.1f}" for c, e in oc.values()))
