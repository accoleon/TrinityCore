import sqlite3
d=sqlite3.connect('file:og.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
T=1798235594128+556800
g=[g for g,s in d.execute('select m.guid,m.spec from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=? and k.instance_id=4',(run,))]
q=','.join(map(str,g))
print(d.execute(f"select u.name,x.spell,count(*),sum(health_removed) from damage_taken x left join unit u on u.id=x.source where run_id=? and x.guid in({q}) and t between ? and ? group by 1,2 order by 4 desc limit 15",(run,T-20000,T+5000)).fetchall())
for (r,) in d.execute("select distinct payload->>'entry'||' '||(payload->>'target')||' '||(payload->>'aura_id') from event_row where run_id=? and payload like '%interference_close%'",(run,)): print(r)
