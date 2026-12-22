from echo import *
import collections
# episodes: (player, echo) dwell with centre distance < r, outside Fury, echo age > 2.5 s, no slash
near=collections.Counter(); hist=collections.Counter(); agehist=collections.Counter(); tot=0
eps=[]
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    spec={a["id"]:a["subType"] for a in d["actors"] if a["type"]=="Player"}
    sl={(e["sourceID"],e.get("sourceInstance",1),e["targetID"]) for e in ev if e.get("abilityGameID")==1255577}
    for k,E in echoes.items():
        if not E["pos"] or not E.get("cast"): continue
        for a in P:
            t=E["t"]+2200; run=None;m=99
            while t<E["end"]:
                infury=any(x<=t<=y+500 for x,y in fur)
                p=at(a,t,700) if not infury else None
                r=math.dist(p,E["pos"]) if p else None
                if r is not None:
                    tot+=1; hist[min(int(r),40)]+=1
                    if r<5:
                        if run is None: run=t;m=99
                        m=min(m,r)
                    elif run is not None: eps.append((d["key"],spec[a],(run-E["t"])/1000,(t-run)/1000,round(m,1),(k+(a,)) in sl)); run=None
                elif run is not None: eps.append((d["key"],spec[a],(run-E["t"])/1000,(t-run)/1000,round(m,1),(k+(a,)) in sl)); run=None
                t+=250
print("player-Echo distance samples (0.25 s, settled Echo, outside Fury):",tot); 
c=0
for r in range(0,15): c+=hist[r]; print(r,hist[r],f"{100*c/tot:.2f}%")
for e in sorted(eps,key=lambda e:e[4])[:70]: print(e)
