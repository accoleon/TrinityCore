import sqlite3,json,collections as C
c=sqlite3.connect('file:kd.sqlite?mode=ro',uri=True)
rows=c.execute("select run_id,guid,t from event where run_id in(8,12,13,15) and type='engage' and payload like '%\"entry\":244889%'").fetchall()
for run,g,t in rows:
    q=[(round((u-(json.loads(p).get('read_ms') or 0)-t)/1000,1),json.loads(p)['spell']) for u,p in c.execute("select t,payload from event where run_id=? and guid=? and type in('cast_verified','cast_unverified') and t between ? and ?",(run,g,t-330000,t+100000))]
    if not any(s==51690 or s==13750 for _,s in q): continue
    first=q[0][0]
    print(run,g,'rows from',first,{n:[u for u,s in q if s==i] for n,i in(('Prep',1277933),('KS',51690),('AR',13750))},'ends',[(round((u-t)/1000),json.loads(p)['entry']) for u,p in c.execute("select t,payload from event where run_id=? and guid=? and type='fight_end' and t between ? and ?",(run,g,t-330000,t+110000))])
