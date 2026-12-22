"""hit.py REF.pkl PKL.. : on the first Spirit, -10..+31 s, by member and ability: hits, damage a hit, crit share, damage (M), reference | mean of the parties; loss split: hits / crit / size a non-critical hit"""
from common import *
from names import N
R=pickle.load(open(sys.argv[1],'rb')); O=[]
for f in sys.argv[2:]: O+=list(pickle.load(open(f,'rb')).values())
AB=R['abil']; nm=lambda s:'melee' if s in(0,1) else (AB.get(s) or N(s) or str(s))
def tab(P,lo=-10,hi=31):
    k=next((x[6] for x in sorted(P['hits'],key=lambda x:x[0]) if x[5]==SPIRIT and x[0]>-15),None)
    D=C.defaultdict(lambda:[0,0,0.])
    for x in P['hits']:
        if x[6]==k and lo<=x[0]<hi: v=D[x[1],nm(x[2])+('*' if x[8]=='periodic' else '')+('~' if x[9] else '')]; v[0]+=1; v[1]+=bool(x[4]); v[2]+=x[3]
    return D
r=tab(R); T=C.defaultdict(lambda:[0,0,0.]); n=len(O)
for P in O:
    for k,v in tab(P).items():
        for i in range(3): T[k][i]+=v[i]/n
for m in ORDER:
    if m=='healer': continue
    print(f"\n{m}: ref {sum(v[2] for k,v in r.items() if k[0]==m)/1e6:.1f}M ours {sum(v[2] for k,v in T.items() if k[0]==m)/1e6:.1f}M")
    for k in sorted({k for k in set(r)|set(T) if k[0]==m},key=lambda k:T[k][2]-r[k][2]):
        a,b=r[k],T[k]
        if abs(a[2]-b[2])<8e4 and max(a[2],b[2])<3e5: continue
        nc=lambda v:v[2]/(v[0]+v[1]) if v[0] else 0
        s=lambda v:f"{v[0]:5.1f} hits {v[2]/v[0]/1e3 if v[0] else 0:6.0f}k crit {100*v[1]/v[0] if v[0] else 0:3.0f}% base {nc(v)/1e3:6.0f}k = {v[2]/1e6:5.2f}M"
        print(f"  {k[1][:26]:26} {s(a)} | {s(b)} | gap {(a[2]-b[2])/1e6:5.2f}  base ratio {nc(b)/nc(a) if nc(a) and nc(b) else 0:.2f}")
