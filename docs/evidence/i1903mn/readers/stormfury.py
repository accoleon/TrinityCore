"""stormfury.py: each logged Stormfury 269005 channel: seconds, creatures struck x noncritical median in thousands, tick by tick."""
import collections as C, statistics as S
from abil import refs, mpc
for rid, r, end in refs(['26968381']):
    ev=[(r.fs(e['timestamp']),e['sourceID'],e.get('unmitigatedAmount')*(0.5 if e.get('hitType')==2 else 1),e['amount'],e.get('hitType')) for e in mpc.ref_damage_events(r,0,end) if e['type']=='damage' and e['abilityGameID']==269005]
    ev.sort(); g=[]
    for t,s,u,a,h in ev:
        if not g or t-g[-1][0]>.1: g.append([t,[]])
        g[-1][1].append((u,h,a))
    ch=[]; 
    for t,x in g:
        if not ch or t-ch[-1][-1][0]>1.8: ch.append([])
        ch[-1].append((t,x))
    for c in ch[:12]: print(f'{c[0][0]:7.1f}', ' '.join(f"+{t-c[0][0]:.1f}:{len(x)}x{S.median([u for u,h,a in x if h!=2] or [0])/1000:.1f}" for t,x in c))
