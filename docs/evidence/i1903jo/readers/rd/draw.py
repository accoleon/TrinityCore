"""draw.py PKL: during the draw, each creature on the tank: seconds from engaged to the tank's first strike; what the tank cast then; energy at each cast."""
from common import *
O = pickle.load(open(sys.argv[1], "rb")); from names import N
W = []
for s, P in O.items():
    eng = {}
    for y in P["other"]:
        if y[2] in ("pull.engaged",) and y[3].get("guid") and y[0] < 0: eng.setdefault(y[3]["guid"], (y[0], y[3].get("name"), y[3].get("tank_yd")))
    row = []
    for g, (t, n, yd) in sorted(eng.items(), key=lambda z: z[1][0]):
        f = min([x[0] for x in P["done"] if x[5] == g and x[1] == "tank"] + [99]); row.append(f"{(n or '?').split()[-1][:4]}{g[-2:]} {t:.0f}+{f-t:.1f}"); W.append(f - t)
    print("==", s, "|", "  ".join(row)); print("    tank:", " ".join(f"{x[0]:.1f}:{N(x[2])}[{x[5]}]" for x in P["casts"] if x[1] == "tank" and -28 < x[0] < 1 and x[2] != 124503))
print("engaged to struck, median", med(W), "over 2 s", sum(w > 2 for w in W), "of", len(W))
