import sys; sys.path.insert(0,'/tmp/gq/gl')
from common import *
import re,math
def pos(r,g,t):
    v=r.feet[g]; i=bisect.bisect(v,(t,)); c=v[max(0,i-1):i+1]; return min(c,key=lambda x:abs(x[0]-t)) if c else None
C=collections.Counter()
for n in P24+P20:
    r=ours(n); ev=r.d['ev']; h=[g for g,x in r.role.items() if x=='Resto'][0]
    for e in ev:
        if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0 and e[0]+20<=r.hoard:
            t=e[0]; out=[]; p=pos(r,h,t+1)
            for g,x in r.role.items():
                H=[q for q in ev if q[2]=='damage/taken' and q[1]==g and t+2.2<=q[0]<=t+20 and q[5]['original']>0]
                b=sum(int(m[1]) for q in ev if q[2]=='damage/taken' and q[1]==g and t<=q[0]<=t+22 for m in [re.search(r'1307578:(\d+)',q[5].get('absorbs') or '')] if m)
                a=pos(r,g,t+1); d=math.hypot(a[1]-p[1],a[2]-p[2]); dead=any(q[5].get('killed') and t-60<q[0]<t+2 for q in ev if q[2]=='damage/taken' and q[1]==g)
                st_='shield' if b else ('dead?' if dead else ('nohit' if not H else 'MISSING')); C[(x,st_,'far' if d>48 else 'near')]+=1
                out.append(f"{x}:{st_}:{d:.0f}yd:{len(H)}:{b//1000}k")
            print(n,round(t),*out)
for k,v in sorted(C.items()): print(k,v)
