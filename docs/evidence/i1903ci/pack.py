#!/usr/bin/env python3
"""The first gather's pack per +24 party against the reference: the creatures the party fights from the tank's chain 12
'begin' row to its 'stand' row +30 s (a creature the party damaged or that damaged the party), counted per creature name.
Reference Rq8vjW6TXLaMwYPA#1, route pulls 1-8 (first hits 20.8-29.1 s): Thornclaw Gatherer 6, Curious Yearling 4,
Keen-Eyed Striker 3, Territorial Matriarch 2, Earthwhisper Tender 1, Spirit of Hunger 1 (plus its Starvation Effigies).
Usage: pack.py DB RUN:SUF,SUF ..."""
import json, sqlite3, sys
from collections import Counter

REF = {"Thornclaw Gatherer": 6, "Curious Yearling": 4, "Keen-Eyed Striker": 3, "Territorial Matriarch": 2,
       "Earthwhisper Tender": 1, "Spirit of Hunger": 1}
ROLES = ("Viadok", "Kukokarn", "Tuflashor", "Tretrar", "Saedrag")
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
names = {g: n for g, n in con.execute("select guid,name from bot")}
entry_name = {}
pooled = Counter(); n = 0
print("party | " + " | ".join(REF) + " | other")
print("ref   | " + " | ".join(str(v) for v in REF.values()) + " |")
for spec in sys.argv[2:]:
    run, sufs = spec.split(":"); run = int(run)
    for suf in sufs.split(","):
        party = [g for g, nm in names.items() if nm.endswith(suf) and nm.startswith(ROLES)]
        tank = [g for g in party if names[g].startswith("Viadok")]
        if not tank:
            continue
        begin = stand = None
        for t, p in con.execute("select t,payload from event where run_id=? and guid=? and feature='pull' and type='chain' order by t", (run, tank[0])):
            d = json.loads(p)
            if d.get("chain") != 12:
                continue
            if d.get("result") == "begin" and begin is None:
                begin = t
            if d.get("result") == "stand" and stand is None:
                stand = t
        if not begin or not stand:
            print(f"{run}:{suf} no stand"); continue
        n += 1
        seen = {}
        for g in party:
            for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='done' and t between ? and ?", (run, g, begin, stand + 30000)):
                d = json.loads(p)
                if d.get("target_entry"):
                    seen[d["target_guid"]] = d["target"]
            for (p,) in con.execute("select payload from event where run_id=? and guid=? and feature='damage' and type='taken' and t between ? and ?", (run, g, begin, stand + 30000)):
                d = json.loads(p)
                if d.get("source_entry") and d.get("source_guid", "").startswith("Creature"):
                    seen[d["source_guid"]] = d["source"]
        c = Counter(seen.values())
        pooled.update(c)
        other = {k: v for k, v in c.items() if k not in REF}
        print(f"{run}:{suf} | " + " | ".join(str(c.get(k, 0)) for k in REF) + f" | {other}")
print(f"\n{n} parties, mean per party: " + ", ".join(f"{k} {pooled[k] / max(1, n):.1f} (ref {v})" for k, v in REF.items()))
