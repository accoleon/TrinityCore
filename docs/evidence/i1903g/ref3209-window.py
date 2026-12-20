import sys, importlib.machinery, importlib.util
from pathlib import Path
p = "/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref"
loader = importlib.machinery.SourceFileLoader("wclref", p)
spec = importlib.util.spec_from_loader("wclref", loader)
m = importlib.util.module_from_spec(spec); sys.modules["wclref"] = m; loader.exec_module(m)
code, fid, boss = "Rq8vjW6TXLaMwYPA", 1, "Nalorakk"
out = Path(sys.argv[1])
w = m.make_client(None, 40, False, False)
cooldowns = m.make_cooldowns()
win = m.wcllib.boss_window(w, code, fid, boss)
if win is None:
    base = ('{ reportData { report(code: "%s") { events(dataType: All, fightIDs: [%d], hostilityType: Enemies, filterExpression: "source.name = \\"Nalorakk\\" and type in (\\"begincast\\",\\"cast\\",\\"damage\\")", limit: 1) { data } } } }' % (code, fid))
    first = w.query(base)["reportData"]["report"]["events"]["data"]
    fe = w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (code, fid))["reportData"]["report"]["fights"][0]
    print("first", first[:1], "fight", fe)
    win = (first[0]["timestamp"], fe["endTime"])
print("window", win)
text, doc = m.build(3209, "dungeon-mythic-plus", 5, boss, code, fid, m.fetch_fight(w, code, fid, win), cooldowns, 24, win, None, None)
m.write(out, text, doc)
print(out, w.points_line())
