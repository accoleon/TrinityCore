"""timeline.py PICKLE PARTY [FROM TO] [MEMBER,...]: every cast of a member in order: second, ability, > target's entry letter (S1 = the first Spirit, S = another Spirit, E Effigy, T Tender, G Gatherer, K Striker, M Matriarch, Y Yearling)."""
import sys, pickle
from common import *
from names import N as DB2
P = pickle.load(open(sys.argv[1], "rb")); R = pickle.load(open("ref.pkl", "rb"))
P = P if sys.argv[2] == "ref" else P[sys.argv[2]]
LO, HI = (float(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else (-10, 31)
M = sys.argv[5].split(",") if len(sys.argv) > 5 else ORDER
AB = R["abil"]; nm = lambda s: "melee" if s in (0, 1) else AB.get(s) or DB2(s)
E = {SPIRIT: "S", EFFIGY: "E", STRIKER: "K", GATHERER: "G", TENDER: "T", MATRIARCH: "M", YEARLING: "Y"}
k1 = next((x[5] for x in sorted(P["done"], key=lambda x: x[0]) if x[4] == SPIRIT and x[0] > -15), None)
SK = {"Gift of the Ox"}
for m in M:
    print(f"\n== {m}")
    line = []
    done = [x for x in P["done"] if x[1] == m]
    for c in sorted([x for x in P["casts"] if x[1] == m and LO <= x[0] < HI], key=lambda x: x[0]):
        n = nm(c[2])
        if n in SK: continue
        # the first strike of the ability within 0.6 s names the target exactly
        h = next((x for x in done if -0.1 <= x[0] - c[0] <= 0.6 and x[2] == c[2]), None)
        t = E.get(c[3], str(c[3]) if c[3] else "-")
        if h: t = E.get(h[4], str(h[4])) + ("1" if h[5] == k1 else "")
        line.append(f"{c[0]:.1f} {n}>{t}" + (f" [{c[5]}]" if len(sys.argv) > 6 else ""))
    print("  ".join(line))
