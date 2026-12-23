# k/s, hits/min, hit, crit by spell in the logs' windows of lo..hi creatures without Heroism
import sys; sys.path[:0]=['/tmp/nw/r']
from st import *
s,lo,hi=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
for g,src in(('logs',[X[s] for r,X in D['ref'].items() if s in X]),('ours',[X[s] for X in D['ours'].values()])):
    d=C.defaultdict(lambda:[0,0,0]);n=0;m=0
    for p in src:
        for w in wins(p,lo,hi,L,0):
            if w[3]: continue
            n+=1;m+=w[0]
            for x in w[4]: a=d[x[1]];a[0]+=1;a[1]+=x[2];a[2]+=bool(x[3])
    if not n: continue
    print('==',s,g,'windows',n,'creatures %.1f'%(m/n),'k/s %.0f'%(sum(a[1] for a in d.values())/n/5000))
    for k,a in sorted(d.items(),key=lambda x:-x[1][1])[:18]: print(f'   {str(N.get(k))[:34]:34} {k:8} k/s {a[1]/n/5000:7.1f} hits/min {a[0]*12/n:7.1f} hit {a[1]/a[0]/1000:7.1f}k crit {100*a[2]/a[0]:.0f}')
