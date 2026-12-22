"""dispels.py LOGDIR: what ended each Cryo Surge 1239860 on a player in the seven logs: the dispel (spell and seconds after it landed) or nothing."""
import sys,glob,pickle,collections as C
sys.argv=[sys.argv[0],sys.argv[1]]
from pathlib import Path
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib"); import wcl as L
class W(L.GuardedWcl):
    error=RuntimeError; budget_error=RuntimeError
    def pace(self): return 1.5
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=60,wait=False,log=lambda m:None)
ID={"BrM-1":("Rq8vjW6TXLaMwYPA",1),"BrM-2":("36Q9x2WAbDnG4rBv",28),"Gua-1":("1gtpwxF3DGCTaXhP",10),"Gua-2":("87RHznXKB94bpfDg",57),"Gua-3":("CX2H3BzaRfc6gykG",6),"Gua-4":("GLnc8tjfHygRvNd4",13),"Blood":("nMqTCFLx9XH31vG6",14)}
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); c,f=ID[D["name"]]
    e=w.query('{ reportData { report(code: "%s") { events(dataType: Dispels, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, hostilityType: Friendlies) { data } } } }'%(c,f,D["s0"],D["s1"]))["reportData"]["report"]["events"]["data"]
    N=C.Counter((D["abil"].get(x.get("extraAbilityGameID")),x.get("extraAbilityGameID"),D["abil"].get(x["abilityGameID"])) for x in e if x["type"]=="dispel")
    on={};out=[]
    for x in sorted(D["DebuffsF"],key=lambda x:x["timestamp"]):
        if x["abilityGameID"]!=1239860: continue
        if x["type"]=="applydebuff": on[x["targetID"]]=x["timestamp"]
        elif x["type"]=="removedebuff" and x["targetID"] in on:
            d=[y for y in e if y.get("extraAbilityGameID")==1239860 and y["targetID"]==x["targetID"] and abs(y["timestamp"]-x["timestamp"])<200]
            out.append((round((x["timestamp"]-on.pop(x["targetID"]))/1e3,2),bool(d)))
    print(D["name"],"Cryo Surge ends:",sum(b for _,b in out),"of",len(out),"by a dispel; the others last",[a for a,b in out if not b],"| all dispels",dict(N))
