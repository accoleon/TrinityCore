"""logs_grips.py: Death Grip casts by target in the stored Den of Nalorakk logs."""
import importlib.machinery, importlib.util, sys, collections
l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); sys.modules["mc"]=m; l.exec_module(m)
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,_=r.master()
    tank=[x["spec"] for x in p.values() if x["role"]=="tank"]
    try: C=r.events("Casts","Friendlies",check=False)
    except Exception as x: print(rid,tank,"no casts",str(x)[:80]); continue
    c=collections.Counter((ac.get(e.get("targetID")) or {}).get("name","?") for e in C if e.get("abilityGameID")==49576 and e["type"]=="cast")
    print(rid,tank,"Death Grip by target",dict(c))
