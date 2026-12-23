"""logs_trash_drift.py: the Glacial Revenant's Snowdrift (areatrigger 40505, aura 1266193) in the stored +18 to +25 logs: its edge round
the dead Revenant 241876, how long it lasts, and how long players stay in one."""
import sys,math,os,bisect
from collections import defaultdict,Counter
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../i1903ny/readers"))
from logs import *
E=Counter();S=[];life=[];err=Counter()
for r,k,f in runs():
    try:
        ac,_=f.master(); eid={i:a.get("gameID") for i,a in ac.items()}; lo,hi=0,1e9
        deb=[e for e in f.events("Debuffs","Friendlies") if e["abilityGameID"]==1266193]
        dead=defaultdict(tuple); pos=defaultdict(list)
        for kind,host in(("DamageTaken","Enemies"),("DamageTaken","Friendlies"),("Casts","Friendlies")):
            for e in f.events(kind,host):
                if "x" not in e: continue
                a=e["sourceID"] if e.get("resourceActor")==1 else e.get("targetID"); v=(e["timestamp"],e["x"]/100,e["y"]/100)
                if eid.get(a)==241876: dead[a,e.get("targetInstance",0)]=max(dead[a,e.get("targetInstance",0)],v)
                elif ac.get(a,{}).get("type")=="Player": pos[a].append(v)
    except Exception as x: err[type(x).__name__+str(x)[:80]]+=1; continue
    iv=defaultdict(list); on={}
    for e in deb:
        p=e["targetID"]
        if e["type"]=="applydebuff": on.setdefault(p,e["timestamp"])
        elif e["type"]=="removedebuff" and p in on: iv[p].append((on.pop(p),e["timestamp"]))
    D=list(dead.values())
    for p,L in iv.items():
        S+=[(b-a)/1e3 for a,b in L]
        life+=[round((b-max(c[0] for c in D if c[0]<b))/1e3,1) for a,b in L if any(c[0]<b for c in D)]
    for p,L in pos.items():
        for u,x,y in L:
            c=[q for q in D if q[0]+300<u<q[0]+19000]
            if c: E[int(4*min(math.hypot(q[1]-x,q[2]-y) for q in c))/4,any(a+100<=u<=b-100 for a,b in iv[p])]+=1
print("logs skipped",dict(err)); print("edge: yd, rows held, free",[(q/4,E[q/4,True],E[q/4,False]) for q in range(4,30)])
S.sort(); print("stays",len(S),"under 2 s",sum(s<2 for s in S),"2-5",sum(2<=s<5 for s in S),"over 5",sum(s>=5 for s in S),"median",S and S[len(S)//2])
life.sort(); print("last moments of an aura after the last Revenant death: longest",life[-8:])
