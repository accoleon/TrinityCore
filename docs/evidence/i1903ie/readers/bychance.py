"""bychance.py: gathers of party runs 4, 5 and this wave by the projected chance of a first death over the creatures met, and how many had one"""
from lib import *
N=NOW();T=collections.defaultdict(lambda:[0,0])
for f in F:
    if not met(f) or f['tkey']>760:continue
    c=100*chance(N,f);b='%s 00-10'%f['set'] if c<10 else '%s 10-20'%f['set'] if c<20 else '%s 20-30'%f['set'] if c<30 else '%s 30+'%f['set']
    T[b][0]+=1;T[b][1]+=died(f) is not None
for b in sorted(T):print(b,'%%: %d gathers, %d with a death'%tuple(T[b]))
