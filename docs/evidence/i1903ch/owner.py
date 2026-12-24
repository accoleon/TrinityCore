import sqlite3,sys,json,math,collections
J="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/"
for S in sys.argv[1:]:
    c=sqlite3.connect(f"file:{S if '/' in S else J+S+'.sqlite'}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; tot=collections.Counter(); ks=collections.defaultdict(set)
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:r for g,r in c.execute("select guid,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g]][0]
        t0=c.execute("select min(begin_ms) from creature_combat join unit u on u.id=unit where run_id=? and instance_id=? and u.entry in(241809,241874,241872) and begin_y<-5540 and begin_x between 4240 and 4480",(run,i)).fetchone()[0]
        P=collections.defaultdict(dict)
        for t,g,x,y in c.execute("select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and hp>0 and t between ? and ?",(run,i,t0-20000,t0+40000)): P[(t-t0)//1000][g]=(x,y)
        for g in mem:
            if g==tk: continue
            O=[(-1e9,"")]
            for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and t between ? and ? and subsystem='Movement' and feature='owner'",(run,g,t0-40000,t0+40000)):
                d=json.loads(p); 
                if ty in("claim","release"): O.append(((t-t0)/1000,(d.get("owner","")+" "+str(d.get("caller",""))) if ty=="claim" else ""))
            for q in P:
                if g in P[q] and tk in P[q] and math.dist(P[q][g],P[q][tk])>20:
                    o=[o for t,o in O if t<=q][-1]; w="before" if q<0 else "after"; tot[w,o]+=1; ks[w,o].add(K)
    print(S,[(k,v,len(ks[k])) for k,v in tot.most_common(14)])
