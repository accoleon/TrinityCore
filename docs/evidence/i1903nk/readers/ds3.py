"""ds3.py: which part of the damage taken Death Strike's heal counts: fit of heal / (percent and bonuses) on health lost and each absorb of the last 5 s, on heals above the minimum."""
import pickle,os,collections as C,statistics as st,bisect,sys
import numpy as np
exec(open('ds.py').read().split("R=[]; mh=[]")[0].split('"""',2)[2])
ab=L['ab']; AB=sorted((e['t'],e['abilityGameID'],e['amount']) for e in L['Healing'] if e['type']=='absorbed' and e['targetID']==1); at=[x[0] for x in AB]
print([k for k in L['Healing'] if k['type']=='absorbed'][3])
X=[];Y=[]; keys=['lost','abs_all']; small=[]; T0=[]
W=float(sys.argv[1]) if len(sys.argv)>1 else 5
rows=[]
for e in L['Healing']:
    if e['abilityGameID']==45470 and e['type']=='heal' and e['targetID']==1:
        t=e['t']; b=e.get('buffs',''); g=e['amount']+e.get('overheal',0); bs=set(b.split('.'))
        base=1.0*(1+.08*hemo(t))*(1.3 if '55233' in bs else 1)*(1.05 if '391459' in bs else 1)*(1+.0)
        lost=sum(x[1] for x in tk[bisect.bisect_left(tt,t-W):bisect.bisect_right(tt,t)]); a=C.Counter()
        for x in AB[bisect.bisect_left(at,t-W):bisect.bisect_right(at,t)]: a[x[1]]+=x[2]
        rows.append((t,g/base,lost,a,e['maxHitPoints'],hemo(t)))
r=sorted(x[1]/x[4] for x in rows); print('heal without bonuses / max health: low end',[round(r[int(len(r)*q)],4) for q in(0,.02,.05,.1,.2,.3,.4,.5)])
mn=r[int(len(r)*.05)]; m=mn/.07; print('other bonuses',round(m,3))
big=[x for x in rows if x[1]/x[4]>mn*1.15]; print('above the minimum',len(big),'of',len(rows))
top=[k for k,_ in sum((C.Counter(x[3]) for x in big),C.Counter()).most_common(9)]
A=np.array([[x[2]]+[x[3][k] for k in top] for x in big],float); y=np.array([x[1]/m/.2 for x in big])
c,res,_,_=np.linalg.lstsq(A,y,rcond=None); print('fit',[('lost',round(c[0],2))]+[(ab.get(k),round(v,2)) for k,v in zip(top,c[1:])]); p=A@c; print('R2',1-((y-p)**2).sum()/((y-y.mean())**2).sum())
for nm,f in (('lost',lambda x:x[2]),('lost+all',lambda x:x[2]+sum(x[3].values())),('lost+all but own shield',lambda x:x[2]+sum(v for k,v in x[3].items() if k!=77535))):
    q2=[x[1]/m/.2/max(1,f(x)) for x in big]; print(nm,'ratio',q(q2))
print('by share of the own Blood Shield in what was taken: ratio to lost+all | lost + all but it')
al=lambda x:x[2]+sum(x[3].values()); nb=lambda x:al(x)-x[3][77535]
for lo,hi in((0,.05),(.05,.2),(.2,.4),(.4,.6),(.6,.8),(.8,1.01)):
    z=[x for x in rows if al(x)>.75*x[4] and lo<=x[3][77535]/al(x)<hi]
    if z: print(lo,hi,len(z),q([x[1]/m/.2/al(x) for x in z]),'|',q([x[1]/m/.2/max(1,nb(x)) for x in z]))
z=[x for x in rows if al(x)>.75*x[4]]; print('by share lost'); 
for lo,hi in((0,.05),(.05,.3),(.3,.6),(.6,1.01)):
    y=[x for x in z if lo<=x[2]/al(x)<hi]
    if y: print(lo,hi,len(y),q([x[1]/m/.2/al(x) for x in y]))
