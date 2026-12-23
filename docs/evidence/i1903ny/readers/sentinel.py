"""Sentinel of Winter in the logs: the boss's casts, each Fractured Shivercore (landing, Winter's Shroud begins and outcomes, death, health), Snowdrift and Rimeshatter."""
from logs import *
from collections import defaultdict
N={1235548:"Torm",1235623:"Squall",1235783:"Spike",1235656:"Temp"}
tot=defaultdict(list)
for r,k,f in runs():
    ac,_=f.master()
    eid={i:a.get("gameID") for i,a in ac.items()}
    for p in pulls(f,"Sentinel of Winter"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        U=defaultdict(lambda:dict(beg=[],cast=[],first=None,last=None,mh=0)); boss=[]
        for e in f.events("Casts","Enemies",lo-1,hi):
            t=f.fs(e["timestamp"])-lo; g=eid.get(e.get("sourceID"))
            if g==244100 and e["abilityGameID"] in N and e["type"]=="begincast": boss.append(f"{N[e['abilityGameID']]} {t:.1f}")
            if g==244759 and e["abilityGameID"]==1235829: U[e["sourceID"],e.get("sourceInstance",0)]["beg" if e["type"]=="begincast" else "cast"].append(t)
        for e in f.events("DamageTaken","Enemies",lo-1,hi):
            if eid.get(e.get("targetID"))==244759:
                u=U[e["targetID"],e.get("targetInstance",0)]; t=f.fs(e["timestamp"])-lo
                u["first"]=t if u["first"] is None else u["first"]; u["last"]=t; u["mh"]=max(u["mh"],e.get("maxHitPoints") or 0)
        kicks=defaultdict(list)
        nb=sum(len(u["beg"]) for u in U.values())
        life=[u["last"]-(min(u["beg"] or [u["first"]])) for u in U.values() if u["last"]]
        gaps=[b-a for u in U.values() for a,b in zip(u["beg"],u["beg"][1:])]
        print(f"{r} +{k} {hi-lo:.0f}s cores {len(U)} shrouds begun {nb} landed {sum(len(u['cast']) for u in U.values())} = {nb/max(1,len(U)):.1f} a core; health {max((u['mh'] for u in U.values()),default=0)}; life from first shroud med {mc.med(life):.1f}; gaps {[round(g,1) for g in sorted(gaps)][:24]}")
        print("   ",boss[:12])
        for key,u in sorted(U.items(),key=lambda x:x[1]['first'] or 0)[:4]: print("     core",key,"first hit",round(u["first"] or -1,1),"begins",[round(x,1) for x in u["beg"]],"last hit",round(u["last"] or -1,1))
