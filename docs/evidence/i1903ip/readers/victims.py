"""victims.py WORKDIR PKL: damage of each member to the first Spirit and to all, seconds 0 to 31, and the enemies each member has as its victim, with the reason."""
import sys
from common import *
W=sys.argv[1]; R=cached(W+"/ref.pkl",reference); O=cached(sys.argv[2],None)
NM={SPIRIT:"Spirit",EFFIGY:"Effigy",STRIKER:"Striker",GATHERER:"Gatherer",TENDER:"Tender",MATRIARCH:"Matriarch",YEARLING:"Yearling"}
def sh(n,P):
    d=P["done"]; f=next(x[5] for x in d if x[4]==SPIRIT)
    print(n,"to Spirit 0..31:",{m:round(sum(x[3] for x in d if x[1]==m and x[5]==f and 0<=x[0]<31)/1e6,1) for m in ORDER},"all:",{m:round(sum(x[3] for x in d if x[1]==m and 0<=x[0]<31)/1e6,1) for m in ORDER})
sh("ref",R)
for k,P in O.items():
    sh(k,P)
    for m in ("tank","Feral","Arms","Outlaw"):
        ev=[(s,d["entry"],d.get("reason","")) for s,mm,kk,d in P["other"] if mm==m and kk=="target.assist" and d.get("what")=="attack"]
        t=C.Counter()
        for i,(s,e,w) in enumerate(ev):
            a,b=max(s,0),min(ev[i+1][0] if i+1<len(ev) else 31,31)
            if b>a: t[(NM.get(e,e),w[:70])]+=b-a
        print("   ",m," | ".join(f"{a[0]} {b:.0f}s {a[1]}" for a,b in t.most_common(4)))
