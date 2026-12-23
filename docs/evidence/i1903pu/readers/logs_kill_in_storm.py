"""logs_kill_in_storm.py PICKLES: the kills inside a Frozen Tempest, and the outside aura 1297749 and Snowdrift in the 12 s after (reads the Warcraft Logs cache)."""
import sys,pickle,glob,json
from pathlib import Path
ROOT="/home/accoleon/wowmidnight"; sys.path.insert(0,ROOT+"/tools/lib")
import wcl as L
w=L.GuardedWcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=60)
for f in sorted(glob.glob(sys.argv[1]+"/*.pkl")):
    D=pickle.load(open(f,"rb")); end=D["pulls"][-1]["endTime"]
    S=[e["timestamp"] for e in D["boss"] if e["abilityGameID"]==1235656 and e["type"]=="cast"]
    if not S or end-S[-1]>7900: continue
    k=json.load(open(f"{ROOT}/docs/reference/mplus/den-of-nalorakk/{D['run']}.json"))["wcl"]
    e=w.query('{ reportData { report(code: "%s") { events(dataType: All, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, filterExpression: "ability.id in (1235656,1235658,1297749,1235841) or type = \'death\'") { data } } } }'%(k["report"],k["fight"],end-3000,end+12000))["reportData"]["report"]["events"]["data"]
    print(D["run"],"kill %.1f s into the storm"%((end-S[-1])/1e3),[(round((x["timestamp"]-end)/1e3,2),x["type"],x.get("abilityGameID")) for x in e if x["timestamp"]>end-300])
