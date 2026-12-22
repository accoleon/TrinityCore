from lib import *
import bisect
R=C.defaultdict(list); Q=C.defaultdict(list); I=C.defaultdict(list)
for n in N:
    r=run(n)
    ev=C.defaultdict(list)
    for h in r["hits"]:
        if h[2] in(1,1311572): ev[h[1]].append((h[0],"S"))
    for b in r["begins"]: ev[b[1]].append((b[0],"B"))
    for c in r["casts"]:
        if c[2]!=1 and c[3]>0: ev[c[1]].append((c[0],"C"))
    for k in r["kicks"]: ev[k[1]].append((k[0],"K"))
    for u,L in ev.items():
        L.sort()
        lasts=None
        for (a,w),(b,x) in zip(L,L[1:]):
            if x=="S" and w=="K": R[u[0]].append(b-a)
            if x=="S" and w=="C": Q[u[0]].append(b-a)
            if x=="S" and w=="S": I[u[0]].append(b-a)
for e in sorted(set(R)|set(Q)):
    f=lambda v:(len(v),)+tuple(round(sorted(v)[int(len(v)*p)],2) for p in(0,.1,.5,.9)) if v else None
    print(e,"kick->swing",f(R[e]),"done->swing",f(Q[e]),"swing->swing",f(I[e]))
