"""ward.py LOGDIR: Rumbling Ward 1296518 in the seven logs: the damage each shield absorbed until it broke over the Terra Rumbler's maximum health, and how long it held."""
import sys,glob,pickle,statistics as S,collections as C
al=[];du=[];un=0
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); A=D["actors"]; k=lambda e:(e["targetID"],e.get("targetInstance") or 0); on={}; w=[]; mx={}
    for e in sorted(D["BuffsE"],key=lambda e:e["timestamp"]):
        if e["abilityGameID"]!=1296518: continue
        if e["type"]=="applybuff": on[k(e)]=e["timestamp"]
        elif e["type"]=="removebuff" and k(e) in on: w.append((k(e),on.pop(k(e)),e["timestamp"]))
    d=C.defaultdict(list)
    for e in D["DamageTakenE"]:
        if (A.get(e["targetID"]) or {}).get("gameID")==241911: d[k(e)].append(e); mx[k(e)]=max(mx.get(k(e),0),e.get("maxHitPoints") or 0) if e.get("resourceActor")==2 else mx.get(k(e),0)
    r=[]
    for u,a,b in w:
        s=sum(e.get("absorbed") or 0 for e in d[u] if a-5<=e["timestamp"]<=b+5); m=mx.get(u) or 0; du.append((b-a)/1e3)
        if m and any(not e.get("absorbed") and e.get("amount") and b<e["timestamp"]<b+800 for e in d[u]): r.append(s/m)
    al+=r; print(D["name"],"wards",len(w),"absorbed / max health",[round(x,2) for x in sorted(r)][:24],"max health M",sorted({round(v/1e6,1) for v in mx.values()}))
if al: print("all: median %.3f of %d broken; held s median %.1f"%(S.median(al),len(al),S.median(du)))
