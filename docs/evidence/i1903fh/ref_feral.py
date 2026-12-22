#!/usr/bin/env python3
"""The reference Feral's Bear Form 5487, Frenzied Regeneration 22842 (cast, ticks, share of maximum health) and defensives beside the boss's hits on it. All five logs."""
from lib import Fight
for b in ("nal", "sent"):
    for lv in (21, 22, 23, 24, 25):
        f = Fight(b, lv); dr = [i for i, s in f.spec.items() if s == "Druid"]
        if not dr: print(b, lv, "no druid"); continue
        d = dr[0]; n = {5487: "Bear", 22842: "FrenziedRegen", 22812: "Barkskin", 61336: "SurvivalInst", 768: "Cat"}
        print(b, lv, " ".join(f"{f.t(e):.1f}:{n[e['abilityGameID']]}" for e in f.ev["CastsF"] if e.get("sourceID") == d and e["type"] == "cast" and e["abilityGameID"] in n and f.t(e) > 0))
        h = [e for e in f.ev["HealingF"] if e.get("targetID") == d and e.get("abilityGameID") == 22842 and e["type"] == "heal" and f.t(e) > 0]
        if h: print(f"   {len(h)} ticks, raw share of maximum health a tick {sum((e['amount'] + e.get('overheal', 0)) / e.get('maxHitPoints', 1) for e in h) / len(h):.3f}")
