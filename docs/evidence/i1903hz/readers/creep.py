"""Members that creep (two stacks of Frigid Roar 1309919 take all movement speed): start s, seconds, member, place; and the Pulverize hits taken meanwhile."""
from common import *
import math
for P in parties():
    out=[]; pos={}
    for t,g,x,y in P.c.execute(f"select t,guid,x,y from event where run_id=? and guid in({P.q}) and t>=? and x is not null and y is not null order by t,id",(P.run,P.o)):
        pos.setdefault(g,{})[(t-P.o)//1000]=(x,y)
    hits=[((r[0]-P.o)/1000,r[1]) for r in P.ev("feature='damage' and type='taken' and json_extract(payload,'$.spell')=1240280")]
    for g,d in pos.items():
        run=0;st=None
        for s in range(0,max(d)+2):
            if s in d and s-1 in d and 0.02<math.dist(d[s],d[s-1])<0.45: run+=1; st=st if st is not None else s
            else:
                if run>=4: out.append((st,run,P.names[g][:4],tuple(round(v) for v in d[st]),['Pulverize %d'%h for h,hg in hits if hg==g and st-1<=h<=st+run+1]))
                run=0;st=None
    print(P.suf,sorted(out))
