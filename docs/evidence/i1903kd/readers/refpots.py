"""refpots.py: every damage potion of the reference run by its buff, with the seconds, and the enemies struck in the 30 s after"""
import sys,importlib.machinery,importlib.util,collections as C
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')); o=C.defaultdict(list)
import inspect
for a in range(0,1900,60):
    try: ev=list(r.events('Casts','Friendlies',a,min(a+60,1900)))
    except Exception as e: print(a,repr(e)[:260]); continue
    for e in ev:
        if e['type']=='cast' and e['abilityGameID'] in(1295132,1236994,1236616,2825): o[e['abilityGameID'],e['sourceID']].append(round(r.fs(e['timestamp'])))
for k,v in sorted(o.items()): print(k,v)
