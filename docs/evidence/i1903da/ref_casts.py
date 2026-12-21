#!/usr/bin/env python3
"""The reference players' casts with their classResources (Warcraft Logs includeResources) over a window of the fight.
Usage: uv run --with click python ref_casts.py FROM_S TO_S [SPEC,...]   (reference Rq8vjW6TXLaMwYPA#1, Den of Nalorakk +24)
Each row: seconds into the fight, spec, ability, target, then each resource the cast carries as type:amount/max (cost)."""
import importlib.machinery, importlib.util, json, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("wclref", str(ROOT / "tools/wcl-ref/wcl-ref"))
spec = importlib.util.spec_from_loader("wclref", loader); m = importlib.util.module_from_spec(spec); loader.exec_module(m)
code, fid = "Rq8vjW6TXLaMwYPA", 1
a, b = float(sys.argv[1]), float(sys.argv[2])
want = sys.argv[3].split(",") if len(sys.argv) > 3 else None
path = ROOT / "docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json"
ref = json.loads(path.read_text())
w = m.make_client(None, 0, False, False)
fight = m.fight_of(w, code, fid)
t0 = fight["startTime"]
names = {}
md = m.report_of(w, m.q_actors_all(code))["masterData"] if hasattr(m, "q_actors_all") else {}
for ab in md.get("abilities", []) or []:
    names[ab["gameID"]] = ab["name"]
for p in ref["players"]:
    if want and p["spec"] not in want:
        continue
    ev = m.paged(w, lambda s, e: m.q_player_resources(code, fid, p["actor_id"], s if s else t0 + int(a * 1000), t0 + int(b * 1000)), t0 + int(b * 1000))
    print(f"== {p['spec']} (actor {p['actor_id']})")
    for e in ev:
        if e.get("type") != "cast":
            continue
        t = (e["timestamp"] - t0) / 1000
        if t < a or t > b:
            continue
        res = " ".join(f"{r['type']}:{r['amount']}/{r['max']}" + (f"(-{r['cost']})" if r.get("cost") else "") for r in e.get("classResources") or [])
        print(f"{t:7.2f} {e.get('abilityGameID'):>8} {names.get(e.get('abilityGameID'), ''):28s} tgt={e.get('targetID', '-')!s:5s} hp={e.get('hitPoints', '-')} {res}")
