from lib import *
import csv,subprocess,json,math
q=subprocess.run(["/home/accoleon/wowmidnight/tools/observe/observe","i1903lr","db","--database","world","SELECT guid,id,position_x,position_y,position_z,MovementType,wander_distance,spawnDifficulties FROM creature WHERE map=2825"],capture_output=True,text=True).stdout.strip().split("\n")
SP=[l.split("\t") for l in q[1:]]
SP=[(int(g),int(e),float(x),float(y),float(z),int(m),float(w)) for g,e,x,y,z,m,w,d in SP if any(k in d.split(",") for k in("8","23"))]
pickle.dump(SP,open("work/sp.pkl","wb"))
W={241869,241872,241874,241876,241911,250478}
allu=C.defaultdict(list)
for n in N:
    D=raw(n); r=run(n); s0=D["s0"]; A=D["actors"]
    first={}
    for e in D["DamageTakenE"]:
        if "x" not in e or e.get("resourceActor")!=2: continue
        g=(A.get(e["targetID"]) or {}).get("gameID")
        if g not in W: continue
        k=(e["targetID"],e.get("targetInstance") or 0); t=(e["timestamp"]-s0)/1e3
        if k not in first: first[k]=(t,g,e["y"]/100,-e["x"]/100)
    for k,(t,g,x,y) in first.items(): allu[g].append((n,t,x,y,k))
    print("##",n)
    ev=sorted(first.values()); 
    grp=[]
    for e in ev:
        if grp and e[0]-grp[-1][-1][0]<12: grp[-1].append(e)
        else: grp.append([e])
    for G in grp: print("  %.0f-%.0f"%(G[0][0],G[-1][0])," ".join(f"{e[1]%1000}@{e[2]:.0f},{e[3]:.0f}" for e in G))
    print("  count",C.Counter(e[1] for e in ev))
print("spawns",C.Counter(s[1] for s in SP if s[1] in W))
for s in SP:
    if s[1] in W: print(s)
pickle.dump(dict(allu),open("work/allu.pkl","wb"))
