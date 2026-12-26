import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pc/tree/docs/evidence/i1903or/readers')
from lib import *
import pickle,bisect,statistics as S
O=pickle.load(open('pool.pkl','rb'))
for ref,(ti,st,pb,ab) in O.items():
    r=mc.resolve_ref(ref,cache); tk=next(g for g,p in r.players().items() if p['role']=='tank')
    RS=sorted((e['timestamp'],e['versatility'],e['maxHitPoints'],e.get('buffs','')) for k in('DamageTaken','Healing','Casts') for e in r.events(k,'Friendlies',check=False) if e.get('resourceActor') and 'versatility' in e and e.get('sourceID' if e['resourceActor']==1 else 'targetID')==tk)
    rt=[x[0] for x in RS]; tt=[x[0] for x in ti]; W=[]
    for t,a in ab:
        if W and t-W[-1][0]<=15100 : W[-1][1]+=a; W[-1][2]=t
        else: W.append([t,a,t])
    L=[]
    for t,a,e in W:
        b=[x for x in pb if x<=t+5]
        if not b: continue
        b=b[-1]; i=bisect.bisect_left(tt,b)
        pool=ti[i-1][1]*20+sum(v for q,v in st if tt[i-1]<q<=b) if i and b-tt[i-1]<700 else 0
        x=RS[max(0,bisect.bisect_right(rt,t)-1)]
        L.append((round(a/(.6*pool),3) if pool else None,round(a/x[2],3),x[1],x[2],round((t-b)/1000,1),round(a/1e3),round((e-t)/1000,1)))
    print(ref); 
    for l in sorted(L,key=lambda x:x[0] or 9): print('  ratio,share of max, vers, max, brew age, k, spent s',l)
