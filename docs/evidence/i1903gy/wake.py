"""Creatures outside the pulled pack woken by a member's own spell, whole run: which spell, how often."""
from g import *
import collections as C
A=C.Counter();ex=[]
for r,s,p in parties():
    R=p['rows'];M=p['members']; lasthit={}
    deaths=[(t,g) for t,g,k,x,y,d in R if k=='death.died']
    near=C.defaultdict(list)
    for t,g,k,x,y,d in R:
        if k=='damage.done' and d.get('target_guid'): near[d['target_guid']].append((t,g,d['spell'],d['kind']))
    for t,g,k,x,y,d in R:
        if k=='pull.engaged' and not d.get('in_pack'):
            h=[z for z in near.get(d['guid'],[]) if abs(z[0]-t)<.35]
            pre=[z for z in near.get(d['guid'],[]) if z[0]<t-.35 and z[0]>t-30]
            if h and not pre:
                z=h[0]; dd=[M[g2] for a,g2 in deaths if t<a<t+15]
                A[(M[z[1]],z[2])]+=1; ex.append((r,s,round(t),d['name'],M[z[1]],z[2],len(dd)))
print(A.most_common(25)); print([e for e in ex if e[5] in(188443,1064,421)][:12])
