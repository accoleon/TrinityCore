"""Each log at the two Glacial Revenants 12195069/070: every cast of Shroud of Concealment 114018, the pair's fight, and where the members stand from the snow field to the ridge.
usage: shroud.py [RUN ...]"""
import sys,math
from logs import *
for run in sys.argv[1:] or RUNS:
    L=Log(run); ref=L.ref
    casts=[e for e in ref.events("Casts") if e.get("abilityGameID")==114018]

    times=sorted({round(ref.fs(e["timestamp"]),1) for e in casts})
    pair={s:(round(L.spawn[s].t),round(L.spawn[s].last)) for s in (12195069,12195070) if s in L.spawn}
    near={s:(round(L.spawn[s].t),round(L.spawn[s].last)) for s in (12195062,12195063,12195064,12195065,12195071,12195072,12195077,12195078) if s in L.spawn}
    print(f"\n=== {run} Shroud casts at {times}; pair fought {pair or 'never'}; beside {near}")
    end=max(v.t for v in L.spawn.values()); rows=[]
    for t in range(600,1000,2):
        tk=L.at(L.tank,t)
        if not tk or not(-5545<tk[1]<-5270 and 4430<tk[0]<4570): continue
        rows.append(f"{t} "+" | ".join("-" if not (p:=L.at(a,t)) else f"{p[0]:.0f},{p[1]:.0f}({seg(p,PAIR):.0f})" for a in L.members))
    print("   "+" | ".join(L.spec[a].split('-')[1][:9] for a in L.members)+"  (yards to the pair's walk)"); print("\n".join(rows))
