"""Nalorakk in the logs: every cast's begin from the pull; the next cycle's Echoing Maul after each Fury; his energy at it."""
from logs import *
N={1242860:"Maul",1297792:"Ons",1297797:"Slam",1243002:"FuryAura",1243011:"Fury"}
import sys
for r,k,f in runs():
    ac,_=f.master()
    ids={i for i,a in ac.items() if a.get("gameID")==246404}
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        mh=max((x[5] for i in ids for kk,v in f.positions().items() if kk.split('.')[0]==str(i) for x in v),default=0)
        out=[]
        for e in f.events("Casts","Enemies",lo-1,hi):
            if e.get("sourceID") in ids and e["abilityGameID"] in N and (e["type"]=="begincast" or e["abilityGameID"] in(1243002,1243011)): out.append(f"{N[e['abilityGameID']]} {f.fs(e['timestamp'])-lo:.1f}")
        print(r,f"+{k} {hi-lo:.0f}s maxhp {mh}:"," ".join(out[:19]))
