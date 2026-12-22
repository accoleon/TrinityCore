import json,sys,pickle
from pathlib import Path
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib")
import wcl as wl
C,F="Rq8vjW6TXLaMwYPA",1
class W(wl.GuardedWcl):
    error=RuntimeError; budget_error=RuntimeError
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=40,wait=False,log=lambda m:print(m,file=sys.stderr))
def rep(q): return w.query(q)["reportData"]["report"]
f=rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }'%(C,F))["fights"][0]
A={a["id"]:a for a in rep('{ reportData { report(code: "%s") { masterData { actors { id gameID name type subType petOwner } } } } }'%C)["masterData"]["actors"]}
try: AB={a["gameID"]:a["name"] for a in rep('{ reportData { report(code: "%s") { masterData { abilities { gameID name } } } } }'%C)["masterData"]["abilities"]}
except Exception as e: print("noab",e); AB={}
def paged(dt,extra):
    o,s=[],f["startTime"]
    while s and s<f["startTime"]+90000:
        e=rep('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000%s) { data nextPageTimestamp } } } }'%(C,dt,F,s,f["endTime"],extra))["events"]
        o+=e["data"]; s=e.get("nextPageTimestamp")
    return o
R={}
for dt,h,r in (("DamageDone","Friendlies",1),("DamageDone","Enemies",1),("Casts","Enemies",1),("Casts","Friendlies",1),("Healing","Friendlies",1),("DamageTaken","Friendlies",1),("Buffs","Friendlies",0),("Debuffs","Friendlies",0),("CombatantInfo",None,0)):
    x=(", hostilityType: %s"%h if h else "")+(", includeResources: true" if r else "")
    try: R[dt+"/"+str(h)]=[dict(e,t=(e["timestamp"]-f["startTime"])/1000) for e in paged(dt,x)]
    except Exception as ex: print(dt,h,"ERR",str(ex)[:200])
pickle.dump(dict(R=R,A=A,AB=AB,f=f),open("/tmp/hn/ref.pkl","wb"))
print({k:(len(v),v[-1]["t"] if v else None) for k,v in R.items()}, f, len(AB))
print([(i,a["name"][:2],a["subType"]) for i,a in A.items() if a["type"]=="Player"])
