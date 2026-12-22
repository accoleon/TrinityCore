#!/usr/bin/env python3
"""Rotten Mushroom 1234740 in our recorded pulls: each one touched, who touched it, how long it stood, what stood on the soaker then,
and the ones nobody touched, with five members alive apart from those after a death.  usage: ours_soaks.py DB:RUNS"""
import bisect, collections, json, math, os, statistics as st, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903ev"))
import hoardlib as h
con, runs = h.connect(sys.argv[1]); marks = ",".join(map(str, runs))
pulls = h.pulls(con, runs)
party = {}                                  # (run, party number) -> member guids are read from the order rows' bots
orders = collections.defaultdict(list)      # cast id -> [(t, run, party, bot, state, reason, land_in, distance)]
for t, run, p in con.execute(f"select t, run_id, payload from event where run_id in ({marks}) and feature='controller' and type='order' and payload like '%1234740%' order by t"):
    d = json.loads(p); orders[run, d["cast_id"]].append((t, d["party"], d["bot"], d["state"], d["reason"], d["land_in_ms"], d["distance"]))
name = {n: g for p in pulls for n, g in p["names"].items()}
def pull_of(bot, t):
    return next((p for p in pulls if name.get(bot) in p["members"] and p["start"] <= t <= p["end"] + 15000), None)
res = collections.Counter(); who = collections.Counter(); age = []; stacks = collections.Counter(); misses = []; far = []; channel = collections.defaultdict(collections.Counter)
app = collections.defaultdict(list)
for t, g, p in con.execute(f"select t, guid, payload from event where run_id in ({marks}) and feature='dispel' and type in ('applied','ended') and payload like '%1234846%' order by t"):
    d = json.loads(p); app[g].append((t, "why" in d, d.get("why"), d.get("age_ms")))
for t, run, p in con.execute(f"select t, run_id, payload from event where run_id in ({marks}) and feature='controller' and type='soak' and payload like '%1234740%' order by t"):
    d = json.loads(p); o = [r for r in orders.get((run, d["cast_id"]), []) if abs(r[0] - t) < 15000]
    q = pull_of(o[-1][2], t) if o else None
    if not q: res["no order given (no living soaker, or outside a pull)", "touched" if d["hits"] else "burst"] += 1; continue
    dead = sum(1 for a, _, _ in q["deaths"] if q["start"] + a * 1000 <= t)
    res["five alive" if not dead else f"{dead} dead", "touched" if d["hits"] else "burst"] += 1
    if d["hits"] and not dead:
        bot = name[o[-1][2]]; who[q["members"][bot]] += 1; age.append((t - o[0][0]) / 1000)
        up = [e for e in app[bot] if e[0] < t - 50][-1:]
        stacks["already poisoned" if up and not up[0][1] and t - up[0][0] < 12000 else "clean"] += 1
        channel[q["id"], round((t - q["start"]) / 40000)][q["members"][bot]] += 1
    if not d["hits"] and not dead: misses.append((q["id"], round((t - q["start"]) / 1000, 1), [r[2:] for r in o]))
for k, v in sorted(res.items()): print(f"{v:4d}  {k[0]}, {k[1]}")
print("five alive: soaker", dict(who), "| seconds from the first order to the touch: median %.1f, 95th percentile %.1f, longest %.1f" % (st.median(age), sorted(age)[int(.95 * len(age))], max(age)), "| soaker then", dict(stacks))
print("most touched by one member in a channel:", sorted(collections.Counter(max(c.values()) for c in channel.values()).items()), "members sharing it", sorted(collections.Counter(len(c) for c in channel.values()).items()))
for m in misses: print("MISS with five alive", m)
gone = [e for v in app.values() for e in v if e[1]]
print("Toxic Spores ended by", dict(collections.Counter(e[2] for e in gone)), "median age %.1f s" % (st.median(e[3] for e in gone) / 1000))
