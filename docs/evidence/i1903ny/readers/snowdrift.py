"""Snowdrift in the logs: the Sentinel's casts of it, seconds from the pull."""
from logs import *
for r,k,f in runs():
    ac,_=f.master(); ids={i for i,a in ac.items() if a.get("gameID")==244100}
    names={}
    for p in pulls(f,"Sentinel of Winter"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]; o={}
        for e in f.events("Casts","Enemies",lo-1,hi):
            if e.get("sourceID") in ids and e["type"]=="cast": o.setdefault(e["abilityGameID"],[]).append(round(f.fs(e["timestamp"])-lo,1))
        print(r,f"+{k}",{a:v[:6] for a,v in o.items() if a!=1})
