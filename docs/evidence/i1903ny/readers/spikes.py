"""Bonespiked 1235405 in the logs: runs of ticks (0.5 s apart) per player: start after the last Bonespike Slam's end and Hearty Bellow's end, length, place."""
from logs import *
import statistics as st
allrun=[]
for r,k,f in runs():
    ac,_=f.master(); pl=f.players()
    for p in pulls(f,"The Hoardmonger"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        sl=[f.fs(e["timestamp"]) for e in f.events("Casts","Enemies",lo,hi) if e["abilityGameID"]==1235129 and e["type"]=="cast"]
        be=[f.fs(e["timestamp"]) for e in f.events("Casts","Enemies",lo,hi) if e["abilityGameID"] in(1235125,1234681) and e["type"]=="cast"]
        T={}
        for e in f.events("DamageTaken","Friendlies",lo,hi):
            if e["abilityGameID"]==1235405 and e["targetID"] in pl: T.setdefault(e["targetID"],[]).append((f.fs(e["timestamp"]),e.get("x"),e.get("y")))
        out=[]
        for a,v in T.items():
            run=[v[0]]
            for q in v[1:]+[(1e9,0,0)]:
                if q[0]-run[-1][0]>0.75:
                    s=run[0][0]; ps=max([x for x in sl if x<=s],default=None); pb=max([x for x in be if x<=s],default=-99)
                    out.append((s,pl[a]["spec"].split("-")[1][:6],len(run),s-ps if ps else -1,s-pb)); run=[]
                run.append(q)
        out.sort(); allrun+=[(r,)+o for o in out]
        print(r,k,f"{len(out)} runs, {sum(o[2] for o in out)} ticks:"," ".join(f"{o[1]}x{o[2]}@{o[3]:.0f}/{o[4]:.1f}" for o in out[:26]))
print("last start after slam",sorted(round(o[4],1) for o in allrun)[-15:])
print("run length", {n:sum(o[3]==n for o in allrun) for n in range(1,12)})
