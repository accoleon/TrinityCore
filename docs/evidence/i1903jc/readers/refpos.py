"""refpos.py KEY...: the reference's floor, seconds from the pull: Nalorakk, each member and the living Echoes at each Maul start, mark end, Onslaught start and hit, Slam (world x/y)."""
import sys,json,glob,math
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts")
from echo import load
w=lambda p:(p[1],-p[0]) if p else None
f1=lambda p:"(%.0f,%.0f)"%w(p) if p else "-"
for k in sys.argv[1:]:
    f=glob.glob("ref/%02d-*.json"%int(k))[0]; d,P,at,ev,echoes,fur=load(f)
    cls={a["id"]:a["subType"][:6] for a in d["actors"] if a["type"]=="Player"}
    t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)-5000
    print("== +%s"%k,"fury",[(round((a-t0)/1000,1),round((b-a)/1000,1)) for a,b in fur])
    boss={}
    for e in ev:
        if e.get("x") and e.get("resourceActor")==1 and e["type"] in("cast","begincast"): 
            ids={a["id"]:a.get("gameID") for a in d["actors"]}
            if ids.get(e["sourceID"])==246404: boss[e["timestamp"]]=(e["x"]/100,e["y"]/100)
    def bat(t):
        c=min(boss,key=lambda u:abs(u-t)); return boss[c] if abs(c-t)<6000 else None
    seen=set()
    for e in ev:
        a,ty,t=e.get("abilityGameID"),e["type"],e["timestamp"]
        n={(1242860,"begincast"):"Maul starts",(1297792,"begincast"):"Onslaught starts",(1297792,"cast"):"Onslaught hits",(1297797,"cast"):"Slam lands",(1242860,"cast"):"Maul lands",(1243002,"applybuff"):"Fury"}.get((a,ty))
        if not n or (n,t//2000) in seen: continue
        seen.add((n,t//2000))
        live=[E for E in echoes.values() if E["t"]<=t<E["end"]+15000 and E["pos"]]
        print(f"{(t-t0)/1000:6.1f} {n:17} boss {f1(bat(t))} "+" ".join(f"{cls[p]}{f1(at(p,t))}" for p in sorted(P,key=lambda p:cls[p]))+(" | Echoes "+" ".join(f1(E["pos"]) for E in live) if "Maul" in n or n=="Fury" else ""))
