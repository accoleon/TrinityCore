import sqlite3,sys,json,math,collections
# what the members over 25 yd are doing between a gather's begin and stand (second gather: begin 95..200)
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; A,B=map(int,sys.argv[2:4]); tot=collections.Counter()
for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
    mem={g:(n[:4],r) for g,n,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g][1]][0]
    ev=[((t-s)/1000,json.loads(p)) for t,p in c.execute("select t,payload from event_row where guid=? and t between ? and ? and run_id=? and feature='pull' and type='chain'",(tk,s+A*1000,s+B*1000,run))]
    bs=[t for t,d in ev if d.get("result")=="begin"]; 
    if not bs: print(K,"none"); continue
    b=bs[0]; e=[t for t,d in ev if d.get("result")=="stand" and t>b+3]; e=e[0] if e else b+40
    P=collections.defaultdict(dict); 
    for t,g,x,y in c.execute("select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and t between ? and ?",(run,i,s+b*1000-2000,s+e*1000)): P[(t-s)//1000][g]=(x,y)
    for g in mem:
        if g==tk: continue
        rows=[((t-s)/1000,f"{a}.{f}.{ty}",json.loads(p)) for t,a,f,ty,p in c.execute("select t,subsystem,feature,type,payload from event_row where guid=? and t between ? and ? and run_id=? and (feature in('way','gate','passage','boon','offering','pull','prep','owner','errand') or subsystem in('Movement','Items'))",(g,s+b*1000-15000,s+e*1000,run))]
        far=[q for q in range(int(b),int(e)) if g in P[q] and tk in P[q] and math.dist(P[q][g],P[q][tk])>25]
        if len(far)>5: print(K,mem[g][0],f"{len(far)}/{int(e-b)} s far; first {far[0]} at {P[far[0]][g][0]:.0f},{P[far[0]][g][1]:.0f}"," | ".join(f"{t:.0f} {n} {d.get('result') or d.get('owner') or ''} {d.get('at') or d.get('why') or d.get('reason') or ''} {d.get('spawn_id','')}" for t,n,d in rows[-9:])[:520])
