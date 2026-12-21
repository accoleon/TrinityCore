#!/usr/bin/env python3
"""The stand lane's gate per stand_pack row of the first gather's stand (+0..+25 s), pooled over parties, and the step and
cut counts per party; the far entries' Spirit of Hunger state. Usage: gates.py DB RUN [--chain N] [--only SFX,...]"""
import collections, json, sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
CHAIN = int(sys.argv[sys.argv.index("--chain") + 1]) if "--chain" in sys.argv else 12
ONLY = set(sys.argv[sys.argv.index("--only") + 1].split(",")) if "--only" in sys.argv else None
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
gates, src, steps, cuts, stale, n = collections.Counter(), collections.Counter(), {}, {}, 0, 0
spirit = collections.Counter()
for g, p in c.execute("select guid,payload from event where run_id=? and type='stand_pack' order by t", (run,)):
    d = json.loads(p)
    sfx = names.get(g, "?")[6:]
    if d.get("chain") != CHAIN or (ONLY and sfx not in ONLY):
        continue
    for e in (d.get("far") or "").split(";"):
        f = e.split(":")
        if len(f) >= 9 and f[0] == "245855":
            spirit[("moving" if f[4] == "moving" else "still") + (" channel " + f[7] if f[7] != "0" else "") + (" cast " + f[2] if f[2] != "0" else "") + (" unreachable" if f[8] == "1" else "")] += 1
    if not d.get("stand") or d["s"] > 25:
        continue
    n += 1
    gates[d.get("gate", "")] += 1
    src[d.get("lane_src", "")] += 1
    stale += d.get("lane_age_ms", -1) > 600 or d.get("lane_age_ms", -1) < 0
    steps[sfx] = max(steps.get(sfx, 0), d.get("steps", 0))
    cuts[sfx] = max(cuts.get(sfx, 0), d.get("cuts", 0))
print(f"run {run} chain {CHAIN}: {len(steps)} parties, {n} stand rows (+0..+25 s), lane not run in the last 0.6 s: {stale}")
print("gate:", ", ".join(f"{k or '-'} {v}" for k, v in gates.most_common()))
print("lane source:", ", ".join(f"{k or '-'} {v}" for k, v in src.most_common()))
print("steps per party:", " ".join(f"{k}:{steps[k]}/{cuts[k]}cut" for k in sorted(steps)))
print("Spirit of Hunger beyond 8 yd (walk and stand rows):", ", ".join(f"{k} {v}" for k, v in spirit.most_common()))
