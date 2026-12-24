import importlib.machinery,importlib.util,sys,collections
sys.dont_write_bytecode=True
l=importlib.machinery.SourceFileLoader("mpc","tools/mplus-compare/mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc",l)); sys.modules["mpc"]=m; l.exec_module(m)
import re
for rid in sys.argv[1:]:
    try: ref=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); pl=ref.players(); a,ab=ref.master()
    except Exception as e: print(rid,'ERR',str(e)[:200]); continue
    print('=====',rid)
    seen=collections.OrderedDict()
    def nm(s): return (ab.get(s) or {}).get('name') if isinstance(ab.get(s),dict) else ab.get(s)
    for kind,who in (("Casts","Friendlies"),("Buffs","Friendlies")):
        for e in ref.events(kind,who):
            s=e.get("abilityGameID"); t=ref.fs(e["timestamp"])
            if t>330: continue
            n=str(nm(s))
            if s in(1239490,) or re.search(r'(?i)offer|berr|salmon|barrel|apple|fish|suppl|incense',n):
                src=pl.get(e.get("sourceID"),{}).get("spec") if e.get("sourceID") in pl else a.get(e.get("sourceID"),{}).get('name') if isinstance(a.get(e.get("sourceID")),dict) else e.get("sourceID")
                print('%7.1f %-12s %-10s %8d %-24s %-22s x %s y %s'%(t,kind,e['type'],s,n,src,e.get('x'),e.get('y')))
