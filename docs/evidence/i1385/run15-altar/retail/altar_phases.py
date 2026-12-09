import sys, json, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
D=json.load(open("./targets.json"))
fights=json.load(open("./fights.json"))
res=[]
for (code,fid,s,e,size),r in zip(fights,D["rows"]):
    bounds=[s+int(t*1000) for _,t in r["phases"]]+[e]
    per=[]
    for i,(pid,_) in enumerate(r["phases"]):
        a,b=bounds[i],bounds[i+1]
        t=w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], viewBy: Target, startTime: %d, endTime: %d) } } }'%(code,fid,a,b))["reportData"]["report"]["table"]["data"]
        z=sum(x["total"] for x in t["entries"] if x.get("guid")==257911)
        m=sum(x["total"] for x in t["entries"] if x.get("guid")==259854)
        o=sum(x["total"] for x in t["entries"] if x.get("guid") not in (257911,259854))
        per.append(dict(phase=pid,secs=(b-a)/1000,zul=z,mal=m,other=o))
    res.append(dict(code=code,fid=fid,dur=(e-s)/1000,size=size,per=per))
json.dump(res,open("./phases.json","w"))
print("live",w.live)
for r in res:
    print(r["code"],r["fid"],round(r["dur"]),"|"," | ".join(f'P{p["phase"]} {p["secs"]:.0f}s Z{p["zul"]/1e6:.0f} M{p["mal"]/1e6:.0f} o{p["other"]/1e6:.1f}' for p in r["per"]))
for k in range(4):
    print("phase",k+1,"secs med",st.median(r["per"][k]["secs"] for r in res),"zul med",st.median(r["per"][k]["zul"] for r in res)/1e6,"mal med",st.median(r["per"][k]["mal"] for r in res)/1e6)
