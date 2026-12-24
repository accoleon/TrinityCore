"""One page per wipe of the report's list: our last 45 s and the logs' stay at the same place. No network, archives read only."""
import sqlite3,os,json,collections,math,sys,re,statistics as st,importlib.util,importlib.machinery
from concurrent.futures import ProcessPoolExecutor
T="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/"; EV="/home/accoleon/wowmidnight-runtime/evidence/"; OUT=EV+"i1903cv-wipes/"
SP={71:"Arms",262:"Ele",261:"Sub",250:"Blood",65:"Holy"}
LOGS=("26968381","26976463","26582959","27177711","27217303","27263458")
KIT={65:{498:"Divine Protection",642:"Divine Shield",633:"Lay on Hands",6940:"Blessing of Sacrifice",1022:"Blessing of Protection",31821:"Aura Mastery",31884:"Avenging Wrath",375576:"Divine Toll",1044:"Blessing of Freedom",216331:"Avenging Crusader",114165:"Holy Prism",200652:"Tyr's Deliverance"},
 250:{55233:"Vampiric Blood",48792:"Icebound Fortitude",48707:"Anti-Magic Shell",49028:"Dancing Rune Weapon",49039:"Lichborne",51052:"Anti-Magic Zone",383269:"Abomination Limb",108199:"Gorefiend's Grasp",207167:"Blinding Sleet",61999:"Raise Ally"},
 71:{118038:"Die by the Sword",97462:"Rallying Cry",46968:"Shockwave",107574:"Avatar",227847:"Bladestorm",386208:"Defensive Stance",202168:"Impending Victory",23920:"Spell Reflection",12323:"Piercing Howl",5246:"Intimidating Shout",107570:"Storm Bolt"},
 262:{108271:"Astral Shift",198103:"Earth Elemental",192077:"Wind Rush Totem",192058:"Capacitor Totem",108281:"Ancestral Guidance",114050:"Ascendance",191634:"Stormkeeper",32182:"Heroism",2825:"Bloodlust",51490:"Thunderstorm",383013:"Poison Cleansing Totem",8143:"Tremor Totem"},
 261:{31224:"Cloak of Shadows",5277:"Evasion",1966:"Feint",185311:"Crimson Vial",121471:"Shadow Blades",185313:"Shadow Dance",2094:"Blind",408:"Kidney Shot"}}
ALL={k:(s,n) for s,d in KIT.items() for k,n in d.items()}; ALL[65116]=(0,"Stoneform"); ALL[20594]=(0,"Stoneform")
LUST={2825,32182,80353,264667,390386,444257,1243972}
def lib():
    l=importlib.machinery.SourceFileLoader("mc","/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"); s=importlib.util.spec_from_loader("mc",l); m=importlib.util.module_from_spec(s); l.exec_module(m); return m
def wipes(db):
    """(label, wipe second, place, deaths of the report, front row)"""
    r=json.load(open(f"{OUT}lq23-report/report.json" if db=="lq23" else f"{EV}i1903{db}/report/report.json"))["sets"]; r=r.get(db) or next(iter(r.values())); return [(k,w) for k in r["keys"] for w in k["wipes"]], r
