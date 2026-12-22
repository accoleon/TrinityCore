"""drawhits.py WORKDIR PKL...: before the stand, per party: target orders issued to the dealers by role, their damage by target entry, and what struck each of them."""
import sys
from common import *
for p in sys.argv[2:]:
    for k,P in cached(p,None).items():
        o=C.Counter((m,d.get("role"),d.get("target")) for s,m,kk,d in P["other"] if kk=="controller.order" and d.get("kind")=="target" and d.get("state")=="issued" and -40<s<0 and m in ORDER[2:])
        dn=C.Counter(); tk=C.Counter()
        for x in P["done"]:
            if x[0]<0 and x[1] in ORDER[2:]: dn[(x[1],x[4])]+=x[3]
        for x in P["taken"]:
            if x[0]<0 and x[1] in ORDER[2:] and x[2]==0: tk[(x[1],x[5])]+=x[3]
        print(k,"orders",dict(o)); print("   done",{f"{a[0]} {a[1]}":round(v/1e6,2) for a,v in dn.most_common(6)}," melee taken",{f"{a[0]} {a[1]}":round(v/1e6,2) for a,v in tk.most_common(4)})
