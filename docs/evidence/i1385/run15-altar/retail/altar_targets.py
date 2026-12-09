import sys, json, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
fights=json.load(open("./fights.json"))
rows=[]
phnames=None
for code,fid,s,e,size in fights:
    r=w.query('{ reportData { report(code: "%s") { phases { encounterID phases { id name isIntermission } } fights(fightIDs: [%d]) { id startTime endTime phaseTransitions { id startTime } } } } }'%(code,fid))["reportData"]["report"]
    if phnames is None:
        for p in r["phases"] or []:
            if p["encounterID"]==3429: phnames={x["id"]:x["name"] for x in p["phases"]}
    f=r["fights"][0]
    pt=[(x["id"],(x["startTime"]-f["startTime"])/1000) for x in f["phaseTransitions"] or []]
    t=w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], viewBy: Target) } } }'%(code,fid))["reportData"]["report"]["table"]["data"]
    tg={}
    for en in t["entries"]:
        tg[f'{en["name"]}:{en.get("guid")}']=en["total"]
    rows.append(dict(code=code,fid=fid,dur=(e-s)/1000,size=size,phases=pt,targets=tg))
json.dump(dict(phnames=phnames,rows=rows),open("./targets.json","w"))
print("phases",phnames,"live",w.live)
tot={}
for r in rows:
    all_=sum(r["targets"].values())
    print(r["code"],r["fid"],round(r["dur"],1),r["size"],[(p,round(t)) for p,t in r["phases"]], round(all_/1e6,1), {k:round(v/1e6,1) for k,v in sorted(r["targets"].items(),key=lambda x:-x[1])[:6]})
