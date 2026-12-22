#!/usr/bin/env python3
"""Every melee swing of Nalorakk 246404 in our archived pulls (a bots-events database), seconds from the pull. ours_swings.py DB"""
import json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
for eid, run, a, b in c.execute("select id, run_id, opened_ms, ended_ms from encounter where encounter_id=3209").fetchall():
    gs = [g for g, in c.execute("select guid from encounter_player where encounter=?", (eid,))]
    r = [(t - a) / 1000 for t, p in c.execute(f"select t, payload from event where type='taken' and run_id=? and t between ? and ? and guid in ({','.join(map(str, gs))}) order by t", (run, a - 500, b)) for d in [json.loads(p)] if d["source_entry"] == 246404 and d["kind"] == "melee"]
    print(f"pull {eid}: {(b - a) / 1000:.0f} s, {len(r)} swings, {len(r) / (b - a) * 60000:.1f} a minute:", " ".join(f"{x:.1f}" for x in r))
