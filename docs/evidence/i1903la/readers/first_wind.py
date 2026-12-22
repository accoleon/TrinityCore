"""first_wind.py LOGDIR: the way into Enduring Winter in the seven logs: every position of a player (its casts and hits) around the first wind the run's phase allows,
exposed or not, with the seconds since the run's wind clock began and the front player's crossing times. Players are numbered."""
import sys,glob,pickle,collections as C
from pathlib import Path
sys.path.insert(0,"/home/accoleon/wowmidnight/tools/lib"); import wcl as L
class W(L.GuardedWcl):
    error=RuntimeError; budget_error=RuntimeError
    def pace(self): return 1.5
w=W(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"),reserve=60,wait=False,log=lambda m:None)
ID={"BrM-1":("Rq8vjW6TXLaMwYPA",1),"BrM-2":("36Q9x2WAbDnG4rBv",28),"Gua-1":("1gtpwxF3DGCTaXhP",10),"Gua-2":("87RHznXKB94bpfDg",57),"Gua-3":("CX2H3BzaRfc6gykG",6),"Gua-4":("GLnc8tjfHygRvNd4",13),"Blood":("nMqTCFLx9XH31vG6",14)}
PH={"Blood":711.7,"BrM-1":659.0,"BrM-2":652.5,"Gua-1":790.4,"Gua-3":820.4,"Gua-4":772.7}
for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl")):
    D=pickle.load(open(p,"rb")); c,f=ID[D["name"]]; s0=D["s0"]; T=lambda e:(e["timestamp"]-s0)/1e3; pl=sorted(D["players"])
    ca=w.query('{ reportData { report(code: "%s") { events(dataType: Casts, fightIDs: [%d], startTime: %d, endTime: %d, limit: 10000, hostilityType: Friendlies, includeResources: true) { data } } } }'%(c,f,s0+600000,s0+760000))["reportData"]["report"]["events"]["data"]
    pos=[]
    for e in ca+D["DamageTakenF"]+D["DamageTakenE"]:
        g=e.get("targetID") if e.get("resourceActor")==2 else e.get("sourceID")
        if g in pl and "x" in e and 600<T(e)<760: pos.append((T(e),pl.index(g)+1,round(e["y"]/100),round(-e["x"]/100)))
    pos.sort(); on=[]; op={}
    for e in D["DebuffsF"]:
        if e["abilityGameID"]==1252825:
            if e["type"]=="applydebuff": op[e["targetID"]]=T(e)
            elif e["type"]=="removedebuff" and e["targetID"] in op: on.append((op.pop(e["targetID"]),T(e),pl.index(e["targetID"])+1))
    hm=next((T(e) for e in D["DeathsE"] if (D["actors"].get(e["targetID"]) or {}).get("gameID")==241812),0)
    cross={X:next((round(t,1) for t,g,x,y in pos if x>=X and -5720<y<-5480),None) for X in (4270,4285,4300,4315,4330,4345,4360,4375,4390)}
    ph=PH.get(D["name"]); print("\n"+D["name"],"Hoardmonger dies %.1f"%hm,"front past x",cross)
    if not ph: continue
    k=ph
    while k-50>cross[4300]-4: k-=50
    print("  first wind the phase allows after the front passes x 4300: %.1f (clock %.1f), first exposure seen %.1f"%(k,k-4,ph))
    tr=C.defaultdict(list)
    for t,g,x,y in pos:
        if k-4<=t<=k+11 and (not tr[g] or t-tr[g][-1][0]>1.4): tr[g].append((round(t-k,1),x,y,"EXPOSED" if any(a-.2<=t<=b+.2 for a,b,h in on if h==g) else "-"))
    for g,v in sorted(tr.items()): print("   player",g,v)
