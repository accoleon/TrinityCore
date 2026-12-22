"""sentinel_rows.py DB RUN: the Sentinel of Winter per key level: parties pulled and killed, pulls, tornado touches (1235641), and of the pulls that reach the second
Frozen Tempest (113.7 s) those with a Fractured Shivercore of the second pair (first damaged 85 to 110 s) not dead by then; damage dealers' arena_walk_in turn-backs, 92 to 114 s."""
import sys, os, collections as C
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../../i1903iy/readers"))
from ours import load, role
sys.path.insert(0, "/home/accoleon/wowmidnight-runtime/evidence/i1903jr/work")
from lib import parties as windows
W = {P["s"]: (P["t0"], P["end"]) for P in windows(sys.argv[1], int(sys.argv[2]))}
T2 = 113.7
tot = C.defaultdict(C.Counter); parties = C.defaultdict(set); killed = C.defaultdict(set)
for p in load(sys.argv[1], int(sys.argv[2]), "Sentinel of Winter"):
    if p["o"] > W[p["tag"]][0] + W[p["tag"]][1] * 1000: continue
    k = "+24" if p["tag"][0] == "w" else "+20"
    a = tot[k]; a["pulls"] += 1; a["kills"] += p["result"] == "kill"; parties[k].add(p["tag"])
    if p["result"] == "kill": killed[k].add(p["tag"])
    touch = sum(1 for e in p["ev"] if e[2] == "Combat.damage" and e[3] == "taken" and e[6].get("spell") == 1235641 and 0 <= e[0] <= p["len"] + 1); a["touches"] += touch; a["s"] += p["len"]
    first, dead = {}, {}
    for t, g, m, ty, x, y, d in p["ev"]:
        if m == "Combat.damage" and ty in ("done", "white") and d.get("target_entry") == 244759:
            u = str(d.get("target_guid")); first.setdefault(u, t)
            if d.get("killed"): dead[u] = t
    pair = [u for u in first if 85 <= first[u] <= 110]
    alive = None
    if p["len"] >= T2 and pair:
        alive = sum(1 for u in pair if dead.get(u, 1e9) > T2); a["reach"] += 1; a["alive"] += alive > 0
    back = C.Counter(role(p, e[1]) for e in p["ev"] if e[2] == "Combat.encounter" and e[3] == "arena_walk_in" and 92 <= e[0] <= 114)
    n = sum(back[r] for r in ("Feral", "Arms", "Outlaw")); a["back"] += n
    print(f"{p['tag']} {k} {p['result']} {p['len']:.0f} s: touches {touch}, second pair alive at {T2} s {alive}, turn-backs {n}")
for k, a in sorted(tot.items()):
    print(f"{k}: parties {len(parties[k])} pulled / {len(killed[k])} killed, {a['kills']} kills in {a['pulls']} pulls; touches {a['touches']} in {a['s']:.0f} s; second pair alive {a['alive']} of {a['reach']} pulls; turn-backs {a['back']}")
