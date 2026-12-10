"""Per-ability damage breakdown of Warcraft Logs Nek'zali raid finder players of one spec, grouped by hero tree."""
import importlib.machinery, importlib.util, json, sys, statistics
from collections import defaultdict
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"]=sl; loader.exec_module(sl)
cls, spec, sid, per_tree, out = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5]
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
rows = []
for page in (1, 2, 3):
    data = wcl.query(sl.q_rankings(3470, 1, "dps", page, cls, spec))
    rows += data["worldData"]["encounter"]["characterRankings"].get("rankings") or []
got = defaultdict(list)
for r in rows:
    rep = r.get("report") or {}
    if not rep.get("code"): continue
    try: players = sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"])))
    except sl.StageError as e:
        if "HTTP 429" in str(e) or "points" in str(e): raise
        continue
    for p in players:
        if p.get("name") != r["name"]: continue
        lo = sl.loadout_of(p, specs, talents)
        if not lo or not lo["talents"] or lo["spec"] != sid: continue
        hero = talents.decode(lo["talents"], sid)["hero_subtree"]
        if len(got[hero]) >= per_tree: continue
        q = ('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], sourceID: %d) } } }'
             % (rep["code"], rep["fightID"], p["id"]))
        t = wcl.query(q)["reportData"]["report"]["table"]["data"]
        total = t.get("totalTime") or 1
        ents = t.get("entries") or []
        s = sum(e.get("total", 0) for e in ents)
        got[hero].append({"name": r["name"], "amount": r["amount"], "export": lo["talents"],
                          "abilities": {"%s %s" % (e.get("guid"), e.get("name")): e.get("total", 0) / s for e in ents if s}})
    if all(len(got[h]) >= per_tree for h in got) and len(got) >= 2: break
json.dump(got, open(out, "w"), indent=1)
for hero, ps in got.items():
    print("== hero subtree", hero, "players", len(ps), "median dps", statistics.median(p["amount"] for p in ps))
    agg = defaultdict(list)
    for p in ps:
        for k, v in p["abilities"].items(): agg[k].append(v)
    for k, v in sorted(agg.items(), key=lambda kv: -sum(kv[1]) / len(ps))[:22]:
        print("   %-45s %5.1f%%  (in %d/%d)" % (k, 100 * sum(v) / len(ps), len(v), len(ps)))
print(sl.points_line(wcl))
