#!/usr/bin/env python3
"""Who carries a Glacial Torment 1235549 for its time in the five logs: ticks (unmitigated, landed, absorbed), health at the start and lowest, the healing it got, and what it and the party cast meanwhile."""
import json, sys
from collections import Counter, defaultdict
sys.path.insert(0, "../i1903fh")
from lib import Fight
ab = {a["gameID"]: a["name"] for a in json.load(open("/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_24.json"))["abilities"]}
for l in (21, 22, 23, 25): ab |= {a["gameID"]: a["name"] for a in json.load(open(f"/home/accoleon/wowmidnight-runtime/evidence/i1903dv/pos/pos_{l}.json"))["abilities"]}
OWN = "Die by the Sword|Defensive Stance|Spell Reflection|Impending Victory|Rallying Cry|Ignore Pain|Astral Shift|Barkskin|Survival Instincts|Frenzied Regeneration|Bear Form|Cloak of Shadows|Feint|Evasion|Crimson Vial|Stoneform|Shadowmeld|Potion|Healthstone|Spirit Link|Healing Tide|Purify Spirit|Shield Wall|Icebound|Anti-Magic|Blur|Darkness|Divine|Lay on|Blessing|Stone Bulwark|Earth Elemental|Prowl|Vanish|Death Pact|Lichborne|Netherwalk|Burrow|Bitter Immunity".split("|")
for lv in range(21, 26):
    f = Fight("sent", lv); on = {}
    print(f"+{lv}")
    for e in sorted(f.ev["DebuffsF"], key=lambda e: e["timestamp"]):
        if e.get("abilityGameID") != 1235549 or e["targetID"] not in f.spec: continue
        m = e["targetID"]
        if e["type"] == "applydebuff": on[m] = f.t(e); continue
        if e["type"] != "removedebuff" or m not in on: continue
        a, b = on.pop(m), f.t(e)
        if b - a < 5: continue
        taken = [x for x in f.ev["DamageTakenF"] if x["targetID"] == m and a - .1 <= f.t(x) <= b + .2 and x["type"] == "damage"]
        T = [x for x in taken if x["abilityGameID"] == 1235549]; W = [x for x in taken if x["abilityGameID"] == 1296519]
        heal = sum(x.get("amount", 0) for x in f.ev["HealingF"] if x["targetID"] == m and a <= f.t(x) <= b)
        hp = [(x["hitPoints"] / x["maxHitPoints"]) for x in taken if x.get("maxHitPoints") and x.get("resourceActor") == 2]
        casts = [f"{ab.get(x['abilityGameID'], x['abilityGameID'])}@{f.t(x) - a:.1f}" for x in f.ev["CastsF"] if x["type"] == "cast" and x.get("sourceID") == m and a - 6 <= f.t(x) <= b and any(o in str(ab.get(x["abilityGameID"], "")) for o in OWN)]
        s = lambda L, k: sum(x.get(k, 0) for x in L)
        print(f"  {f.who(m)} {a:.0f}-{b:.0f} s: Torment {len(T)} ticks unmitigated {s(T, 'unmitigatedAmount') / 1e6:.2f}M landed {s(T, 'amount') / 1e6:.2f} absorbed {s(T, 'absorbed') / 1e6:.2f}; ward {len(W)} pulses {(s(W, 'amount') + s(W, 'absorbed')) / 1e6:.2f}M; all {(s(taken, 'amount') + s(taken, 'absorbed')) / 1e6:.2f}M; healed {heal / 1e6:.2f}M; health lowest {min(hp, default=0):.0%}; own {casts}")
        print("      tick shares", [round((x.get("amount", 0) + x.get("absorbed", 0)) / max(1, x.get("unmitigatedAmount", 1)), 2) for x in T], "size k", round(max((x.get("unmitigatedAmount", 0) for x in T), default=0) / 1e3))
