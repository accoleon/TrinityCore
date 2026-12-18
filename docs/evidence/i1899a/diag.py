import sys, os
from collections import defaultdict
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
os.environ.setdefault("WOWDB2_DATA_DIR", "/home/accoleon/wowmidnight/data/dbc/enUS")
import wowdb2
T = wowdb2.open_table
specname = {r.id: (r["ClassID"], r["Name"]) for r in T("ChrSpecialization").by_id.values()}
specsets = defaultdict(set)
for r in T("SpecSetMember").by_id.values(): specsets[r["SpecSetID"]].add(r["ChrSpecializationID"])
conds = {r.id: r for r in T("TraitCond").by_id.values()}
node_conds = defaultdict(list)
for r in T("TraitNodeXTraitCond").by_id.values(): node_conds[r["TraitNodeID"]].append(r["TraitCondID"])
grp_conds = defaultdict(list)
for r in T("TraitNodeGroupXTraitCond").by_id.values(): grp_conds[r["TraitNodeGroupID"]].append(r["TraitCondID"])
node_grps = defaultdict(list)
for r in T("TraitNodeGroupXTraitNode").by_id.values(): node_grps[r["TraitNodeID"]].append(r["TraitNodeGroupID"])
entry_conds = defaultdict(list)
for r in T("TraitNodeEntryXTraitCond").by_id.values(): entry_conds[r["TraitNodeEntryID"]].append(r["TraitCondID"])
nodes = {r.id: r for r in T("TraitNode").by_id.values()}
entries = {r.id: r for r in T("TraitNodeEntry").by_id.values()}
defs = {r.id: r for r in T("TraitDefinition").by_id.values()}
subtrees = {r.id: r["Name"] for r in T("TraitSubTree").by_id.values()}
names = {r.id: r["Name"] for r in T("SpellName").by_id.values()}
def fmt(cid):
    c = conds[cid]
    return f"cond{cid}(type={c['CondType']} specs={sorted(specsets.get(c['SpecSetID'],()))} spent={c['SpentAmountRequired']} lvl={c['RequiredLevel']})"
for s in map(int, sys.argv[1:]):
    print("=====", s, names.get(s))
    for r in T("SpecializationSpells").by_id.values():
        if s in (r["SpellID"], r["OverridesSpellID"]):
            print("  SpecSpells", r["SpecID"], specname.get(r["SpecID"]), "spell", r["SpellID"], "overrides", r["OverridesSpellID"])
    for r in T("SkillLineAbility").by_id.values():
        if r["Spell"] == s:
            print("  SLA skill", r["SkillLine"], "classmask", r["ClassMask"], "spell", r["Spell"])
    for x in T("TraitNodeXTraitNodeEntry").by_id.values():
        e = entries.get(x["TraitNodeEntryID"]); d = defs.get(e["TraitDefinitionID"]) if e else None
        if d is None: continue
        if s in (d["SpellID"], d["OverridesSpellID"], d["VisibleSpellID"]):
            n = nodes[x["TraitNodeID"]]
            cl = [fmt(c) for c in node_conds[n.id]] + [f"grp{g}:"+fmt(c) for g in node_grps[n.id] for c in grp_conds[g]] + ["entry:"+fmt(c) for c in entry_conds[e.id]]
            print(f"  node {n.id} tree {n['TraitTreeID']} subtree {subtrees.get(n['TraitSubTreeID'], n['TraitSubTreeID'])} pos {n['PosX']},{n['PosY']} def spell {d['SpellID']} over {d['OverridesSpellID']} vis {d['VisibleSpellID']}")
            for c in cl: print("     ", c)
