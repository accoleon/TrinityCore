"""drops.py KEYMIN KEYMAX: the references' mark drops: walk from the Maul's start to the drop, distance from Nalorakk then, from the tank at the next Fury, from the nearest living Echo; by role."""
import sys,glob,math,statistics as st,collections as C
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903jc/tree/docs/evidence/i1903dw/scripts")
from echo import load
q=lambda v:[round(x,1) for x in (min(v),*st.quantiles(v,n=4),max(v))]+[len(v)]
A=C.defaultdict(list)
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    if not int(sys.argv[1])<=d["key"]<=int(sys.argv[2]): continue
    t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)
    n=C.Counter(e["targetID"] for e in d["taken"] if e.get("abilityGameID")==1297797); tank=n.most_common(1)[0][0]
    cls={a["id"]:a["subType"] for a in d["actors"] if a["type"]=="Player"}
    h=C.Counter()
    for e in d["heal"]: h[e.get("sourceID")]+=e.get("amount",0)
    healer=max((p for p in P),key=lambda p:h[p])
    B=[(e["timestamp"],(e["x"]/100,e["y"]/100)) for e in ev if e.get("x") and e.get("resourceActor")==1 and e.get("abilityGameID")in(1242860,1297792,1297797,1243569) and e["type"]in("cast","begincast")]
    E=[v for v in echoes.values() if v["pos"]]
    for v in E:
        r="healer" if v["bearer"]==healer else "dealer"
        a=at(v["bearer"],v["t"]-3600)
        if a: A["walk "+r].append(math.dist(a,v["pos"]))
        b=min(B,key=lambda x:abs(x[0]-v["t"]+3600))[1]; A["from Nalorakk "+r].append(math.dist(b,v["pos"]))
        nf=[x for x in fur if x[0]>v["t"]]
        for k,x in enumerate(nf[:2]):
            tp=at(tank,x[0])
            if tp: A[f"from tank at its Fury {k+1}"].append(math.dist(tp,v["pos"]))
        o=[math.dist(v["pos"],u["pos"]) for u in E if u is not v and u["t"]<=v["t"]+1500 and v["t"]<u["end"]+15000]
        if o: A["nearest Echo "+r].append(min(o))
        m=[math.dist(at(p,v["t"]),v["pos"]) for p in P if p!=v["bearer"] and at(p,v["t"])]
        if m: A["nearest member "+r].append(min(m))
for k in sorted(A): print(f"{k:28} min/q1/med/q3/max n",q(A[k]))
