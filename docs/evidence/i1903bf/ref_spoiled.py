#!/usr/bin/env python3
"""Spoiled Supplies (1234233) in a reference fight: each cast, then every Spoiled Supplies hit (1234734) on a player and every
Rotten Mushroom (1234740) cast or summon by The Hoardmonger in the 8 s after it, with the time from the cast, the target and the
aura tick (1100 ms period) it falls in. Usage: ref_spoiled.py CODE FIGHT [CODE FIGHT ...]"""
import collections
import os
import sys
from pathlib import Path

sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl  # noqa: E402

w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
BOSS = "The Hoardmonger"


def events(code, fid, t0, t1, dt, host, expr):
    out, start = [], t0
    while True:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, '
             'filterExpression: "%s", limit: 10000) { data nextPageTimestamp } } } }' % (code, dt, host, fid, start, t1, expr))
        e = w.query(q)["reportData"]["report"]["events"]
        out += e["data"]
        start = e.get("nextPageTimestamp")
        if not start:
            return out


args = sys.argv[1:]
summary = collections.Counter()
for code, fid in zip(args[0::2], map(int, args[1::2])):
    rep = w.query('{ reportData { report(code: "%s") { fights { id startTime endTime keystoneLevel } masterData { actors { id name type } } } } }' % code)["reportData"]["report"]
    f = next(x for x in rep["fights"] if x["id"] == fid)
    names = {a["id"]: a["name"] for a in rep["masterData"]["actors"]}
    t0, t1 = f["startTime"], f["endTime"]
    casts = [e for e in events(code, fid, t0, t1, "Casts", "Enemies", 'source.name = \\"%s\\" and ability.id in (1234233, 1234734, 1234740)' % BOSS)]
    hits = [e for e in events(code, fid, t0, t1, "DamageTaken", "Friendlies", 'ability.id = 1234734') if e["type"] == "damage"]
    summons = [e for e in events(code, fid, t0, t1, "Summons", "Enemies", 'source.name = \\"%s\\"' % BOSS)]
    print(f"##### {code}#{fid} +{f.get('keystoneLevel')}")
    for c in [e for e in casts if e["abilityGameID"] == 1234233 and e["type"] == "cast"]:
        ct = c["timestamp"]
        print(f"  Spoiled Supplies cast at {(ct - t0) / 1000:.1f} s")
        rows = []
        for e in hits:
            if ct <= e["timestamp"] <= ct + 8000:
                rows.append(((e["timestamp"] - ct) / 1000, "hit", names.get(e["targetID"], e["targetID"]), e.get("amount", 0) + e.get("absorbed", 0)))
        for e in casts:
            if e["abilityGameID"] != 1234233 and ct <= e["timestamp"] <= ct + 8000:
                rows.append(((e["timestamp"] - ct) / 1000, f"{e['type']} {e['abilityGameID']}", names.get(e.get("targetID"), ""), 0))
        for e in summons:
            if ct <= e["timestamp"] <= ct + 8000:
                rows.append(((e["timestamp"] - ct) / 1000, f"summon {e.get('abilityGameID')}", "", 0))
        per_tick = collections.defaultdict(lambda: collections.Counter())
        for t, kind, who, amt in sorted(rows, key=lambda r: r[0]):
            tick = int(t / 1.1 + 0.5)
            per_tick[tick][kind.split()[0]] += 1
            print(f"    +{t:5.2f} s  tick~{tick}  {kind:18} {str(who):22} {amt:>10}")
        n_hits = sum(1 for r in rows if r[1] == "hit")
        n_sum = sum(1 for r in rows if r[1].startswith("summon"))
        print(f"    hits {n_hits}, summons {n_sum}, per tick " + ", ".join(f"{k}:{dict(v)}" for k, v in sorted(per_tick.items())))
        summary["casts"] += 1
        summary["hits"] += n_hits
        summary["summons"] += n_sum
print("total", dict(summary))
