"""Counts each talent entry over the players of wcl_talents.py and names its spell (TraitNodeEntry -> TraitDefinition -> SpellName).
usage: python3 -I map_talents.py <talents.json> > wcl-talents-<spec>.txt (run from the repository root, it calls wowdb2)"""
import json, subprocess, sys, collections
W='dev-tools/wowdb2/bin/wowdb2'
def get(t,i):
    o=subprocess.run([W,'--json','get',t,'--id',str(i)],capture_output=True,text=True).stdout
    try:
        d=json.loads(o); return d[0] if isinstance(d,list) else d
    except: return {}
data=json.load(open(sys.argv[1]))
cnt=collections.Counter(); names={}
for p in data:
    for e in p['talentTree'] or []:
        cnt[(e['id'],e['rank'])]+=1
cache={}
for (eid,rank),c in sorted(cnt.items(), key=lambda x:-x[1]):
    ne=get('TraitNodeEntry',eid); dfn=ne.get('TraitDefinitionID')
    d=get('TraitDefinition',dfn) if dfn else {}
    sid=d.get('SpellID') or d.get('OverridesSpellID')
    nm=get('SpellName',sid).get('Name') if sid else d.get('OverrideName_lang')
    print(f"{c:2d}/{len(data)} entry {eid} rank {rank} spell {sid} {nm}")
