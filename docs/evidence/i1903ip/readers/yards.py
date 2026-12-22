"""yards.py WORKDIR PKL...: members' median yards from the tank at 0, +5 and +10 s and the healer's; the healer's mana percent at 0, 20, 40 and 60 s beside the reference."""
import sys
from common import *
W=sys.argv[1]; R=cached(W+"/ref.pkl",reference)
def mana(P,ref):
    v=P.get("mana",[]) if ref else [(s,m,d["mana_pct"]) for s,m,k,d in P["other"] if "mana_pct" in d]
    return [next((round(x[2]) for x in sorted((x for x in v if x[1]=="healer"),key=lambda x:abs(x[0]-t))[:1] if abs(x[0]-t)<6),None) for t in (0,20,40,60)]
print("ref healer mana",mana(R,True))
for p in sys.argv[2:]:
    A=C.defaultdict(list); H=C.defaultdict(list)
    for k,P in cached(p,None).items():
        for t in (0,5,10):
            at={}
            for s,m,x,y in P["pos"]:
                if abs(s-t)<=1.5 and (m not in at or abs(s-t)<abs(at[m][0]-t)): at[m]=(s,x,y)
            if "tank" in at:
                d={m:((at[m][1]-at["tank"][1])**2+(at[m][2]-at["tank"][2])**2)**.5 for m in at if m!="tank"}
                A[t].append(med(list(d.values()))); H[t]+= [d["healer"]] if "healer" in d else []
        hp=[d for s,m,kk,d in P["other"] if m=="healer" and 0<s<60]; keys=C.Counter(a for d in hp for a in d if "mana" in a)
        print(k,"healer mana",mana(P,False),dict(keys))
    print(p.split("/")[-1],"members",[round(med(A[t]),1) for t in (0,5,10)],"healer",[round(med(H[t]),1) for t in (0,5,10)])
