import math,itertools,collections,pickle,statistics as st
from load import *
from comp import sp,route,packs,N
M_,Y,G,T,S,H=241808,241809,241813,241814,241816,245855
HP={M_:31.255e6,Y:6.523e6,H:40.77e6,G:27.28e6,T:24.65e6,S:24.5e6}
def sim_kill(hs,d1,a,lust,step=.5,bonus=.3,ls=40):
    hs=list(hs);t=0
    while t<300:
        al=[i for i,h in enumerate(hs) if h>0]
        if not al:return t
        low=min(al,key=lambda i:hs[i]); d=d1*len(al)**a*(1+bonus if lust and t<ls else 1)
        for i in al:hs[i]-=d*.7/len(al)*step
        if hs[low]>0:hs[low]-=d*.3*step
        t+=step
    return None
UN={}
for n,l in route.items():
    for p in packs([x[0] for x in l]): UN.setdefault(n,[]).append([sp[i][0] for i in p])
def comps(pulls,count):
    """entry lists the logged unit keys can stand for, of the given size"""
    ps=collections.Counter(int(x.split('.')[0]) for x in pulls.split(','))
    opts=[]
    for n,k in ps.items():
        u=UN.get(n)
        if u is None: return []
        opts.append([sum(c,[]) for c in itertools.combinations(u,min(k,len(u)))])
    r=[sum(c,[]) for c in itertools.product(*opts)]
    out=[]
    for x in r:
        if len(x)==count and sorted(x) not in out: out.append(sorted(x))
    return out
