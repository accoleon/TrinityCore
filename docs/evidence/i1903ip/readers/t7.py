"""t7.py WORKDIR: 0 to +30 s, each dealer: seconds without a landed melee-range ability or swing for 1.6 s and more, its yards from the tank then, and its own events in the gap."""
import sys, math, bisect
from common import *
from t4 import nm
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference); O = cached(W + "/ih8.pkl", None)
DOT = {"Rip", "Rake", "Tear", "Deep Wounds", "Rend", "Instant Poison", "Dreadful Wound", "Void Eruption", "Venomfang Burst", "Acidbrood Scourge", "Breath of Corruption", "Bloodseeker Vines"}
def gaps(P, m, lo=0, hi=30, least=1.6):
    ts = sorted(x[0] for x in P["done"] if x[1] == m and nm(x[2]) not in DOT and lo - 5 <= x[0] <= hi + 5); out = []; last = lo
    for t in [t for t in ts if lo <= t <= hi] + [hi]:
        if t - last >= least: out.append((last, t))
        last = t
    return out
for m in ORDER[2:]:
    print(f"\n{m}: ref " + ", ".join(f"{a:.0f}-{b:.0f}" for a, b in gaps(R, m)) + f" = {sum(b-a for a,b in gaps(R,m)):.0f} s")
    for k, P in O.items():
        g = gaps(P, m); print(f"  {k}: {sum(b-a for a,b in g):.0f} s")
        tk = [(s, d["tank_x"], d["tank_y"]) for s, d, U in P["pack"]]
        for a, b in g:
            yd = [math.dist((x, y), min(tk, key=lambda q: abs(q[0] - s))[1:]) for s, mm, x, y in P["pos"] if mm == m and a <= s <= b]
            c = C.Counter()
            for s, mm, kk, d in P["other"]:
                if mm == m and a <= s <= b and kk not in ("facing.melee_side_facing", "rotation.cast_verified"):
                    c[kk + ":" + str(d.get("what") or d.get("result") or d.get("owner") or d.get("spell_name") or d.get("kind") or "")] += 1
            print(f"     {a:5.1f}-{b:4.1f} yd {min(yd):.0f}-{max(yd):.0f} " + ", ".join(f"{q} x{n}" for q, n in c.most_common(7)) if yd else f"     {a:.1f}-{b:.1f}")
