#!/usr/bin/env python3
"""i1903dc reader: per party (key level from Group.run.keystone running), the Spirits of Hunger 245855 fought (distinct
creatures the party damaged) and killed, the adds that joined pulls (Group.pull.add: entry, spawn, link), the hold spots drawn
round a patrol (Group.pull.hold_spot draw_crossed / at_head), the capacity decisions and forecasts that counted a patrol
(`patrols`, `:p` in forced_pulls), and the `from_pull` of the forecast rows. Window: key start to key start + N minutes.

Usage: patrols.py DB RUN [--minutes 30]"""
import json
import sqlite3
import sys
from collections import Counter, defaultdict

db, run = sys.argv[1], int(sys.argv[2])
minutes = float(sys.argv[sys.argv.index("--minutes") + 1]) if "--minutes" in sys.argv else 30.0
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(con.execute("SELECT guid, name FROM bot"))
start, level = {}, {}
for t, p in con.execute("SELECT t, payload FROM event WHERE run_id=? AND subsystem='Group' AND feature='run' AND type='keystone'", (run,)):
    j = json.loads(p)
    if j.get("result") == "running" and j.get("group") not in start:
        start[j["group"]] = t
        level[j["group"]] = j.get("level") or j.get("key_level")
end = {g: s + int(minutes * 60000) for g, s in start.items()}
suffix = {}
spirits = defaultdict(set)
spirit_killed = defaultdict(set)
for t, g, p in con.execute("SELECT t, guid, payload FROM event WHERE run_id=? AND subsystem='Combat' AND feature='damage' AND type='done' "
                           "AND payload LIKE '%\"target_entry\":245855%'", (run,)):
    j = json.loads(p)
    sfx = names.get(g, "??")[-2:]
    spirits[sfx].add(j["target_guid"])
    if j.get("killed"):
        spirit_killed[sfx].add(j["target_guid"])
adds = defaultdict(Counter)
holds = defaultdict(Counter)
decide_p = defaultdict(list)
ahead_p = defaultdict(list)
from_pull = defaultdict(Counter)
for t, p, typ in con.execute("SELECT t, payload, type FROM event WHERE run_id=? AND subsystem='Group' AND feature='pull' "
                             "AND type IN ('add','hold_spot','capacity')", (run,)):
    j = json.loads(p)
    g = j.get("group")
    if g not in start or not (start[g] <= t <= end[g]):
        continue
    if typ == "add":
        adds[g][(j.get("entry"), j.get("name"), j.get("spawn_id"), j.get("link"), j.get("pull_n"))] += 1
    elif typ == "hold_spot" and j.get("result") in ("clear", "none_clear"):
        holds[g]["spots"] += 1
        holds[g]["draw_crossed"] += 1 if j.get("draw_crossed") else 0
        holds[g]["at_head"] += 1 if j.get("at_head") else 0
        if j.get("crossed_spawn"):
            holds[g][f"crossed:{j['crossed_spawn']}"] += 1
    elif typ == "capacity" and j.get("result") == "decide" and j.get("patrols"):
        decide_p[g].append(f"chain {j.get('chain')} {j.get('route_pulls')} patrols {j['patrols']} forced={j.get('forced')}")
    elif typ == "capacity" and j.get("result") == "ahead":
        from_pull[g][j.get("from_pull")] += 1
        if ":p" in (j.get("forced_pulls") or ""):
            ahead_p[g].append(j["forced_pulls"])
# party suffix from a member's group rows
member_sfx = {}
for g2, p in con.execute("SELECT guid, payload FROM event WHERE run_id=? AND subsystem='Group' AND feature='run' AND type='keystone'", (run,)):
    j = json.loads(p)
    if j.get("group") and g2 in names:
        member_sfx[j["group"]] = names[g2][-2:]
print(f"# run {run}: {len(start)} parties, window {minutes:.0f} min from key start\n")
print("| party | key | Spirits fought | Spirits killed | Spirit adds (spawn x rows) | other adds (entry:spawn x rows) | hold spots: drawn across a patrol / at the head | forecast from_pull |")
print("|---|---|---|---|---|---|---|---|")
tot = Counter()
for g in sorted(start, key=lambda g: member_sfx.get(g, g)):
    sfx = member_sfx.get(g, "?")
    sp = Counter(k[2] for k, n in adds[g].items() for _ in range(n) if k[0] == 245855)
    other = Counter(f"{k[0]}:{k[2]}" for k, n in adds[g].items() for _ in range(n) if k[0] != 245855)
    h = holds[g]
    fp = ",".join(f"{k}x{v}" for k, v in sorted(from_pull[g].items(), key=lambda kv: kv[0] or 0))
    print(f"| {sfx} | {level.get(g)} | {len(spirits[sfx])} | {len(spirit_killed[sfx])} | {' '.join(f'{k}x{v}' for k, v in sorted(sp.items()))} | "
          f"{' '.join(f'{k}x{v}' for k, v in sorted(other.items()))} | {h['draw_crossed']}/{h['spots']}, {h['at_head']} | {fp} |")
    if level.get(g) == 24:
        tot["parties"] += 1
        tot["spirits"] += len(spirits[sfx])
        for s, n in sp.items():
            tot[f"spirit_add:{s}"] += n
print()
print("+24 totals:", dict(tot))
print("\n## capacity decisions that counted a patrol")
for g in sorted(decide_p, key=lambda g: member_sfx.get(g, g)):
    for line in decide_p[g][:6]:
        print(f"- {member_sfx.get(g)}: {line}")
print("\n## forecasts with a patrol counted (first 3 per party)")
for g in sorted(ahead_p, key=lambda g: member_sfx.get(g, g)):
    for line in ahead_p[g][:3]:
        print(f"- {member_sfx.get(g)}: {line}")
