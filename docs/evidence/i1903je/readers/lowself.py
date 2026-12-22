"""lowself.py DB,RUN,PKL..: at the healer's health <=50 % in 0..60 s: its Healing Wave, Chain Heal and Riptide by target and the target's health"""
import sys; sys.path.insert(0,'rd')
from common import *
K=C.Counter(); L=[]
for a in sys.argv[1:]:
    db,run,pk=a.split(','); 
    for n,P in pickle.load(open(pk,'rb')).items():
        hp=C.defaultdict(list)
        for x in P['taken']:
            if x[8] and x[11] is not None: hp[x[1]].append((x[0],round(100*x[11]/x[8])))
        end=min([60]+[t for t,m,_ in P.get('deaths',[]) if m=='healer'])
        for s,m,sp,te,tn,_ in P['casts']:
            if m!='healer' or sp not in(77472,1064,61295,73685) or not 0<=s<=end: continue
            b=s-(2.0 if sp in(77472,1064) else 0.4); h=[v for u,v in hp['healer'] if b-1.2<=u<=b]
            if not h or h[-1]>50: continue
            w=CODE.get((tn or '')[:4]); v=([v for u,v in hp[w] if u<=b] or [100])[-1]
            K['self' if w=='healer' else 'other <=35' if v<=35 else 'other 36-60' if v<=60 else 'other >60']+=1
            if w!='healer': L.append((n,round(b,1),h[-1],sp,w,v))
print(dict(K)); print(L)
