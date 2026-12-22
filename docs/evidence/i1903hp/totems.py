"""totems.py DB RUNS: each first pull's Healing Stream and Stormstream Totem casts of the Restoration as seconds from the nearest bellow hit; how many bellows have one from -1.2 to +2 s."""
import json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); sp = mpc.Spells(); have = tot = near = casts = 0
for k, t, m, o, run in pulls:
    g = next(x for x, s in m.items() if s == "Restoration"); q = ",".join(map(str, m)); H = []
    for x, in c.execute(f"select t from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') and payload like '%\"kind\":\"spell\"%' order by t", (run, o, o + t * 1000)):
        if not H or (x - o) / 1e3 - H[-1] > 6: H.append((x - o) / 1e3)
    C = [(x - o) / 1e3 for x, p in c.execute("select t,payload from event where run_id=? and guid=? and t between ? and ? and type in('cast_verified','cast_unverified')", (run, g, o, o + t * 1000)) if sp.name(json.loads(p)["spell"]) in ("Healing Stream Totem", "Stormstream Totem")]
    out = []
    for h in H:
        d = [round(x - h, 1) for x in C if -5 <= x - h <= 8]; tot += 1; have += any(-1.2 <= x <= 2 for x in d); out.append(f"{h:.0f}:{d}")
    casts += len(C); near += sum(any(-1.2 <= x - h <= 2 for h in H) for x in C); print(run, k, " ".join(out))
print(f"bellows {tot}, with a totem from -1.2 to +2 s {have}; casts {casts}, of them there {near}")
