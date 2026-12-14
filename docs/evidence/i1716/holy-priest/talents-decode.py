import sys, importlib.machinery, importlib.util
from pathlib import Path
p='/home/accoleon/wowmidnight/tools/stage-library/stage-library'
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/stage-library'); sys.path.insert(0,'/home/accoleon/wowmidnight/tools')
loader=importlib.machinery.SourceFileLoader('stagelib',p); spec=importlib.util.spec_from_loader('stagelib',loader); m=importlib.util.module_from_spec(spec); loader.exec_module(m)
t=m.Talents()
db=m.open_db2(m.DB2_DIR)
entry_def={r.id:r.get('TraitDefinitionID') for r in db('TraitNodeEntry').records}
defs={r.id:r for r in db('TraitDefinition').records}
names={r.id:r.get('Name') for r in db('SpellName').records}
out=t.decode(sys.argv[1], int(sys.argv[2]))
print('hero_subtree', out['hero_subtree'])
for node,(e,rank) in out['nodes'].items():
    d=defs.get(entry_def.get(e)); sid=d.get('SpellID') if d else 0; ov=d.get('OverridesSpellID') if d else 0
    print(node, e, rank, t.node[node][0], t.node[node][2], sid, names.get(sid), ov or '')
print('granted', out['granted_nodes'])
