"""effigy.py WORKDIR PKL...: per wave, how far a Starvation Effigy's place moves between two stand_pack rows (the nearest Effigy of the earlier row within 6 yd), and its Insatiable Hunger casts begun and landed."""
import sys
from common import *
for p in sys.argv[2:]:
    mv=[]; n=C.Counter()
    for k,P in cached(p,None).items():
        n.update(y for s,y,e,g,sp,d in P["enemy"] if e==EFFIGY and sp==1238801); last=[]
        for s,d,U in P["pack"]:
            now=[(float(u[1]),float(u[2])) for u in U if u[0]==str(EFFIGY)]
            for a in now:
                q=[((a[0]-b[0])**2+(a[1]-b[1])**2)**.5 for b in last]
                if q and min(q)<6: mv.append(min(q))
            last=now
    print(p.split("/")[-1],dict(n),"steps",len(mv),"moved over 0.5 yd",sum(m>.5 for m in mv),"largest",round(max(mv or [0]),1))
