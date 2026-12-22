"""swings.py REF WAVE: per 5 s the landed swings on the tank by creature: count x mean before Stagger (thousands); then the creatures alive that hit it."""
from common import *
R = pickle.load(open(sys.argv[1], "rb")); O = pickle.load(open(sys.argv[2], "rb"))
E = {SPIRIT: "Spi", EFFIGY: "Eff", STRIKER: "Str", GATHERER: "Gat", TENDER: "Ten", MATRIARCH: "Mat", YEARLING: "Yea"}
for n, P in [("ref", R)] + list(O.items()):
    print(f"\n== {n}"); t = -5
    die = next((x for x, m, _ in P.get("deaths", []) if m == "tank"), 99)
    while t < min(60, die):
        T = [x for x in P["taken"] if t <= x[0] < t + 5 and x[1] == "tank" and x[2] != 124255]
        D = C.defaultdict(list); K = C.defaultdict(set)
        for x in T:
            if x[2] in (0, 1): K[E.get(x[6], x[6])].add(x[7])
            if x[3] + x[4] > 0: D[E.get(x[6], str(x[6])) if x[2] in (0, 1) else f"s{x[2]}"].append(x[3] + x[4])
        for x in P["done"]: pass
        a = [x for x in P["taken"] if t <= x[0] < t + 5 and x[1] != "tank"]
        print(f"{t:4} n={sum(map(len, K.values())):2} big={max([x[3]+x[4] for x in T] or [0])/1e6:4.2f} " + " ".join(f"{k}:{len(K.get(k, []))}c {len(v)}x{sum(v)/len(v)/1e3:.0f}" for k, v in sorted(D.items(), key=lambda z: -sum(z[1]))[:9]) + f"   [others took {sum(x[3]+x[4] for x in a)/1e6:.1f}]")
        t += 5
