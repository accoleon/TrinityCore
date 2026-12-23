"""logs_geometry.py PICKLES: yards (Warcraft Logs' x and y are hundredths). The drift's size: how far a player stood from the dead
Fractured Shivercore with Snowdrift and without; how far the drift lies from the boss in the storm; how long each core lives; the
speed of a player that crosses a drift; the tank's share."""
import sys,pickle,glob,math,statistics as st
from collections import defaultdict,Counter
import os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from logs_drift_lib import ivs,at
IN=[];OUT=[];BD=[];BS=[];who=Counter();whon=Counter();single=0;mv=[];cd=[]
for f in sorted(glob.glob(sys.argv[1]+"/*.pkl")):
    D=pickle.load(open(f,"rb")); A=D["actors"]; end=D["pulls"][-1]["endTime"]
    P=D["players"]; dr={p:ivs(D["debuff"],1235841,p,end) for p in P}
    pos=defaultdict(list); core=defaultdict(list); boss=[]
    for k in("cast","done","taken"):
        for e in D[k]:
            if "x" not in e: continue
            a=e["sourceID"] if e.get("resourceActor")==1 else e.get("targetID")
            if a in dr: pos[a].append((e["timestamp"],e["x"]/100,e["y"]/100))
            elif A.get(a,{}).get("gameID")==244759: core[a,e.get("targetInstance",0)].append((e["timestamp"],e["x"]/100,e["y"]/100,e["hitPoints"]))
            elif A.get(a,{}).get("gameID")==244100: boss.append((e["timestamp"],e["x"]/100,e["y"]/100))
    for v in pos.values(): v.sort()
    boss.sort(); dead=[]
    for v in core.values():
        v.sort()
        if v[-1][3]==0 or True: dead.append(v[-1])
    storms=[e["timestamp"] for e in D["boss"] if e["abilityGameID"]==1235656 and e["type"]=="cast"]
    for t in storms:
        cs=[c for c in dead if t-70000<c[0]<t+8000 and not any(q+8000<t and c[0]<q+8000 for q in storms if q<t)]
        b=[x for x in boss if t<=x[0]<=t+8000]; b0=[x for x in boss if t-26000<=x[0]<=t-24000]
        if not b or not cs: continue
        bx=st.median(x[1] for x in b); by=st.median(x[2] for x in b)
        near=min(math.hypot(c[1]-bx,c[2]-by) for c in cs); BD.append(round(near,1))
        if b0: BS.append(round(math.hypot(b0[-1][1]-bx,b0[-1][2]-by),1))
        for p in P:
            whon[A[p]["subType"]]+=1; who[A[p]["subType"]]+=any(max(0,min(y,t+8000)-max(x,t))>4000 for x,y in dr[p])
            for u,x,y in pos[p]:
                if t+500<=u<=t+7800:
                    d=min(math.hypot(c[1]-x,c[2]-y) for c in cs if c[0]<u) if any(c[0]<u for c in cs) else None
                    if d is None: continue
                    (IN if at(dr[p],u) else OUT).append(d); 
                    if at(dr[p],u): cd.append(math.hypot(x-bx,y-by))
q=lambda v,p:round(sorted(v)[int(p*(len(v)-1))],1)
print("with the drift: distance to the nearest dead core p10 p50 p90 p95 p99",[q(IN,p) for p in(.1,.5,.9,.95,.99)],len(IN))
print("without it: p1 p5 p10 p50",[q(OUT,p) for p in(.01,.05,.1,.5)],len(OUT))
h=Counter(int(d) for d in IN); g=Counter(int(d) for d in OUT)
print("by yard with/without",[(k,h[k],g[k]) for k in range(16)])
print("nearest dead core to the boss in the storm",sorted(BD),"median",st.median(BD))
print("boss moved in the 25 s before the storm",sorted(BS))
print("held player to the boss p10 p50 p90 p99",[q(cd,p) for p in(.1,.5,.9,.99)])
print("held over half the storm",{k:f"{who[k]}/{whon[k]}" for k in whon})
