#!/usr/bin/env python3
"""The Hoardmonger's pile runs (Resourceful Measures 1235072/1235075/1235076) against its slams (Earthshatter Slam 1234021,
Bonespike Slam 1235129) and bellows (1234681/1235125) in the pooled reference fights: per fight the boss's 90/70/40 % health
crossings, each cast start, all in s from the boss's first cast or damage taken, and for each crossing the slam nearest it.
Usage: ref_order.py DIR (docs/reference/mplus/den-of-nalorakk: each run's wcl report and fight)."""
import glob
import json
import os
import sys
from pathlib import Path

sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl  # noqa: E402

w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
BOSS = "The Hoardmonger"
NAMES = {1235072: "Meat", 1235075: "Bone", 1235076: "Mushroom", 1234021: "Slam", 1235129: "Bonespike", 1234681: "Bellow",
         1235125: "Hearty", 1234233: "Spoiled"}
PILES, SLAMS = {1235072, 1235075, 1235076}, {1234021, 1235129}


def events(code, fid, t0, t1, dt, host, expr, resources=False):
    out, start = [], t0
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, '
             'filterExpression: "%s", %s limit: 10000) { data nextPageTimestamp } } } }'
             % (code, dt, host, fid, start, t1, expr, "includeResources: true," if resources else ""))
        e = w.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        start = e.get("nextPageTimestamp")
        if not start:
            return out


rows = []
for f in sorted(glob.glob(os.path.join(sys.argv[1], "*.json"))):
    d = json.load(open(f))
    ref = d.get("wcl") or {}
    if ref.get("status") != "matched":
        continue
    code, fid = ref["report"], ref["fight"]
    rep = w.query('{ reportData { report(code: "%s") { fights { id startTime endTime keystoneLevel } } } }' % code)["reportData"]["report"]
    fight = next(x for x in rep["fights"] if x["id"] == fid)
    t0, t1 = fight["startTime"], fight["endTime"]
    casts = [e for e in events(code, fid, t0, t1, "Casts", "Enemies", 'source.name = \\"%s\\"' % BOSS)
             if e.get("abilityGameID") in NAMES and e["type"] in ("begincast", "cast")]
    hp = [(e["timestamp"], 100.0 * e["hitPoints"] / e["maxHitPoints"]) for e in
          events(code, fid, t0, t1, "DamageTaken", "Enemies", 'target.name = \\"%s\\"' % BOSS, True)
          if e.get("type") == "damage" and e.get("maxHitPoints")]
    if not hp:
        continue
    pull = min([hp[0][0]] + [e["timestamp"] for e in casts])
    rel = lambda t: (t - pull) / 1000.0  # noqa: E731
    starts = {}
    for e in casts:   # one start per cast: the begincast, else the cast
        key = (e["abilityGameID"], round(e["timestamp"] / 500))
        if e["type"] == "begincast" or not any(abs(k[1] - key[1]) <= 8 and k[0] == key[0] for k in starts):
            starts[key] = e
    seq = sorted((rel(e["timestamp"]), NAMES[e["abilityGameID"]], e["abilityGameID"]) for e in starts.values())
    seq = [s for i, s in enumerate(seq) if i == 0 or not (s[1] == seq[i - 1][1] and s[0] - seq[i - 1][0] < 4.0)]
    cross = {}
    for t, p in sorted(hp):
        for th in (90, 70, 40):
            if th not in cross and p <= th:
                cross[th] = rel(t)
    level = d.get("mythic_level")
    print(f"##### {code}#{fid} +{level} kill {rel(t1):.1f} s")
    print("  crossings " + ", ".join(f"{k}%@{v:.1f}" for k, v in cross.items()))
    print("  casts     " + ", ".join(f"{n}@{t:.1f}" for t, n, _ in seq))
    for th, tc in cross.items():
        pile = next(((t, n) for t, n, i in seq if i in PILES and t >= tc - 0.5), None)
        slams = [(t, n) for t, n, i in seq if i in SLAMS]
        before = [s for s in slams if tc - 4.0 <= s[0] <= tc]
        after = [s for s in slams if pile and tc < s[0] <= pile[0] + 0.01]
        nxt = next((s for s in slams if s[0] > tc), None)
        state = ("slam_casting" if before else "slam_first" if after else "pile_first")
        rows.append((level, th, tc, pile, nxt, state))
        print(f"  {th}%: crossed {tc:.1f}, pile {pile[1] + '@' + format(pile[0], '.1f') if pile else '-'} (+{(pile[0] - tc) if pile else 0:.1f} s), "
              f"next slam {nxt[1] + '@' + format(nxt[0], '.1f') if nxt else '-'} -> {state}")
print("\nthreshold crossings with a slam due within 6 s after them or casting at them (level, threshold, crossed, pile delay, slam delay, order):")
for level, th, tc, pile, nxt, state in rows:
    if nxt and (nxt[0] - tc <= 6.0 or state == "slam_casting"):
        print(f"  +{level:<3} {th}%  crossed {tc:6.1f}  pile +{(pile[0] - tc) if pile else float('nan'):5.1f} s  slam +{nxt[0] - tc:5.1f} s  {state}")
