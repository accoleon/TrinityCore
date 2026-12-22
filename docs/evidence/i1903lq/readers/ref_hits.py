"""The seven logged +24 runs at Nalorakk: every damage event of the listed abilities on a player with its buffs, health and absorbs. usage: ref_hits.py OUT.json"""
import json, sys
sys.argv0 = sys.argv; OUT = sys.argv[1]
src = open("/home/accoleon/wowmidnight/stacks/active/i1903lq/tree/docs/evidence/i1903lc/readers/ref_fetch.py").read().split("res = []")[0]
exec(src)
res = []
for code, fid in RUN:
    h = rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers } masterData { actors { id gameID name type subType icon petOwner } } } } }' % (code, fid))
    f = h["fights"][0]; P = set(f["friendlyPlayers"]); A = {a["id"]: (a["icon"] if a["id"] in P else a["name"]) for a in h["masterData"]["actors"]}
    ev = []
    for ab in (1297797, 1242887, 1297793, 1243408):
        ev += events(code, fid, f["startTime"], f["endTime"], "DamageTaken", ability="abilityID: %d, " % ab)
    ts = [e["timestamp"] for e in ev]; a, b = min(ts) - 15000, max(ts) + 3000
    casts = events(code, fid, a, b, "Casts"); heals = events(code, fid, a, b, "Healing"); buffs = events(code, fid, a, b, "Buffs"); en = events(code, fid, a, b, "Casts", "Enemies"); ab = events(code, fid, a, b, "DamageTaken")
    deaths = events(code, fid, a, b, "Deaths")
    res.append(dict(code=code, fid=fid, A=A, P={p: A[p] for p in P}, hits=ev, casts=casts, heals=heals, buffs=buffs, en=en, taken=ab, deaths=deaths)); print(code, len(ev), len(casts), len(heals), len(buffs), {k: v for k, v in res[-1]["P"].items()}, len(deaths), flush=True)
json.dump(res, open(OUT, "w"))
