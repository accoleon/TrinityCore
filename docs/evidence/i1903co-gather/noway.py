import sqlite3,sys,json
SN=(241874,241876,241872,241911)
for db in sys.argv[1:]:
  c=sqlite3.connect(f"file:/home/accoleon/wowmidnight-runtime/cache/i1903co/{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un=dict(c.execute("select id,entry from unit"))
  for K,(kid,i) in enumerate(c.execute("select id,instance_id from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
    tk=c.execute("select guid from keystone_member where keystone_run=? and role like '%ank%'",(kid,)).fetchone()[0]
    b=[x for u,x in c.execute("select unit,begin_ms from creature_combat where run_id=? and instance_id=?",(run,i)) if un[u] in SN]
    if not b: continue
    t0=min(b); eng={}
    print("==",db,"key",K)
    for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and guid=? and feature='pull' and type in('chain','approach','engaged') and t between ? and ? order by t,id",(run,tk,t0-3000,t0+75000)):
        q=json.loads(p); T=(t-t0)/1000
        if ty=="engaged": eng.setdefault(q["spawn_id"],T); continue
        r=q.get("result")
        if ty=="chain" and r in("defer","skip","straggler_left","done","joined_all") : print(f" {T:+.1f} chain {r} {q.get('why','')} {q.get('spawn_id')} {q.get('name')} | {q.get('tried','')[-230:]}")
        if ty=="approach" and r not in("detour","straight"): print(f" {T:+.1f} approach {r} {q.get('when')} head {q.get('head_spawn')} {q.get('head_yd',0):.0f}yd on_way {q.get('on_way_spawn')} drawn={q.get('on_way_spawn') in eng} | {q.get('tried','')[-200:]}")
    print("  engaged:",sorted((round(v,1),k-12195000) for k,v in eng.items()))
