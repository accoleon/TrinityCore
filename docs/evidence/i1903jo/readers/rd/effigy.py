"""effigy.py REF WAVE...: Starvation Effigies: first seen, dead, life; Effigies alive and curse applications per 5 s; dispels by member; who damaged them."""
from common import *
from lib import ref
r = ref("26582959"); pl = r.players(); T0 = 31.0; ACT, AB = r.master()
def show(n, done, taken, app, rem, kills, die):
    L = {}
    for t, m, k, a in done:
        d = L.setdefault(k, [t, t, C.Counter()]); d[1] = max(d[1], t); d[0] = min(d[0], t); d[2][m] += a
    for t, k in taken:
        d = L.setdefault(k, [t, t, C.Counter()]); d[1] = max(d[1], t); d[0] = min(d[0], t)
    print(f"\n== {n}: Effigies in {die:.0f} s: {sum(v[0]<die for v in L.values())}")
    for k, v in sorted(L.items(), key=lambda z: z[1][0]):
        if v[0] < 60: print(f"   {v[0]:5.1f} to {v[1]:5.1f} {'dead' if k in kills else 'lives'} {v[1]-v[0]:4.0f} s  " + " ".join(f"{m}:{a/1e6:.1f}M" for m, a in v[2].most_common()))
    print("   alive  " + " ".join(f"{sum(v[0] <= t + 5 and v[1] >= t for v in L.values()):3}" for t in range(0, 60, 5)))
    print("   curses " + " ".join(f"{sum(t <= x < t + 5 for x in app):3}" for t in range(0, 60, 5)))
    print("   removed" + " ".join(f"{sum(t <= x < t + 5 for x in rem):3}" for t in range(0, 60, 5)))
E = EFFIGY
if sys.argv[1] != "-":
    R = pickle.load(open(sys.argv[1], "rb"))
    app, rem = [], []
    for e in r.events("Debuffs", "Friendlies", check=False):
        if e.get("abilityGameID") == 1238801 and e.get("type") in ("applydebuff", "applydebuffstack", "refreshdebuff"): app.append(r.fs(e["timestamp"]) - T0)
    try:
        for e in r.events("Dispels", "Friendlies", check=False):
            if e.get("extraAbilityGameID") == 1238801: rem.append(r.fs(e["timestamp"]) - T0)
    except Exception as x: print("Dispels", repr(x)[:80])
    show("ref", [(x[0], x[1], x[5], x[3]) for x in R["done"] if x[4] == E], [(x[0], x[7]) for x in R["taken"] if x[6] == E], app, rem, {x[5] for x in R["done"] if x[4] == E and x[6]}, 60)
for f in sys.argv[2:]:
    for s, P in pickle.load(open(f, "rb")).items():
        app = [x[0] for x in P["other"] if x[2] == "dispel.applied" and x[3].get("aura") == 1238801]; rem = [x[0] for x in P["other"] if x[2] == "dispel.ended" and x[3].get("aura") == 1238801 and "dispel" in str(x[3].get("why", x[3].get("result", "")))]
        show(s, [(x[0], x[1], x[5], x[3]) for x in P["done"] if x[4] == E], [(x[0], x[7]) for x in P["taken"] if x[6] == E], app, rem, {x[5] for x in P["done"] if x[4] == E and x[6]}, min([t for t, m, _ in P.get("deaths", []) if m == "tank"] + [60]))
