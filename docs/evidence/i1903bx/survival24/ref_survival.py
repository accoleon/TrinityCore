#!/usr/bin/env python3
"""Survival terms of the +24 reference (Rq8vjW6TXLaMwYPA#1) in a fight-time window, from the Warcraft Logs cache.

Usage: ref_survival.py FROM_S TO_S [--json OUT]

Prints: the tank's damage taken split (raw before mitigation = unmitigatedAmount; avoided = dodge/parry/miss, valued at
the mean raw hit of the same source creature and ability; absorbed per absorbing spell from the `absorbed` events;
staggered = the Stagger 115069 absorb; other mitigation = raw - absorbed - taken), by source creature and ability; melee
per swing; healing received by spell and caster; the tank's health; buff uptimes on the tank and the party; the enemy
units alive per second and their time to death; the party's damage per second into the pack; enemy casts and
interrupts; the party's damage taken and deaths.
"""
import json, sys
from collections import Counter, defaultdict

import wcl

T0, T1 = float(sys.argv[1]), float(sys.argv[2])
OUT = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
W = (int(wcl.FIGHT_START + T0 * 1000), int(wcl.FIGHT_START + T1 * 1000))
DUR = T1 - T0
A, B = wcl.master()
P = wcl.PLAYERS
TANK = 1
AVOID = {0: "miss", 7: "dodge", 8: "parry", 10: "immune"}
R = {"window": [T0, T1], "seconds": DUR}


def nm(aid):
    a = A.get(aid)
    if aid in P:
        return P[aid]
    if a and a.get("petOwner") in P:
        return f"{P[a['petOwner']]}'s {a['name']}"
    return a["name"] if a else f"actor {aid}"


def ab(s):
    return "Melee" if s == 1 else B.get(s, f"spell {s}")


def fs(ts):
    return wcl.fight_s(ts)


dt, cov = wcl.events("DamageTaken", "Friendlies", W)
heal, cov_h = wcl.events("Healing", "Friendlies", W)
print(f"# reference window {T0:.0f}-{T1:.0f} s fight time ({DUR:.0f} s); pages cover: damage taken {cov}, healing {cov_h}")

# ---- 1. tank damage taken ----
absorb_ev = [e for e in heal if e["type"] == "absorbed" and e["targetID"] == TANK]
absorb_by = defaultdict(float)
for e in absorb_ev:
    absorb_by[ab(e["abilityGameID"])] += e["amount"]
tk = [e for e in dt if e["targetID"] == TANK and e["type"] == "damage"]
mean_raw = defaultdict(list)
for e in tk:
    if e.get("hitType") not in AVOID and e.get("unmitigatedAmount"):
        mean_raw[(nm(e["sourceID"]) if e["sourceID"] != TANK else "self", e["abilityGameID"])].append(e["unmitigatedAmount"])
mean_raw_all_melee = [v for (s, a), l in mean_raw.items() if a == 1 for v in l]
tot = Counter()
rows = defaultdict(Counter)
for e in tk:
    src = "Stagger (self)" if e["sourceID"] == TANK else nm(e["sourceID"])
    k = (src, ab(e["abilityGameID"]))
    r = rows[k]
    if e.get("hitType") in AVOID:
        l = mean_raw.get((src, e["abilityGameID"])) or mean_raw_all_melee
        est = sum(l) / len(l) if l else 0
        r["avoided"] += est
        r["avoid_n"] += 1
        r["raw"] += est
        tot["avoided"] += est
        tot["raw"] += est
        tot[AVOID[e["hitType"]] + "_n"] += 1
        continue
    amt = e.get("amount", 0) + e.get("overkill", 0)
    absd = e.get("absorbed", 0)
    raw = e.get("unmitigatedAmount", amt + absd)
    if e["sourceID"] == TANK:  # stagger tick: deferred damage, not new raw
        r["stagger_tick"] += amt
        r["taken"] += amt
        tot["stagger_tick"] += amt
        tot["taken"] += amt
        r["n"] += 1
        continue
    r["raw"] += raw
    r["taken"] += amt
    r["absorbed"] += absd
    r["mitigated"] += max(0, raw - amt - absd)
    r["n"] += 1
    if e.get("hitType") == 2:
        r["crit"] += 1
    tot["raw"] += raw
    tot["taken"] += amt
    tot["absorbed"] += absd
    tot["mitigated"] += max(0, raw - amt - absd)
    tot["hits"] += 1
R["tank_taken"] = {k: v / DUR for k, v in tot.items() if not k.endswith("_n")}
R["tank_taken_counts"] = {k: v for k, v in tot.items() if k.endswith("_n") or k == "hits"}
R["tank_absorb_by"] = {k: v / DUR for k, v in absorb_by.items()}
print("\n## 1. tank damage taken per second")
print(" | ".join(f"{k} {v / DUR / 1000:.0f}k" for k, v in tot.items() if not k.endswith("_n") and k != "hits"),
      "| hits", tot["hits"], "| avoided:", {k: v for k, v in tot.items() if k.endswith("_n")})
