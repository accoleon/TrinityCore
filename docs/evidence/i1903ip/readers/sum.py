"""sum.py WORKDIR PKL [PKL...]: per party the stand, deaths, wipe, party damage to +20 and +60, the first Spirit's damage to +31 and death, beside the reference."""
import sys
from common import *
W = sys.argv[1]; R = cached(W + "/ref.pkl", reference)
def row(n, P):
    w = P.get("wipe", [None])[0]; end = min(P.get("wipe", []) + [999]); d = P["done"]
    dm = lambda hi, f=lambda x: True: sum(x[3] for x in d if x[0] < min(hi, end) and f(x)) / 1e6
    sp = [x for x in d if x[4] == SPIRIT]; first = sp[0][5] if sp else None
    kill = next((x[0] for x in sp if x[5] == first and x[6]), None)
    dead = [f"{m} {s:.0f}" for s, m, _ in P.get("deaths", [])][:6]
    print(f"{n} dmg+0 {dm(0):.1f} +20 {dm(20):.0f} +60 {dm(60):.0f} spirit+31 {dm(31, lambda x: x[5]==first):.1f} first struck {sp[0][0] if sp else 0:.1f} killed {kill} wipe {w and round(w)} deaths {dead}")
    return dm(20), dm(60), dm(31, lambda x: x[5] == first)
row("ref", R)
for p in sys.argv[2:]:
    v = [row(k, P) for k, P in cached(p, None).items()]; print("median", [round(med(list(x)), 1) for x in zip(*v)])
