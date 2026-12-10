#!/usr/bin/env python3
"""The talents of a loadout export string by spell id and name (stage-library's decoder over the DB2 files).
Usage: talnames.py SPEC EXPORT"""
import importlib.machinery, importlib.util, sys
loader = importlib.machinery.SourceFileLoader("stage_library", "/home/accoleon/wowmidnight/tools/stage-library/stage-library")
s_ = importlib.util.spec_from_loader("stage_library", loader); sl = importlib.util.module_from_spec(s_); sys.modules["stage_library"] = sl; loader.exec_module(sl)
T = sl.Talents(sl.DB2_DIR); tab = sl.open_db2(sl.DB2_DIR)
entry_def = {r.id: r.get("TraitDefinitionID") for r in tab("TraitNodeEntry").records}
def_spell = {r.id: (r.get("SpellID"), r.get("OverrideName")) for r in tab("TraitDefinition").records}
names = {r.id: r.get("Name") for r in tab("SpellName").records}
d = T.decode(sys.argv[2], int(sys.argv[1]))
for n, (e, r) in sorted(d['nodes'].items()):
    sp, ov = def_spell.get(entry_def.get(e), (0, ''))
    print(f"{sp}\t{r}\t{ov or names.get(sp, '?')}")
