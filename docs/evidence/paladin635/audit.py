"""item 635 audit: Paladin trait tree 790 spells (class + Protection nodes + the Templar hero subtree 48) whose
SpellAuraOptions proc on PROC_FLAG_2_CAST_SUCCESSFUL (ProcTypeMask2 & 4) with NO class mask on any aura effect and NO
spell_proc row - i.e. they proc off every successful cast, the 432929/427445 defect shape.
usage (repo root): tools/observe/observe <stack> db --database world "SELECT SpellId FROM spell_proc" | tail -n +2 > ids.txt
                   python3 -I audit.py dev-tools/wowdb2 data/dbc/enUS ids.txt
"""
import sys
sys.path.insert(0, sys.argv[1])
from wowdb2.db2 import open_table

dbc, ids = sys.argv[2], sys.argv[3]
T = lambda n: open_table(n, directory=dbc)
procrows = {int(x) for x in open(ids).read().split()}
PROT, TREE, TEMPLAR = 66, 790, 48

nodes = {r.get("ID"): r for r in T("TraitNode").records if r.get("TraitTreeID") == TREE}
specsets = {}
for r in T("SpecSetMember").records:
    specsets.setdefault(r.get("SpecSetID"), set()).add(r.get("ChrSpecializationID"))
conds = {r.get("ID"): r for r in T("TraitCond").records}
node_conds = {}
for r in T("TraitNodeXTraitCond").records:
    node_conds.setdefault(r.get("TraitNodeID"), []).append(r.get("TraitCondID"))
group_conds = {}
for r in T("TraitNodeGroupXTraitCond").records:
    group_conds.setdefault(r.get("TraitNodeGroupID"), []).append(r.get("TraitCondID"))
for r in T("TraitNodeGroupXTraitNode").records:
    node_conds.setdefault(r.get("TraitNodeID"), []).extend(group_conds.get(r.get("TraitNodeGroupID"), []))

def specs_of(node_id):
    s = set()
    for c in node_conds.get(node_id, []):
        sid = conds.get(c) and conds[c].get("SpecSetID")
        if sid:
            s |= specsets.get(sid, set())
    return s  # empty = class node (every spec)

entries = {r.get("ID"): r for r in T("TraitNodeEntry").records}
defs = {r.get("ID"): r for r in T("TraitDefinition").records}
spells = {}  # spell -> where
for r in T("TraitNodeXTraitNodeEntry").records:
    n = nodes.get(r.get("TraitNodeID"))
    if not n:
        continue
    sub = n.get("TraitSubTreeID")
    sp = specs_of(n.get("ID"))
    if sub == TEMPLAR:
        where = "Templar"
    elif sub:
        continue
    elif not sp:
        where = "class"
    elif PROT in sp:
        where = "Protection"
    else:
        continue
    e = entries.get(r.get("TraitNodeEntryID"))
    d = e and defs.get(e.get("TraitDefinitionID"))
    if d and d.get("SpellID"):
        spells[d.get("SpellID")] = where

opts = {}
for r in T("SpellAuraOptions").records:
    if r.get("SpellID") in spells and r.get("DifficultyID") == 0:
        opts[r.get("SpellID")] = r
effects = {}
for r in T("SpellEffect").records:
    if r.get("SpellID") in spells and r.get("DifficultyID") == 0:
        effects.setdefault(r.get("SpellID"), []).append(r)
names = {}
nt = T("SpellName")
for s in spells:
    rec = nt.by_id.get(s) if hasattr(nt, "by_id") else None
    names[s] = rec.get("Name") if rec else "?"

print("| spell | name | where | ProcTypeMask1/2 | chance | charges | aura effects (aura->trigger) | spell_proc row |")
print("|---|---|---|---|---|---|---|---|")
n = 0
for s in sorted(spells):
    o = opts.get(s)
    if not o or not (o.get("ProcTypeMask2") & 4):
        continue
    aura_effs = [e for e in effects.get(s, []) if e.get("EffectAura")]
    masked = any(e.get("EffectSpellClassMask%d" % i) for e in aura_effs for i in (1, 2, 3, 4))
    if masked:
        continue
    desc = ", ".join("%d:%d->%d" % (e.get("EffectIndex"), e.get("EffectAura"), e.get("EffectTriggerSpell")) for e in aura_effs)
    print("| %d | %s | %s | %d/%d | %d | %d | %s | %s |" % (s, names[s], spells[s], o.get("ProcTypeMask1"), o.get("ProcTypeMask2"),
          o.get("ProcChance"), o.get("ProcCharges"), desc, "yes" if s in procrows else "**no**"))
    n += 1
print("\n%d tree spells scanned (%d Templar), %d any-cast procs without a class mask listed" %
      (len(spells), sum(1 for v in spells.values() if v == "Templar"), n))
