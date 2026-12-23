"""logs_edges.py PICKLES: the drift's edge and the eye's edge by quarter yards, what the storm does to a held and a free player, when
players enter the drift, and what a drift does outside a storm."""
import sys,os,pickle,glob,math,statistics as st,bisect
from collections import defaultdict,Counter
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from logs_drift_lib import ivs,at
E=Counter();Y=Counter();R=defaultdict(list);ent=[];S=[];pre=Counter()
for f in sorted(glob.glob(sys.argv[1]+"/*.pkl")):
    D=pickle.load(open(f,"rb")); A=D["actors"]; end=D["pulls"][-1]["endTime"]; P=D["players"]
    dr={p:ivs(D["debuff"],1235841,p,end) for p in P}; ou={p:ivs(D["debuff"],1297749,p,end) for p in P}
    pos=defaultdict(list); core=defaultdict(list); boss=[]
    for k in("cast","done","taken"):
        for e in D[k]:
            if "x" not in e: continue
            a=e["sourceID"] if e.get("resourceActor")==1 else e.get("targetID"); v=(e["timestamp"],e["x"]/100,e["y"]/100)
            if a in dr: pos[a].append(v)
            elif A.get(a,{}).get("gameID")==244759: core[a,e.get("targetInstance",0)].append(v)
            elif A.get(a,{}).get("gameID")==244100: boss.append(v)
    dead=[max(v) for v in core.values()]
    storms=[e["timestamp"] for e in D["boss"] if e["abilityGameID"]==1235656 and e["type"]=="cast"]
    for p in P: pos[p]=sorted(set(pos[p]))
    alive=lambda u:[c for c in dead if c[0]+300<u and not any(c[0]<q+8000<u for q in storms)]
    for t in storms:
        b=[x for x in boss if t<=x[0]<=t+8000]
        if not b: continue
        bx=st.median(x[1] for x in b); by=st.median(x[2] for x in b)
        for p in P:
            L=[z for z in pos[p] if t+400<=z[0]<=t+7900]
            for (u,x,y),(u2,x2,y2) in zip(L,L[1:]):
                d1,d2=math.hypot(x-bx,y-by),math.hypot(x2-bx,y2-by)
                if 150<u2-u<1500: R[at(dr[p],u) and at(dr[p],u2), "held"].append((d2-d1)/(u2-u)*1e3)
            for u,x,y in L:
                Y[int(4*math.hypot(x-bx,y-by))/4,at(ou[p],u)]+=1
        ent+=[round((q[0]-t)/1e3,1) for p in P for q in dr[p] if t-4500<q[0]<t+8000]
    for p in P:
        for u,x,y in pos[p]:
            c=alive(u)
            if c: E[int(4*min(math.hypot(q[1]-x,q[2]-y) for q in c))/4,at(dr[p],u)]+=1
        for q in dr[p]:
            if any(t-4000<=q[1] and q[0]<=t+8300 for t in storms): continue
            n=sum(1 for e in D["cast"] if e.get("sourceID")==p and e["type"]=="cast" and q[0]<=e["timestamp"]<=q[1]); S.append(((q[1]-q[0])/1e3,n))
    # between a core's death and the next storm's cast: is the player in a drift
    for c in dead:
        nx=[t-4000 for t in storms if t-4000>c[0]]
        if nx and nx[0]-c[0]<40000:
            for p in P: pre["s"]+=(nx[0]-c[0])/1e3; pre["drift s"]+=sum(max(0,min(y,nx[0])-max(x,c[0])) for x,y in dr[p])/1e3
print("drift edge: yd, rows held, rows free"); print([(k/4,E[k/4,True],E[k/4,False]) for k in range(8,28)])
print("eye edge: yd from the boss, rows with the outside aura, without"); print([(k/4,Y[k/4,True],Y[k/4,False]) for k in range(28,56)])
for k,v in R.items(): v.sort(); print("in a drift" if k[0] else "free","yd a second away from the boss: median %.2f, mean %.2f, share over 1: %.2f, n %d"%(st.median(v),st.mean(v),sum(x>1 for x in v)/len(v),len(v)))
ent.sort(); print("entered, s from the storm's start: p10 p25 p50 p75 p90",[ent[int(p*(len(ent)-1))] for p in(.1,.25,.5,.75,.9)],"n",len(ent),"during the cast",sum(-4<=x<0 for x in ent))
print("outside a storm: stays",len(S),"under 2 s",sum(a<2 for a,_ in S),"2-5",sum(2<=a<5 for a,_ in S),"over 5",sum(a>=5 for a,_ in S),"seconds",round(sum(a for a,_ in S)),"of it over 5 s",round(sum(a for a,_ in S if a>=5)),"casts a minute in the stays over 2 s %.1f"%(60*sum(n for a,n in S if a>=2)/max(1,sum(a for a,_ in S if a>=2))))
print("from a core's death to the next storm's cast: player seconds",round(pre["s"]),"in a drift",round(pre["drift s"]))
