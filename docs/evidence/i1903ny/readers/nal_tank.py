"""Nalorakk's and his tank's median place by health band in the logs, world coordinates (x = log y, y = -log x), sampled each second out of the cast windows' positions."""
from logs import *
import statistics as st, bisect
TANKS={("DeathKnight","Blood"),("Monk","Brewmaster"),("Druid","Guardian"),("Paladin","Protection"),("Warrior","Protection"),("DemonHunter","Vengeance")}
B=[(100,90),(90,78),(78,62),(62,45),(45,25),(25,0)]
for r,k,f in runs({r for r,k in RUNS.items() if k>=22}):
    ac,_=f.master(); pos=f.positions(); ids={str(i) for i,a in ac.items() if a.get("gameID")==246404}
    for p in pulls(f,"Nalorakk"):
        lo,hi=p["fight_start_s"],p["fight_end_s"]
        boss=sorted(x for kk,v in pos.items() if kk.split('.')[0] in ids for x in v if lo<=x[0]<=hi)
        hits={}
        for e in f.events("DamageTaken","Friendlies",lo,hi):
            if str(e.get("sourceID")) in ids and e["abilityGameID"]==1: hits[e["targetID"]]=hits.get(e["targetID"],0)+1
        if not hits or not boss: print(r,"no data"); continue
        t=str(max(hits,key=hits.get)); T=sorted(x for kk,v in pos.items() if kk.split('.')[0]==t for x in v if lo<=x[0]<=hi); tt=[x[0] for x in T]
        o=[]
        for a,b in B:
            s=[]
            for x in boss:
                h=100*x[4]/x[5]
                if b<=h<a+0.01:
                    j=bisect.bisect(tt,x[0]); q=T[min(j,len(T)-1)]
                    if abs(q[0]-x[0])<1: s.append((x[2],-x[1],q[2],-q[1]))
            if s: m=[st.median(z) for z in zip(*s)]; o.append(f"{a}-{b}: boss ({m[0]:.0f},{m[1]:.0f}) tank ({m[2]:.0f},{m[3]:.0f})")
        print(f"{r} +{k} | "+" | ".join(o))
