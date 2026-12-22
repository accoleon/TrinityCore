#!/usr/bin/env python3
"""One timeline per boss and run: enemy casts, boss health, and per 10 s the party's damage (boss, others), damage taken, healing. ref_timeline.py sent|nal [LEVELS]"""
import sys
from collections import defaultdict
from lib import Fight, BOSS
import re
boss = sys.argv[1]; levels = [int(x) for x in sys.argv[2].split(",")] if len(sys.argv) > 2 else [21, 22, 23, 24, 25]
CD = {108280: "Healing Tide Totem", 98008: "Spirit Link Totem", 114052: "Ascendance", 97462: "Rallying Cry", 118038: "Die by the Sword", 386208: "Defensive Stance", 23920: "Spell Reflection",
 1966: "Feint", 31224: "Cloak of Shadows", 5277: "Evasion", 185311: "Crimson Vial", 22812: "Barkskin", 61336: "Survival Instincts", 22842: "Frenzied Regeneration", 5487: "Bear Form", 319454: "Heart of the Wild",
 108271: "Astral Shift", 198103: "Earth Elemental", 115203: "Fortifying Brew", 1241059: "Celestial Infusion", 322507: "Celestial Brew", 31821: "Aura Mastery", 642: "Divine Shield", 498: "Divine Protection", 633: "Lay on Hands", 6940: "Blessing of Sacrifice",
 48707: "Anti-Magic Shell", 51052: "Anti-Magic Zone", 48792: "Icebound Fortitude", 55233: "Vampiric Blood", 49028: "Dancing Rune Weapon", 196718: "Darkness", 198589: "Blur", 2825: "Bloodlust", 32182: "Heroism", 80353: "Time Warp", 390386: "Fury of the Aspects", 264667: "Primal Rage",
 107574: "Avatar", 227847: "Bladestorm", 167105: "Colossus Smash", 13750: "Adrenaline Rush", 51690: "Killing Spree", 102543: "Incarnation", 106951: "Berserk", 191427: "Metamorphosis", 132578: "Niuzao", 1263569: "Anger Capacitor"}
for lv in levels:
    f = Fight(boss, lv); print(f"\n=== {boss} +{lv}: {f.len:.1f} s, party " + ", ".join(sorted(f.who(p) for p in f.spec)))
    casts = defaultdict(list)
    for e in f.ev["CastsE"]:
        if f.t(e) >= -1: casts[(f.name(e["sourceID"]), e["abilityGameID"], e["type"])].append(f.t(e))
    for k, v in sorted(casts.items(), key=lambda x: x[1][0]):
        if k[1] != 1: print(f"  {k[0]:22} {k[1]:8} {k[2]:9} " + " ".join(f"{x:.1f}" for x in v[:40]))
    hp = {}; mx = 0
    for e in f.ev["DamageDoneF"]:
        if f.name(e["targetID"]) == BOSS[boss] and e.get("maxHitPoints") and e.get("resourceActor") == 2: hp[int(f.t(e) // 10)] = e["hitPoints"] / e["maxHitPoints"]; mx = max(mx, e["maxHitPoints"])
    print(f"  boss max health {mx / 1e6:.0f}M")
    b = defaultdict(lambda: defaultdict(float))
    for e in f.ev["DamageDoneF"]:
        if e["type"] == "damage" and f.enemy(e["targetID"]): b[int(f.t(e) // 10)]["B" if f.name(e["targetID"]) == BOSS[boss] else "O"] += e.get("amount", 0) + e.get("absorbed", 0)
    for e in f.ev["DamageTakenF"]:
        if e["type"] == "damage" and e["targetID"] in f.spec and e.get("abilityGameID") != 124255:
            k = "T" if e["targetID"] == f.tank else "P"; b[int(f.t(e) // 10)][k] += e.get("unmitigatedAmount", 0); b[int(f.t(e) // 10)][k + "l"] += e.get("amount", 0) + e.get("absorbed", 0)
    for e in f.ev["HealingF"]:
        if e["type"] in ("heal", "absorbed") and e.get("targetID") in f.spec: b[int(f.t(e) // 10)]["H"] += e.get("amount", 0)
    print("  10 s bins, M a second: party on boss | on others | unmitigated tank | after reduction tank | unmitigated 4 others | after reduction | healing+absorbs | boss health at bin end")
    for i in range(0, int(f.len // 10) + 1):
        r = b[i]; print(f"  {i * 10:4} " + " ".join(f"{r[k] / 1e7:7.2f}" for k in ("B", "O", "T", "Tl", "P", "Pl", "H")) + f"  {hp.get(i, -1):5.0%}")
    n = max(f.len, 1)
    print("  mean " + " ".join(f"{sum(b[i][k] for i in b if i >= 0) / n / 1e6:7.2f}" for k in ("B", "O", "T", "Tl", "P", "Pl", "H")))
    pc = defaultdict(list)
    for e in f.ev["CastsF"]:
        if e["type"] == "cast" and e["abilityGameID"] in CD and e.get("sourceID") in f.spec: pc[(f.who(e["sourceID"]), CD[e["abilityGameID"]])].append(f.t(e))
    for k, v in sorted(pc.items()): print(f"  {k[0]:12} {k[1]:22} " + " ".join(f"{x:.0f}" for x in v))
