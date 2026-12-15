#!/usr/bin/env python3
"""Damage per window per bot from the slice's Combat.damage events (done, white, pet_white amounts), grouped by side.
usage: windows.py SQLITE SIDE=ENC,ENC,... [SIDE=...]   (the bot's base name is its name without the 2-letter copy suffix)
Prints, per side: each potion drinker's damage in 0-30 s and 30-60 s and its whole-pull DPS, and per spec the 0-30 s DPS."""
import collections, json, sqlite3, sys

POTION_BASES = None
db = sqlite3.connect("file:%s?mode=ro" % sys.argv[1], uri=True)
names = dict(db.execute("SELECT guid, name FROM bot"))
W = [(0, 30), (30, 60), (0, 10), (10, 20), (20, 30)]
sides = {}
for arg in sys.argv[2:]:
    side, encs = arg.split("=")
    sides[side] = [int(x) for x in encs.split(",")]

drinkers = set()
for (g,) in db.execute("SELECT DISTINCT guid FROM event WHERE feature='consumable' AND type='used' AND payload LIKE '%damage_potion%'"):
    drinkers.add(names[g][:-2])
# a bot given a potion that does not drink it (the base side) is matched by base name with the after side's drinkers

out = {}
for side, encs in sides.items():
    per = collections.defaultdict(lambda: collections.defaultdict(float))
    spec_of, dur_of = {}, {}
    for eid in encs:
        opened, ended, name = db.execute("SELECT opened_ms, ended_ms, name FROM encounter WHERE id=?", (eid,)).fetchone()
        guids = dict(db.execute("SELECT guid, spec FROM encounter_player WHERE encounter=?", (eid,)))
        q = ("SELECT guid, t, payload FROM event WHERE subsystem='Combat' AND feature='damage' AND type IN ('done','white','pet_white') "
             "AND t BETWEEN ? AND ? AND guid IN (%s)" % ",".join("?" * len(guids)))
        for g, t, p in db.execute(q, [opened, ended] + list(guids)):
            s = (t - opened) / 1000
            a = json.loads(p).get("amount", 0)
            key = (eid, g)
            per[key]["all"] += a
            for w in W:
                if w[0] <= s < w[1]:
                    per[key]["%d-%d" % w] += a
        for g, spec in guids.items():
            spec_of[(eid, g)] = spec
            dur_of[(eid, g)] = (ended - opened) / 1000
    out[side] = (per, spec_of, dur_of)

for side, (per, spec_of, dur_of) in out.items():
    print("== %s (encounters %s)" % (side, ",".join(map(str, sides[side]))))
    rows = []
    for (eid, g), d in per.items():
        base = names[g][:-2]
        if base in drinkers:
            rows.append((base, eid, names[g], d["0-30"] / 30 / 1000, d["30-60"] / 30 / 1000, d["all"] / dur_of[(eid, g)] / 1000))
    print("  potion bots (k dps): name enc 0-30 30-60 pull")
    for r in sorted(rows):
        print("   %-13s %3d %8.0f %8.0f %8.0f" % (r[2], r[1], r[3], r[4], r[5]))
    sums = collections.defaultdict(list)
    for (base, eid, n, a, b, c) in rows:
        sums[base].append((a, b, c))
    print("  potion bots mean per base name: 0-30 30-60 pull")
    for base, v in sorted(sums.items()):
        print("   %-11s %8.0f %8.0f %8.0f  (n=%d)" % (base, sum(x[0] for x in v) / len(v), sum(x[1] for x in v) / len(v), sum(x[2] for x in v) / len(v), len(v)))
    tot = collections.defaultdict(float)
    for (eid, g), d in per.items():
        for k in ("0-10", "10-20", "20-30", "30-60", "all"):
            tot[(eid, k)] += d[k]
    print("  raid k dps per pull: enc 0-10 10-20 20-30 30-60 pull")
    for eid in sides[side]:
        dur = max(v for (e, g), v in dur_of.items() if e == eid)
        print("   %3d %8.0f %8.0f %8.0f %8.0f %8.0f" % (eid, tot[(eid, "0-10")] / 10e3, tot[(eid, "10-20")] / 10e3, tot[(eid, "20-30")] / 10e3,
                                                  tot[(eid, "30-60")] / 30e3, tot[(eid, "all")] / dur / 1e3))
