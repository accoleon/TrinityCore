#!/usr/bin/env python3
"""Pooled first burst cast after each stand (chain 12 = route pulls 1-8, chain 21 = route pull 10): per spell, per party
the first cast at or after the stand - 15 s (time from the stand, creatures the player damages in the next 3 s), then the
median and the worst (earliest) over the parties, and how many came before the stand.

Usage: burst_summary.py OURS.json   (ours_extract.py output)"""
import json, statistics, sys

BURST = {107574: "Avatar", 167105: "Colossus Smash", 227847: "Bladestorm", 446035: "Bladestorm", 102543: "Incarnation", 5217: "Tiger's Fury",
         285381: "Primal Wrath", 1243807: "Frantic Frenzy", 13750: "Adrenaline Rush", 51690: "Killing Spree", 132578: "Invoke Niuzao"}
REF = {12: {"Avatar": "+5/17", "Colossus Smash": "+5/17", "Bladestorm": "+5/17", "Incarnation": "+5/17", "Tiger's Fury": "+5/17",
            "Primal Wrath": "+5/17", "Frantic Frenzy": "+6/18", "Adrenaline Rush": "+2/12", "Killing Spree": "+2/12", "Invoke Niuzao": "-1/8"},
       21: {"Avatar": "-", "Colossus Smash": "+7/16", "Bladestorm": "+9/16", "Incarnation": "+7/15", "Tiger's Fury": "+8/15",
            "Primal Wrath": "+7/15", "Frantic Frenzy": "+8/15", "Adrenaline Rush": "+4/13", "Killing Spree": "+9/15", "Invoke Niuzao": "-"}}
ours = json.load(open(sys.argv[1]))
for chain in (12, 21):
    print(f"=== chain {chain}: spell | reference t/n | ours first cast per party: median t, median n, earliest t, before the stand, parties")
    rows = {}
    for p in ours:
        st = p["anchors"].get(f"stand{chain}")
        if st is None:
            continue
        nxt = [w for w in p.get("wipes", []) if w > st]
        end = min(nxt[0] if nxt else st + 40, st + 40)
        for spec, P in p["players"].items():
            seen = set()
            for t, spell, src in P["casts"]:
                name = BURST.get(spell)
                if not name or name in seen or not (st - 15 <= t <= end):
                    continue
                seen.add(name)
                n = len({d[4] for d in P["damage"] if t <= d[0] < t + 3})
                rows.setdefault(name, []).append((t - st, n))
    for name in BURST.values():
        v = rows.get(name)
        if not v:
            print(f"  {name:16s} ref {REF[chain][name]:7s} | none")
            continue
        ts = [x[0] for x in v]
        ns = [x[1] for x in v]
        print(f"  {name:16s} ref {REF[chain][name]:7s} | median {statistics.median(ts):+.1f} s / {statistics.median(ns):.0f}, "
              f"earliest {min(ts):+.1f} s, before the stand {sum(1 for t in ts if t < 0)}/{len(v)}")
