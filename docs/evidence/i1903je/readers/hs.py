"""hs.py WAVE.pkl...: the healer, health and healing on itself by source, per 5 s; time from its first drop."""
import sys; sys.path.insert(0,'rd')
from common import *
from names import N as DB2
R=pickle.load(open('ref.pkl','rb')); AB=R['abil']; nm=lambda s: AB.get(s) or DB2(s) or str(s)
def go(n,P):
    print(f"\n=== {n} deaths {[(round(t,1),m) for t,m,_ in P.get('deaths',[]) if t<90][:4]}")
    rows=P['heal']+P.get('absorb',[])
    tot=C.Counter()
    for t in range(-10,60,5):
        h=C.Counter()
        for x in rows:
            if t<=x[0]<t+5 and x[1]=='healer': h[nm(x[5]) if x[5] else '?']+=x[3]
        k=sum(x[3] for x in P['taken'] if t<=x[0]<t+5 and x[1]=='healer'); ab=sum(x[4] for x in P['taken'] if t<=x[0]<t+5 and x[1]=='healer')
        al=sum(x[3] for x in rows if t<=x[0]<t+5); hp=[x[11] for x in P['taken'] if t<=x[0]<t+5 and x[1]=='healer' and x[11] is not None]
        print(f"{t:4} took {k/1e6:5.2f} abs {ab/1e6:4.2f} selfheal {sum(h.values())/1e6:5.2f} party {al/1e6:5.2f} hpmin {min(hp) if hp else '-'} | "+" ".join(f"{a}:{v/1e3:.0f}" for a,v in h.most_common(6)))
        tot.update(h)
    print("  TOTAL",[(a,round(v/1e6,2)) for a,v in tot.most_common(14)])
go('ref',R)
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items(): go(n,P)
