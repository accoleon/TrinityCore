#!/usr/bin/env python3
"""Reference tanks' damage taken per hit by ability, from a `wcl-ref events --type damage --json` document."""
import json, sys
from collections import defaultdict

d = json.load(open(sys.argv[1]))
for kill in d["kills"]:
    agg = defaultdict(lambda: [0, 0, 0])
    for ev in kill["events"]:
        tgt = ev.get("target", "")
        if not any(s in tgt for s in ("Warrior-Protection", "Druid-Guardian")):
            continue
        key = (tgt.split("#")[0], ev.get("ability"), ev.get("ability_name", ""))
        a = agg[key]
        a[0] += 1
        a[1] += ev.get("amount", 0) or 0
        a[2] += ev.get("absorbed", 0) or 0
    print(f"{'tank':20} {'spell':>8} {'ability':24} {'hits':>5} {'amount':>9} {'absorbed':>9} {'per_hit':>8} {'per_hit+abs':>11}")
    for (t, s, n), (h, amt, ab) in sorted(agg.items()):
        print(f"{t:20} {s!s:>8} {n[:24]:24} {h:>5} {amt:>9} {ab:>9} {amt // h:>8} {(amt + ab) // h:>11}")
