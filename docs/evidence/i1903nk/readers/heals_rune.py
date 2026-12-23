import sys,os,re,glob,collections as C
from pathlib import Path
ROOT="/home/accoleon/wowmidnight"; sys.dont_write_bytecode=True; sys.argv=['x']; sys.path.insert(0,ROOT+"/stacks/active/i1903nk/tree/docs/evidence/i1903mj/readers"); import ref
import importlib.machinery,importlib.util
sys.path.insert(0,ROOT+"/tools/lib"); sys.path.insert(0,ROOT+"/tools/mplus-compare")
l=importlib.machinery.SourceFileLoader("mc",ROOT+"/tools/mplus-compare/mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",l)); sys.modules["mc"]=m; l.exec_module(m)
codes=sorted({re.sub(r"-(\d+)\.json$",r"#\1",f.split("den-of-nalorakk-")[1]) for f in glob.glob(ROOT+"/docs/reference/wcl/12825-*den-of-nalorakk-*.json")})
STAT=(1287772,1287774,1287771,1287770)
for c in codes:
    try: r=m.resolve_ref(c,m.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))); pl=r.players(); H=list(r.events("Healing")); 
    except (Exception,SystemExit) as x: continue
    try: B=list(r.events("Buffs"))
    except (Exception,SystemExit): B=[]
    try: D=list(r.events("DamageDone"))
    except (Exception,SystemExit): D=[]
    for i,p in pl.items():
        if p['role']!='healer': continue
        k=lambda E,s:sum(1 for e in E if e.get('sourceID')==i and e['abilityGameID'] in s)
        print(c,p['spec'],'heal rune',k(H,(1263002,)),'orb heal',k(H,(1286721,)),'dmg rune',k(D,(1286970,)),'orb dmg',k(D,(1286716,)),'stat gains',sum(1 for e in B if e.get('sourceID')==i and e['abilityGameID'] in STAT and e['type'] in('applybuff','applybuffstack')),'min',round((max(e['timestamp'] for e in H)-min(e['timestamp'] for e in H))/6e4,1))
