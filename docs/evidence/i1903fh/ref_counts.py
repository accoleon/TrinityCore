#!/usr/bin/env python3
"""Per run: Echo casts at each Echoing Maul, Echoing Fury hits per Fury with the Fury's length, hits per boss cast (Nalorakk); hits per cast and Raging Squall touches (Sentinel).
Boss melee: swings in and out of the casts that hold the boss."""
from collections import defaultdict
from lib import *
def groups(ts, gap):
    g = []
    for t in sorted(ts):
        if g and t - g[-1][-1] < gap: g[-1].append(t)
        else: g.append([t])
    return " ".join(f"{x[0]:.1f}x{len(x)}" for x in g)
for lv in range(21, 26):
    f = Fight("nal", lv); print(f"nal +{lv} {f.len:.0f} s")
    for ab, nm in ((1242976, "Echo's Echoing Maul begins"),): print("  ", nm, groups([f.t(e) for e in f.ev["CastsE"] if e.get("abilityGameID") == ab and e["type"] == "begincast"], 3))
    up = [f.t(e) for e in f.ev["BuffsE"] if e.get("abilityGameID") == 1243002]
    print("   Fury aura", " ".join(f"{a:.1f}-{b:.1f}" for a, b in zip(up[::2], up[1::2])))
    for ab, nm, gap in ((1242887, "Echoing Maul hits", 3), (1297793, "Onslaught hits", 3), (1297797, "Forceful Slam hits", 3), (1243408, "Echoing Fury hits", 8), (1255577, "Spectral Slash", 2), (1262253, "Demoralizing Scream", 2)):
        print(f"   {nm:20}", groups([f.t(e) for e in f.ev["DamageTakenF"] if e.get("abilityGameID") == ab and e["type"] == "damage" and e["targetID"] in f.spec], gap))
for lv in range(21, 26):
    f = Fight("sent", lv); print(f"sent +{lv} {f.len:.0f} s")
    for ab, nm, gap in ((1235549, "Glacial Torment ticks", 6), (1235635, "Raging Squall impacts", 2), (1235641, "tornado touches", 2), (1235795, "Frostspike", 2), (1235829, "Winter's Shroud", 1), (1263590, "Rimeshatter", 1), (1263597, "Rime Detonation", 1), (1235658, "Frozen Tempest", 3), (1297749, "outside the eye", 3), (1236289, "Blizzard's Wrath", 3)):
        print(f"   {nm:22}", groups([f.t(e) for e in f.ev["DamageTakenF"] if e.get("abilityGameID") == ab and e["type"] == "damage" and e["targetID"] in f.spec], gap))
