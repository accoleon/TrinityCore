#!/usr/bin/env python3
"""Intimidation (19577 -> 24394) and Storm Bolt (107570 -> 132169) on Restless Amani: tactic-step casts, tactic orders by
final state and reason, and the stun's hit/miss/apply rows (Combat.encounter.control).
Usage: stun_spells.py <bots-events.sqlite> [--since-ms MS]"""
import argparse, json, sqlite3
from collections import Counter

ap = argparse.ArgumentParser()
ap.add_argument("sqlite")
ap.add_argument("--since-ms", type=int, default=0)
a = ap.parse_args()
db = sqlite3.connect(f"file:{a.sqlite}?mode=ro", uri=True)
for cast, aura, name in ((19577, 24394, "Intimidation"), (107570, 132169, "Storm Bolt")):
    casts = Counter(r[0] for r in db.execute(
        "select json_extract(payload,'$.what') from event where subsystem='Combat' and feature='rotation' and type='cast' "
        "and json_extract(payload,'$.spell')=? and t>=?", (cast, a.since_ms)))
    final = {}
    for t, p in db.execute("select t, payload from event where subsystem='Group' and feature='controller' and type='order' "
                           "and json_extract(payload,'$.kind')='tactic' and json_extract(payload,'$.spell')=? and t>=? order by t",
                           (cast, a.since_ms)):
        d = json.loads(p)
        final[(d["bot"], d["order_id"])] = (d["state"], d["reason"])
    states = Counter(f"{s}{':' + r if r else ''}" for s, r in final.values())
    rows = Counter((r[0], r[1]) for r in db.execute(
        "select json_extract(payload,'$.what'), json_extract(payload,'$.miss') from event where subsystem='Combat' and "
        "feature='encounter' and type='control' and json_extract(payload,'$.spell')=? and json_extract(payload,'$.target_entry')=261509 "
        "and t>=?", (aura, a.since_ms)))
    print(f"{name} {cast}: rotation cast rows {dict(casts)}; orders {len(final)} final {dict(states)}; "
          f"{aura} on Amani: " + ", ".join(f"{w}{'(miss ' + str(m) + ')' if m else ''} {n}" for (w, m), n in sorted(rows.items(), key=str)))
