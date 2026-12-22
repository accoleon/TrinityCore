"""spirit.py REF.pkl OURS.pkl [PARTY,...] [FROM TO]: per member and ability, casts and damage into the first Spirit of Hunger and in all; the reference beside ours (median of the parties)."""
import sys, pickle
from common import *
from names import N as DB2
R = pickle.load(open(sys.argv[1], "rb")); O = pickle.load(open(sys.argv[2], "rb"))
S = sys.argv[3].split(",") if len(sys.argv) > 3 and sys.argv[3] != "all" else list(O)
LO, HI = (float(sys.argv[4]), float(sys.argv[5])) if len(sys.argv) > 5 else (-10, 31)
AB = R["abil"]
def nm(s): return "melee" if s in (0, 1) else AB.get(s) or DB2(s) or str(s)
def first(P): return next((x[5] for x in sorted(P["done"], key=lambda x: x[0]) if x[4] == SPIRIT and x[0] > -15), None)
def tab(P):
    k = first(P); D = C.defaultdict(lambda: [0, 0.0, 0.0, 0])
    for x in P["done"]:
        if LO <= x[0] < HI:
            a = D[x[1], nm(x[2])]; a[2] += x[3]
            if x[5] == k: a[1] += x[3]; a[3] += 1
    for x in P["casts"]:
        if LO <= x[0] < HI: D[x[1], nm(x[2])][0] += 1
    return D
r = tab(R); o = [tab(O[s]) for s in S]
for m in ORDER:
    keys = {k[1] for d in [r] + o for k in d if k[0] == m}; rows = []
    g = lambda k, i: med([d[m, k][i] if (m, k) in d else 0 for d in o])
    for k in keys:
        rr = r[m, k] if (m, k) in r else [0, 0, 0, 0]
        rows.append((k, rr, [g(k, i) for i in range(4)]))
    rows.sort(key=lambda x: x[2][1] - x[1][1])
    t = lambda i, d: sum(v[i] for k, v in d.items() if k[0] == m) / 1e6
    print(f"\n{m}: Spirit {t(1, r):.1f}M | " + " ".join(f"{s} {t(1, d):.1f}" for s, d in zip(S, o)) + f"; all {t(2, r):.1f}M | " + " ".join(f"{t(2, d):.1f}" for d in o))
    print(f"  {'ability':34}{'casts':>12}{'hits':>12}{'Spirit M':>14}{'all M':>14}")
    for k, a, b in rows:
        if a[0] + b[0] >= 1 or a[2] + b[2] > 2e5: print(f"  {k[:33]:34}{a[0]:>6}{b[0]:>6.4g}{a[3]:>6}{b[3]:>6.4g}{a[1]/1e6:>7.2f}{b[1]/1e6:>7.2f}{a[2]/1e6:>7.2f}{b[2]/1e6:>7.2f}")
