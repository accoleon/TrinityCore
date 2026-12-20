#!/usr/bin/env python3
"""Creature melee per hit before armor, every Den of Nalorakk trash entry: the reference (Rq8vjW6TXLaMwYPA#1, the whole
fight's melee 1 on players, Warcraft Logs unmitigatedAmount of the non-critical hits, the source's Mother's Wrath 1238053
stacks at the hit from the enemy Buffs events) against ours (telemetry damage.taken melee rows: `original` + `clean`
(CleanDamage, the armor part plus the avoided part) = the swing before armor, of normal/dodge/parry/block swings; swing interval from consecutive rows of one source). Usage: melee_table.py OURS_DB[:SUFFIXES] [...] (SUFFIXES: the staged parties' name suffixes to read, e.g. abc)"""
import collections, json, os, sqlite3, statistics as st, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "tools" / "lib"))
import wcl
CODE, FID = "Rq8vjW6TXLaMwYPA", 1
w = wcl.GuardedWcl(Path(os.environ.get("RUNTIME_ROOT", "/home/accoleon/wowmidnight-runtime")) / "cache" / "warcraftlogs")
rep = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } masterData { actors { id name type gameID } } } } }' % (CODE, FID))["reportData"]["report"]
t0, t1 = rep["fights"][0]["startTime"], rep["fights"][0]["endTime"]
game = {a["id"]: a["gameID"] for a in rep["masterData"]["actors"]}
name = {a["gameID"]: a["name"] for a in rep["masterData"]["actors"] if a["type"] == "NPC"}
def events(dt, host, extra):
    ev, start = [], t0
    while start:
        q = ('{ reportData { report(code: "%s") { events(dataType: %s, hostilityType: %s, fightIDs: [%d], startTime: %d, endTime: %d, %s limit: 10000) { data nextPageTimestamp } } } }'
             % (CODE, dt, host, FID, start, t1, extra))
        e = w.query(q)["reportData"]["report"]["events"]
        ev += e["data"]; start = e.get("nextPageTimestamp")
    return ev
melee = [e for e in events("DamageTaken", "Friendlies", "abilityID: 1,") if e.get("type") == "damage"]
wrath = events("Buffs", "Enemies", "abilityID: 1238053,")
stacks = collections.defaultdict(list)          # (source id, instance) -> [(t, stacks)]
for e in wrath:
    k = (e["targetID"], e.get("targetInstance", 0))
    s = {"applybuff": 1, "removebuff": 0}.get(e["type"], e.get("stack"))
    if s is not None: stacks[k].append((e["timestamp"], s))
def stack_at(k, t):
    s = 0
    for tt, v in stacks.get(k, []):
        if tt <= t: s = v
    return s
ref = collections.defaultdict(lambda: collections.defaultdict(list))
swing = collections.defaultdict(list); last = {}
for e in melee:
    g = game.get(e["sourceID"])
    if g not in name: continue
    k = (e["sourceID"], e.get("sourceInstance", 0))
    kv = k + (e["targetID"],)
    if kv in last and e["timestamp"] - last[kv] < 6000: swing[g].append(e["timestamp"] - last[kv])
    last[kv] = e["timestamp"]
    if e.get("hitType") == 1 and e.get("unmitigatedAmount"):
        ref[g][stack_at(k, e["timestamp"])].append(e["unmitigatedAmount"])
ours = collections.defaultdict(list); oswing = collections.defaultdict(list)
for arg in sys.argv[1:]:
    db, _, sufs = arg.partition(":")
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    olast = {}
    for t, p, who in con.execute("select e.t, e.payload, b.name from event e join bot b on b.guid=e.guid where e.feature='damage' and e.type='taken' "
                                 "and json_extract(e.payload,'$.kind')='melee' order by e.t"):
        if sufs and who[-1:] not in sufs: continue
        d = json.loads(p); g = d.get("source_entry")
        if not g: continue
        k = (d.get("source_guid"), who)      # the swing interval on one victim
        if k in olast and t - olast[k] < 6000: oswing[g].append(t - olast[k])
        olast[k] = t
        if d.get("outcome") in ("normal", "dodge", "parry", "block") and d.get("clean"):
            ours[g].append(d["clean"] + d.get("original", 0))
print(f"{'entry':>7s} {'name':24s} {'ref n':>6s} {'ref 0 stk':>10s} {'ref all':>7s} {'ref by stacks (median M, n)':40s} {'ref swing':>9s} | {'ours n':>6s} {'ours':>7s} {'swing':>6s} {'ours/ref0':>9s}")
for g in sorted(set(ref) | set(ours), key=lambda g: name.get(g, str(g))):
    r = ref.get(g, {}); allr = [x for v in r.values() for x in v]
    r0 = st.median(r[0]) if r.get(0) else None
    bys = " ".join(f"{s}:{st.median(v)/1e6:.2f}({len(v)})" for s, v in sorted(r.items()) if s)
    o = st.median(ours[g]) if ours.get(g) else None
    print(f"{g:7d} {name.get(g, '?')[:24]:24s} {len(allr):6d} {r0/1e6 if r0 else 0:9.2f}M {st.median(allr)/1e6 if allr else 0:6.2f}M {bys[:40]:40s} {st.median(swing[g])/1000 if swing.get(g) else 0:8.2f}s | "
          f"{len(ours.get(g, [])):6d} {o/1e6 if o else 0:6.2f}M {st.median(oswing[g])/1000 if oswing.get(g) else 0:5.2f}s {o/r0 if o and r0 else 0:9.2f}")
