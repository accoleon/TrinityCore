"""taken.py REF.pkl WAVE.pkl [FROM TO]: damage taken (health + absorbed, M) per member and by source ability, healing on the tank, enemies' casts landed; the reference beside every party."""
from common import *
from names import N as DB2
R = pickle.load(open(sys.argv[1], "rb")); O = pickle.load(open(sys.argv[2], "rb")); LO, HI = (float(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else (0, 35)
AB = R["abil"]; nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s) or str(s)
Q = [("ref", R)] + list(O.items())
def tab(P):
    D = C.Counter()
    for x in P["taken"]:
        if LO <= x[0] < HI and nm(x[2]) != "Stagger": D[("tank" if x[1] == "tank" else "party"), f"{nm(x[2])} ({x[5]})"[:44]] += x[3] + x[4]
    return D
T = {s: tab(P) for s, P in Q}
print(f"{'':52}" + "".join(f"{s:>7}" for s, _ in Q))
for who in ("tank", "party"):
    print(f"{who:52}" + "".join(f"{sum(v for k, v in T[s].items() if k[0] == who)/1e6:7.2f}" for s, _ in Q))
    keys = sorted({k for t in T.values() for k in t if k[0] == who}, key=lambda k: -max(t[k] for t in T.values()))[:14]
    for k in keys: print(f"   {k[1]:49}" + "".join(f"{T[s][k]/1e6:7.2f}" for s, _ in Q))
for m in ORDER:
    print(f"healed on {m:42}" + "".join(f"{sum(x[3] for x in P['heal'] if x[1] == m and LO <= x[0] < HI)/1e6:7.2f}" for _, P in Q))
