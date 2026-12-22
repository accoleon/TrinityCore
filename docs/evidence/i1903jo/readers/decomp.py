"""decomp.py REF.pkl PKL..: the gap on the first Spirit -10..+31 s by member (M, medians of the parties' own values): the reference's damage on it before our member's first strike (late), fewer hits after it at the
reference's damage a hit (hits), less damage a hit (a hit), per ability summed; the share of our strikes after that time that go elsewhere"""
import sys; sys.path.insert(0,'rd')
from common import *
R=pickle.load(open(sys.argv[1],'rb')); O={}
for f in sys.argv[2:]: O.update(pickle.load(open(f,'rb')))
from names import N
AB=R['abil']; nm=lambda s:'melee' if s in(0,1) else AB.get(s) or N(s) or str(s)
def rows(P):
    k=next((x[5] for x in sorted(P['done'],key=lambda x:x[0]) if x[4]==SPIRIT and x[0]>-15),None)
    return [x for x in P['done'] if x[5]==k and -10<=x[0]<31]
rr=rows(R)
for m in ORDER:
    if m=='healer': continue
    L=[]
    for n,P in O.items():
        o=[x for x in rows(P) if x[1]==m]; r=[x for x in rr if x[1]==m]
        big=[x[0] for x in o if x[3]>30000]
        if not big: continue
        f=min(big); late=sum(x[3] for x in r if x[0]<f)/1e6
        a=C.defaultdict(lambda:[0,0]); b=C.defaultdict(lambda:[0,0])
        for x in r:
            if x[0]>=f: a[nm(x[2])][0]+=1; a[nm(x[2])][1]+=x[3]/1e6
        for x in o: b[nm(x[2])][0]+=1; b[nm(x[2])][1]+=x[3]/1e6
        h=d=0
        for k in set(a)|set(b):
            nr,vr=a[k]; no,vo=b[k]
            if nr and no: h+=(nr-no)*vr/nr; d+=no*(vr/nr-vo/no)
            else: h+=vr-vo
        L.append((sum(x[3] for x in r)/1e6-sum(x[3] for x in o)/1e6,late,h,d,f))
    print(f"{m:7} gap {med([l[0] for l in L]):5.1f} = late {med([l[1] for l in L]):4.1f} (first strike at {med([l[4] for l in L]):.1f} s) + fewer hits {med([l[2] for l in L]):4.1f} + damage a hit {med([l[3] for l in L]):4.1f}")
