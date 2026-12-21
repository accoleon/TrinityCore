#!/usr/bin/env python3
"""The reference Restoration Shaman (Warcraft Logs Rq8vjW6TXLaMwYPA#1) over a stand window: every cast with its target
and time, each heal by spell with target (self/other), crit share and per-hit amount, Ancestral Awakening 382311 heals
with their target, and Healing Wave cast times (begincast -> cast).
Usage: ref_heals.py [STAND_S] [SPAN_S]"""
import collections, statistics, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
CODE, FID, T0 = "Rq8vjW6TXLaMwYPA", 1, 7389
STAND = float(sys.argv[1]) if len(sys.argv) > 1 else 31.0
SPAN = float(sys.argv[2]) if len(sys.argv) > 2 else 32.0
A, B = T0 + int(STAND * 1000), T0 + int((STAND + SPAN) * 1000)
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType gameID petOwner } abilities { gameID name } } } } }' % CODE)["reportData"]["report"]["masterData"]
act = {a["id"]: a for a in md["actors"]}
names = {a["id"]: (a["subType"] or a["name"]) for a in md["actors"]}
abil = {a["gameID"]: a["name"] for a in md["abilities"]}
sham = next(a["id"] for a in md["actors"] if a["subType"] == "Shaman" and a["type"] == "Player")


def fetch(dt, extra=""):
    ev, start = [], A - 5000
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true %s) { data nextPageTimestamp } } } }'
             % (CODE, dt, FID, start, B, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev


rel = lambda x: (x["timestamp"] - T0) / 1000 - STAND
inw = lambda x: A <= x["timestamp"] <= B
casts = [x for x in fetch("Casts", ", sourceID: %d" % sham) if inw(x) or x.get("type") == "begincast"]
begin = {}
hw_ct = []
print(f"== reference shaman casts, stand {STAND:.1f} s + {SPAN:.0f} s")
line = []
for x in casts:
    sp = x.get("abilityGameID")
    if x.get("type") == "begincast":
        begin[sp] = x["timestamp"]; continue
    if x.get("type") != "cast" or not inw(x):
        continue
    tg = x.get("targetID")
    tn = "self" if tg == sham else names.get(tg, "-")
    ct = (x["timestamp"] - begin.pop(sp)) / 1000 if sp in begin else 0.0
    if sp == 77472:
        hw_ct.append(ct)
    line.append(f"{rel(x):+.1f} {abil.get(sp, sp)}>{tn}" + (f" ({ct:.2f}s)" if ct else ""))
print("  " + "\n  ".join(line))
print(f"  Healing Wave cast times: {', '.join(f'{c:.2f}' for c in hw_ct)}")
heal = [x for x in fetch("Healing", ", sourceID: %d" % sham) if x.get("type") == "heal" and inw(x)]
by = collections.defaultdict(lambda: {"self": [0, 0, 0, []], "other": [0, 0, 0, []]})
for x in heal:
    k = "self" if x.get("targetID") == sham else "other"
    b = by[x.get("abilityGameID")][k]
    amt = x.get("amount", 0) + x.get("overheal", 0)
    b[0] += x.get("amount", 0); b[1] += 1; b[2] += 1 if x.get("hitType") == 2 else 0; b[3].append(amt)
print("  heals by spell: effective k/s, hits, crits, median raw (amount+overheal) per hit")
for sp, d in sorted(by.items(), key=lambda kv: -(kv[1]["self"][0] + kv[1]["other"][0]))[:16]:
    parts = []
    for k in ("self", "other"):
        b = d[k]
        if b[1]:
            parts.append(f"{k} {b[0] / SPAN / 1000:.0f}k/s n={b[1]} crit={b[2]} med={statistics.median(b[3]) / 1000:.0f}k")
        else:
            parts.append(f"{k} -")
    print(f"    {abil.get(sp, sp)} {sp}: " + "; ".join(parts))
aa = [x for x in heal if x.get("abilityGameID") == 382311]
print(f"  Ancestral Awakening 382311: {len(aa)} heals, on self {sum(1 for x in aa if x.get('targetID') == sham)}; targets " + ", ".join(f"{rel(x):+.1f}>{'self' if x.get('targetID') == sham else names.get(x.get('targetID'))} {(x.get('amount', 0) + x.get('overheal', 0)) / 1000:.0f}k" for x in aa))
src = [x for x in heal if x.get("abilityGameID") in (77472, 61295)]
print(f"  Healing Wave + Riptide heals {len(src)} (crit {sum(1 for x in src if x.get('hitType') == 2)}); AA per source heal {len(aa) / max(1, len(src)):.2f}")
print("  heal sequence around each Ancestral Awakening (2 s before): time spell>target raw (crit)")
for a in aa:
    near = [x for x in heal if a["timestamp"] - 2000 <= x["timestamp"] <= a["timestamp"] and x.get("abilityGameID") not in (73921, 382024, 143924, 52042, 1267745)]
    print(f"    AA {rel(a):+.2f} {(a.get('amount', 0) + a.get('overheal', 0)) / 1000:.0f}k <- " + ", ".join(f"{rel(x):+.2f} {abil.get(x.get('abilityGameID'))}>{'self' if x.get('targetID') == sham else names.get(x.get('targetID'))} {(x.get('amount', 0) + x.get('overheal', 0)) / 1000:.0f}k{'*' if x.get('hitType') == 2 else ''}" for x in near))
print("  Ancestral Awakening detail: time effective overheal hitPoints/maxHitPoints of the target after")
for a in aa:
    print(f"    {rel(a):+.2f} eff {a.get('amount', 0) / 1000:.0f}k over {a.get('overheal', 0) / 1000:.0f}k hp {a.get('hitPoints')}/{a.get('maxHitPoints')}")
