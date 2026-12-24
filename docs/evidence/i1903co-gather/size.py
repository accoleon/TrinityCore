"""size.py NAME=DB...: per key, every creature of the instance (not the snow field's entries alone) that joined from 10 s before the first snow-field hit to +60 s, the most alive at once in that time, what the capacity chose for chain 1160 and which way fixes ran."""
import sqlite3,sys,json
SN=(241874,241876,241872,241911)
for a in sys.argv[1:]:
    w,db=a.split("="); c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un=dict(c.execute("select id,entry from unit"))
    for k,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        cc=c.execute("select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=?",(run,i)).fetchall(); t0=min(b for u,b,e in cc if un[u] in SN)
        near=[(b,e) for u,b,e in cc if b<=t0+60000 and (e is None or e>t0)]
        most=max(sum(b<=t and (e is None or e>t) for b,e in near) for t in range(t0,t0+60000,500))
        q=[json.loads(p) for p, in c.execute("select payload from event_row where run_id=? and feature='pull' and type in('capacity','chain','approach') and t between ? and ? order by t",(run,t0-30000,t0+90000)) if f'"instance_id":{i},' in p]
        d=[f"{x['chosen']}/{x['ceiling']}" for x in q if x.get("result")=="decide" and x.get("chain")==1160]
        w5=[round((t-t0)/1000,1) for t, in c.execute("select t from damage_taken where run_id=? and spell=1252825 and guid in (select guid from keystone_member where keystone_run=?) and t between ? and ? order by t",(run,kid,t0-10000,t0+150000))]
        print(w,"key",k,"fighting by +60 s:",len(near),"most at once:",most,"chosen:",*d,"past the drawn:",sum('past the drawn' in str(x.get('tried','')) and x.get('result')=='detour' for x in q),"joined_first:",sum(x.get('result')=='joined_first' for x in q),"pauses to the stand:",sum(x.get('result')=='pause' and bool(x.get('to_stand')) for x in q),"wind ticks at",w5)