def one(a):
    db,key,wt=a; q=sqlite3.connect(f"file:{T}{db}.sqlite?mode=ro",uri=True); un={i:(n,e) for i,n,e in q.execute("select id,name,entry from unit")}
    nm={k:v for k,v in q.execute("select distinct json_extract(payload,'$.spell'),json_extract(payload,'$.spell_name') from event_row where run_id=4 and json_extract(payload,'$.spell_name')<>''")}
    nm.update({1238725:'Feast of Misery',1239871:'Cryo Surge',1240280:'Pulverize',1241464:'Glacial Tomb',1296519:'Rumbling Ward',1235125:'Hearty Bellow',1234734:'Spoiled Supplies',1265400:'Frostbite',1252825:'Harsh Winter',1241214:'Earth Bolt'})
    for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=4").fetchall():
        mem={g:(n,SP.get(sp,sp),sp) for g,n,sp in q.execute("select guid,name,spec from keystone_member where keystone_run=?",(kid,))}
        if any(n.endswith(key) for n,_,_ in mem.values()): break
    S=lambda t:(t-s)/1000; gl=",".join(map(str,mem)); W=s+wt*1000
    dd=[(t,g) for t,g in q.execute(f"select t,guid from event_row where run_id=4 and type='died' and guid in ({gl}) and t between ? and ? order by t",(W-120000,W+60000))]
    # the chain of deaths the wipe ends: no gap over 35 s
    ch=[x for x in dd if x[0]<=W+2000]; k=len(ch)-1
    while k>0 and ch[k][0]-ch[k-1][0]<35000: k-=1
    first=ch[k:][0][0] if ch else W; last=max([x[0] for x in dd if x[0]<=W+45000] or [W]); lo=first-45000; o={}
    o.update(db=db,key=key,kid=kid,wipe=round(wt),first=round(S(first),1),last=round(S(last),1),deaths=[(round(S(t),1),mem[g][1]) for t,g in dd if t>=first])
    cc=[(u,un[u][0],b,e or 9e15,bx,by,eb) for u,b,e,bx,by,eb in q.execute("select unit,begin_ms,end_ms,begin_x,begin_y,end_by from creature_combat where run_id=4 and instance_id=? and begin_ms<? and (end_ms is null or end_ms>?)",(i,last,lo-60000))]
    ms=collections.defaultdict(list)
    for g,t,x,y,h,mh in q.execute(f"select guid,t,x/100.0,y/100.0,hp,max_hp from member_sample where run_id=4 and guid in ({gl}) and t between ? and ? order by t",(lo-2000,last+2000)): ms[g].append((t,x,y,h/mh if mh else 0))
    near=lambda g,t:min((r for r in ms[g] if abs(r[0]-t)<1600),key=lambda r:abs(r[0]-t),default=None)
    tank=[g for g in mem if mem[g][2]==250][0]; o["tankpos"]=near(tank,first)[1:3] if near(tank,first) else None
    dm=[(t,g,sp,a,u) for t,g,sp,a,u in q.execute(f"select t,guid,spell,amount+absorbed,target from damage_done where run_id=4 and guid in ({gl}) and t between ? and ?",(lo,last))]
    tk=[(t,g,un.get(src,("?",0))[0],nm.get(sp) or ("melee" if not sp else str(sp)),d or 0,ab or 0,mx or 1) for t,g,src,sp,d,ab,mx in q.execute(f"select t,guid,source,spell,damage,absorbed,max_hp from damage_taken where run_id=4 and guid in ({gl}) and t between ? and ?",(lo,last))]
    L=[]
    for t in range(int(lo),int(last)+1,5000):
        a=[n for u,n,b,e,*_ in cc if b<=t+4999 and e>t]; tp=near(tank,t+2500)
        row=[f"{S(t):.0f}",str(len(a)),f"{sum(x[3] for x in dm if t<=x[0]<t+5000)/5e6:.1f}"]
        for g in sorted(mem,key=lambda g:mem[g][2]!=250):
            v=[r[3] for r in ms[g] if t<=r[0]<t+5000]; p=near(g,t+2500); row.append((f"{100*min(v):.0f}%" if v else "-")+("" if g==tank or not p or not tp else f" {math.dist(p[1:3],tp[1:3]):.0f}yd"))
        non=[x for x in tk if t<=x[0]<t+5000 and x[1]!=tank]; c=collections.Counter()
        for x in non: c[x[3]]+=(x[4]+x[5])/x[6]*5
        row.append(", ".join(f"{k} {v:.0f}" for k,v in c.most_common(3))); L.append(row)
    o["specs"]=[mem[g][1] for g in sorted(mem,key=lambda g:mem[g][2]!=250)]; o["line"]=L
    o["alive"]=dict(collections.Counter(n for u,n,b,e,*_ in cc if b<=first and e>first)); J=[]
    for u,n,b,e,x,y,eb in sorted(cc,key=lambda r:r[2]):
        if b>=lo-20000:
            tp=near(tank,b); J.append((round(S(b),1),n,None if not tp else round(math.dist(tp[1:3],(x,y))),"until "+(f"{S(e):.0f}" if e<9e15 else "-")))
    o["joins"]=J
    ev=q.execute(f"select t,guid,feature,type,payload from event_row where run_id=4 and t between ? and ? and (instance_id=? or guid in ({gl})) and type in ('engaged','add','chain','route_pull','enemy_cast_begin','interrupt_outcome','carry','resurrect','casters_overrun','patrol_wait','leftover','external_wait','kick_unassigned','defensive_hit','defensive','external_cast','group_cooldown','lust_schedule','cast_verified','secure','pull') order by t",(lo-20000,last,i)).fetchall()
    PL=[];EC=collections.defaultdict(collections.Counter);PR=[];DH=[];lus=None
    for t,g,f,y,p in ev:
        d=json.loads(p); r=d.get("result")
        if y in("chain",) and r not in("nothing_to_gather","compact"): PL.append((round(S(t),1),y,r,{k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k in("why","living","added","pack","kind","stand_yd","boss","creatures","beside_yd","tank_hp_pct")}))
        elif y in("route_pull","carry","secure","patrol_wait") or (y=="pull" and r=="pulling"): PL.append((round(S(t),1),y,r,{k:d[k] for k in("route_pull","name","pack","yd","why","added","found") if k in d}))
        elif y=="enemy_cast_begin": EC[(un and next((v[0] for v in un.values() if v[1]==d.get("caster_entry")),d.get("caster_entry")),nm.get(d["spell"],d["spell"]))]["begun"]+=1
        elif y=="interrupt_outcome": EC[("kicks","")][r]+=1
        elif y=="cast_verified" and (d.get("spell") in ALL): PR.append((round(S(t),1),mem[g][1] if g in mem else "?",ALL[d["spell"]][1]))
        elif y=="defensive_hit" and t>=first-12000: DH.append((round(S(t),1),d["member"][:4],nm.get(d["driver_spell"],d["driver_spell"]),"covered" if d["covered"] else "none: "+str(d.get("none_why"))[:90]))
        elif y=="lust_schedule": lus=(round(S(t),1),r,d.get("ready_in_s") and round(d["ready_in_s"]),d.get("creatures"))
    o.update(pull=PL,casts={f"{a} {b}".strip():dict(v) for (a,b),v in EC.items()},pressed=PR,hits=DH,lust=lus)
    o["broken"]=[(round(S(t),1),json.loads(p).get("joined"),json.loads(p).get("fighting"),json.loads(p).get("undrawn")) for t,p in q.execute("select t,payload from event_row where run_id=4 and instance_id=? and type='chain' and json_extract(payload,'$.result')='joined' and json_extract(payload,'$.stops')=1 and t between ? and ?",(i,s,first))]
    o["lust_up"]=[round(S(t)) for t,sp,w in q.execute(f"select t,spell,what from member_aura where run_id=4 and guid=? and t between ? and ? and what=0 order by t",(tank,s,last)) if sp in LUST]
    o["blows"]=[]
    for t,g in dd:
        if t<first: continue
        c=collections.Counter(); 
        for x in tk:
            if x[1]==g and t-8000<=x[0]<=t+300: c[f"{x[2]}: {x[3]}"]+=100*x[4]/x[6]
        o["blows"].append((round(S(t),1),mem[g][1],[f"{a} {b:.0f}%" for a,b in c.most_common(4)]))
    return o
