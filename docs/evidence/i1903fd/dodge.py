"""Dodge and miss share of the swings on the tank by the swings in the 2 s before, so tanks with other gather sizes compare."""
from norm import *
import bisect
def go(L,nm):
    d=collections.defaultdict(collections.Counter)
    for r in L:
        H=[h for h in r['hits'] if h['sp']==0]; T=[h['t'] for h in H]
        for i,h in enumerate(H):
            n=i-bisect.bisect_left(T,h['t']-2)
            b=0 if n<2 else 2 if n<4 else 4 if n<7 else 7 if n<11 else 11
            d[b][h['out']]+=1
    print(nm.ljust(15),{b:' '.join(f'{k} {100*v/sum(d[b].values()):.0f}' for k,v in d[b].most_common(4))+f' n{sum(d[b].values())}' for b in sorted(d)})
for c,n in REFS: go([ref(c)],n)
for s in('dd','df','dg','dn','dj'): go(load([s]),s)
