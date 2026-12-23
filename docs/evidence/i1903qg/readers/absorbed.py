"""absorbed.py: absorbed and net damage by creature entry in the two logs."""
import importlib.machinery, importlib.util, sys, collections as C
from pathlib import Path
R=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(R/'tools/lib'),str(R/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(R/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); m=importlib.util.module_from_spec(s); l.exec_module(m)
c=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')
for rid in ('26968381','22980036'):
    r=m.resolve_ref(rid,c); act,names=r.master(); a=C.Counter(); n=C.Counter(); u=C.defaultdict(set)
    for e in m.ref_damage_events(r,0,1e9):
        if e['type']!='damage': continue
        g=act.get(e.get('targetID'),{}).get('gameID',0); a[g]+=e.get('absorbed',0); n[g]+=e.get('amount',0); u[g].add(e.get('targetInstance',0))
    print(rid,'absorbed total M',round(sum(a.values())/1e6),{g:(round(v/1e6),round(n[g]/1e6),len(u[g])) for g,v in a.most_common(6)})
