import importlib.machinery, importlib.util, json, sys
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Warrior", "Fury"))["worldData"]["encounter"]["characterRankings"]["rankings"]
n = 0
for r in rows:
    rep = r.get("report") or {}
    players = sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"])))
    for p in players:
        if p.get("name") != r["name"]: continue
        lo = sl.loadout_of(p, specs, talents)
        if not lo or not lo["talents"] or lo["spec"] != 72: continue
        if talents.decode(lo["talents"], 72)["hero_subtree"] != 60: continue
        q = ('{ reportData { report(code: "%s") { table(dataType: Resources, abilityID: 101, fightIDs: [%d], sourceID: %d) } } }' % (rep["code"], rep["fightID"], p["id"]))
        t = wcl.query(q)["reportData"]["report"]["table"]["data"]
        json.dump(t, open("/tmp/r57wcl/%s.json" % r["name"], "w")); tt = 1
        print("==", r["name"], "minutes %.2f" % tt)
        for key in ("gains", "spends", "wastes"):
            ents = t.get(key) or t.get("resources" if key=="gains" else key) or []
            for e in sorted(ents, key=lambda e: -(e.get("total") or 0))[:14]:
                print("  %-6s %8s %-28s total/min %7.1f  hits/min %6.1f" % (key, e.get("guid"), e.get("name"), (e.get("total") or 0)/tt/10 if False else (e.get("total") or 0)/tt, (e.get("hitCount") or e.get("uses") or 0)/tt))
        print("  keys", list(t.keys()))
        n += 1
    if n >= 2: break
print(sl.points_line(wcl))
