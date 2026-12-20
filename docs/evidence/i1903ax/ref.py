#!/usr/bin/env python3
"""The reference's route pull 10-12 window (Rq8vjW6TXLaMwYPA#1, 114-160 s): damage taken per player by source and ability,
and the Brewmaster's casts at 114-135 s. Reads the JSON of
`wcl-ref events 12825 --difficulty m+ --ability 1,1297699,1297701,1241214 --type damage --limit 0 --json` (DMG) and
`wcl-ref events 12825 --difficulty m+ --ability 121253,115181,205523,100780,101546,119582,1241059,115546,322109,1217413,116705,119381 --type cast --limit 0 --json` (CASTS).
Usage: ref.py DMG CASTS"""
import json, sys, collections
dmg, casts = (json.load(open(p))["kills"][0]["events"] for p in sys.argv[1:3])
a, b = 114, 160
tk = collections.defaultdict(collections.Counter); tot = collections.Counter()
for e in dmg:
    if a <= e["t_s"] <= b and e["type"] == "damage" and "#" in str(e.get("target")):
        amt = e.get("amount", 0) + e.get("absorbed", 0)
        tk[e["target"]][(e["source"], e["ability_name"])] += amt; tot[e["target"]] += amt
print(f"damage taken {a}-{b} s (amount + absorbed)")
for n in tot:
    print(f"  {n:24s} {tot[n]/1e3:8.0f}k {tot[n]/(b-a)/1e3:6.1f}k/s")
    for k, v in tk[n].most_common(5): print(f"        {v/1e3:8.0f}k {k}")
print("Brewmaster casts 114-135 s:", [(round(e["t_s"], 1), e["ability_name"]) for e in casts if 114 <= e["t_s"] <= 135 and "Brew" in e["source"]])
