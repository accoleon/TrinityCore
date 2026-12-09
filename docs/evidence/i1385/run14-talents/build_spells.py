#!/usr/bin/env python3
"""Spells of a loadout export string: decode (stage-library port of BotTalentMgr's decoder) and list each paid or
granted node's TraitDefinition spell. With a second string, the spells only one of them has.
  build_spells.py <spec_id> <export> [<other export>]
"""
import importlib.machinery
import importlib.util
import sys
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("stage_library", str(ROOT / "tools/stage-library/stage-library"))
s = importlib.util.spec_from_loader("stage_library", loader)
sl = importlib.util.module_from_spec(s)
sys.modules["stage_library"] = sl
loader.exec_module(sl)

t = sl.Talents(sl.DB2_DIR)
table = sl.open_db2(sl.DB2_DIR)
entry_def = {r.id: r.get("TraitDefinitionID") for r in table("TraitNodeEntry").records}
defs = {r.id: (r.get("SpellID"), r.get("OverridesSpellID")) for r in table("TraitDefinition").records}
from wowdb2 import open_table
names = {r.id: r.get("Name") for r in open_table("SpellName").records}


def spells(spec, text):
    d = t.decode(text, spec)
    out = {}
    for node, (entry, rank) in d["nodes"].items():
        sp, ov = defs.get(entry_def.get(entry), (0, 0))
        out[sp] = (node, entry, rank, ov)
    for node in d.get("granted_nodes", []):
        pass
    return d, out


spec = int(sys.argv[1])
d, a = spells(spec, sys.argv[2])
print("hero_subtree", d["hero_subtree"], "ranks", len(d["ranks"]))
if len(sys.argv) > 3:
    _, b = spells(spec, sys.argv[3])
    for sp in sorted(set(a) - set(b)):
        print("+ %d %s (node %d entry %d rank %d overrides %s)" % (sp, names.get(sp), a[sp][0], a[sp][1], a[sp][2], a[sp][3]))
    for sp in sorted(set(b) - set(a)):
        print("- %d %s (node %d entry %d rank %d overrides %s)" % (sp, names.get(sp), b[sp][0], b[sp][1], b[sp][2], b[sp][3]))
else:
    for sp in sorted(a):
        print("  %d %s rank %d overrides %s" % (sp, names.get(sp), a[sp][2], a[sp][3]))
