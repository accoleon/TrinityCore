"""Melee cadence of an enemy entry in the +22..+25 runs: the gaps between one unit's consecutive melee events (all hit types), the share of events within 0.15 s of another, the unmitigated amounts, and the same for a second ability id. Usage: swing.py RECON_DIR ENTRY[:ABILITY] ..."""
import sys,json,statistics as st
from collections import defaultdict,Counter
sys.path.insert(0,sys.argv[1]); import recon
w=recon.wcllib.GuardedWcl(recon.CACHE,offline=True,reserve=0,wait=False,log=lambda m:None)
seen=set();reps=[]
for k,c,f in recon.runs():
    if k in (22,23,24,25) and k not in seen:
        try: reps.append((k,recon.load(w,c,f,False,('meta','damage')))); seen.add(k)
        except Exception: pass
for a in sys.argv[2:]:
    e,ab=(list(map(int,a.split(':')))+[1])[:2]
    ht=Counter();gap=[];am=[];pairs=[];n=0;first=[]
    for k,rep in reps:
        act={x['id']:x for x in rep['meta']['masterData']['actors']};T=defaultdict(list)
        for ev in rep['damage']:
            s=act.get(ev.get('sourceID'))
            if s and s.get('gameID')==e and ev['abilityGameID']==ab: T[(ev['sourceID'],ev.get('sourceInstance'))].append(ev)
        for L in T.values():
            for x in L:
                ht[x.get('hitType')]+=1;n+=1
                if k==24 and x.get('unmitigatedAmount'): am.append(x['unmitigatedAmount'])
            for x,y in zip(L,L[1:]): gap.append((y['timestamp']-x['timestamp'])/1000)
    q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else 0
    print(a,'n',n,'hitTypes',dict(ht),'gap p10/25/50/75/90 %.2f %.2f %.2f %.2f %.2f'%tuple(q(gap,p) for p in(.1,.25,.5,.75,.9)),'<0.15s %.0f%%'%(100*sum(g<.15 for g in gap)/len(gap)),'+24 unmit p5/25/50/75/95',[round(q(am,p)/1000) for p in(.05,.25,.5,.75,.95)])
