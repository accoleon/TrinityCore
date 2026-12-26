# per route and spec: damage missing to second 620, split into the mix (seconds by number of creatures the party strikes) and the rate at the same number;
# the rate part split into seconds the member deals no damage and damage in the seconds it does
from mix import *
def sec(ev):
    T=C.defaultdict(set); D=C.defaultdict(C.Counter)
    for t,s,a,g,*_ in ev:
        if 0<=t<W: T[int(t)].add(g); D[int(t)][s]+=a
    N={x:(b(len(T[x]|T.get(x-1,set())|T.get(x+1,set()))) if x in T else 0) for x in range(W)}
    return N,D
rows=[]; clock=[]
for route,p in (('blood',J+'rh.sqlite'),('log-23320902','/tmp/rv/rm.sqlite'),('log-24460440','/tmp/rv/rm.sqlite'),('log-24953478','/tmp/rv/rm.sqlite')):
    rN,rD=sec(refev(route)); O=[sec(ourev(P,W)) for P in ours(p,route)]
    n=len(O); rs=C.Counter(rN.values()); os_=C.Counter(k for N,_ in O for k in N.values())
    clock.append((route,'seconds without a blow: log %d ours %.0f; one creature: log %d ours %.0f; seven and more: log %d ours %.0f'%(rs[0],os_[0]/n,rs[1],os_[1]/n,rs[4]+rs[5],(os_[4]+os_[5])/n)))
    for q in {q for d in rD.values() for q in d}:
        rt=C.Counter();ot=C.Counter();ra=C.Counter();oa=C.Counter()
        for x in range(W):
            rt[rN[x]]+=rD[x][q]; ra[rN[x]]+=rD[x][q]>0
            for N,D in O: ot[N[x]]+=D[x][q]; oa[N[x]]+=D[x][q]>0
        L=sum(rt.values())/1e6; U=sum(ot.values())/n/1e6
        mix=sum(rt[k]/max(rs[k],1)*(rs[k]-os_[k]/n) for k in rs)/1e6; rate=L-U-mix
        # share of the rate part from seconds without damage
        idle=sum(rt[k]/max(ra[k],1)*(ra[k]/max(rs[k],1)-oa[k]/max(os_[k],1))*os_[k]/n for k in rs if k)/1e6
        rows.append((rate,route,q,L,U,mix,idle))
for c_ in clock: print(*c_)
print('%-14s %-20s %6s %6s | %6s %6s (of it idle)'%('route','spec','log M','ours M','mix','rate'))
for r,route,q,L,U,mix,idle in sorted(rows,reverse=True): print('%-14s %-20s %6.0f %6.0f | %6.0f %6.0f (%5.0f)'%(route,q,L,U,mix,r,idle))
