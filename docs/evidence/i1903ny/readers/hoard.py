"""The Hoardmonger in the logs: every cast with the time from the pull and the boss's health; when 90, 70 and 40 percent were crossed."""
from logs import *
N={1234681:"Rav",1235125:"HEARTY",1234021:"EARTH",1235129:"BONE",1235072:"rmMeat",1235075:"rmBone",1235076:"rmMush",1234233:"Spoil"}
for r,k,f in runs():
    ac,_=f.master()
    for p in pulls(f,"The Hoardmonger"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        ids={i for i,a in ac.items() if a.get("gameID")==241812}
        hp=sorted((x[0]-lo,100*x[4]/x[5]) for i in ids for kk,v in f.positions().items() if kk.split(".")[0]==str(i) for x in v if x[5] and lo-5<=x[0]<=hi)
        def at(t):
            c=[h for tt,h in hp if tt<=t]; return c[-1] if c else 100
        cross=[next((round(t,1) for t,h in hp if h<=th),None) for th in (90,70,40)]
        out=[]
        seen={}
        for e in f.events("Casts","Enemies",lo-2,hi):
            if e.get("sourceID") in ids and e["abilityGameID"] in N:
                t=f.fs(e["timestamp"])-lo; s=e["abilityGameID"]
                if e["type"]=="begincast" or s==1234233: out.append(f"{N[s]} {t:.1f}({at(t):.0f})")
        print(f"{r} +{k} kill {hi-lo:.0f}s hp n{len(hp)} maxhp {max((x[5] for i in ids for kk,v in f.positions().items() if kk.split('.')[0]==str(i) for x in v),default=0)} crossed {cross}: "+" ".join(out[:17]))
