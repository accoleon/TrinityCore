"""coretime.py DB RUN FROM TO [ENCOUNTER...]: per dealer and 2 s, damage in thousands by target (B boss, 1/2 the cores of the window), its position and
the cores' positions, for the window FROM..TO of the Sentinel of Winter pulls."""
import sys
from collections import defaultdict
from ours import load, role
db, run, a, b = sys.argv[1], int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
for p in load(db, run, "Sentinel of Winter", ids=[int(x) for x in sys.argv[5:]] or None):
    cores = {}; dmg = defaultdict(lambda: defaultdict(float)); pos = {}
    for t, g, f, ty, x, y, d in p["ev"]:
        if not a <= t <= b: continue
        k = int((t - a) // 2)
        if x is not None: pos[g, k] = (x, y)
        if f == "Combat.damage" and ty == "done":
            tg = str(d.get("target_guid", "")); e = d.get("target_entry")
            if e == 244759: n = cores.setdefault(tg, len(cores) + 1)
            elif e == 244100: n = "B"
            else: n = "x"
            dmg[g, k][n] += d["amount"] / 1000
    print(f"== {p['tag']} {p['id']} {p['result']} {p['len']:.0f}; cores {[c[-4:] for c in cores]}")
    for g in p["who"]:
        r = role(p, g)
        if r in ("Resto",): continue
        print(f"  {r:7}" + " ".join(f"{a+2*k:.0f}:" + ("/".join(f"{n}{v:.0f}" for n, v in sorted(dmg[g, k].items(), key=str)) or "-") + (f"@{pos[g,k][0]-4500:.0f},{pos[g,k][1]+5200:.0f}" if (g, k) in pos else "") for k in range(int((b - a) // 2))))
