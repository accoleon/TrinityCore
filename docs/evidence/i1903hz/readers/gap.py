# seconds between the last kill of pull 20 and the first engagement of 21, by what the tank's rows of each second say (first match)
import sys,collections
sys.path.insert(0,'/home/accoleon/wowmidnight-runtime/evidence/i1903hz/work/readers')
from common import *
for P in parties():
    if P.o is None: continue
    E=[(e[0],route.get(e[5]['spawn_id'],0)) for e in P.ev("feature='pull' and type='engaged'")]; e21=[t for t,r in E if r==21]
    if not e21: continue
    f=e21[0]; K=[k[0] for k in P.ev("feature='pull' and type='kill'") if k[0]<f]; k0=max(K); C=collections.Counter(); 
    R=P.c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t",(P.run,P.tank,k0,f)).fetchall()
    for b in range(k0,f,1000):
        s=' '.join(f"{a} {ty} {p or ''}" for t,a,ty,p in R if b<=t<b+1000)
        C['shelter' if '"kind":"shelter"' in s or 'dungeon_shelter' in s or 'shelter hold' in s else 'approach blocked' if '"blocked"' in s else 'pull walk' if 'pull_walk' in s else 'regen/ready' if 'ready' in s or 'drink' in s else 'other']+=1
    print(P.suf,'last kill',round((k0-P.o)/1000),'first of 21',round((f-P.o)/1000),dict(C))
