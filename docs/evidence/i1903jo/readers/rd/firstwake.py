"""firstwake.py DB RUN PKL: for every creature of the first gather that hit a member other than the tank before +4 s: the rows of the party that name it, up to its first swing."""
import sqlite3
from common import *
from names import N
db, run, pk = sys.argv[1], int(sys.argv[2]), sys.argv[3]

for s, P in pickle.load(open(pk, "rb")).items():
    print("==", s); seen = {}
    for x in sorted(P["taken"], key=lambda x: x[0]):
        if x[1] != "tank" and x[0] < 4 and x[2] in (0, 1) and x[7] and x[7] not in seen: seen[x[7]] = x
    for g, x in seen.items():
        tail = g[-10:]; low = int(tail, 16)
        ds = sorted([(y[0], y[1], y[2]) for y in P["done"] if y[5] == g])[:3]
        sw = sorted([(y[0], y[1]) for y in P["taken"] if y[7] == g])[:3]
        eng = [(round(y[0], 1), y[3].get("victim"), round(y[3].get("tank_yd", 0) or 0)) for y in P["other"] if y[2] in ("pull.engaged", "pull.add") and y[3].get("guid") == g][:2]
        hl = [(round(y[0], 1), y[2], y[1], round(y[3] / 1e3)) for y in P["heal"] if x[0] - 4 <= y[0] <= x[0] and y[2] in ("healer", x[1]) and y[3] > 5000][-3:]
        print(f"  {x[5][:20]:20} {tail[-3:]} first swings", [(round(a, 1), b) for a, b in sw], "engaged", eng, "struck", [(round(a, 1), b, N(k)) for a, b, k in ds], "heals before", hl)
