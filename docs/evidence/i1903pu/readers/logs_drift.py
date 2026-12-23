"""logs_drift.py PICKLES: for each Frozen Tempest of the logged Sentinels, how long each player had Snowdrift 1235841 and
Frozen Tempest's outside aura 1297749, the outside ticks with and without a drift, the casts in and out of one, and when each
drift held its first player against the last hit on a Fractured Shivercore 244759."""
import sys,pickle,glob,os,statistics as st,math
from collections import defaultdict,Counter
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from logs_drift_lib import ivs,at
ov=lambda iv,a,b:sum(max(0,min(b,y)-max(a,x)) for x,y in iv)/1e3
T=Counter(); rows=[]; perlevel=defaultdict(Counter); shares=[]; out=Counter(); lead=[]; roles=defaultdict(list)
for f in sorted(glob.glob(sys.argv[1]+"/*.pkl")):
    D=pickle.load(open(f,"rb")); A=D["actors"]; end=D["pulls"][-1]["endTime"]; s=D["pulls"][0]["startTime"]
    P=D["players"]; dr={p:ivs(D["debuff"],1235841,p,end) for p in P}; os_={p:ivs(D["debuff"],1297749,p,end) for p in P}
    storms=[e["timestamp"] for e in D["boss"] if e["abilityGameID"]==1235656 and e["type"]=="cast"]
    core=defaultdict(list)
    for e in D["done"]:
        if A.get(e.get("targetID"),{}).get("gameID")==244759: core[e["targetID"],e.get("targetInstance",0)].append(e["timestamp"])
    died=sorted(max(v) for v in core.values())
    line=[]
    for t in storms:
        b=min(t+8000,end)
        if b-t<3000: continue
        L=(b-t)/1e3; n=0; ds=0; o=0
        for p in P:
            x=ov(dr[p],t,b); y=ov(os_[p],t,b); ds+=x; o+=y; n+=x>L/2
            T["player storms"]+=1; T["in a drift over half of it"]+=x>L/2; T["never in a drift"]+=x==0
            T["sec"]+=L; T["drift sec"]+=x; T["outside sec"]+=y; T["outside sec with drift"]+=sum(ov([(max(q[0],r[0]),min(q[1],r[1]))],t,b) for q in dr[p] for r in os_[p] if min(q[1],r[1])>max(q[0],r[0]))
            for e in D["taken"]:
                if e["targetID"]==p and e["abilityGameID"]==1297749 and t<=e["timestamp"]<=b+300: T["outside tick, drift" if at(dr[p],e["timestamp"]) else "outside tick, no drift"]+=1
            for e in D["cast"]:
                if e.get("sourceID")==p and e["type"]=="cast" and t<=e["timestamp"]<=b: T["cast, drift" if at(dr[p],e["timestamp"]) else "cast, no drift"]+=1
        after=[round((x-t)/1e3,1) for x in died if -14000<x-t<8000]
        line.append((round(ds/len(P)/L,2),n,round(o,1),after))
        perlevel[D["level"]//10][ "storms"]+=1; perlevel[D["level"]//10]["with 3+ players held"]+=n>=3
    # the cycle outside the storm: time in a drift
    for p in P:
        T["other sec"]+=(end-s)/1e3; T["other drift sec"]+=ov(dr[p],s,end)
        for q in dr[p]:
            if not any(t-4000<=q[1] and q[0]<=t+8300 for t in storms): T["stays outside a storm"]+=1; roles["stay s"].append((q[1]-q[0])/1e3)
    print(D["run"],"+%d"%D["level"],"storm: share of the party's time in a drift, players over half, outside aura s, last hits on cores from the storm's start",line)
print(dict(T)); print({k*10:dict(v) for k,v in perlevel.items()})
v=sorted(roles["stay s"]); print("stays outside a storm",len(v),"median",v and st.median(v),"over 5 s",sum(x>5 for x in v))
d,n=T["drift sec"],T["sec"]-T["drift sec"]
print(f"ticks a minute: in a drift {60*T['outside tick, drift']/d:.2f}, not {60*T['outside tick, no drift']/n:.2f}; casts a minute: in {60*T['cast, drift']/d:.1f}, not {60*T['cast, no drift']/n:.1f}")
