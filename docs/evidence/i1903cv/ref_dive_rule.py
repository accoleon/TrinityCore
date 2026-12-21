#!/usr/bin/env python3
"""Razor Dive 1238440 target rule on retail, over every stored Den of Nalorakk Mythic+ reference (wcl-ref list 12825).
Per dive: the Keen-Eyed Striker unit (sourceID.sourceInstance), the victim, its role, its health before the hit, the
Striker's own melee target (its last melee swing within 6 s before the cast), the distance Striker->victim at the cast,
and the victim's distance rank among the living players (0 = nearest). Per Striker: the victim sequence.
Usage: ref_dive_rule.py [--json OUT] REPORT#FIGHT..."""
import collections, json, math, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl
w = wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
args = sys.argv[1:]
out = None
if args and args[0] == "--json":
    out, args = args[1], args[2:]


def events(code, fid, a, b, dt, extra):
    ev, start = [], a
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true %s) { data nextPageTimestamp } } } }'
             % (code, dt, fid, start, b, extra))
        e = w.query(q)["reportData"]["report"]["events"]; ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev


rows = []
for ref in args:
    code, fid = ref.split("#"); fid = int(fid)
    md = w.query('{ reportData { report(code: "%s") { masterData { actors { id name type subType } } fights(fightIDs: [%d]) { startTime endTime keystoneLevel } playerDetails(fightIDs: [%d]) } } }' % (code, fid, fid))["reportData"]["report"]
    f = md["fights"][0]; t0, t1, key = f["startTime"], f["endTime"], f.get("keystoneLevel")
    pd = md["playerDetails"]["data"]["playerDetails"]
    role = {}
    for r, lst in pd.items():
        for p in lst:
            role[p["id"]] = ({"tanks": "tank", "healers": "healer", "dps": "dps"}.get(r, r), f'{p.get("type")}-{(p.get("specs") or [{}])[0].get("spec", "?")}')
    casts = [x for x in events(code, fid, t0, t1, "Casts", ", hostilityType: Enemies, abilityID: 1238440") if x.get("type") == "cast"]
    if not casts:
        print(f"{ref} +{key}: no Razor Dive casts"); continue
    hits = [x for x in events(code, fid, t0, t1, "DamageDone", ", hostilityType: Enemies, abilityID: 1238439") if x.get("type") == "damage"]
    strikers = {x["sourceID"] for x in casts}
    melee = [x for x in events(code, fid, t0, t1, "DamageDone", ", hostilityType: Enemies, abilityID: 1") if x.get("sourceID") in strikers]
    pos = collections.defaultdict(list)   # player -> [(t, x, y, hp%)]
    for x in events(code, fid, t0, t1, "Casts", ", hostilityType: Friendlies"):
        if x.get("sourceID") in role and "x" in x and x.get("type") == "cast":
            pos[x["sourceID"]].append((x["timestamp"], x["x"], x["y"], 100 * x.get("hitPoints", 0) / max(1, x.get("maxHitPoints", 1))))
    for x in events(code, fid, t0, t1, "DamageTaken", ", hostilityType: Friendlies"):
        if x.get("targetID") in role and "x" in x:
            pos[x["targetID"]].append((x["timestamp"], x["x"], x["y"], 100 * x.get("hitPoints", 0) / max(1, x.get("maxHitPoints", 1))))
    for v in pos.values():
        v.sort()

    def at(pid, t, span=2500):
        best = None
        for e in pos.get(pid, ()):
            if abs(e[0] - t) <= span and (best is None or abs(e[0] - t) < abs(best[0] - t)):
                best = e
        return best

    for c in casts:
        k = (c["sourceID"], c.get("sourceInstance", 0)); t = c["timestamp"]
        h = next((x for x in hits if x["sourceID"] == k[0] and x.get("sourceInstance", 0) == k[1] and 0 <= x["timestamp"] - t <= 2000), None)
        vic = c.get("targetID") if c.get("targetID", -1) in role else (h or {}).get("targetID")
        sw = [m for m in melee if m["sourceID"] == k[0] and m.get("sourceInstance", 0) == k[1] and 0 <= t - m["timestamp"] <= 6000]
        own = sw[-1]["targetID"] if sw else None
        sx, sy = c.get("x"), c.get("y")
        d = {}
        hp = {}
        for pid in role:
            e = at(pid, t)
            if e and sx is not None:
                d[pid] = math.hypot(e[1] - sx, e[2] - sy) / 100
                hp[pid] = e[3]
        rank = sorted(d, key=d.get).index(vic) if vic in d else None
        vhp = None
        if h and h.get("hitPoints") is not None:
            vhp = 100 * (h["hitPoints"] + h.get("amount", 0)) / max(1, h.get("maxHitPoints", 1))
        rows.append(dict(ref=ref, key=key, striker=f"{k[0]}.{k[1]}", t=round((t - t0) / 1000, 1), victim=vic,
                         vrole=role.get(vic, ("?", "?"))[0], vspec=role.get(vic, ("?", "?"))[1], own=own,
                         own_role=role.get(own, ("?", "?"))[0] if own else None, dist=round(d[vic], 1) if vic in d else None,
                         rank=rank, n=len(d), vhp=round(vhp) if vhp is not None else None,
                         dists={role[p][1]: round(v, 1) for p, v in d.items()}))
    print(f"== {ref} +{key}: {len(casts)} dives")
    per = collections.defaultdict(list)
    for r in rows:
        if r["ref"] == ref:
            per[r["striker"]].append(r)
    for s, seq in sorted(per.items(), key=lambda kv: kv[1][0]["t"]):
        print(f"  Striker {s}: " + ", ".join(f'{r["t"]:.0f}>{r["vrole"][0]}{"=own" if r["own"] == r["victim"] else ""}'
                                            f'({r["dist"]}yd r{r["rank"]}/{r["n"]} {r["vhp"]}%)' for r in seq))

if out:
    Path(out).write_text(json.dumps(rows, indent=1))
same = diff = 0
for ref in args:
    per = collections.defaultdict(list)
    for r in rows:
        if r["ref"] == ref:
            per[r["striker"]].append(r["victim"])
    for seq in per.values():
        for a, b in zip(seq, seq[1:]):
            same += a == b; diff += a != b
n = len(rows)
c = collections.Counter(r["vrole"] for r in rows)
print(f"\n== {n} dives over {len(args)} runs; victim role: " + ", ".join(f"{k} {v} ({100*v/n:.0f}%)" for k, v in c.most_common()))
print(f"  consecutive dives of one Striker on the same victim: {same}, on another: {diff}")
print(f"  victim is the Striker's own melee target: {sum(r['own'] == r['victim'] for r in rows)}; own target known: {sum(r['own'] is not None for r in rows)}; own target's role: {collections.Counter(r['own_role'] for r in rows)}")
rk = collections.Counter(r["rank"] for r in rows if r["rank"] is not None)
print("  victim distance rank (0 nearest): " + ", ".join(f"{k}:{v}" for k, v in sorted(rk.items())) + f"  (players with a position per dive: {collections.Counter(r['n'] for r in rows)})")
far = sum(1 for r in rows if r["rank"] is not None and r["rank"] == r["n"] - 1)
print(f"  victim is the farthest player: {far} of {sum(1 for r in rows if r['rank'] is not None)}")
ds = sorted(r["dist"] for r in rows if r["dist"] is not None)
if ds:
    print(f"  distance Striker->victim: min {ds[0]} median {ds[len(ds)//2]} max {ds[-1]}; under 8 yd {sum(d < 8 for d in ds)}")
