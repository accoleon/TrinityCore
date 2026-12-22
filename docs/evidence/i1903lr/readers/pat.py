# every unit's first positions in the seven logs (any event with its own position): frigid stretch, the Avatar's route
from lib import *
for n in N:
    D=raw(n); s0=D["s0"]; A=D["actors"]
    P_=C.defaultdict(list)
    for key in ("DamageTakenE","CastsE","BuffsE","HealingE"):
        for e in D.get(key,[]):
            ra=e.get("resourceActor"); i,ins=(e.get("targetID"),e.get("targetInstance") or 0) if ra==2 else (e.get("sourceID"),e.get("sourceInstance") or 0)
            g=(A.get(i) or {}).get("gameID")
            if g in(241876,241869) and "x" in e: P_[(g,i,ins)].append(((e["timestamp"]-s0)/1e3,e["y"]/100,-e["x"]/100))
    for k,v in sorted(P_.items()): v.sort(); print(n,k," ".join("%.0f:(%.0f,%.0f)"%p for p in v[:3]))
