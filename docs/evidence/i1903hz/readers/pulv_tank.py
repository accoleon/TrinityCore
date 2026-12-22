# every Pulverize (1240280) cast's hit on the tank in the wave: count, share of tombs that hit the tank, the tank's hazard walk in the 4 s before (start, yards moved), stunned seconds; per party
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903hz/work/readers')
from common import *
N=0
for P in parties():
    if P.o is None: continue
    H=[r for r in P.ev("feature='damage' and type='taken'") if r[5].get('spell')==1240280]
    T=[r for r in H if r[1]==P.tank]
    X=P.c.execute("select t,x,y,feature,type,payload from event where run_id=? and guid=? and x is not null and t between ? and ? order by t",(P.run,P.tank,P.o,P.e)).fetchall()
    out=[]
    for r in T:
        w=[e for e in X if r[0]-4500<=e[0]<=r[0]]
        hz=[e for e in w if e[3]=='steer' and 'hazard' in (e[5] or '')]
        mv=max([((e[1]-w[0][1])**2+(e[2]-w[0][2])**2)**.5 for e in w] or [0])
        out.append(f"{(r[0]-P.o)/1000:.0f}s hz{('%.1f'%((hz[0][0]-r[0])/1000)) if hz else '-'} mv{mv:.0f} hp{r[5]['hp']/r[5]['max_hp']*100:.0f}")
    print(P.suf,'hits',len(H),'tank',len(T),'|',' ; '.join(out))