def main():
    J=[]; rep={}
    for db in ("lq17","lq18","lq19","lq20","lq21","lq22","lq23"):
        w,r=wipes(db)
        for k,x in w: J.append((db,k["key"][-2:] if len(k["key"])>2 else k["key"],x["t"])); rep[J[-1]]=(k,x)
    for x in (("lq19","ab",1155.7),("lq20","ba",1147.6),("lq23","ad",1208.0)):   # after the second the key could no longer be timed: not in the report
        J.append(x); rep[x]=(dict(deaths_list=[]),dict(place="ridge (after the report's cut)"))
    with ProcessPoolExecutor(8) as ex: R=list(ex.map(one,J))
    for j,o in zip(J,R): o["place"]=rep[j][1]["place"]; o["ready"]=[(round(d["t"]),d["member"],d.get("ready"),str(d.get("external_ready"))+" pressed "+str(d.get("pressed"))) for d in rep[j][0]["deaths_list"] if o["first"]-2<=d["t"]<=o["last"]+1]
    json.dump(R,open(OUT+"wipes.json","w"))
    return R
if __name__=="__main__": 
    for o in main(): print(o["db"],o["key"],o["kid"],o["place"],"first",o["first"],"wipe",o["wipe"],o["deaths"],o["tankpos"],o["alive"])
