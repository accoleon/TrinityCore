import sqlite3,sys,json
for db in ("w1","w2","w3"):
  c=sqlite3.connect(f"file:/home/accoleon/wowmidnight-runtime/cache/i1903co/{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]
  for K,(kid,i) in enumerate(c.execute("select id,instance_id from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
    tk=c.execute("select guid from keystone_member where keystone_run=? and role like '%ank%'",(kid,)).fetchone()[0]
    for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='pull' and type in('chain','capacity') order by t,id",(run,tk)):
        q=json.loads(p); r=q.get("result"); 
        if ty=="capacity" and r=="decide": print(db,K,t//1000%100000,"decide",q["chain"],q["candidates"],"chosen",q["chosen"],"ceil",q["ceiling"],q["route_pulls"],q["reason"],"forced",q["forced"],{k:v for k,v in q.items() if "death" in k})
        if ty=="chain" and (r=="joined" or r=="stop"): print("    ",db,K,t//1000%100000,r,q.get("why",""),q["chain"],{k:q.get(k) for k in("leg","legs","joined","fighting","undrawn","chance","stops","tank_hp_pct")})
