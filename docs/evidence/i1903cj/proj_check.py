#!/usr/bin/env python3
"""The heal pick's projection (`Combat.heal.cast`: loss % over the 2.5 s look-ahead) against the target's damage in the
next 2.5 s (`original` before absorbs/Stagger, and `health_removed`), by target role and phase (gather = before the
stand, stand = 0-30 s), pooled over the ours_healer.py JSON files given; and the healer's cooldown casts relative to the
stand.  Usage: proj_check.py OURS.json ..."""
import json, statistics, sys
from collections import defaultdict, Counter
agg = defaultdict(list); cds = defaultdict(list); tank_full = Counter(); n_parties = 0
CD = {"Healing Tide Totem", "Spirit Link Totem", "Surging Totem", "Nature's Swiftness", "Astral Shift", "Healing Stream Totem",
      "Unleash Life", "Spiritwalker's Grace", "Ascendance", "Stormstream Totem", "Totemic Projection"}
for f in sys.argv[1:]:
    for P in json.load(open(f)):
        n_parties += 1
        for x in P["proj"]:
            if x["rel"] > 30: continue
            ph = "gather" if x["rel"] < 0 else "stand"
            agg[(x["target"], ph)].append(x)
        for c in P["casts"]:
            if c["name"] in CD and -25 <= c["rel"] <= 30:
                cds[c["name"]].append(c["rel"])
            if c["target"] == "Brewmaster" and c["name"] in ("Chain Heal", "Healing Wave", "Riptide", "Unleash Life") and 0 <= c["rel"] <= 30:
                tank_full["all"] += 1
                if (c["target_hp"] or 0) >= 90: tank_full[">=90"] += 1
med = lambda v: statistics.median(v) if v else float("nan")
print(f"parties {n_parties}")
print("target | phase | picks | median now % | median projected % | median predicted loss % | median rate loss % | median actual original % | median actual health removed % | picks with projected 0 | swing term present")
for (t, ph), xs in sorted(agg.items(), key=lambda k: (str(k[0][0]), k[0][1])):
    print(f"{t} | {ph} | {len(xs)} | {med([x['now'] for x in xs]):.0f} | {med([x['projected'] for x in xs]):.0f} | {med([x['loss'] for x in xs]):.0f} | {med([x['rate_loss'] for x in xs]):.0f} | "
          f"{med([x['actual_original_pct'] for x in xs]):.0f} | {med([x['actual_removed_pct'] for x in xs]):.0f} | {sum(x['projected'] < 1 for x in xs)} | {sum('swing' in (x['incoming'] or '') for x in xs)}")
print(f"\nheals on the tank 0-30 s: {tank_full['all']}, at 90% health or more {tank_full['>=90']}")
print("\ncooldown | casts per party (-25..+30 s) | median s from the stand | times")
for k, v in sorted(cds.items()):
    print(f"{k} | {len(v) / n_parties:.2f} | {med(v):+.1f} | {', '.join(f'{x:+.1f}' for x in sorted(v)[:20])}")
