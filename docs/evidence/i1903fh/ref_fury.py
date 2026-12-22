#!/usr/bin/env python3
"""Fury of the War God in the references: who takes each Echoing Fury 1243408, the members' distance to the boss, and each spec's damage a second on Nalorakk in and out of Fury."""
import math
from collections import defaultdict
from lib import *
for lv in range(21, 26):
    f = Fight("nal", lv); up = [f.t(e) for e in f.ev["BuffsE"] if e.get("abilityGameID") == 1243002]; ws = [(a - 1, b) for a, b in zip(up[::2], up[1::2])]
    print(f"+{lv}")
    for a, b in ws:
        n = defaultdict(int); low = {}
        for e in f.ev["DamageTakenF"]:
            if a <= f.t(e) <= b + 1 and e["targetID"] in f.spec and e["type"] == "damage":
                p = f.who(e["targetID"])
                if e.get("abilityGameID") == 1243408: n[p] += 1
                if e.get("maxHitPoints") and e.get("resourceActor") == 2: low[p] = min(low.get(p, 1), e["hitPoints"] / e["maxHitPoints"])
        print(f"  Fury {a:.0f}-{b:.0f}: hits", dict(n), "lowest health", {k: f"{v:.0%}" for k, v in low.items()})
    # damage a second on the boss in and out
    inn, out = defaultdict(float), defaultdict(float); ti = sum(b - a for a, b in ws)
    for e in f.ev["DamageDoneF"]:
        if e["type"] == "damage" and f.name(e["targetID"]) == "Nalorakk" and 0 <= f.t(e):
            p = f.who(f.src(e["sourceID"])); (inn if any(a <= f.t(e) <= b for a, b in ws) else out)[p] += e.get("amount", 0) + e.get("absorbed", 0)
    print("  damage k/s on the boss in Fury / outside:", ", ".join(f"{p} {inn[p] / ti / 1e3:.0f}/{out[p] / (f.len - ti) / 1e3:.0f}" for p in sorted(out) if p[0] != "?"))