print("absorbed by spell (k/s):", {k: round(v / DUR / 1000) for k, v in sorted(absorb_by.items(), key=lambda x: -x[1])})
print("source | ability | n (avoided) | raw k/s | avoided | absorbed | other mitigated | taken k/s | raw per landed hit")
by_src = []
for (s, a), r in sorted(rows.items(), key=lambda x: -x[1]["raw"] - x[1]["taken"]):
    land = r["n"]
    print(f"{s} | {a} | {r['n']} ({r['avoid_n']}) | {r['raw'] / DUR / 1000:.0f} | {r['avoided'] / DUR / 1000:.0f} | "
          f"{r['absorbed'] / DUR / 1000:.0f} | {r['mitigated'] / DUR / 1000:.0f} | {r['taken'] / DUR / 1000:.0f} | "
          f"{(r['raw'] - r['avoided']) / land / 1000 if land and a != 'Stagger' else 0:.0f}k")
    by_src.append({"source": s, "ability": a, **{k: v for k, v in r.items()}})
R["tank_rows"] = by_src
# melee per swing by creature name
sw = defaultdict(lambda: [0, 0, 0.0, 0.0])
for e in tk:
    if e["abilityGameID"] != 1 or e["sourceID"] == TANK:
        continue
    k = nm(e["sourceID"])
    sw[k][0] += 1
    if e.get("hitType") in AVOID:
        sw[k][1] += 1
    else:
        sw[k][2] += e.get("unmitigatedAmount", 0)
        sw[k][3] += e.get("amount", 0) + e.get("absorbed", 0)
print("melee swings: creature | swings | avoided | raw per landed | after armor per landed")
for k, (n, av, raw, aft) in sorted(sw.items(), key=lambda x: -x[1][0]):
    print(f"  {k} | {n} | {av} | {raw / max(1, n - av) / 1000:.0f}k | {aft / max(1, n - av) / 1000:.0f}k")
R["melee"] = {k: v for k, v in sw.items()}

# tank health
hp = [(fs(e["timestamp"]), e["hitPoints"] / e["maxHitPoints"] * 100, e["maxHitPoints"]) for e in dt + heal
      if e.get("targetID") == TANK and e.get("resourceActor") == 2 and e.get("maxHitPoints")]
