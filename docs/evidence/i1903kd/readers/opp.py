"""opp.py: the reference's Overpower and Dreadnaught hits with and without Opportunist 456120 / Master of Warfare 1269394 in the source's buffs: share and crit multiple"""
import sys; sys.argv=['x','4']
src=open('refcrit4.py').read().split('R=C.defaultdict')[0]
exec(src)
for s in(7384,315961,1269383,1464,12294):
    Z=C.defaultdict(list)
    for (q,*_),L in H.items():
        if q!=s: continue
        P=[(t,a) for t,a,c,b in L if not c and a>0]
        for t,a,c,b in L:
            k=('456120' in b)
            if c and a>0:
                n=min(((abs(u-t),x) for u,x in P),default=(9,1)); Z[k].append(a/n[1] if n[0]<6 else None)
            else: Z[k].append(None)
    print(s,{k:(len(v),C.Counter(round(x,2) for x in v if x).most_common(6)) for k,v in Z.items()})
