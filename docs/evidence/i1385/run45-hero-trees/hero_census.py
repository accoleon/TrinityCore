#!/usr/bin/env python3
"""Most common full talent loadout of the Warcraft Logs reference players of one encounter (raid finder), per spec.

For each class:spec, the first N ranking pages of the encounter's characterRankings (metric dps), each ranked
fight's playerDetails combatantInfo talentTree encoded as the client loadout export string (stage-library
Talents.encode). Identical strings are grouped; the pick is the largest group, a tie goes to the group with the
higher median dps; with no repeated string it is the sampled loadout agreeing with the most per-node modal
choices. The old default build is decoded beside it and the changed nodes are listed.
  hero_census.py <out dir> <encounter> <pages> <Class:Spec:specID:oldExport> ...
"""
import importlib.machinery, importlib.util, json, statistics, sys
from collections import Counter
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("stage_library", str(ROOT / "tools/stage-library/stage-library"))
s_ = importlib.util.spec_from_loader("stage_library", loader)
sl = importlib.util.module_from_spec(s_)
sys.modules["stage_library"] = sl
loader.exec_module(sl)

out = Path(sys.argv[1]); EID = int(sys.argv[2]); PAGES = int(sys.argv[3])
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
res = {}
out.mkdir(parents=True, exist_ok=True)
for arg in sys.argv[4:]:
    cls, spec, sid, old = arg.split(":"); sid = int(sid)
    metric = "hps" if specs.spec[sid]["role"] == 1 else "dps"
    rows = []
    for page in range(1, PAGES + 1):
        data = wcl.query(sl.q_rankings(EID, 1, metric, page, cls, spec))
        rows += data["worldData"]["encounter"]["characterRankings"].get("rankings") or []
    plist = []
    seen = set()
    for r in rows:
        rep = r.get("report") or {}
        if not rep.get("code") or (rep["code"], rep["fightID"], r["name"]) in seen:
            continue
        seen.add((rep["code"], rep["fightID"], r["name"]))
        try:
            players = sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"])))
        except sl.StageError as e:
            if "HTTP 429" in str(e) or "points" in str(e): raise
            print("skip", rep["code"], e, file=sys.stderr); continue
        for p in players:
            if p.get("name") != r["name"]: continue
            lo = sl.loadout_of(p, specs, talents)
            if lo and lo["talents"] and lo["spec"] == sid:
                plist.append({"export": lo["talents"], "amount": r["amount"]})
    groups = {}
    for p in plist: groups.setdefault(p["export"], []).append(p["amount"])
    best = max(groups, key=lambda e: (len(groups[e]), statistics.median(groups[e])))
    method = "full loadout"
    if len(groups[best]) < 2:
        dec = {e: talents.decode(e, sid)["nodes"] for e in groups}
        nodes = Counter((n, er) for d in dec.values() for n, er in d.items())
        modal = {}
        for (n, er), c in nodes.items():
            if n not in modal or c > modal[n][1]: modal[n] = (er, c)
        best = max(groups, key=lambda e: (sum(1 for n, er in dec[e].items() if modal[n][0] == er), e))
        method = "per-node modal medoid"
    dn = talents.decode(best, sid)
    do = talents.decode(old, sid) if old != "-" else {"nodes": {}, "hero_subtree": None}
    changed = sorted(n for n in set(dn["nodes"]) | set(do["nodes"]) if dn["nodes"].get(n) != do["nodes"].get(n))
    res[sid] = {"_sid": sid, "class": cls, "spec": spec, "metric": metric, "sampled": len(plist), "distinct": len(groups),
                "top_groups": [[len(v), statistics.median(v), e] for e, v in sorted(groups.items(), key=lambda kv: -len(kv[1]))[:5]],
                "export": best, "count": len(groups[best]), "median_amount": statistics.median(groups[best]),
                "median_all": statistics.median(p["amount"] for p in plist), "method": method,
                "old_hero": do["hero_subtree"], "new_hero": dn["hero_subtree"], "old": old,
                "changed_nodes": [[n, do["nodes"].get(n), dn["nodes"].get(n)] for n in changed]}
    (out / ("census-%d.json" % sid)).write_text(json.dumps(res[sid], indent=1, sort_keys=True) + "\n")
    print(sid, cls, spec, "sampled", len(plist), "distinct", len(groups), "pick", len(groups[best]), "median", res[sid]["median_amount"],
          "hero", do["hero_subtree"], "->", dn["hero_subtree"], "changed", len(changed), file=sys.stderr)
(out / "census.json").write_text(json.dumps(res, indent=1, sort_keys=True) + "\n")
print(sl.points_line(wcl), file=sys.stderr)
