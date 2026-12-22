"""Every dispellable aura application in one form: dict(run,party,level,aura,name,type,bearer,role,t0,t1,why,by,spell,ticks,dmg)."""
import sqlite3,json,pickle,glob,collections as C
SPLASH={1239860:1239871}   # an aura whose ticks strike through another spell
HEAL={264,65,270,105,256,257,1468}; TANK={250,268,104,66,73,581}
def ours(db,run,minlevel=0):
    c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); names=dict(c.execute("select guid,name from bot"))
    lev={}; spec={}
    for g,p in c.execute("select guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(run,)):
        d=json.loads(p)
        if "level" in d and g in names: lev[names[g][-2:]]=d["level"]
    for g,p in c.execute("select guid,payload from event where run_id=? and feature='spec' and type='spec_set'",(run,)): spec[g]=json.loads(p)["to"]
    A={};out=[]
    for t,ty,p in c.execute("select t,type,payload from event where run_id=? and feature='dispel' order by t,id",(run,)):
        d=json.loads(p)
        if ty=="applied":
            n=d["target"]; s=spec.get(d["target_guid"])
            A[d["app"]]=dict(app=d["app"],run=f"{db.split('/')[-1][:2]}{run}",party=n[-2:],level=lev.get(n[-2:]),aura=d["aura"],name=d["aura_name"],type=d["dispel_type"],guid=d["target_guid"],bearer=n[:-2],role="tank" if s in TANK else "healer" if s in HEAL else "dealer",t0=t,t1=None,why="open",by=None,spell=None,ms=d["applied_ms"],dur=d["duration_ms"],caster=d["caster_entry"],ticks=0,dmg=0,splash=0,orders=[])
        elif d["app"] in A:
            a=A[d["app"]]
            if ty=="ended": a["t1"]=t; a["why"]=d["why"]; a["age"]=d["age_ms"]/1e3
            elif d["result"]=="removed": a["by"]=d["dispeller"][:-2]; a["spell"]=d["spell"]
    L=list(A.values()); by=C.defaultdict(list)
    for a in L: by[(a["party"],SPLASH.get(a["aura"],a["aura"]))].append(a)
    want=tuple({k[1] for k in by})
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='damage' and type='taken'",(run,)):
        d=json.loads(p)
        if d["spell"] not in want: continue
        party=names.get(g,"  ")[-2:]
        for a in by.get((party,d["spell"]),()):
            if a["t0"]-50<=t<=(a["t1"] or t)+60:
                dm=d["health_removed"]+d["absorbed"]
                if a["guid"]==g: a["ticks"]+=1; a["dmg"]+=dm
                elif a["aura"] in SPLASH: a["splash"]+=dm
    for t,p in c.execute("select t,payload from event where run_id=? and feature='order' and payload like '%\"kind\":\"dispel\"%' order by t,id",(run,)): 
        pass
    return L
def logs(d,disp,types):
    D0=pickle.load(open(disp,"rb")); T={int(l.split()[0]):int(l.split("=")[1]) for l in open(types)}; out=[]
    for p in sorted(glob.glob(d+"/[BG]*.pkl")):
        D=pickle.load(open(p,"rb")); e=D0[D["name"]]; P=D["players"]; on={}; L=[]
        cls={i:D["actors"][i]["subType"] for i in P}
        for x in sorted(D["DebuffsF"],key=lambda x:x["timestamp"]):
            S=x["abilityGameID"]
            if T.get(S) not in(1,2,3,4) or x["targetID"] not in P: continue
            k=(x["targetID"],S,x.get("sourceID"),x.get("sourceInstance"))
            if x["type"]=="applydebuff": on[k]=x["timestamp"]
            elif x["type"]=="removedebuff" and k in on:
                t0=on.pop(k); q=[y for y in e if y["type"]=="dispel" and y.get("extraAbilityGameID")==S and y["targetID"]==x["targetID"] and abs(y["timestamp"]-x["timestamp"])<200]
                dead=any(y.get("targetID")==x["targetID"] and abs(y["timestamp"]-x["timestamp"])<300 for y in D["DeathsF"])
                L.append(dict(run=D["name"],aura=S,name=D["abil"].get(S),type={1:"magic",2:"curse",3:"disease",4:"poison"}[T[S]],guid=x["targetID"],bearer=cls[x["targetID"]],t0=t0,t1=x["timestamp"],age=(x["timestamp"]-t0)/1e3,why="dispel" if q else "death" if dead else "ended",by=cls.get(q[0].get("sourceID"),"?") if q else None,spell=D["abil"].get(q[0]["abilityGameID"]) if q else None,ticks=0,dmg=0,splash=0))
        for h in D["DamageTakenF"]:
            if h["type"]!="damage": continue
            for a in L:
                if h["abilityGameID"]==SPLASH.get(a["aura"],a["aura"]) and a["t0"]-50<=h["timestamp"]<=a["t1"]+60:
                    dm=(h.get("amount")or 0)+(h.get("absorbed")or 0)
                    if h["targetID"]==a["guid"]: a["ticks"]+=1; a["dmg"]+=dm
                    elif a["aura"] in SPLASH: a["splash"]+=dm
        out+=L
    return out
