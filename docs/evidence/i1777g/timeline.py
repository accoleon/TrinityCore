#!/usr/bin/env python3
"""Added Combat.timeline.entry rows per (spell, source) of map 3004 area casts: entries and mean members (target_count)
in one event-log run, and the real targets of the same spell (Debug.SpellHits rows are not used here; the cast_bar entry
of the same spell, built from the live cast, is the reference). usage: timeline.py EVENTS.sqlite RUN [RUN...]"""
import json, sqlite3, sys, collections
db = sqlite3.connect(sys.argv[1])
for run in sys.argv[2:]:
    acc = collections.defaultdict(list)
    for (p,) in db.execute("select payload from event where run_id=? and feature='timeline' and type='entry'", (run,)):
        d = json.loads(p)
        if d["map"] != 3004 or d["state"] != "added" or d["source"] == "melee" or d["spell"] == 0:
            continue
        acc[(d["spell"], d["spell_name"], d["source"])].append(d["target_count"])
    print(f"run {run}")
    for (sp, name, src), v in sorted(acc.items()):
        print(f"  {sp:>8} {name:<28} {src:<10} entries {len(v):>5}  members mean {sum(v)/len(v):6.1f}  zero {sum(1 for x in v if x == 0):>4}")
