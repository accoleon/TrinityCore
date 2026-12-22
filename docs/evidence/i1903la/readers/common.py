"""common.py: the enemy side of a run in one form, from a stored log (log(path)) or our bots-events archive (ours(db, run, level)).
A run is a dict: units {key: [entry, first, last, died]}, begins and casts [(t, key, spell, cast_ms, x, y)], hits [(t, key, spell, member, role, before mitigation,
health lost, absorbed, outcome, periodic, x, y)], auras [(t, what, member, spell, stacks, source entry)], kicks [(t, key, spell)], deaths [(t, member)], roles.
A unit's key is (entry, id) and its first second is its first cast, hit or hit taken; seconds count from the run's start."""
import pickle,json,sqlite3,collections as C
TANK={250,268,104,66,73,581}; HEAL={264,65,270,105,256,257,1468}
def seen(U,k,t):
    u=U.setdefault(k,[k[0],t,t,None]); u[1]=min(u[1],t); u[2]=max(u[2],t)
def log(path):
    D=pickle.load(open(path,"rb")); A=D["actors"]; P=D["players"]; s0=D["s0"]; R=dict(name=D["name"],units={},begins=[],casts=[],hits=[],auras=[],kicks=[],deaths=[],abil=D["abil"],names={a["gameID"]:a["name"] for a in A.values() if a.get("gameID")},ebuffs=[],xf=100.)
    ent=lambda i:(A.get(i) or {}).get("gameID"); f=lambda e:(e["timestamp"]-s0)/1e3; npc=lambda i:(A.get(i) or {}).get("type")=="NPC" and not (A.get(i) or {}).get("petOwner")
    sk=lambda e:(ent(e.get("sourceID")),(e.get("sourceID"),e.get("sourceInstance") or 0)); tk=lambda e:(ent(e.get("targetID")),(e.get("targetID"),e.get("targetInstance") or 0))
    taken=C.Counter()
    for e in D["DamageTakenF"]:
        if e["type"]=="damage" and e["targetID"] in P and npc(e.get("sourceID")) and e.get("abilityGameID")==1: taken[e["targetID"]]+=1
    tank=taken.most_common(1)[0][0]; R["roles"]={p:"tank" if p==tank else "other" for p in P}
    pos=lambda e:(e["x"]/100,e["y"]/100) if "x" in e else (None,None)
    op={}
    for e in D["CastsE"]:
        if not npc(e.get("sourceID")): continue
        k=sk(e); t=f(e); seen(R["units"],k,t); x,y=pos(e) if e.get("resourceActor")==1 else (None,None); S=e["abilityGameID"]
        if e["type"]=="begincast": R["begins"].append((t,k,S,e.get("duration"),x,y)); op[k]=(t,S)
        elif e["type"]=="cast":
            b=op.pop(k,None); R["casts"].append((t,k,S,round((t-b[0])*1e3) if b and b[1]==S else 0,x,y,e.get("targetID") if e.get("targetID") in P else None))
    for e in D["DamageTakenF"]:
        if e["type"]!="damage" or e.get("targetID") not in P: continue
        own=A.get(e.get("sourceID")) or {}
        # Harsh Winds has the player hit as its source, an Echo's hits a pet of the boss: neither is a creature's in the log.
        if not npc(e.get("sourceID")) and not (e["abilityGameID"]==1252825 or own.get("petOwner") and e["abilityGameID"] in (1255577,1242887,1243408)): continue
        k=(250478,(0,0)) if e["abilityGameID"]==1252825 else sk(e); t=f(e); x,y=pos(e) if e.get("resourceActor")==2 else (None,None)
        if not e.get("tick") and npc(e.get("sourceID")): seen(R["units"],k,t)
        R["hits"].append((t,k,e["abilityGameID"],e["targetID"],R["roles"][e["targetID"]],e.get("unmitigatedAmount") or 0,e.get("amount") or 0,e.get("absorbed") or 0,e.get("hitType"),bool(e.get("tick")),x,y))
    for e in D["DamageTakenE"]:
        if npc(e.get("targetID")) and ent(e.get("targetID")): seen(R["units"],tk(e),f(e))
    for e in D["DebuffsF"]:
        if e.get("targetID") in P and npc(e.get("sourceID")): R["auras"].append((f(e),e["type"],e["targetID"],e["abilityGameID"],e.get("stack") or 1,ent(e["sourceID"])))
    for e in D["BuffsE"]:
        if npc(e.get("targetID")): R["ebuffs"].append((f(e),e["type"],tk(e),e["abilityGameID"],e.get("stack") or 1))
    for e in D["InterruptsF"]:
        if npc(e.get("targetID")): R["kicks"].append((f(e),tk(e),e.get("extraAbilityGameID")))
    for e in D["DeathsE"]:
        k=tk(e)
        if k in R["units"]: R["units"][k][3]=f(e)
    for e in D["DeathsF"]:
        if e.get("targetID") in P: R["deaths"].append((f(e),e["targetID"]))
    return R
