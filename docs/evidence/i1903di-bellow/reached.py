# seconds of the key at which each party's first fight with The Hoardmonger opened; the live slice's own database, read only
import sqlite3,sys
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
now=db.execute("select max(t) from event_row where run_id=?",(R,)).fetchone()[0]
for k,i,r,s,l,res in db.execute("select id,instance_id,route,started_ms,level,result from keystone_run where run_id=? order by id",(R,)).fetchall():
    e=db.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name like '%Hoard%' order by opened_ms",(R,i)).fetchall()
    print(k,r,l,res,'clock',round((now-s)/1000) if s else None,[(round((a-s)/1000),round((b-a)/1000) if b else None,x) for a,b,x in e])
