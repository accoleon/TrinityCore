import sys,pickle; sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib")
from pathlib import Path
import wcl as L
class W(L.GuardedWcl):
    error=RuntimeError; budget_error=RuntimeError
    def pace(self): return 1.5
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=60,wait=True,log=lambda m:print(m,flush=True))
def rep(q): return w.query(q)["reportData"]["report"]
c="nMqTCFLx9XH31vG6"
D=pickle.load(open("work/logs/home/accoleon/wowmidnight-runtime/evidence/i1903la/work/Blood.pkl","rb"))
out={}
for dt in("Casts","Buffs","Debuffs"):
    ev=[];st=D["s0"]
    while st:
        e=rep('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [14], startTime: %d, endTime: %d, limit: 10000, hostilityType: %s, includeResources: true) { data nextPageTimestamp } } } }'%(c,dt,st,D["s1"],"Friendlies" if dt!="Debuffs" else "Enemies"))["events"]
        ev+=e["data"]; st=e.get("nextPageTimestamp")
    out[dt]=ev
pickle.dump(out,open("work/bloodpl.pkl","wb")); print({k:len(v) for k,v in out.items()},w.points_line())
