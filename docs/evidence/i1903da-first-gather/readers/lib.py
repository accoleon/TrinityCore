import importlib.util,importlib.machinery,sys,sqlite3,json,collections,math
import os
P=os.path.join(os.environ["WOW_ROOT"],"tools/mplus-compare/mplus-compare")
l=importlib.machinery.SourceFileLoader("mc",P); sp=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(sp); l.exec_module(m)
C=m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")
DB="lq26.sqlite"
def ref(r): return m.resolve_ref(r,C)
def db(p=DB): return sqlite3.connect(f"file:{p}?mode=ro",uri=True)
NM=m.Spells()
class Side: pass
SPEC={268:"Brewmaster",264:"Restoration",103:"Feral",71:"Arms",260:"Outlaw"}
def refside(rid,hi=135):
    r=ref(rid); s=Side(); s.r=r; p=r.players(); ow=r.owner(); ac,ab=r.master(); s.name=lambda x:ab.get(x) or NM.name(x)
    sp={k:v["spec"].split("-")[1] for k,v in p.items()}; s.tag="LOG "+rid
    who=lambda i: sp.get(i) or sp.get(ow.get(i))
    nm=lambda i:ac.get(i,{}).get("name")
    s.dmg=[];s.taken=[];s.heal=[];s.casts=[];s.death=[];s.hp=collections.defaultdict(list)
    for e in m.ref_damage_events(r,0,hi):
        if e["type"]=="damage" and who(e.get("sourceID")) and not who(e.get("targetID")):
            s.dmg.append((r.fs(e["timestamp"]),who(e["sourceID"]),e["abilityGameID"],e.get("amount",0)+e.get("absorbed",0),(nm(e["targetID"]),f'{e["targetID"]}.{e.get("targetInstance",0)}'),e["sourceID"] in sp))
    for e in r.events("DamageTaken","Friendlies",0,hi):
        if e["type"]=="damage" and e.get("targetID") in sp:
            s.taken.append((r.fs(e["timestamp"]),sp[e["targetID"]],e["abilityGameID"],e.get("amount",0),e.get("absorbed",0),nm(e.get("sourceID")),e.get("unmitigatedAmount",0),e.get("hitType")))
    for e in r.events("Healing","Friendlies",0,hi):
        if e.get("targetID") in sp: s.heal.append((r.fs(e["timestamp"]),who(e.get("sourceID")),sp[e["targetID"]],e.get("abilityGameID"),e.get("amount",0),e.get("overheal",0),e["type"]))
    for e in r.events("Casts","Friendlies",0,hi):
        if e["type"]=="cast" and who(e.get("sourceID")): s.casts.append((r.fs(e["timestamp"]),who(e["sourceID"]),e["abilityGameID"],nm(e.get("targetID")),e["sourceID"] in sp))
    s.ecasts=[(r.fs(e["timestamp"]),nm(e.get("sourceID")),e["abilityGameID"],e["type"],sp.get(e.get("targetID")),f'{e["sourceID"]}.{e.get("sourceInstance",0)}') for e in r.events("Casts","Enemies",0,hi)]
    for e in r.events("Deaths","Friendlies",0,hi):
        if e.get("targetID") in sp: s.death.append((r.fs(e["timestamp"]),sp[e["targetID"]]))
    for k,v in r.positions().items():
        i,_=k.split("."); i=int(i)
        if i in sp and _=="0": s.hp[sp[i]]=[(x[0],x[4],x[5],x[1],x[2]) for x in v if x[0]<hi]
    s.auras=[(r.fs(e["timestamp"]),sp.get(e.get("targetID")),e["abilityGameID"],e["type"],who(e.get("sourceID")),e.get("stack")) for e in r.events("Buffs","Friendlies",0,hi) if e.get("targetID") in sp]
    s.kills=[(r.fs(e["timestamp"]),nm(e.get("targetID"))) for e in r.events("Deaths","Enemies",0,hi)]
    return s
def ourside(kid,p=DB,hi=135,run=None):
    q=db(p); s=Side(); run=run or q.execute("select max(run_id) from keystone_run").fetchone()[0]
    i,st=q.execute("select instance_id,started_ms from keystone_run where id=?",(kid,)).fetchone(); s.start=st;s.inst=i;s.q=q;s.run=run
    sp={g:SPEC.get(x,str(x)) for g,x in q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}; s.sp=sp; ids=",".join(map(str,sp)); a,b=st,st+hi*1000; s.name=NM.name
    un={x:n for x,n in q.execute("select id,name from unit")}; s.un=un; s.tag=f"OURS {kid}"; T=lambda t:(t-st)/1000
    W=f"run_id={run} and guid in ({ids}) and t between {a} and {b}"
    s.dmg=[(T(t),sp[g],spl,am+(ab or 0)*0,(un.get(tg),tg),src is None) for t,g,spl,am,ab,tg,src in q.execute(f"select t,guid,spell,amount,absorbed,target,source from damage_done where {W}")]
    s.taken=[(T(t),sp[g],spl or 1,d,ab or 0,un.get(src),o,oc) for t,g,spl,d,ab,src,o,oc in q.execute(f"select t,guid,spell,health_removed,absorbed,source,original,outcome from damage_taken where {W} order by t")]
    s.takencols=None
    s.heal=[(T(t),sp[g],sp.get(tg,tg),spl,ef,am-ef,"heal") for t,g,tg,spl,ef,am in q.execute(f"select t,guid,target,spell,effective,amount from heal_done where {W} order by t")]
    s.casts=[]
    for t,g,ty,pl in q.execute(f"select t,guid,type,payload from event_row where {W} and feature='rotation' and type in('cast_verified','cast_unverified') order by t"):
        d=json.loads(pl); s.casts.append((T(t),sp[g],int(d["spell"]),d.get("target"),True))
    s.death=[(T(t),sp[g]) for t,g in q.execute(f"select t,guid from event_row where {W} and type='died'")]
    s.hp=collections.defaultdict(list)
    for t,g,h,mh,x,y in q.execute(f"select t,guid,hp,max_hp,x,y from member_sample where {W} order by t"): s.hp[sp[g]].append((T(t),h,mh,x/100,y/100))
    s.auras=[(T(t),sp[g],spl,{0:"applybuff",1:"stack",2:"removebuff"}.get(w,w),c,n) for t,g,spl,w,c,n in q.execute(f"select t,guid,spell,what,caster,stacks from member_aura where {W} order by t,id")]
    s.kills=[(T(t),un.get(u)) for t,u,by in q.execute(f"select end_ms,unit,end_by from creature_combat where run_id={run} and instance_id={i} and end_ms between {a} and {b} and (end_hp=0 or killer is not null)")]
    s.cc=[(T(x),un.get(u),y and T(y),by,rs,eh,mh) for x,u,y,by,rs,eh,mh in q.execute(f"select begin_ms,unit,end_ms,end_by,reason,end_hp,max_hp from creature_combat where run_id={run} and instance_id={i} and begin_ms<{b}")]
    return s
