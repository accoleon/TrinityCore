"""fetch.py OUTDIR: the enemy side of the seven logged +24 runs through the project's Warcraft Logs cache, one pickle a run.
Events with resources (positions): enemy casts, damage taken by players, damage done to enemies, debuffs on players, buffs on enemies, interrupts, deaths."""
import sys,pickle,time
from pathlib import Path
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib")
import wcl as L
class W(L.GuardedWcl):
    error=RuntimeError; budget_error=RuntimeError
    def pace(self): return 1.5
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=60,wait=True,log=lambda m:print(m,flush=True))
RUN=[("Rq8vjW6TXLaMwYPA",1,"BrM-1"),("36Q9x2WAbDnG4rBv",28,"BrM-2"),("1gtpwxF3DGCTaXhP",10,"Gua-1"),("87RHznXKB94bpfDg",57,"Gua-2"),("CX2H3BzaRfc6gykG",6,"Gua-3"),("GLnc8tjfHygRvNd4",13,"Gua-4"),("nMqTCFLx9XH31vG6",14,"Blood")]
KIND=[("Casts","Enemies"),("DamageTaken","Friendlies"),("DamageTaken","Enemies"),("Debuffs","Friendlies"),("Buffs","Enemies"),("Interrupts","Friendlies"),("Deaths","Enemies"),("Deaths","Friendlies"),("Healing","Enemies")]
def rep(q): return w.query(q)["reportData"]["report"]
out=Path(sys.argv[1])
for code,fid,name in RUN:
    if (out/f"{name}.pkl").exists(): continue
    h=rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers keystoneLevel } masterData { actors { id gameID name type subType petOwner } abilities { gameID name } } } } }'%(code,fid))
    f=h["fights"][0]; D=dict(name=name,s0=f["startTime"],s1=f["endTime"],players=set(f["friendlyPlayers"]),actors={a["id"]:a for a in h["masterData"]["actors"]},abil={a["gameID"]:a["name"] for a in h["masterData"]["abilities"]})
    for dt,host in KIND:
        ev=[];st=f["startTime"]
        while st:
            e=rep('{ reportData { report(code: "%s") { events(dataType: %s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, hostilityType: %s, includeResources: true) { data nextPageTimestamp } } } }'%(code,dt,fid,st,f["endTime"],host))["events"]
            ev+=e["data"]; st=e.get("nextPageTimestamp")
        D[dt+host[0]]=ev
    pickle.dump(D,open(out/f"{name}.pkl","wb")); print(name,(f["endTime"]-f["startTime"])/1e3,{k:len(v) for k,v in D.items() if isinstance(v,list)},w.points_line(),flush=True)
