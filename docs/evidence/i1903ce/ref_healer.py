#!/usr/bin/env python3
"""The reference Restoration Shaman (Warcraft Logs Rq8vjW6TXLaMwYPA#1) over the first stand (fight 31.0 s, 32 s):
healing by spell (effective, overheal, events, distinct targets per volley), casts with their target and the target's
health, Healing Rain ticks (targets per tick), heals by target role, and the shaman's buffs gained in the window.
Usage: ref_healer.py [STAND_S] [SPAN_S] [--timeline]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
args = [a for a in sys.argv[1:] if not a.startswith("--")]
STAND = float(args[0]) if args else 31.0
SPAN = float(args[1]) if len(args) > 1 else 32.0
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType gameID petOwner } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
names = {a["id"]: (a["subType"] or a["name"]) for a in md["actors"]}
abil = {a["gameID"]: a["name"] for a in md["abilities"]}
sham = next(a["id"] for a in md["actors"] if a["subType"] == "Shaman" and a["type"] == "Player")
pets = {a["id"] for a in md["actors"] if a.get("petOwner") == sham}
def fetch(dt, extra=""):
    ev, start, end = [], T0 + int(STAND * 1000), T0 + int((STAND + SPAN) * 1000)
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000 %s) { data nextPageTimestamp } } } }'
             % (CODE, dt, FID, start, end, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev
heal = [x for x in fetch("Healing", ', sourceID: %d' % sham) if x.get("type") in ("heal", "absorbed")]
heal += [x for p in pets for x in fetch("Healing", ', sourceID: %d' % p) if x.get("type") in ("heal",)]
_seen = set()
heal = [x for x in heal if not (repr(sorted(x.items())) in _seen or _seen.add(repr(sorted(x.items()))))]  # a pet's events come back once per pet actor query that names it
casts = [x for x in fetch("Casts", ', sourceID: %d' % sham) if x.get("type") == "cast"]
buffs = [x for x in fetch("Buffs", ', sourceID: %d' % sham) if x.get("targetID") == sham]
rel = lambda x: (x["timestamp"] - T0) / 1000 - STAND
by = collections.defaultdict(lambda: [0, 0, 0, collections.Counter()])
for x in heal:
    r = by[x.get("abilityGameID")]
    r[0] += x.get("amount", 0) or 0; r[1] += x.get("overheal", 0) or 0; r[2] += 1; r[3][names.get(x.get("targetID"), "?")] += x.get("amount", 0) or 0
tot = sum(r[0] for r in by.values())
print(f"== reference shaman, stand {STAND:.1f} s + {SPAN:.0f} s: {tot / SPAN / 1000:.0f}k/s effective")
print("spell | effective M | overheal % | events | effective by target spec (k)")
for s, r in sorted(by.items(), key=lambda kv: -kv[1][0]):
    tg = ", ".join(f"{k} {v / 1000:.0f}" for k, v in r[3].most_common())
    print(f"{s} {abil.get(s, '')} | {r[0] / 1e6:.2f} | {100 * r[1] / max(1, r[0] + r[1]):.0f} | {r[2]} | {tg}")
# Healing Rain ticks: events of 73921 grouped by timestamp within 0.3 s
for sid in (73921, 382311, 1064):
    ts = sorted(rel(x) for x in heal if x.get("abilityGameID") == sid)
    groups = []
    for t in ts:
        if groups and t - groups[-1][0] < 0.3:
            groups[-1][1] += 1
        else:
            groups.append([t, 1])
    print(f"{sid} {abil.get(sid, '')}: {len(groups)} volleys, targets per volley {collections.Counter(g[1] for g in groups)}, first {groups[0][0] if groups else '-'}")
ah = [x for x in heal if x.get("abilityGameID") == 382311]
print("Ancestral Awakening: " + "; ".join(f"{rel(x):.1f}s {names.get(x.get('targetID'))} {x.get('amount',0)//1000}k+{x.get('overheal',0)//1000}k hp{x.get('hitPoints','?')}" for x in ah))
print("== casts (s, spell, target, target hp% at cast)")
cc = collections.Counter(abil.get(x.get("abilityGameID"), x.get("abilityGameID")) for x in casts)
print(", ".join(f"{k} {v}" for k, v in cc.most_common()))
for x in casts:
    print(f"  {rel(x):5.1f} {abil.get(x.get('abilityGameID'), x.get('abilityGameID'))} -> {names.get(x.get('targetID'), '-')} hp{x.get('hitPoints', '?')} mana{x.get('classResources', [{}])[0].get('amount', '?') if x.get('classResources') else '?'}")
print("== buffs on the shaman (apply / refresh / stack / remove counts)")
bc = collections.Counter((abil.get(x.get("abilityGameID"), x.get("abilityGameID")), x.get("type")) for x in buffs)
for (a, t), v in sorted(bc.items(), key=lambda kv: str(kv[0])):
    print(f"  {a} {t} {v}")
if "--timeline" in sys.argv:
    for x in sorted(heal, key=lambda x: x["timestamp"]):
        print(f"  {rel(x):5.2f} {abil.get(x.get('abilityGameID'))} -> {names.get(x.get('targetID'))} {x.get('amount',0)//1000}k over {x.get('overheal',0)//1000}k hp{x.get('hitPoints','?')} crit{x.get('hitType')}")
