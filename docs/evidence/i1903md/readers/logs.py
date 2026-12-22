"""Deaths, resurrects, casts of the Den's ranked runs at keys 18-25. Writes logs.json (no names)"""
import sys,json; sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib"); import wcl
from pathlib import Path
w=wcl.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=300,offline=True)

runs=[]
for k in (25,24,23,22,21,20,19,18):
    try: r=wcl.dungeon_runs(w,12825,40 if k<24 else 12,max_pages=3,keystone=k)
    except wcl.WclError: continue
    print(k,len(r),file=sys.stderr); runs+=r
for c,f,k in (("Rq8vjW6TXLaMwYPA",1,24),("nMqTCFLx9XH31vG6",14,24)):
    if not any(a==c and b==f for a,b,_ in runs): runs.append((c,f,k))
json.dump(runs,open("runs.json","w"))
def ev(code,f,s,e,typ,extra=""):
    out=[];st=s
    while st is not None:
        q='{ reportData { report(code: "%s") { events(fightIDs: [%d], startTime: %s, endTime: %s, dataType: %s, limit: 10000%s) { data nextPageTimestamp } } } }'%(code,f,st,e,typ,extra)
        d=w.query(q)["reportData"]["report"]["events"]; out+=d["data"]; st=d["nextPageTimestamp"]
    return out
out=[]
for code,f,k in runs:
    try:
        d=w.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime kill friendlyPlayers keystoneTime dungeonPulls { startTime endTime } } masterData { actors { id type subType gameID petOwner } } playerDetails(fightIDs: [%d]) } } }'%(code,f,f))["reportData"]["report"]
        F=d["fights"][0]; s,e=F["startTime"],F["endTime"]
        pd=d["playerDetails"]["data"]["playerDetails"]; role={}; spec={}
        for r,ps in pd.items():
            for p in ps: role[p["id"]]=r; spec[p["id"]]=p["type"]+"-"+(p.get("specs") or [{}])[0].get("spec","?")
        res=ev(code,f,s,e,"All",', filterExpression: "type=\\"resurrect\\""'); de=ev(code,f,s,e,"Deaths")
        out.append(dict(code=code,fight=f,key=k,s=s,e=e,role=role,spec=spec,kst=F["keystoneTime"],res=[(x["timestamp"]-s,x.get("sourceID"),x.get("targetID"),x.get("abilityGameID")) for x in res],
            deaths=[(x["timestamp"]-s,x["targetID"],x.get("killingAbilityGameID")) for x in de if x["targetID"] in role]))
    except wcl.WclError as x: pass
json.dump(out,open("logs.json","w"))
