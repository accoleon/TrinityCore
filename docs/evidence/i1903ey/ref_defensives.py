#!/usr/bin/env python3
"""Every cast hit of a boss ability on the party: per member health before, landed, absorbed, health after; and the defensive, absorb and healing
cooldowns each member cast from 8 s before to 4 s after its first hit. ref_defensives.py sent|nal ABILITY [LO HI]"""
import sys
from ref_lib import load, tanks
CD = {108280: "Healing Tide Totem", 98008: "Spirit Link Totem", 114052: "Ascendance", 97462: "Rallying Cry", 118038: "Die by the Sword", 386208: "Defensive Stance", 190456: "Ignore Pain",
 1966: "Feint", 31224: "Cloak of Shadows", 5277: "Evasion", 185311: "Crimson Vial", 22812: "Barkskin", 61336: "Survival Instincts", 22842: "Frenzied Regeneration", 5487: "Bear Form", 124974: "Nature's Vigil", 319454: "Heart of the Wild",
 108271: "Astral Shift", 108270: "Stone Bulwark Totem", 192077: "Wind Rush Totem", 198103: "Earth Elemental", 115203: "Fortifying Brew", 122278: "Dampen Harm", 122783: "Diffuse Magic", 1241059: "Celestial Infusion", 322507: "Celestial Brew", 119582: "Purifying Brew", 132578: "Niuzao",
 31821: "Aura Mastery", 642: "Divine Shield", 498: "Divine Protection", 633: "Lay on Hands", 184662: "Shield of Vengeance", 403876: "Divine Protection", 6940: "Blessing of Sacrifice", 1022: "Blessing of Protection", 204018: "Spellwarding",
 48707: "Anti-Magic Shell", 51052: "Anti-Magic Zone", 48792: "Icebound Fortitude", 55233: "Vampiric Blood", 49028: "Dancing Rune Weapon", 49039: "Lichborne", 48743: "Death Pact", 196718: "Darkness", 198589: "Blur", 23920: "Spell Reflection", 202168: "Impending Victory",
 207399: "Ancestral Protection", 198838: "Earthen Wall Totem", 383013: "Poison Cleansing", 974: "Earth Shield", 443454: "Ancestral Swiftness", 378081: "Nature's Swiftness", 77764: "Stampeding Roar", 106898: "Stampeding Roar", 102342: "Ironbark", 29166: "Innervate"}
boss, ab = sys.argv[1], int(sys.argv[2]); lo, hi = (int(sys.argv[3]), int(sys.argv[4])) if len(sys.argv) > 4 else (21, 25)
for lvl, t0, spec, names, k, d in load(boss, lo, hi):
    tank = tanks(k["taken"], spec)
    hits = sorted((e for e in k["taken"] if e.get("abilityGameID") == ab and e["targetID"] in spec and e["type"] == "damage"), key=lambda e: e["timestamp"])
    groups = []
    for e in hits:
        if groups and e["timestamp"] - groups[-1][-1]["timestamp"] < 2500: groups[-1].append(e)
        else: groups.append([e])
    print(f"\n+{lvl}")
    for g in groups:
        a, b = g[0]["timestamp"], g[-1]["timestamp"]; out = []
        for p in sorted({e["targetID"] for e in g}):
            es = [e for e in g if e["targetID"] == p]; f = es[0]
            before = (f.get("hitPoints", 0) + f.get("amount", 0)) / max(f.get("maxHitPoints", 1), 1)
            low = min(e.get("hitPoints", 0) / max(e.get("maxHitPoints", 1), 1) for e in es)
            out.append(f"{spec[p][:6]}{'*' if p == tank else ''} {before:.0%}>{low:.0%} landed {sum(e.get('amount', 0) for e in es) / 1e3:.0f}k abs {sum(e.get('absorbed', 0) for e in es) / 1e3:.0f}k")
        cds = [f"{(e['timestamp'] - a) / 1000:+.1f} {spec[e['sourceID']][:6]} {CD[e['abilityGameID']]}" for e in sorted(k["pcast"], key=lambda e: e["timestamp"]) if e["type"] == "cast" and e.get("sourceID") in spec and e["abilityGameID"] in CD and e["abilityGameID"] not in (190456, 119582) and a - 8000 <= e["timestamp"] <= b + 4000]
        print(f" {(a - t0) / 1000:6.1f} s  " + " | ".join(out) + "\n           CD: " + ("; ".join(cds) or "none"))
