"""steps.py BUILDER: floor steps and microseconds of the dearest searches of all route pulls, found and not."""
import sys
from ways import *
F=[];N=[]; prev=ENTRANCE; L=[];K=[]
for p in sorted(pulls):
    own=comes(pulls[p]); w=[x for x in static if x not in own and pull_of.get(x,99)>p]
    goal=pos(min(pulls[p],key=lambda x:math.dist(pos(x),prev))); t=threats(prev,goal,w)
    for m in (7,5,2,1):
        for r in (0,15.5,28):
            for ins in (0,6): L.append(line("new",r,m,.75 if not ins else 0,ins,prev,goal,t)); K.append((p,m,r,ins))
    prev=centre(pulls[p])
R=ask(L)
f=sorted(((r["steps"],r["us"],k) for r,k in zip(R,K) if r["found"]),reverse=True)[:6]; n=sorted(((r["steps"],r["us"],k) for r,k in zip(R,K) if not r["found"]),reverse=True)[:6]
print("found",*f,sep="\n "); print("none",*n,sep="\n ")
