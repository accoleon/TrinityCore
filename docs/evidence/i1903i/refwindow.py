"""Build a per-boss window reference from the stored Den of Nalorakk Mythic+ run (wcl-ref's own build).
usage: refwindow.py ENCOUNTER_ID BOSS_NAME OUT.json"""
import sys, importlib.machinery, importlib.util
from pathlib import Path
p = "/home/accoleon/wowmidnight/tools/wcl-ref/wcl-ref"
loader = importlib.machinery.SourceFileLoader("wclref", p)
spec = importlib.util.spec_from_loader("wclref", loader)
m = importlib.util.module_from_spec(spec); sys.modules["wclref"] = m; loader.exec_module(m)
code, fid = "Rq8vjW6TXLaMwYPA", 1
eid, boss, out = int(sys.argv[1]), sys.argv[2], Path(sys.argv[3])
w = m.make_client(None, 40, False, False)
win = m.wcllib.boss_window(w, code, fid, boss)
print("window", win)
text, doc = m.build(eid, "dungeon-mythic-plus", 5, boss, code, fid, m.fetch_fight(w, code, fid, win), m.make_cooldowns(), 24, win, None, None)
m.write(out, text, doc)
print(out, w.points_line())