def ours(db,run,level=None,want=None):
    c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); names=dict(c.execute("select guid,name from bot")); inst={}; lev={}
    for g,p in c.execute("select guid,payload from event where run_id=? and feature='run' and type='keystone' order by t",(run,)):
        d=json.loads(p)
        if "level" in d and "instance_id" in d: inst[g]=d["instance_id"]; lev[d["instance_id"]]=d["level"]
    sfx={names[g][-2:]:i for g,i in inst.items() if g in names}; gi={g:sfx[n[-2:]] for g,n in names.items() if n[-2:] in sfx}; n2g={n:g for g,n in names.items()}
    spec={}
    for g,p in c.execute("select guid,payload from event where run_id=? and feature='spec' and type='spec_set'",(run,)): spec[g]=json.loads(p)["to"]
    R={}
    for i,l in lev.items():
        if level is None or l==level: R[i]=dict(name=f"{i}+{l}",level=l,units={},begins=[],casts=[],hits=[],auras=[],kicks=[],deaths=[],ebuffs=[],roles={g:"tank" if spec.get(g) in TANK else "other" for g,j in gi.items() if j==i})
    t0=c.execute("select min(t) from event where run_id=?",(run,)).fetchone()[0]; low=lambda s:int(s.split("-")[-1],16); T=lambda t:(t-t0)/1e3
    for t,y,p in c.execute("select t,type,payload from event where run_id=? and feature='timeline' and type in ('enemy_cast','enemy_cast_begin') order by t",(run,)):
        d=json.loads(p); r=R.get(d["instance_id"])
        if not r: continue
        k=(d["caster_entry"],d["caster_guid"])
        if y=="enemy_cast_begin": seen(r["units"],k,T(t)); r["begins"].append((T(t),k,d["spell"],d["cast_ms"],d.get("caster_x"),d.get("caster_y")))
        else: r["casts"].append((T(t),k,d["spell"],d["cast_ms"],None,None,None))
    for t,g,y,x,yy,p in c.execute("select t,guid,type,x,y,payload from event where run_id=? and feature='damage' and type in ('taken','done','white') order by t",(run,)):
        r=R.get(gi.get(g))
        if not r: continue
        if y=="taken":
            if '"source_entry":0' in p: continue
            d=json.loads(p); k=(d["source_entry"],low(d["source_guid"]))
            if not d["source_guid"].startswith(("Creature","Vehicle")): continue
            per=d["kind"]=="periodic"
            if not per: seen(r["units"],k,T(t))
            r["hits"].append((T(t),k,d["spell"] or 1,g,r["roles"][g],d["original"],d["health_removed"],d["absorbed"],d["outcome"],per,x,yy))
        elif '"target_guid":"Creature' in p:
            d=json.loads(p); k=(d["target_entry"],low(d["target_guid"])); seen(r["units"],k,T(t))
            if d.get("killed"): r["units"][k][3]=T(t)
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='metrics' and type='aura' order by t",(run,)):
        r=R.get(gi.get(g))
        if r and '"self":true' not in p:
            d=json.loads(p)
            if d["caster"] not in n2g: r["auras"].append((T(t),d["what"],g,d["spell"],d.get("stacks",1),d["caster"]))
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='rotation' and type='interrupt_outcome'",(run,)):
        r=R.get(gi.get(g)); 
        if r: d=json.loads(p); r["kicks"].append((T(t),(d["victim_entry"],d["victim_guid"]),d["spell"]) if d["result"]=="interrupted" else (T(t),None,0))
    for t,g in c.execute("select t,guid from event where run_id=? and feature='death' and type='died'",(run,)):
        r=R.get(gi.get(g))
        if r: r["deaths"].append((T(t),g))
    return list(R.values())
