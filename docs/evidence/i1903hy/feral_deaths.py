"""feral_deaths.py DB RUNS: the Feral's first death of each pull: every hit over 100k in the last 14 s (percent of health left), its presses, and how long before it each
defensive was last pressed in the pull."""
import json, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "i1903hp"))
from dps_compare import *
D = {22842: "Frenzied Regeneration", 5487: "Bear Form", 22812: "Barkskin", 61336: "Survival Instincts"}
sp = mpc.Spells(); c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")])
for k, t, m, o, run in pulls:
    g = next(x for x, y in m.items() if y == "Feral")
    die = c.execute("select min(t) from event where run_id=? and guid=? and type='died' and t between ? and ?", (run, g, o, o + 320e3)).fetchone()[0]
    if not die or die - o > t * 1e3 + 1500: continue
    out, last = [], {}
    for tt, ty, p in c.execute("select t,type,payload from event where run_id=? and guid=? and t between ? and ? and type in('taken','cast_verified','cast_unverified') order by t,id", (run, g, o, die)):
        p = json.loads(p); x = (tt - die) / 1e3 - (.3 if ty != "taken" else 0)
        if ty != "taken" and p["spell"] in D: last.setdefault(D[p["spell"]], []).append(round(x))
        if x < -14: continue
        if ty == "taken":
            a = p.get("amount") or p.get("damage") or 0
            if a > 1e5: out.append(f"{x:+.1f} <-{sp.name(p.get('spell') or 0)} {a / 1e3:.0f}k{' to %.0f%%' % (p['hp_to'] / p['max_hp'] * 100) if p.get('max_hp') and 'hp_to' in p else ''}")
        else: out.append(f"{x:+.1f} {sp.name(p['spell'])}")
    print(f"{k} dies at {(die - o) / 1e3:.0f} s\n   ", "; ".join(out), "\n   ", {a: b[-3:] for a, b in last.items()})
