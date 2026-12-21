#!/usr/bin/env python3
"""The reference Restoration Shaman (Warcraft Logs Rq8vjW6TXLaMwYPA#1) over a stand window: damage taken by source and
ability (amount + absorbed = before absorbs), Razor Dive 1238439 per tick and the most ticks in one second (stacks), per
member, healing on itself by spell (effective) and from others, absorbs on itself by absorb spell, its buffs' uptime
(Astral Shift 108271, Earth Shield 383648/974, Soulcoil Barrier 1307578, Spirit Link, Earthen Wall), its casts of
defensives and trinkets, and its distance to the tank and to the nearest Keen-Eyed Striker / Spirit of Hunger at each hit
(Warcraft Logs x/y, hundredths of a yard).
Usage: ref_recap.py [STAND_S] [SPAN_S]"""
import collections, math, sys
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
tank = next(a["id"] for a in md["actors"] if a["subType"] == "Monk" and a["type"] == "Player")
players = [1, 2, 3, 4, 5]


def fetch(dt, extra=""):
    ev, start = [], A - 20000
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true %s) { data nextPageTimestamp } } } }'
             % (CODE, dt, FID, start, B, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev


rel = lambda x: (x["timestamp"] - T0) / 1000 - STAND
inw = lambda x: A <= x["timestamp"] <= B
taken = [x for x in fetch("DamageTaken", ", sourceID: %d" % sham) if x.get("type") == "damage" and inw(x)]
tot = sum(x.get("amount", 0) + x.get("absorbed", 0) for x in taken)
print(f"== reference shaman, stand {STAND:.1f} s + {SPAN:.0f} s: taken (before absorbs) {tot / 1e6:.2f}M = {tot / SPAN / 1000:.0f}k/s")
by = collections.defaultdict(lambda: [0, 0, 0])
for x in taken:
    k = (names.get(x.get("sourceID"), x.get("sourceID")), x.get("abilityGameID"))
    by[k][0] += x.get("amount", 0) + x.get("absorbed", 0); by[k][1] += x.get("absorbed", 0); by[k][2] += 1
for k, b in sorted(by.items(), key=lambda kv: -kv[1][0])[:8]:
    print(f"  {k[0]} {k[1]} {abil.get(k[1], '')}: {b[0] / 1e6:.2f}M ({b[0] / SPAN / 1000:.0f}k/s) absorbed {b[1] / 1e6:.2f}M n={b[2]}")
# Razor Dive per member
for p in players:
    ev = [x for x in fetch("DamageTaken", ", sourceID: %d, abilityID: 1238439" % p) if x.get("type") == "damage" and inw(x)]
    secs = collections.Counter(int(rel(x)) for x in ev)
    ticks = sorted(x.get("amount", 0) + x.get("absorbed", 0) for x in ev)
    unm = sorted(x.get("unmitigatedAmount", 0) for x in ev)
    print(f"  Razor Dive on {names[p]}: {len(ticks)} ticks, {sum(ticks) / 1e6:.2f}M, per tick median {ticks[len(ticks) // 2] / 1000 if ticks else 0:.0f}k max {ticks[-1] / 1000 if ticks else 0:.0f}k, most ticks in one second {max(secs.values(), default=0)}, unmitigated median {unm[len(unm) // 2] / 1000 if unm else 0:.0f}k")
heal = [x for x in fetch("Healing", ", targetID: %d" % sham) if x.get("type") == "heal" and inw(x)]
selfh = collections.Counter(); other = collections.Counter()
for x in heal:
    src = x.get("sourceID")
    own = src == sham or act.get(src, {}).get("petOwner") == sham
    (selfh if own else other)[(x.get("abilityGameID"), names.get(src))] += x.get("amount", 0)
print(f"  self heal {sum(selfh.values()) / SPAN / 1000:.0f}k/s: " + ", ".join(f"{abil.get(s, s)} {v / SPAN / 1000:.0f}" for (s, _), v in selfh.most_common(14)))
print(f"  from others {sum(other.values()) / SPAN / 1000:.0f}k/s: " + ", ".join(f"{abil.get(s, s)}({n}) {v / SPAN / 1000:.0f}" for (s, n), v in other.most_common(5)))
absorbed = [x for x in fetch("Healing", ", targetID: %d" % sham) if x.get("type") == "absorbed" and inw(x)]
ab = collections.Counter()
for x in absorbed:
    ab[x.get("abilityGameID")] += x.get("amount", 0)
print(f"  absorbs on the shaman {sum(ab.values()) / 1e6:.2f}M: " + ", ".join(f"{abil.get(s, s)} {s} {v / 1e6:.2f}M" for s, v in ab.most_common(6)))
buffs = sorted([x for x in fetch("Buffs", ", targetID: %d" % sham)], key=lambda x: x["timestamp"])
for sp in (108271, 383648, 974, 1307578, 98007, 98008, 198838, 201633):
    on, up, ev = None, 0, []
    for x in buffs:
        if x.get("abilityGameID") != sp:
            continue
        ev.append(f"{x['type']}@{rel(x):+.1f}")
        if x["type"] in ("applybuff",) and on is None:
            on = x["timestamp"]
        elif x["type"] == "removebuff":
            if on is None:
                on = A - 20000
            up += max(0, min(x["timestamp"], B) - max(on, A)); on = None
    if on is not None:
        up += max(0, B - max(on, A))
    if ev:
        print(f"  buff {abil.get(sp, sp)} {sp}: up {100 * up / (B - A):.0f}% of the window; {' '.join(ev[:10])}")
casts = [x for x in fetch("Casts", ", sourceID: %d" % sham) if x.get("type") == "cast" and x["timestamp"] <= B]
want = {108271, 98008, 198838, 974, 383648, 1307578, 79206, 108280, 16191, 207399, 5394, 108281}
print("  casts: " + ", ".join(f"{abil.get(x['abilityGameID'], x['abilityGameID'])} {x['abilityGameID']}@{rel(x):+.1f}" for x in casts if x["abilityGameID"] in want or abil.get(x["abilityGameID"], "").lower().find("soul") >= 0))
# positions: the shaman's (on damage taken, its own resources), the tank's and the creatures' (their casts)
pos = collections.defaultdict(list)
for x in fetch("DamageTaken", ", hostilityType: Friendlies") + fetch("Casts", ", hostilityType: Enemies") + fetch("Casts"):
    src = x.get("resourceActor") == 1
    rid = x.get("sourceID") if src else x.get("targetID")
    if "x" in x and rid:
        key = (rid, x.get("sourceInstance") if src else x.get("targetInstance"))
        pos[key].append((x["timestamp"], x["x"] / 100, x["y"] / 100))


def at(key, t):
    p = pos.get(key)
    if not p:
        return None
    return min(p, key=lambda q: abs(q[0] - t))


creat = {k for k in pos if act.get(k[0], {}).get("name") in ("Keen-Eyed Striker", "Spirit of Hunger")}
dt, ds, dh = [], [], []
for x in taken:
    me = (x["timestamp"], x["x"] / 100, x["y"] / 100) if "x" in x else None
    tk = at((tank, None), x["timestamp"])
    if not me:
        continue
    if tk and abs(tk[0] - x["timestamp"]) < 3000:
        dt.append(math.hypot(me[1] - tk[1], me[2] - tk[2]))
    for nm, lst in (("Keen-Eyed Striker", ds), ("Spirit of Hunger", dh)):
        c = [at(k, x["timestamp"]) for k in creat if act[k[0]]["name"] == nm]
        c = [q for q in c if q and abs(q[0] - x["timestamp"]) < 3000]
        if c:
            lst.append(min(math.hypot(me[1] - q[1], me[2] - q[2]) for q in c))
med = lambda l: sorted(l)[len(l) // 2] if l else float("nan")
print(f"  distance at hits: tank median {med(dt):.1f} yd (n={len(dt)}), nearest Keen-Eyed Striker {med(ds):.1f} yd (n={len(ds)}), nearest Spirit of Hunger {med(dh):.1f} yd (n={len(dh)})")
