# when each creature of the valley (y -5400..-5640, x 4180..4300) is first struck and dies: log by position is not known here; list by entry
from mix import *
import sys
route,p,lo,hi=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4])
def show(ev,label):
    F={};Lm={};A=C.Counter()
    for t,s,a,g,*_ in ev:
        if lo<=t<hi: F.setdefault(g,t);Lm[g]=t;A[g]+=a
    print('##',label)
    print('  '+' '.join('%s:%.0f-%.0f(%.0fM)'%(g.split(':')[-1],F[g],Lm[g],A[g]/1e6) for g in sorted(F,key=F.get) if A[g]>5e5))
show(refev(route),'log')
for i,P in enumerate(ours(p,route)): show(ourev(P,hi+5),f'key {i}')
