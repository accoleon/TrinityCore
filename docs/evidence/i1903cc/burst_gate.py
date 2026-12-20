#!/usr/bin/env python3
"""Per party, per gather (chain 12 = route pulls 1-8, chain 21 = route pull 10): the stand, the collapse row (collapsed /
collapse_bound, its near/fighting), and each burst cast's time from the stand with the distinct creatures the player
damages in the next 3 s.

Usage: burst_gate.py OURS.json[,OURS.json...]   (ours_extract.py output)"""
import json, sys

BURST = {107574: "Avatar", 167105: "Colossus Smash", 227847: "Bladestorm", 446035: "Bladestorm", 102543: "Incarnation",
         5217: "Tiger's Fury", 285381: "Primal Wrath", 1243807: "Frantic Frenzy", 13750: "Adrenaline Rush",
         51690: "Killing Spree", 132578: "Invoke Niuzao"}
ours = [p for f in sys.argv[1].split(",") for p in json.load(open(f))]
for chain in (12, 21):
    print(f"=== chain {chain}")
    for p in ours:
        st = p["anchors"].get(f"stand{chain}")
        if st is None:
            continue
        end = p["wipe_s"] if p["wipe_s"] and p["wipe_s"] > st else st + 40
        col = next(((ct, d) for ct, who, d in p["chain"] if d.get("chain") == chain and d.get("result") in ("collapsed", "collapse_bound")
                    and ct >= st), None)
        cs = f"{col[1]['result']} +{col[0] - st:.1f} s near {col[1].get('near')}/{col[1].get('fighting')}" if col else "no collapse row"
        stand_row = next((d for ct, who, d in p["chain"] if d.get("chain") == chain and d.get("result") == "stand"), {})
        print(f"{p['suffix']} stand {st:.1f} fighting {stand_row.get('fighting')}; {cs}; window to {end:.1f}")
        for spec, P in p["players"].items():
            items = []
            for t, spell, src in P["casts"]:
                if spell in BURST and st - 15 <= t <= min(end, st + 30):
                    n = len({d[4] for d in P["damage"] if t <= d[0] < t + 3})
                    items.append(f"{BURST[spell]} {t - st:+.1f}/{n}")
            if items:
                print(f"    {spec:12s} " + ", ".join(dict.fromkeys(items)))
