"""logs_fetch.py OUTDIR: The Sentinel of Winter in every logged Den of Nalorakk reference, one pickle a run, through the project's
Warcraft Logs cache: boss casts, debuffs and damage taken of the players, their own casts and damage (positions)."""
import sys,pickle,json,glob
from pathlib import Path
ROOT="/home/accoleon/wowmidnight"
sys.path.insert(0,ROOT+"/tools/lib")
import wcl as L
class W(L.GuardedWcl):
    def pace(self): return 0.7
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=100,wait=False)
def rep(q): return w.query(q)["reportData"]["report"]
out=Path(sys.argv[1]); out.mkdir(exist_ok=True)
for path in sorted(glob.glob(ROOT+"/docs/reference/mplus/den-of-nalorakk/*.json")):
    j=json.load(open(path)); k=j["wcl"]
    if k.get("status")!="matched" or (out/f"{j['run_id']}.pkl").exists(): continue
    code,fid=k["report"],k["fight"]
    h=rep('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime friendlyPlayers dungeonPulls { name startTime endTime } } masterData { actors { id gameID name type subType petOwner } } } } }'%(code,fid))
    f=h["fights"][0]
    ps=[p for p in f["dungeonPulls"] or [] if "Sentinel of Winter" in p["name"]]
    if not ps: print(j["run_id"],"no Sentinel pull"); continue
    D=dict(run=j["run_id"],level=j["mythic_level"],players=f["friendlyPlayers"],actors={a["id"]:a for a in h["masterData"]["actors"]},pulls=ps,fight0=f["startTime"])
    for a in D["actors"].values():
        if a["type"]=="Player": a["name"]=a["subType"]
    for name,args in dict(boss='dataType: Casts, hostilityType: Enemies',debuff='dataType: Debuffs, hostilityType: Friendlies',taken='dataType: DamageTaken, hostilityType: Friendlies',cast='dataType: Casts, hostilityType: Friendlies',done='dataType: DamageDone, hostilityType: Friendlies').items():
        ev=[]
        for p in ps:
            st=p["startTime"]
            while st:
                e=rep('{ reportData { report(code: "%s") { events(%s, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, includeResources: true) { data nextPageTimestamp } } } }'%(code,args,fid,st,p["endTime"]))["events"]
                ev+=e["data"]; st=e.get("nextPageTimestamp")
        D[name]=ev
    pickle.dump(D,open(out/f"{j['run_id']}.pkl","wb"))
    print(j["run_id"],j["mythic_level"],{a:len(b) for a,b in D.items() if isinstance(b,list)},w.points_line(),flush=True)
