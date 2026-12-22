# Displacement from the place at the Onslaught's last hit, by time after it, radial away from Nalorakk and total; stored kills and our pulls
import json,glob,math,statistics as S,collections as C,sys
B=C.defaultdict(list); R=C.defaultdict(list)
for f in sorted(glob.glob("/home/accoleon/wowmidnight-runtime/evidence/i1903jc/work/ref/*.json")):
    d=json.load(open(f))
    if d["key"]<14: continue
    sp={s["actor_id"]:s for s in d["specs"]}; pos={}
    for e in d["taken"]+d["pcast"]+d["heal"]:
        a=e.get("targetID") if e.get("resourceActor")==2 else e.get("sourceID")
        if a in sp and e.get("x") is not None: pos.setdefault(a,[]).append((e["timestamp"],e["x"]/100,e["y"]/100))
    bp=sorted((e["timestamp"],e["x"]/100,e["y"]/100) for e in d["boss"]+d["bossf"] if e.get("x") is not None and e.get("resourceActor")==1)
    hits={}
    for e in d["taken"]:
        if e.get("abilityGameID")==1297793 and e.get("targetID") in sp and e.get("resourceActor")==2: hits.setdefault(e["targetID"],[]).append(e)
    for a,h in hits.items():
        h.sort(key=lambda e:e["timestamp"])
        for i,e in enumerate(h):
            if i+1<len(h) and h[i+1]["timestamp"]-e["timestamp"]<3000: continue
            x,y=e["x"]/100,e["y"]/100; b=[q for q in bp if abs(q[0]-e["timestamp"])<8000]
            for t,px,py in pos[a]:
                dt=t-e["timestamp"]
                if 0<dt<=4000:
                    k=int(dt//250)*250; B[k].append(math.dist((px,py),(x,y)))
                    if b:
                        q=min(b,key=lambda q:abs(q[0]-e["timestamp"])); r=math.dist((x,y),q[1:]) or 1
                        R[k].append(((px-x)*(x-q[1])+(py-y)*(y-q[2]))/r)
for k in sorted(B): print(k,"n",len(B[k]),"total med %.1f p90 %.1f"%(S.median(B[k]),sorted(B[k])[int(.9*len(B[k]))]),"away from him med %s"%(R[k] and round(S.median(R[k]),1)))
