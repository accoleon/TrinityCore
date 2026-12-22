"""refev.py OUT: the reference's raw events 1290-1402 s of the dealers: casts and damage, with resources, to a pickle"""
import sys,pickle,importlib.machinery,importlib.util
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'))
act,ab=r.master(); out={'players':r.players(),'owner':r.owner(),'actors':act,'ab':ab,'t0':r.start_ms}
for k,(d,h) in dict(casts=('Casts','Friendlies'),done=('DamageDone','Friendlies'),ecasts=('Casts','Enemies'),taken=('DamageTaken','Friendlies')).items():
    ev=r.events(d,h,1285,1405); out[k]=[(r.fs(e['timestamp']),e) for e in ev]
pickle.dump(out,open(sys.argv[1],'wb'))
import collections as C
for k in('casts','done'):
    print(k,len(out[k])); 
    seen=set()
    for t,e in out[k]:
        key=(e['type'],e.get('sourceID'))
        if key in seen: continue
        seen.add(key); print(t,e)
