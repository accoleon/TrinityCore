import sqlite3,json,sys
from collections import Counter
for name,db in [a.split("=") for a in sys.argv[1:]]:
    c=sqlite3.connect(f"file:{db}?mode=ro&immutable=1",uri=True)
    print("=====",name)
    for run,inst,start,kid in c.execute("select run_id,instance_id,started_ms,id from keystone_run").fetchall():
        who=dict(c.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))); nm=c.execute("select name from keystone_member where keystone_run=?",(kid,)).fetchone()[0][-2:]
        end=start+130000
        pulls=[(round((t-start)/1000),json.loads(p).get('chain'),json.loads(p).get('pack')) for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and type='chain' and payload like '%gathered%' and t<? order by t",(run,inst,end))]
        rows=[]
        for t,g,p in c.execute("select t,guid,payload from event_row where run_id=? and type='died' and t between ? and ? and guid in (%s) order by t"%",".join(map(str,who)),(run,start,end)):
            k=c.execute("select s.name,d.spell from damage_taken d left join unit s on s.id=d.source where d.run_id=? and d.guid=? and d.t between ? and ? order by d.killed desc,d.t desc limit 1",(run,g,t-1500,t+200)).fetchone()
            rows.append((round((t-start)/1000),who[g],k))
        print(nm,"gathered",pulls,"deaths",len(rows),rows)
