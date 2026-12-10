"""Talent entries of Warcraft Logs builds vs the bot default build (bot_talent_build rows), by spell name.
usage: talcmp.py <spec> <bot rows tsv> <export> [<export>...]"""
import importlib.machinery, importlib.util, sys, collections
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
T = sl.Talents(sl.DB2_DIR); tab = sl.open_db2(sl.DB2_DIR)
entry_def = {r.id: r.get("TraitDefinitionID") for r in tab("TraitNodeEntry").records}
def_spell = {r.id: (r.get("SpellID"), r.get("OverrideName")) for r in tab("TraitDefinition").records}
names = {r.id: r.get("Name") for r in tab("SpellName").records}
def nm(e):
    sp, ov = def_spell.get(entry_def.get(e), (0, ''))
    return f"{ov or names.get(sp, '?')} ({sp})"
spec = int(sys.argv[1])
bot = collections.Counter()
for l in open(sys.argv[2]):
    f = l.split()
    if f: bot[nm(int(f[1]))] += int(f[2]) if len(f) > 2 else 1
wcl = []
for ex in sys.argv[3:]:
    d = T.decode(ex, spec)
    wcl.append(collections.Counter({nm(e): r for n, (e, r) in d['nodes'].items()}))
allk = set(bot) | set(k for w in wcl for k in w)
for k in sorted(allk):
    b = bot.get(k, 0); w = [x.get(k, 0) for x in wcl]
    if any(v != b for v in w): print(f"  {k:50s} bot {b}  wcl {w}")
