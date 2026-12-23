"""blastpick.py: the Elemental Blast buffs (118522, 173183, 173184) of the two logs: which one an apply picks by the number up, and applies matched one to one with a blast hit (117014, 120588, 465717) up to 1.6 s later."""
import importlib.machinery, importlib.util, sys, collections as C
from pathlib import Path
R=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(R/'tools/lib'),str(R/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(R/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); m=importlib.util.module_from_spec(s); l.exec_module(m)
c=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')
for rid in ('26968381','22980036'):
    r=m.resolve_ref(rid,c); pl=r.players(); me=next(i for i,p in pl.items() if 'Elemental' in p['spec']); own=r.owner(); B=(118522,173183,173184)
    ev=[(e['timestamp'],e['type'],e['abilityGameID']) for e in r.events('Buffs',check=False) if e.get('targetID')==me and e['abilityGameID'] in B]
    up={}; n=C.Counter(); dur=[]
    for t,ty,a in ev:
        if ty=='removebuff':
            if a in up: dur.append((t-up[a])/1000)
            up.pop(a,None); continue
        if ty not in('applybuff','refreshbuff'): continue
        n[len(up),'picked one that was up' if a in up else 'picked a missing one']+=1; up[a]=t
    print(rid,{f"{k} buffs up, {w}":v for (k,w),v in sorted(n.items())},'s from the last apply to the end',sorted(dur)[len(dur)//2])
    hits=sorted(e['timestamp'] for e in r.events('DamageDone') if e['abilityGameID'] in(117014,120588,465717) and (e.get('sourceID')==me or own.get(e.get('sourceID'))==me)); ap=[t for t,ty,_ in ev if ty in('applybuff','refreshbuff')]
    lo=ap[0]; used=set(); ok=0
    for t in ap:
        k=next((i for i,h in enumerate(hits) if i not in used and 0<=h-t<=1600),None)
        if k is not None: used.add(k); ok+=1
    hw=[h for h in hits if lo-100<=h<=ap[-1]+1600 and any(abs(h-x)<20000 for x in ap)]
    print('  applies',len(ap),'matched one to one with a later blast hit',ok,'blast hits in the span',len(hw))
