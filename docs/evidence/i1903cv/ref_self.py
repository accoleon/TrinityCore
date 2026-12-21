#!/usr/bin/env python3
"""The reference Restoration Shaman (Warcraft Logs Rq8vjW6TXLaMwYPA#1) over its first stand: its health per second, the
damage it takes by ability, its health at each of its heal casts and the target of each, the Healing Wave hits with their
crit and the buffs it carries (Unleash Life, Nature's Swiftness, Tidal Waves, Spiritwalker's Grace, Earth Shield).
Usage: ref_self.py [STAND_S] [SPAN_S]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
STAND = float(sys.argv[1]) if len(sys.argv) > 1 else 31.0
SPAN = float(sys.argv[2]) if len(sys.argv) > 2 else 32.0
A, B = T0 + int((STAND - 3) * 1000), T0 + int((STAND + SPAN) * 1000)
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType gameID petOwner } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
names = {a["id"]: (a["subType"] or a["name"]) for a in md["actors"]}
abil = {a["gameID"]: a["name"] for a in md["abilities"]}
sham = next(a["id"] for a in md["actors"] if a["subType"] == "Shaman" and a["type"] == "Player")


def fetch(dt, extra=""):
    ev, start = [], A
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true %s) { data nextPageTimestamp } } } }'
             % (CODE, dt, FID, start, B, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev


rel = lambda x: (x["timestamp"] - T0) / 1000 - STAND
taken = [x for x in fetch("DamageTaken", ", targetID: %d" % sham) if x.get("type") == "damage"]
healed = [x for x in fetch("Healing", ", targetID: %d" % sham) if x.get("type") == "heal"]
hp = sorted([(rel(x), 100 * x["hitPoints"] / x["maxHitPoints"]) for x in taken + healed if x.get("maxHitPoints")])
print(f"== reference shaman health from the stand {STAND:.1f} s (max health {next((x['maxHitPoints'] for x in taken if x.get('maxHitPoints')), '?')})")
per = collections.defaultdict(list)
for t, h in hp:
    if t >= 0:
        per[int(t // 2) * 2].append(h)
print("  " + " ".join(f"{k:+d}:{min(v):.0f}-{max(v):.0f}" for k, v in sorted(per.items())))
allh = [h for t, h in hp if 0 <= t <= SPAN]
print(f"  health % over the window: min {min(allh):.0f} median {sorted(allh)[len(allh)//2]:.0f}; share of readings under 70: {sum(h < 70 for h in allh) / len(allh):.2f}, under 50: {sum(h < 50 for h in allh) / len(allh):.2f}")
by = collections.Counter()
for x in taken:
    if 0 <= rel(x) <= SPAN:
        by[abil.get(x.get("abilityGameID"), x.get("abilityGameID"))] += x.get("amount", 0) + x.get("absorbed", 0)
print(f"  damage taken (amount+absorbed) k/s by ability: " + ", ".join(f"{k} {v / SPAN / 1000:.0f}" for k, v in by.most_common(8)) + f"; total {sum(by.values()) / SPAN / 1000:.0f}")
casts = [x for x in fetch("Casts", ", sourceID: %d" % sham) if x.get("type") == "cast" and 0 <= rel(x) <= SPAN]
print("  heal casts: time spell>target own health %")
for x in casts:
    tg = x.get("targetID")
    own = 100 * x["hitPoints"] / x["maxHitPoints"] if x.get("maxHitPoints") else None
    print(f"    {rel(x):+.1f} {abil.get(x.get('abilityGameID'), x.get('abilityGameID'))}>{'self' if tg == sham else names.get(tg, '-')} own {own:.0f}%" if own is not None else f"    {rel(x):+.1f} {abil.get(x.get('abilityGameID'))}")
hw = [x for x in healed if x.get("abilityGameID") == 77472 and x.get("sourceID") == sham]
print("  Healing Wave on itself: time raw (effective, overheal) crit, health after")
for x in hw:
    if 0 <= rel(x) <= SPAN:
        print(f"    {rel(x):+.2f} {(x.get('amount', 0) + x.get('overheal', 0)) / 1000:.0f}k ({x.get('amount', 0) / 1000:.0f}k, {x.get('overheal', 0) / 1000:.0f}k){' crit' if x.get('hitType') == 2 else ''} -> {100 * x['hitPoints'] / x['maxHitPoints']:.0f}%")
buffs = [x for x in fetch("Buffs", ", targetID: %d" % sham) if x.get("type") in ("applybuff", "removebuff", "applybuffstack", "removebuffstack", "refreshbuff")]
watch = {73685, 378081, 53390, 79206, 383648, 974, 52127, 108271, 2825, 444995, 1267089, 382021, 457496, 470058, 1238439}
print("  buffs on it (Unleash Life, Nature's Swiftness, Tidal Waves, Spiritwalker's Grace, Earth Shield, Water Shield, Astral Shift, ...)")
for x in buffs:
    if x.get("abilityGameID") in watch or rel(x) >= -3:
        if -3 <= rel(x) <= SPAN:
            print(f"    {rel(x):+.2f} {x['type']} {abil.get(x.get('abilityGameID'), x.get('abilityGameID'))} {x.get('abilityGameID')}")
