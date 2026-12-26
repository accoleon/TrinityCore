"""patrol_log.py RUN LO HI: each member's place, health and distance to the healer second by second, and the healer's casts."""
from logs import *
run, lo, hi = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
r, pl, tr, act, healer, tank = read(run); ts = {g: [p[0] for p in v] for g, v in tr.items()}
_, ab = r.master(); order = [tank, healer] + [g for g in pl if g not in (tank, healer)]
casts = collections.defaultdict(list)
for e in r.events("Casts", "Friendlies", lo, hi):
    if e["type"] == "cast" and e.get("sourceID") in pl: casts[e["sourceID"], int(r.fs(e["timestamp"]))].append(str(ab.get(e["abilityGameID"], e["abilityGameID"])))
print("s | " + " | ".join(pl[g]["spec"].split("-")[-1] + " x,y hp yd-to-healer" for g in order) + " | healer casts | tank casts")
for t in range(lo, hi):
    h = at(tr[healer], ts[healer], t); row = []
    for g in order:
        a = at(tr[g], ts[g], t); row.append("-" if not a else f"{a[1]:.0f},{a[2]:.0f} {100*a[4]/max(1,a[5]):.0f}% " + (f"{math.dist(a[1:3], h[1:3]):.0f}" if h else "?"))
    print(t, "|", " | ".join(row), "|", ", ".join(casts[healer, t]), "|", ", ".join(casts[tank, t]))
