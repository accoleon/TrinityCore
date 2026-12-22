"""healer.py DB RUN [NAME]: per pull the Glacial Torment dispels, own defensives, potions, group cooldowns, the healer's casts and mana."""
import sys
from collections import Counter, defaultdict
from ours import load, role, ROLE
p = load(sys.argv[1], int(sys.argv[2]), sys.argv[3] if len(sys.argv) > 3 else "Sentinel of Winter")
OWN = {115203: "Fortifying Brew", 322507: "Celestial Brew", 1241059: "Celestial Infusion", 122278: "Dampen Harm", 108271: "Astral Shift", 61336: "Survival Instincts", 22812: "Barkskin", 118038: "Die by the Sword",
       23920: "Spell Reflection", 97462: "Rallying Cry", 185311: "Crimson Vial", 31224: "Cloak of Shadows", 5277: "Evasion", 1966: "Feint", 98008: "Spirit Link", 108280: "Healing Tide", 114052: "Ascendance", 202168: "Impending Victory", 22842: "Frenzied Regeneration", 198103: "Earth Elemental", 108281: "Ancestral Guidance"}
for q in p:
    ages = [round(e[6]["age_ms"] / 1000, 1) for e in q["ev"] if e[2] == "Combat.dispel" and e[3] == "ended" and e[6].get("aura") == 1235549]
    print(f"== {q['tag']} {q['id']} {q['result']} {q['len']:.0f} s; Glacial Torment held {sorted(ages)}")
    own = defaultdict(list)
    for e in q["ev"]:
        if e[2] == "Combat.cooldown" and e[3] == "cast" and e[6]["spell"] in OWN: own[role(q, e[1])].append((round(e[0]), OWN[e[6]["spell"]]))
        if e[2] == "Items.consumable" and e[3] == "used": own[role(q, e[1])].append((round(e[0]), e[6]["category"]))
    for r in ROLE.values(): print("  ", r, sorted(own[r]))
    heal = Counter(); low = []
    for e in q["ev"]:
        if e[2] == "Combat.heal" and e[3] == "cast" and role(q, e[1]) == "Resto": heal[e[6]["spell"]] += 1
        if e[2] == "Combat.heal" and e[3] == "raid_low": low.append((round(e[6]["t_ms"] / 1000), e[6]["name"][:4], round(e[6]["low_pct"])))
    print("   healer casts per minute", {k: round(v * 60 / q["len"], 1) for k, v in heal.most_common(8)}, "low", low[:12])
