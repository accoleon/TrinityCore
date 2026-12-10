import importlib.machinery, importlib.util, json, sys
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Warrior", "Fury"))["worldData"]["encounter"]["characterRankings"]["rankings"]
for r in rows[:2]:
    rep = r["report"]; p = next(p for p in sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"]))) if p["name"] == r["name"])
    t = wcl.query('{ reportData { report(code: "%s") { table(dataType: Buffs, fightIDs: [%d], sourceID: %d) } } }' % (rep["code"], rep["fightID"], p["id"]))["reportData"]["report"]["table"]["data"]
    tot = t.get("totalTime") or 1
    print("==", r["name"], "haste stat", (sl.cinfo(p).get("stats") or {}).get("Haste"))
    for a in sorted(t.get("auras", []), key=lambda a: -a.get("totalUptime", 0))[:30]:
        print("  %8d %-34s uptime %5.1f%% uses %d" % (a["guid"], a["name"], 100 * a.get("totalUptime", 0) / tot, a.get("totalUses", 0)))
