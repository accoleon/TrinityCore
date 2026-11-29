#!/usr/bin/env python3
"""Item 1257 run report: per finder party, the boss kills (s after t0), the guide step 14-17 outcomes and the
walk_reject fall rows of the guide callers. Usage: runreport.py <bots-events.sqlite> <t0 ms> [group,...]"""
import json, sqlite3, sys

BOSSES = {46962: "Baron Ashbury", 3887: "Baron Silverlaine", 4278: "Commander Springvale", 46963: "Lord Walden", 46964: "Lord Godfrey"}
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
t0 = int(sys.argv[2])
only = set(sys.argv[3].split(",")) if len(sys.argv) > 3 else None
rows = db.execute("select e.t, e.subsystem, e.feature, e.type, e.x, e.y, e.z, e.payload, coalesce(b.name, '') from event e left join bot b on b.guid = e.guid "
                  "where e.t >= ? and ((e.feature='pull' and e.type='kill') or (e.feature='step' and e.type in ('done','failed')) "
                  "or (e.feature='run' and e.type in ('enter','end')) or e.type='walk_reject') order by e.t", (t0,)).fetchall()
parties, memberOf = {}, {}
for t, sub, feat, typ, x, y, z, p, name in rows:
    d = json.loads(p)
    g = d.get("group")
    if typ == "enter" and g:
        memberOf[name] = g
        parties.setdefault(g, {"members": set(), "kills": {}, "steps": {}, "falls": [], "end": None})["members"].add(name)
for t, sub, feat, typ, x, y, z, p, name in rows:
    d = json.loads(p)
    g = d.get("group") or memberOf.get(name)
    if g not in parties or (only and g[-2:] not in only):
        continue
    P = parties[g]
    s = (t - t0) / 1000.0
    if typ == "kill" and d.get("entry") in BOSSES:
        P["kills"].setdefault(BOSSES[d["entry"]], s)
    elif feat == "step" and d.get("step") in (14, 15, 16, 17):
        P["steps"].setdefault(d["step"], []).append(f"{typ}@{s:.0f}" + (f"({d.get('reason')})" if typ == "failed" else ""))
    elif typ == "walk_reject" and d.get("reason") == "fall" and str(d.get("caller", "")).startswith("dungeon_guide"):
        P["falls"].append(f"{name}@{s:.0f}s ({x:.2f},{y:.2f},{z:.2f}) {d.get('caller')}/{d.get('candidate')} detail={d.get('detail', 0):.2f}")
    elif typ == "end":
        P["end"] = f"{d.get('ended_by')}@{s:.0f}s killed={d.get('killed')} done={d.get('done')}/{d.get('total')} wipes={d.get('wipes')} deaths={d.get('deaths')}"
for g, P in sorted(parties.items()):
    if only and g[-2:] not in only:
        continue
    print(f"party {g[-2:]} members={','.join(sorted(P['members']))}")
    print(f"  bosses {len(P['kills'])}/5: " + ", ".join(f"{b} {s:.0f}s" for b, s in sorted(P["kills"].items(), key=lambda kv: kv[1])))
    print("  steps 14-17: " + "; ".join(f"{k}: {' '.join(v)}" for k, v in sorted(P["steps"].items())))
    print(f"  guide walk_reject fall rows: {len(P['falls'])}")
    for f in P["falls"][:10]:
        print(f"    {f}")
    print(f"  run end: {P['end']}")
