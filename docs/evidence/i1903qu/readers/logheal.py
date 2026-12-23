"""most healing the members beside the healer's target get from the Holy Paladin (and any other member) over 20 s, the two logs"""
import sys,json,importlib.machinery,importlib.util,collections as C
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare'));s=importlib.util.spec_from_loader('mpc',l);mpc=importlib.util.module_from_spec(s);l.exec_module(mpc)
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
for rid in('22980036','26968381'):
    r=mpc.resolve_ref(rid,cache);pl=r.players();own=r.owner()
    H=C.Counter()
    try: ev=r.events('Healing')
    except Exception as x: print(rid,x); continue
    for e in ev:
        src=e.get('sourceID');src=own.get(src,src)
        if e.get('type') in('heal','absorbed') and src in pl and e.get('targetID') in pl and src!=e['targetID'] and pl[src]['spec'].endswith('Holy'): H[int(r.fs(e['timestamp'])-7.1)]+=e.get('amount',0)
    n=max(H)+1; w=sorted(((sum(H[i+j] for j in range(20))/20e3,i) for i in range(n)),reverse=True)
    print(rid,'top 20 s windows k/s',[(round(a),i) for a,i in w[::40][:14]])
