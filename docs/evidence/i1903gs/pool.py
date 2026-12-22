"""How far from a Rotten Ground pool's centre a member stands when it ticks on him (references): the pool opens where Rotten Supplies 1297699 hit a member."""
from lib import *
import math,statistics as st
allin=[];byrun={}; miss=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x); pl=r.players(); P=[]; T=[]; pos=defaultdict(list)
    for e in r.events("DamageTaken","Friendlies",check=False):
        if e.get('targetID') not in pl or 'x' not in e or e.get('resourceActor')!=2: continue
        t=r.fs(e['timestamp']); q=(e['x']/100,e['y']/100); pos[e['targetID']].append((t,*q))
        if e.get('abilityGameID')==1297699: P.append((t,*q))
        if e.get('abilityGameID')==1297701: T.append((t,*q,e['targetID']))
    d=[]
    for t,a,b,p in T:
        c=[math.dist((a,b),z[1:]) for z in P if 0.5<=t-z[0]<=40]
        if c: d.append(min(c))
    byrun[x]=(lv,len(P),len(T),[round(v,1) for v in st.quantiles(d,n=10)] if len(d)>3 else d, round(max(d),1) if d else None)
    allin+=d
    # members standing near a live pool, at any hit, without a tick within 1.1 s
    for p,v in pos.items():
        tk=[z[0] for z in T if z[3]==p]
        for t,a,b in v:
            c=[math.dist((a,b),z[1:]) for z in P if 1.5<=t-z[0]<=8]
            if c and min(c)<7: miss.append((min(c),any(abs(t-z)<1.1 for z in tk)))
for k,v in byrun.items(): print(k,v)
print('ticks',len(allin),'distance to the nearest pool centre, 5 percent steps',[round(v,1) for v in st.quantiles(allin,n=20)])
for a in range(0,7): 
    z=[m[1] for m in miss if a<=m[0]<a+1]; print('%d-%d yd from a pool 1.5-8 s old: samples %d, share with a tick within 1.1 s %.2f'%(a,a+1,len(z),sum(z)/max(1,len(z))))
