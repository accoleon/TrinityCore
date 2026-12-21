#!/usr/bin/env python3
"""Major cooldowns (Combat.cooldown.cast, cooldown >= 60 s) cast inside forced against other gather decisions (decide row to the
next decide, at most 250 s), per party member spec, and the lust's moment (Combat.controller.keystone_lust).

Usage: cds.py DB RUN [--minutes 30]
"""
import collections
import json
import sqlite3
import sys

db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = dict(c.execute("select guid, name from bot"))
SPELLS = {108280: "Healing Tide Totem", 98008: "Spirit Link Totem", 114052: "Ascendance", 108271: "Astral Shift",
          97462: "Rallying Cry", 118038: "Die by the Sword", 107574: "Avatar", 227847: "Bladestorm", 115203: "Fortifying Brew",
          22812: "Barkskin", 61336: "Survival Instincts", 5277: "Evasion", 31224: "Cloak of Shadows", 2825: "Bloodlust",
          13750: "Adrenaline Rush", 102543: "Incarnation: Avatar of Ashamane", 132578: "Invoke Niuzao", 322109: "Touch of Death"}
dec = collections.defaultdict(list)
for t, g, p in c.execute("select t, guid, payload from event where run_id=? and subsystem='Group' and feature='pull' and type='capacity' "
                         "and payload like '%\"result\":\"decide\"%'", (run,)):
    j = json.loads(p)
    if j.get("key_level") == 24:
        dec[names.get(g, '?')[-2:]].append((t, j["forced"]))
cds = collections.defaultdict(list)
for t, g, p in c.execute("select t, guid, payload from event where run_id=? and subsystem='Combat' and feature='cooldown' and type='cast'", (run,)):
    j = json.loads(p)
    cds[names.get(g, '?')[-2:]].append((t, j.get("spell")))
inF, inN = collections.Counter(), collections.Counter()
secF = secN = 0.0
for party, ds in dec.items():
    ds.sort()
    for i, (t, forced) in enumerate(ds):
        end = min(ds[i + 1][0] if i + 1 < len(ds) else t + 250000, t + 250000)
        for tt, sp in cds[party]:
            if t <= tt < end and sp in SPELLS:
                (inF if forced else inN)[sp] += 1
        if forced:
            secF += (end - t) / 1000
        else:
            secN += (end - t) / 1000
print(f"forced decision windows {secF:.0f} s, other {secN:.0f} s")
print("| spell | in forced | per forced min | in other | per other min |")
print("|---|---|---|---|---|")
for sp in sorted(SPELLS, key=lambda s: -(inF[s] + inN[s])):
    if inF[sp] + inN[sp]:
        print(f"| {SPELLS[sp]} {sp} | {inF[sp]} | {inF[sp] / secF * 60:.2f} | {inN[sp]} | {inN[sp] / secN * 60:.2f} |")
lust = collections.Counter()
for (p,) in c.execute("select payload from event where run_id=? and type='keystone_lust'", (run,)):
    j = json.loads(p)
    if "party" in j:
        lust[(j.get("at"), j.get("route_pull"))] += 1
print("\nkeystone_lust (at, route pull): count")
for k, v in sorted(lust.items(), key=lambda kv: str(kv[0])):
    print(f"- {k}: {v}")
