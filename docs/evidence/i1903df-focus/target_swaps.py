#!/usr/bin/env python3
"""Changes of the assist target per dealer in the first 35 s after the first hit on the Spirit of Hunger, those within 100 ms of the last one, and the most
frequent pair of reasons.

target_swaps.py NAME=DECOMPRESSED_ARCHIVE ...
"""
import json
import sqlite3
import sys
from collections import Counter, defaultdict

SPECS = {71: "Arms", 261: "Subtlety", 260: "Outlaw", 251: "Frost", 103: "Feral", 577: "Havoc", 70: "Retribution", 262: "Elemental"}
for name, db in (a.split("=") for a in sys.argv[1:]):
    c = sqlite3.connect(f"file:{db}?mode=ro&immutable=1", uri=True)
    print(f"# {name}: party, spec, changes in 35 s, of them within 100 ms of the last, most frequent pair")
    out = []
    for run, inst, start, kid in c.execute("select run_id,instance_id,started_ms,id from keystone_run").fetchall():
        members = c.execute("select guid,spec,name from keystone_member where keystone_run=?", (kid,)).fetchall()
        who = {g: s for g, s, _ in members}
        zero = c.execute("select min(t) from damage_done d join unit u on u.id=d.target where d.run_id=? and d.instance_id=? and u.entry=245855 and t>=?", (run, inst, start)).fetchone()[0]
        if not zero:
            continue
        last, count, quick, pairs = {}, Counter(), Counter(), defaultdict(Counter)
        for g, t, p in c.execute("select guid,t,payload from event_row where run_id=? and type='assist' and t between ? and ? order by t", (run, zero, zero + 35000)):
            d = json.loads(p)
            if g not in who or d.get("what") != "attack" or who[g] not in SPECS:
                continue
            reason = d.get("reason") or ""
            why = "order" if "order" in reason else d.get("aided") if d.get("aided") in ("held_spot", "set_aside", "chain_gather") else "pick"
            if g in last:
                count[g] += 1
                quick[g] += t - last[g][0] <= 100
                pairs[g][f"{last[g][1]} > {why}"] += 1
            last[g] = (t, why)
        out += [(members[0][2][-2:], SPECS[who[g]], count[g], quick[g], pairs[g].most_common(1)) for g in who if who[g] in SPECS]
    for row in sorted(out):
        print("  %s %-12s %5d %5d  %s" % row)
