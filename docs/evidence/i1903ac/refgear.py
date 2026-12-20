import importlib.machinery, importlib.util, sys, json, os
from pathlib import Path
ROOT=Path("/home/accoleon/wowmidnight")
os.chdir(ROOT)
loader=importlib.machinery.SourceFileLoader("sl", str(ROOT/"tools/stage-library/stage-library"))
spec=importlib.util.spec_from_loader("sl", loader); sl=importlib.util.module_from_spec(spec); loader.exec_module(sl)
cache=Path(os.environ.get("RUNTIME_ROOT","/home/accoleon/wowmidnight-runtime"))/"cache/warcraftlogs"
w=sl.make_wcl(True, cache, 0, False)
code, fight = sys.argv[1], int(sys.argv[2])
d=w.query(sl.q_player_details(code, fight))
gs=sl.GearStats()
lvl=int(sys.argv[3]) if len(sys.argv)>3 else 90
for p in sl.players_of(d):
    ci=sl.cinfo(p)
    cls={"Monk":10,"Shaman":7,"Druid":11,"Warrior":1,"Rogue":4}[p["type"]]
    tot,unl=gs.gear_only(ci.get("gear") or [], cls, lvl)
    st=ci.get("stats") or {}
    sheet={k: st[v]["max"] for k,v in sl.SHEET_KEY.items() if v in st}
    print(p["type"], p.get("specs"), "sheet", sheet, "\n   model", tot, "unlogged", [g["id"] for g in unl])
    if "-v" in sys.argv:
        for g in ci.get("gear") or []:
            if not g.get("id"): continue
            s,_=gs.item_stats(g["id"], g.get("itemLevel") or 0, g.get("quality") or 0, g.get("bonusIDs") or [])
            e=gs.enchant_stats(g["permanentEnchant"], cls, lvl) if g.get("permanentEnchant") else {}
            gems=[ (gid, gs.enchant_stats(gs.gem_props[gs.sparse[gid]["GemProperties"]]["EnchantId"], cls, lvl, gem=True)) for gid in sl.gem_ids(g) if gid in gs.sparse]
            print("     ", g.get("slot"), g["id"], g.get("itemLevel"), g.get("quality"), s, "ench", g.get("permanentEnchant"), e, "gems", gems)
