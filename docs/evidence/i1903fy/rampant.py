import sys
"""rampant.py: Rampant Ferocity a non-critical hit (k, at attack power 3983) by the finisher before it and the creatures struck"""
from lib import *
# Rampant Ferocity a non-crit hit by what triggered it (last of 22568/441591 damage within .3 s) and creatures struck
for nm,rs in (('refs',ref_runs('Feral')),('ours',our_runs('Feral'))):
    A=defaultdict(list); U=[]
    for q in rs:
        f=3983/q.ap if q.ref else 1; g=defaultdict(list); fb=[]
        for x in q.dmg:
            if x[1]==391710: g[round(x[0],1)].append(x)
            if x[1] in(22568,441591): fb.append((x[0],x[1]))
        import bisect; fb.sort(); ts=[y[0] for y in fb]
        for t,v in g.items():
            i=bisect.bisect(ts,t+.15)-1
            if i<0 or t-ts[i]>.6: k='?'
            else: k=fb[i][1]
            n=len(v); b=3 if n<=4 else 8 if n<=10 else 15
            nc=[x[2]*f/1e3 for x in v if not x[4]]
            if nc: A[k,b].append(med(nc))
    print(nm,{k:(len(v),[round(med(v,z)) for z in(.25,.5,.75)]) for k,v in sorted(A.items(),key=str)})
