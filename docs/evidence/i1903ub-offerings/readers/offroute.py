"""offroute.py ARCHIVE GUIDE [SECOND]: the creatures of the map's spawns each party engaged before The Hoardmonger that are on no pull of its route, with second and who
they were in a fight with first (pull.engaged); the instance has no other pulls before the boss."""
from common import *
import re, collections
guide = open(sys.argv[2]).read()
held = {r: {int(s) for line in re.findall(rf"^route keystone/{r} \d+ spawn ([\d,]+)", guide, re.M) for s in line.split(",")} for r in ("blood", "log-22980036", "log-23351536")}
clean = collections.Counter(); keys = collections.Counter()
for k, (label, run, inst, start, end) in KEYS.items():
    boss = boss_at(k) or end
    seen = {}
    for t, _, p in rows(k, "pull", "engaged", start, boss):
        s = p.get("spawn_id")
        if s and p.get("entry") != 241812 and s not in held[ROUTE[k]]: seen.setdefault(s, (sec(k, t), p["name"], p.get("victim")))
    keys[ROUTE[k]] += 1; clean[ROUTE[k]] += not seen
    print(label, ROUTE[k], "none" if not seen else "; ".join(f"{t:.0f} s {n} {s} at {v}" for s, (t, n, v) in seen.items()))
for r in keys: print(r, f"{clean[r]} of {keys[r]} fight no creature off the route")
