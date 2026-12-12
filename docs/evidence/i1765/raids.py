#!/usr/bin/env python3
"""Per finder raid of The Soulcoilers (map 3004): landing, step open, holds, first pull, Nek'zali pull, give-ups, min z, west moves.

usage: raids.py <bots-events.sqlite> [since_ms]
"""
import json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
since = int(sys.argv[2]) if len(sys.argv) > 2 else 0
q = lambda sql, *a: db.execute(sql, a).fetchall()

starts = q("""select t, json_extract(payload,'$.group'), json_extract(payload,'$.instance_id'), json_extract(payload,'$.puller')
              from event where subsystem='Group' and feature='run' and type='enter' and map=3004
              and json_extract(payload,'$.what')='start' and t>=? order by t""", since)
fails = 0
for t0, grp, inst, puller in starts:
    def rows(sub, feat, typ, extra=""):
        return q(f"""select t, guid, payload from event where subsystem=? and feature=? and type=? and map=3004
                     and json_extract(payload,'$.group')=? and json_extract(payload,'$.instance_id')=? {extra} order by t""",
                 sub, feat, typ, grp, inst)
    rel = lambda t: None if t is None else round((t - t0) / 1000.0, 1)
    first = lambda r: r[0][0] if r else None
    members = [g for (g,) in q("""select distinct guid from event where subsystem='Group' and feature='run' and type='enter' and map=3004
                                  and json_extract(payload,'$.group')=? and json_extract(payload,'$.instance_id')=?
                                  and json_extract(payload,'$.what')='member'""", grp, inst)]
    opens = rows("Guide", "step", "open")
    nek_open = [r for r in opens if json.loads(r[2]).get("npc_id") == 259927]
    conj = rows("Group", "run", "conjure")
    eq = rows("Group", "run", "entry_quest")
    hh = rows("Group", "pull", "healer_hold")
    pulls = rows("Group", "pull", "pull")
    gfail = rows("Guide", "step", "failed")
    drives = rows("Group", "lead", "drive")
    # Nek'zali's encounter start: the encounter table row (opened_ms) for this instance
    enc = q("select opened_ms, ended_ms, result from encounter where map=3004 and instance_id=? and encounter_id=3470 and opened_ms>=? order by opened_ms", inst, t0)
    nek = enc[0][0] if enc else None
    end = nek if nek else 10**15
    noprog = [r for r in gfail if r[0] < end and json.loads(r[2]).get("reason") == "no_progress"]
    gend = [r for r in drives if r[0] < end and "guide_end" in (json.loads(r[2]).get("result"), json.loads(r[2]).get("ended_by"), json.loads(r[2]).get("why"))]
    print(f"== raid {grp} instance {inst} puller {puller} landing t0={t0} members={len(members)}")
    print(f"  step open (Nek'zali kill) +{rel(first(nek_open))}s")
    for name, r in (("conjure", conj), ("entry_quest", eq), ("healer_hold", hh)):
        print(f"  {name}: " + "; ".join(f"+{rel(t)} {json.loads(p).get('result')}" + (f" {json.loads(p).get('seconds')}s" if json.loads(p).get('seconds') is not None else "") for t, g, p in r[:6]))
    print(f"  first trash pull +{rel(first(pulls))}s  pulls before Nek'zali: {sum(1 for r in pulls if r[0] < end)}")
    print(f"  Nek'zali encounter start +{rel(nek)}s  " + (f"(result {enc[0][2]}, {len(enc)} pulls)" if enc else "(none)"))
    for t, g, p in gfail:
        print(f"  Guide.step.failed +{rel(t)} {p[:200]}")
    for t, g, p in drives:
        print(f"  Group.lead.drive +{rel(t)} {p[:200]}")
    zlow = 0
    west = []
    for g in members:
        name = q("select name from bot where guid=?", g)[0][0]
        mz = q("select min(z), count(*) from event where guid=? and map=3004 and t between ? and ? and z is not null", g, t0, end)[0]
        if mz[0] is not None and mz[0] < 500:
            zlow += 1
        w = q("select t, x, z, subsystem||'.'||feature||'.'||type, substr(payload,1,160) from event where guid=? and map=3004 and t between ? and ? and x < -50 order by t limit 1", g, t0, end)
        print(f"    {name:14s} min_z {mz[0] if mz[0] is None else round(mz[0],1)} rows {mz[1]}" + (f"  WEST first x<-50 +{rel(w[0][0])} x={round(w[0][1],1)} by {w[0][3]} {w[0][4]}" if w else ""))
        if w:
            west.append(name)
    ok = bool(nek) and not noprog and not gend and zlow == 0
    fails += not ok
    print(f"  verdict: {'PASS' if ok else 'FAIL'}  (no_progress {len(noprog)}, guide_end {len(gend)}, members z<500 {zlow}, west {len(west)})")
print(f"raids {len(starts)}, failing {fails}")
