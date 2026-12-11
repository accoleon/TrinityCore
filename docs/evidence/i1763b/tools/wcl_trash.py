"""Per creature and ability, the damage the players took in a report's trash fights: hits, casts, damage per cast,
casts per creature, the creature's fight time and damage per second per creature."""
import sys, json, collections
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
from wcl import Wcl
w = Wcl("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs")
code = sys.argv[1]; fights = [int(x) for x in sys.argv[2].split(",")]
want = set(sys.argv[3].split(",")) if len(sys.argv) > 3 else None
meta = w.query("""{ reportData { report(code: "%s") { fights { id startTime endTime }
  masterData { actors { id gameID name type petOwner } abilities { gameID name } } } } }""" % code)["reportData"]["report"]
actors = {a["id"]: a for a in meta["masterData"]["actors"]}
abil = {a["gameID"]: a["name"] for a in meta["masterData"]["abilities"]}
fspan = {f["id"]: (f["startTime"], f["endTime"]) for f in meta["fights"]}

def events(dt, host, fid):
    s, e = fspan[fid]; out = []
    while s is not None:
        q = """{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }""" % (code, dt, host, fid, s, e)
        r = w.query(q)["reportData"]["report"]["events"]
        out += r["data"]; s = r["nextPageTimestamp"]
    return out

dmg = collections.defaultdict(lambda: dict(hits=0, amount=0, targets=set(), srcs=set()))
casts = collections.defaultdict(int)
first = {}; last = {}
for fid in fights:
    for ev in events("DamageTaken", "Friendlies", fid):
        if ev.get("type") not in ("damage",): continue
        src = actors.get(ev.get("sourceID"), {}); 
        if src.get("type") != "NPC": continue
        name = src["name"]
        key = (name, ev["abilityGameID"])
        d = dmg[key]; d["hits"] += 1; d["amount"] += ev.get("amount", 0) + ev.get("absorbed", 0)
        d["targets"].add(ev.get("targetID")); d["srcs"].add((fid, ev.get("sourceID"), ev.get("sourceInstance", 0)))
    for ev in events("Casts", "Enemies", fid):
        src = actors.get(ev.get("sourceID"), {})
        if src.get("type") != "NPC": continue
        inst = (fid, ev.get("sourceID"), ev.get("sourceInstance", 0))
        if ev.get("type") == "cast":
            casts[(src["name"], ev["abilityGameID"])] += 1
    # creature lifetimes: first and last event where the NPC deals or takes damage
    for dt, host, role in (("DamageDone", "Enemies", "sourceID"), ("DamageTaken", "Enemies", "targetID")):
        for ev in events(dt, host, fid):
            a = actors.get(ev.get(role), {})
            if a.get("type") != "NPC": continue
            inst = (fid, ev.get(role), ev.get("sourceInstance" if role == "sourceID" else "targetInstance", 0))
            first[inst] = min(first.get(inst, ev["timestamp"]), ev["timestamp"]); last[inst] = max(last.get(inst, 0), ev["timestamp"])

life = collections.defaultdict(lambda: [0, 0.0])
for inst, t0 in first.items():
    n = actors[inst[1]]["name"]; life[n][0] += 1; life[n][1] += (last[inst] - t0) / 1000.0
rows = []
for (name, aid), d in sorted(dmg.items(), key=lambda kv: (kv[0][0], -kv[1]["amount"])):
    if want and name not in want: continue
    c = casts.get((name, aid), 0); n, secs = life[name]
    rows.append(dict(creature=name, ability=aid, name=abil.get(aid, "?"), amount=d["amount"], hits=d["hits"], casts=c,
        per_cast=round(d["amount"] / c) if c else None, per_hit=round(d["amount"] / d["hits"]), units=n, unit_s=round(secs, 1),
        dps_per_unit=round(d["amount"] / secs) if secs else None, cast_every_s=round(secs / c, 1) if c else None,
        targets_per_cast=round(d["hits"] / c, 2) if c else None))
for name, (n, secs) in sorted(life.items()):
    if want and name not in want: continue
    rows.append(dict(creature=name, ability=0, name="(lifetime)", units=n, unit_s=round(secs, 1)))
json.dump(rows, sys.stdout, indent=1)
