"""spiritlife.py REF.pkl WAVE.pkl...: per party the first Spirit's first hit and death, its Feasts, the party's damage 0..+20 and 0..+60, deaths."""
from common import *
for f in sys.argv[1:]:
    O = pickle.load(open(f, "rb")); O = {"ref": O} if "done" in O else O; A = []
    for s, P in O.items():
        first = next((x[5] for x in sorted(P["done"], key=lambda x: x[0]) if x[4] == SPIRIT and x[0] > -15), None)
        sp = [x for x in P["done"] if x[5] == first]; dead = [x[0] for x in sp if x[6]]
        last = dead[0] if dead else 1e9
        fe = sorted({round(e[0], 1) for e in P["enemy"] if e[4] == 1238687 and e[1] == "enemy_cast" and e[3] == first and e[0] <= last})
        b = [sum(x[3] for x in P["done"] if 0 <= x[0] < e) / 1e6 for e in (20, 60)]; A.append(b)
        d = " ".join(f"{m}@{t:.0f}" for t, m, _ in P.get("deaths", [])[:6])
        print(f"{s:4} Spirit first struck {sp[0][0]:5.1f}, dead {dead[0] if dead else '-'}, to +31 {sum(x[3] for x in sp if x[0] < 31)/1e6:4.1f}M; Feasts {fe}; {b[0]:.0f} / {b[1]:.0f}M; deaths {d}")
    print(f"  median {med([a[0] for a in A]):.0f} / {med([a[1] for a in A]):.0f}M")
