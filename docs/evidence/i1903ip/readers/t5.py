"""t5.py WORKDIR: each member's victim over the 30 s from the Spirit's arrival (seconds by entry and by the reason it was taken), the Effigies' lives and who damages them."""
import sys, re
from common import *
from t4 import EN, nm
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
near = {"ua": 20.4, "ub": 10.2, "uc": 14.5, "ud": -2.4, "ue": 6.7, "uf": .7}
tot = {m: C.Counter() for m in ORDER}; why = {m: C.Counter() for m in ORDER}
for k, P in O.items():
    lo, hi = near[k], near[k] + 30
    for m in ORDER:
        ev = [(s, d["entry"], re.sub(r"\d+|'[^']*'|\(.*?\)", "", d.get("reason", ""))[:60]) for s, mm, kk, d in P["other"] if mm == m and kk == "target.assist" and d["what"] == "attack"]
        for i, (s, e, w) in enumerate(ev):
            a, b = max(s, lo), min(ev[i + 1][0] if i + 1 < len(ev) else hi, hi)
            if b > a: tot[m][EN.get(e, e)] += (b - a) / 6; why[m][(EN.get(e, e), w)] += (b - a) / 6
for m in ORDER: print(m, "of 30 s:", ", ".join(f"{a} {b:.1f}" for a, b in tot[m].most_common(7))); [print("     ", f"{v:.1f}", *k) for k, v in why[m].most_common(9)]
def eff(P, name):
    L = C.OrderedDict()
    for x in P["done"]:
        if x[4] == EFFIGY: L.setdefault(x[5], []).append(x)
    for g, v in L.items():
        by = C.Counter(); ab = C.Counter()
        for x in v: by[x[1]] += x[3]; ab[(x[1], nm(x[2]))] += x[3]
        if v[0][0] < 90: print(f"  {name} Effigy {v[0][0]:.1f} to {v[-1][0]:.1f} s, {sum(by.values())/1e6:.1f}M: " + " ".join(f"{a} {b/1e6:.1f}" for a, b in by.most_common()) + " | " + ", ".join(f"{a[0]} {a[1]} {b/1e6:.2f}" for a, b in ab.most_common(6)))
eff(R, "ref"); [eff(P, k) for k, P in O.items()]
