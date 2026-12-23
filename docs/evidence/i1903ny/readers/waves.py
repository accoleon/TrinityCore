"""Spoiled Supplies: hits of each of the three waves of every cast (hit type 10 = immune, 7 = dodge, 1 = hit) and who is missing."""
from logs import *
from collections import Counter,defaultdict
tot=Counter()
for r,k,f in runs():
    ac,_=f.master(); pl=f.players(); ids={i for i,a in ac.items() if a.get("gameID")==241812}
    dead=[(f.fs(e["timestamp"]),e["targetID"]) for e in f.events("Deaths","Friendlies",check=False) if e.get("targetID") in pl]
    for p in pulls(f,"The Hoardmonger"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]; out=[]
        casts=[f.fs(e["timestamp"]) for e in f.events("Casts","Enemies",lo,hi) if e["abilityGameID"]==1234233]
        H=[(f.fs(e["timestamp"]),e["targetID"],e.get("hitType"),e.get("amount",0)+e.get("absorbed",0)) for e in f.events("DamageTaken","Friendlies",lo,hi) if e["abilityGameID"]==1234734]
        for c in casts:
            if hi-c<8: continue
            w=defaultdict(list)
            for t,a,h,am in H:
                if 0.9<=t-c<=8: w[min(2,int((t-c-0.95)//2.2))].append((round(t-c,1),pl[a]["spec"].split("-")[1][:5],h))
            alive=5-len({a for t,a in dead if lo<t<c})
            ns=[len(w[i]) for i in range(3)]; tot[sum(ns)]+=1
            out.append("/".join(map(str,ns))+(f"(alive {alive})" if alive<5 else ""))
            if sum(ns)<9: out[-1]+=" t"+",".join(str(x[0]) for i in range(3) for x in w[i])
        print(r,k,[v["spec"].split("-")[1][:5] for v in pl.values()],out)
print(tot)
