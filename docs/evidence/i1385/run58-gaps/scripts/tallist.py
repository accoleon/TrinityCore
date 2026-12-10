import importlib.machinery, importlib.util, sys
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
tab = sl.open_db2(sl.DB2_DIR)
entry_def = {r.id: r.get("TraitDefinitionID") for r in tab("TraitNodeEntry").records}
def_spell = {r.id: (r.get("SpellID"), r.get("OverrideName")) for r in tab("TraitDefinition").records}
names = {r.id: r.get("Name") for r in tab("SpellName").records}
for l in open(sys.argv[1]):
    f = l.split()
    if not f: continue
    sp, ov = def_spell.get(entry_def.get(int(f[1])), (0, ''))
    print(f"{sp}:{ov or names.get(sp, '?')}:{f[2] if len(f)>2 else 1}", end="; ")
print()
