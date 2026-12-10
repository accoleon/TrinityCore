"""Per-ability share, hits and casts of Warcraft Logs Nek'zali raid finder players of one spec, grouped by hero tree.

usage: wclhits.py <class> <spec> <spec id> <players per tree> <DamageDone|Healing> <out.json>
"""
import importlib.machinery, importlib.util, json, sys, statistics
from collections import defaultdict
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
cls, spec, sid, per_tree, dtype, out = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5], sys.argv[6]
metric = "hps" if dtype == "Healing" else "dps"
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
rows = []
for page in (1, 2, 3):
    data = wcl.query(sl.q_rankings(3470, 1, metric, page, cls, spec))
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
        q = ('{ reportData { report(code: "%s") { table(dataType: %s, fightIDs: [%d], sourceID: %d) } } }'
             % (rep["code"], dtype, rep["fightID"], p["id"]))
        t = wcl.query(q)["reportData"]["report"]["table"]["data"]
        total_time = (t.get("totalTime") or 0) / 1000.0
        ents = t.get("entries") or []
        s = sum(e.get("total", 0) for e in ents)
        got[hero].append({"name": r["name"], "amount": r["amount"], "export": lo["talents"], "seconds": total_time,
                          "abilities": {"%s %s" % (e.get("guid"), e.get("name")):
                                        {"share": e.get("total", 0) / s if s else 0, "hits": e.get("hitCount", 0),
                                         "casts": e.get("uses", 0), "total": e.get("total", 0), "crits": e.get("critHitCount", 0),
                                         "overheal": e.get("overheal", 0)} for e in ents}})
    if all(len(got[h]) >= per_tree for h in got) and len(got) >= 2: break
json.dump(got, open(out, "w"), indent=1)
for hero, ps in got.items():
    print("== hero subtree", hero, "players", len(ps), "median %s" % metric, statistics.median(p["amount"] for p in ps),
          "median fight s", statistics.median(p["seconds"] for p in ps))
    agg = defaultdict(list)
    for p in ps:
        for k, v in p["abilities"].items(): agg[k].append((v["share"], v["hits"] * 60.0 / max(p["seconds"], 1), v["total"] / max(v["hits"], 1), v.get("crits", 0) / max(v["hits"], 1)))
    for k, v in sorted(agg.items(), key=lambda kv: -sum(x[0] for x in kv[1]) / len(ps))[:24]:
        print("   %-45s %5.1f%%  hits/min %6.1f  mean hit %8.0f  crit %4.0f%%  (in %d/%d)" % (
            k, 100 * sum(x[0] for x in v) / len(ps), statistics.median(x[1] for x in v), statistics.median(x[2] for x in v), 100 * statistics.median(x[3] for x in v), len(v), len(ps)))
print(sl.points_line(wcl))
