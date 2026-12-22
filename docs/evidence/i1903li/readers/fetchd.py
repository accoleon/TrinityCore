import sys,glob,pickle
from pathlib import Path
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib"); import wcl as L
class W(L.GuardedWcl):
    error=RuntimeError; budget_error=RuntimeError
    def pace(self): return 1.5
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=60,wait=False,log=lambda m:None)
ID={"BrM-1":("Rq8vjW6TXLaMwYPA",1),"BrM-2":("36Q9x2WAbDnG4rBv",28),"Gua-1":("1gtpwxF3DGCTaXhP",10),"Gua-2":("87RHznXKB94bpfDg",57),"Gua-3":("CX2H3BzaRfc6gykG",6),"Gua-4":("GLnc8tjfHygRvNd4",13),"Blood":("nMqTCFLx9XH31vG6",14)}
out={}
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); c,f=ID[D["name"]]
    e=w.query('{ reportData { report(code: "%s") { events(dataType: Dispels, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, hostilityType: Friendlies) { data } } } }'%(c,f,D["s0"],D["s1"]))["reportData"]["report"]["events"]["data"]
    out[D["name"]]=e
pickle.dump(out,open(sys.argv[2],"wb"))
ids=set()
for p in glob.glob(sys.argv[1]+"/[BG]*.pkl"):
    D=pickle.load(open(p,"rb"))
    ids|={e["abilityGameID"] for k in ("DebuffsF","BuffsE") for e in D[k]}
print(len(ids)); open(sys.argv[2]+".ids","w").write("\n".join(map(str,sorted(ids))))
