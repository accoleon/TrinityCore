#!/usr/bin/env python3
"""Per gather (chain 12, chain 21): parties that reached the stand, the tank alive at the stand and 15/30 s after it, the
party's next wipe after the stand; parties whose tank died in the gather before any stand.

Usage: survival.py OURS.json   (ours_extract.py output)"""
import json, statistics, sys

ours = json.load(open(sys.argv[1]))
for chain in (12, 21):
    rows, gather_deaths = [], []
    for p in ours:
        b, st = p["anchors"].get(f"begin{chain}"), p["anchors"].get(f"stand{chain}")
        deaths = p["players"]["Brewmaster"]["deaths"]
        if b is None:
            continue
        if st is None:
            d = [x for x in deaths if x > b]
            gather_deaths.append(f"{p['suffix']} tank died +{d[0] - b:.0f} s after begin" if d else f"{p['suffix']} no stand")
            continue
        d = [x for x in deaths if x >= st - 0.5]
        w = [x for x in p.get("wipes", []) if x >= st]
        rows.append((p["suffix"], d[0] - st if d else None, w[0] - st if w else None))
    print(f"=== chain {chain}: {len(rows)} stands")
    for s, d, w in rows:
        print(f"  {s}: tank death {'+%.1f s' % d if d is not None else 'none'} after the stand, next wipe {'+%.1f s' % w if w is not None else 'none'}")
    alive15 = sum(1 for _, d, _ in rows if d is None or d > 15)
    alive30 = sum(1 for _, d, _ in rows if d is None or d > 30)
    print(f"  tank alive at +15 s {alive15}/{len(rows)}, at +30 s {alive30}/{len(rows)}; no stand: {gather_deaths}")
