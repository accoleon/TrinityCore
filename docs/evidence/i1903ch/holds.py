"""holds.py SET...: what holds each member over 20 yd from the tank, from 20 s before the first hit on a snow-field creature until the tank and all living members stand together (or +90 s)."""
import sqlite3,sys,json,math,collections,bisect
J="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/"
SNOW=(241874,241876,241872,241911,241809,241808)
def path(s): return s if "/" in s else J+s+".sqlite"
for S in sys.argv[1:]:
    c=sqlite3.connect(f"file:{path(S)}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]
    tot=collections.Counter(); keys=collections.defaultdict(set); n=0; secs=0
    print("==",S)
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:(nm[:4],r) for g,nm,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}
        tk=[g for g,(a,r) in mem.items() if "ank" in r][0]
        f=c.execute("select min(begin_ms) from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and u.entry in(241809,241874,241872) and begin_y<-5540 and begin_x between 4240 and 4480",(run,i)).fetchone()[0]
        if not f: print("key",K,"no snow field"); continue
        t0=f; P=collections.defaultdict(dict)
        for t,g,x,y,hp in c.execute("select t,guid,x/100.0,y/100.0,hp from member_sample where run_id=? and instance_id=? and t between ? and ?",(run,i,t0-25000,t0+95000)): P[(t-t0)//1000][g]=(x,y,hp)
        ev=collections.defaultdict(list); ch=[]
        for g in mem:
            for t,ft,ty,p in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and run_id=? and ((subsystem='Group' and feature in('pull','way')) or (subsystem='Dungeon' and type='order'))",(g,t0-60000,t0+95000,run)):
                d=json.loads(p); d["_t"]=(t-t0)/1000; d["_k"]=ft+"."+ty
                if d["_k"]=="way.round": ev[g,"way"].append(d)
                elif d.get("result")=="member_wait": ev[g,"wait"].append(d)
                elif d["_k"]=="pull.chain" and g==tk: ch.append(d)
        def last(k,t):
            r=[d for d in ev[k] if d["_t"]<=t]; return r[-1] if r else None
        stand=[d["_t"] for d in ch if d["result"] in("stand",) and d["_t"]>0]; stand=stand[0] if stand else None
        rg=[d["_t"] for d in ch if d["result"]=="stop" and d["_t"]>0]; stops=[(round(d["_t"]),d.get("why"),round(d.get("tank_hp_pct",0))) for d in ch if d["result"]=="stop" and d["_t"]>0][:2]
        ends=[(round(d["_t"]),d["result"]) for d in ch if "stop_yd" in d and d["_t"]>0]
        res=collections.Counter(); arrived=None
        for sec in range(-20,91):
            if tk not in P[sec]: continue
            T=P[sec][tk]; liv=[g for g in mem if g!=tk and g in P[sec] and P[sec][g][2]>0]
            ds=[math.dist(P[sec][g][:2],T[:2]) for g in liv]
            if stand and sec>=stand and (not ds or max(ds)<20): arrived=sec; break
            fp=[d for d in ch if d["result"]=="party_approach" and d["_t"]<=sec]; 
            for g,d in zip(liv,ds):
                secs+=1
                if d<=20: continue
                w=last((g,"way"),sec); m=last((g,"wait"),sec); led=w and w["result"] not in("clear","out","moved","rests","errand","walked_end","let_go") 
                prev=P[sec-2].get(g) if sec-2 in P else None; mv=math.dist(prev[:2],P[sec][g][:2])/2 if prev else 0
                still="stands" if mv<1 else "walks"
                pt=P[sec-2].get(tk) if sec-2 in P else None
                if led: k=("way-lane "+w["result"]+(" patrol" if w.get("patrol") else ""),still,str(w.get("spawn_id")))
                elif [e for e in ends if e[0]<=sec]: k=("gather over, walks/fights itself",still,"")
                elif m: 
                    back=""
                    if prev and pt and math.dist(P[sec][g][:2],T[:2])-math.dist(prev[:2],T[:2])>0 and m["at"]=="stand" and mv>3 and math.dist(P[sec][g][:2],(4420,-5515))>math.dist(prev[:2],(4420,-5515))-1: back=" (not nearer the stand)"
                    k=("chain "+m["at"]+back,still,"")
                else: k=("none",still,"")
                res[k]+=1; tot[k]+=1; keys[k].add(K)
        print("key",K,"clock",round((t0-s)/1000),"stand",stand and round(stand),"arrived",arrived,"stops",stops,"end",ends[:1]," ".join(f"{k[0]}/{k[1]}{'/'+k[2] if k[2] else ''}:{v}" for k,v in res.most_common(4)))
    print("member-seconds",secs,"over 20 yd",sum(tot.values()))
    for k,v in tot.most_common(16): print(f"{v:5d} {len(keys[k])} keys",*k)
