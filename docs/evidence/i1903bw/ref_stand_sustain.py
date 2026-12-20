#!/usr/bin/env python3
"""Reference tank (Monksea, Warcraft Logs Rq8vjW6TXLaMwYPA#1) over the first stand (fight 31.0 s) in 5 s buckets up to 15 s:
damage taken per source creature (swings, landed, avoided, damage before mitigation, health removed), distinct melee
attackers, healing received per ability (effective, absorbs as their own rows). Usage: ref_stand_sustain.py [STAND_S] [SPAN_S]"""
import collections, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
STAND = float(sys.argv[1]) if len(sys.argv) > 1 else 31.0
SPAN = float(sys.argv[2]) if len(sys.argv) > 2 else 15.0
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType gameID } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
names = {a["id"]: a["name"] for a in md["actors"]}
abil = {a["gameID"]: a["name"] for a in md["abilities"]}
tank = next(a["id"] for a in md["actors"] if a["name"] == "Monksea")
def fetch(dt, host):
    ev, start = [], T0 + int(STAND * 1000)
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }'
             % (CODE, dt, host, FID, start, T0 + int((STAND + SPAN) * 1000)))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev
dmg = [x for x in fetch("DamageTaken", "Friendlies") if x.get("targetID") == tank and x.get("type") == "damage"]
heal = [x for x in fetch("Healing", "Friendlies") if x.get("targetID") == tank and x.get("type") in ("heal", "absorbed")]
src = collections.defaultdict(lambda: [0, 0, 0, 0.0, 0.0])
att = collections.defaultdict(set)
for x in dmg:
    t = (x["timestamp"] - T0) / 1000 - STAND
    k = int(t // 5)
    s = names.get(x.get("sourceID"), "?")
    r = src[(s, x.get("abilityGameID"))]
    r[0] += 1
    if x.get("hitType") in (7, 8, 0):
        r[2] += 1
    else:
        r[1] += 1
    r[3] += x.get("unmitigatedAmount", 0) or 0
    r[4] += x.get("amount", 0) or 0
    if x.get("abilityGameID") == 1:
        att[k].add(x.get("sourceID"), ) if False else att[k].add((x.get("sourceID"), x.get("sourceInstance")))
print(f"== reference stand {STAND:.1f} s + {SPAN:.0f} s: damage taken by source/ability (n, landed, avoided, unmitigated k/s, health removed k/s)")
for (s, a), r in sorted(src.items(), key=lambda kv: -kv[1][3]):
    print(f"   {s:28s} {abil.get(a, a)!s:24s} n {r[0]:3d} landed {r[1]:3d} avoided {r[2]:3d} raw {r[3]/SPAN/1000:7.0f}k/s removed {r[4]/SPAN/1000:6.0f}k/s")
tot = [sum(r[i] for r in src.values()) for i in range(5)]
print(f"   total n {tot[0]} landed {tot[1]} avoided {tot[2]} raw {tot[3]/SPAN/1000:.0f}k/s removed {tot[4]/SPAN/1000:.0f}k/s")
print("   distinct melee attackers per 5 s:", [len(att[k]) for k in range(int(SPAN // 5))])
hs = collections.Counter()
for x in heal:
    nm = abil.get(x.get("abilityGameID"), x.get("abilityGameID"))
    src_n = names.get(x.get("sourceID"), "?")
    hs[(src_n, nm)] += x.get("amount", 0) or 0
print(f"== reference healing received by the tank (effective, k/s over {SPAN:.0f} s; Stagger rows are absorbs)")
for (s, nm), v in hs.most_common():
    print(f"   {s:14s} {nm!s:36s} {v/SPAN/1000:7.0f}k/s")
print(f"   total without Stagger {sum(v for (s, nm), v in hs.items() if nm != 'Stagger')/SPAN/1000:.0f}k/s")
