import importlib.machinery, importlib.util, json, sys
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
wcl = sl.make_wcl(False, sl.WCL_CACHE, 40, False)
specs, talents = sl.Specs(sl.DB2_DIR), sl.Talents(sl.DB2_DIR)
rows = wcl.query(sl.q_rankings(3470, 1, "dps", 1, "Warrior", "Fury"))["worldData"]["encounter"]["characterRankings"]["rankings"]
n=0
for r in rows[:40]:
    rep = r.get("report") or {}
    players = sl.players_of(wcl.query(sl.q_player_details(rep["code"], rep["fightID"])))
    for p in players:
        if p.get("name") != r["name"]: continue
        ci = sl.cinfo(p)
        g = ci.get("gear") or []
        w = [(x.get("slot"), x.get("id"), x.get("itemLevel"), x.get("bonusIDs")) for x in g if x.get("slot") in (15,16)]
        print(r.get("amount") and int(r["amount"]), w)
        n+=1
    if n>=15: break