hp.sort()
if hp:
    bins = defaultdict(lambda: 101.0)
    for t, p, m in hp:
        bins[int((t - T0) // 5)] = min(bins[int((t - T0) // 5)], p)
    print("tank min health % per 5 s:", " ".join(f"{bins[i]:.0f}" for i in range(int(DUR // 5) + 1)),
          "| max health", hp[0][2])
    R["tank_min_hp_5s"] = [bins[i] for i in range(int(DUR // 5) + 1)]

# ---- 2. healing received ----
hr = defaultdict(lambda: [0.0, 0.0, 0])
for e in heal:
    if e["type"] != "heal" or e["targetID"] != TANK:
        continue
    k = (ab(e["abilityGameID"]), nm(e["sourceID"]))
    hr[k][0] += e.get("amount", 0)
    hr[k][1] += e.get("overheal", 0)
    hr[k][2] += 1
th = sum(v[0] for v in hr.values())
print(f"\n## 2. tank healing received: {th / DUR / 1000:.0f}k/s effective (+ absorbs {sum(absorb_by.values()) / DUR / 1000:.0f}k/s, of which Stagger {absorb_by.get('Stagger', 0) / DUR / 1000:.0f}k/s)")
for (s, c), (a, o, n) in sorted(hr.items(), key=lambda x: -x[1][0])[:25]:
    print(f"  {s} ({c}) | {n} | {a / DUR / 1000:.1f}k/s | overheal {o / DUR / 1000:.1f}k/s")
R["tank_heal"] = {f"{s} ({c})": a / DUR for (s, c), (a, o, n) in hr.items()}

# ---- 3. buff uptimes ----
bev, _ = wcl.events("Buffs", "Friendlies", (W[0] - 60000, W[1]))
up = defaultdict(float)
state = {}
seen_before = set()
for e in bev:
    k = (e["targetID"], e["abilityGameID"])
    t = e["timestamp"]
    if e["type"] in ("applybuff",):
        state[k] = t
    elif e["type"] in ("refreshbuff", "applybuffstack", "removebuffstack"):
        if k not in state:
            state[k] = W[0] if t >= W[0] else t
    elif e["type"] == "removebuff":
        s = state.pop(k, None)
        if s is None and t >= W[0]:
            s = W[0]  # active since before the page
        if s is not None:
            a, b = max(s, W[0]), min(t, W[1])
            if b > a:
                up[k] += b - a
for k, s in state.items():
    a, b = max(s, W[0]), W[1]
    if b > a:
        up[k] += b - a
print("\n## 3. buff uptime % (tank, then party)")
for tgt in [1, 2, 3, 4, 5]:
    l = sorted(((ab(a), v / (DUR * 10)) for (t, a), v in up.items() if t == tgt), key=lambda x: -x[1])
    print(f"  {P[tgt]}: " + ", ".join(f"{n} {p:.0f}" for n, p in l if p >= 1))
R["uptime"] = {f"{P[t]}|{ab(a)}": v / (DUR * 10) for (t, a), v in up.items() if t in P}

# friendly casts in the window (defensives, crowd control)
casts, _ = wcl.events("Casts", "Friendlies", W)
cc = Counter((P.get(e["sourceID"], nm(e["sourceID"])), ab(e["abilityGameID"])) for e in casts if e["type"] == "cast")
print("\nfriendly casts in window:")
for p in P.values():
    print(f"  {p}: " + ", ".join(f"{a} {n}" for (s, a), n in sorted(cc.items(), key=lambda x: -x[1]) if s == p))
R["casts"] = {f"{s}|{a}": n for (s, a), n in cc.items()}

# ---- 4. pack ----
ed, _ = wcl.events("DamageTaken", "Enemies", (wcl.FIGHT_START, W[1] + 120000))
deaths, _ = wcl.events("Deaths", "Enemies", (wcl.FIGHT_START, W[1] + 120000))
first, dth = {}, {}
for e in ed:
    first.setdefault((e["targetID"], e.get("targetInstance")), e["timestamp"])
for e in deaths:
    dth[(e["targetID"], e.get("targetInstance"))] = e["timestamp"]
alive = [k for k, t in first.items() if t <= W[1] and dth.get(k, 10 ** 12) >= W[0]]
print(f"\n## 4. enemy units in the window: {len(alive)}")
for k in sorted(alive, key=lambda k: first[k]):
    d = dth.get(k)
    print(f"  {nm(k[0])} #{k[1]}: first hit {fs(first[k]):.1f}, death {fs(d) if d else '-'}, "
          f"time to death {((d - first[k]) / 1000) if d else '-'}")
per_s = [sum(1 for k in alive if first[k] <= W[0] + i * 1000 < dth.get(k, 10 ** 12)) for i in range(int(DUR) + 1)]
print("  alive per second:", " ".join(map(str, per_s)))
pdmg = sum(e.get("amount", 0) for e in ed if W[0] <= e["timestamp"] <= W[1] and
           (e["sourceID"] in P or A.get(e["sourceID"], {}).get("petOwner") in P))
print(f"  party damage into enemies: {pdmg / DUR / 1e6:.2f}M/s")
R["pack"] = {"alive_per_s": per_s, "units": len(alive), "party_dps": pdmg / DUR,
             "deaths_in_window": sum(1 for k in alive if W[0] <= dth.get(k, 0) <= W[1])}

# ---- 5. enemy casts and interrupts ----
ec, _ = wcl.events("Casts", "Enemies", W)
ecc = Counter((nm(e["sourceID"]), ab(e["abilityGameID"]), e["type"]) for e in ec)
print("\n## 5. enemy casts (begincast/cast):")
for (s, a, ty), n in sorted(ecc.items()):
    print(f"  {s} | {a} | {ty} {n}")
ints, _ = wcl.events("Interrupts", "Friendlies", W)
print("  interrupts:", [(round(fs(e["timestamp"]), 1), nm(e["sourceID"]), ab(e.get("extraAbilityGameID", 0))) for e in ints])
R["enemy_casts"] = {f"{s}|{a}|{ty}": n for (s, a, ty), n in ecc.items()}
R["interrupts"] = len(ints)

# ---- 7. party damage taken ----
pt = defaultdict(Counter)
for e in dt:
    if e["type"] != "damage" or e["targetID"] == TANK or e["targetID"] not in P:
        continue
    pt[P[e["targetID"]]][ab(e["abilityGameID"]) + " (" + nm(e["sourceID"]) + ")"] += e.get("amount", 0) + e.get("absorbed", 0)
print("\n## 7. party damage taken per second (amount + absorbed), top abilities")
for p, c in pt.items():
    print(f"  {p}: {sum(c.values()) / DUR / 1000:.0f}k/s; " + ", ".join(f"{a} {v / DUR / 1000:.0f}k" for a, v in c.most_common(5)))
R["party_taken"] = {p: sum(c.values()) / DUR for p, c in pt.items()}
hh = defaultdict(float)
for e in heal:
    if e["type"] == "heal" and e["sourceID"] == 3:
        hh["Restoration"] += e.get("amount", 0)
print(f"  healer effective healing {hh['Restoration'] / DUR / 1000:.0f}k/s")
mana = [(fs(e["timestamp"]), cr["amount"], cr["max"]) for e in casts if e.get("sourceID") == 3 and e.get("classResources")
        for cr in e["classResources"] if cr.get("type") == 0]
if mana:
    print(f"  healer mana: first {mana[0][1] / mana[0][2] * 100:.0f}% at {mana[0][0]:.0f} s, last {mana[-1][1] / mana[-1][2] * 100:.0f}% at {mana[-1][0]:.0f} s")
R["healer_hps"] = hh["Restoration"] / DUR
if OUT:
    json.dump(R, open(OUT, "w"), indent=1, default=str)
