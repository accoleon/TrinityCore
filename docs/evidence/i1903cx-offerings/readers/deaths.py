"""Members' deaths by second, per key, to 330 s.  deaths.py DB RUN"""
import sqlite3,sys
D,R=sys.argv[1],int(sys.argv[2]);c=sqlite3.connect(f'file:{D}?mode=ro',uri=True)
print(D.split('/')[-1],[len(set(round((t-s)/3000) for t, in c.execute("select t from damage_taken where run_id=? and instance_id=? and killed=1 and t<? and guid in(select guid from keystone_member where keystone_run=?)",(R,i,s+330000,k)))) and c.execute("select count(*) from damage_taken where run_id=? and instance_id=? and killed=1 and t<? and guid in(select guid from keystone_member where keystone_run=?)",(R,i,s+330000,k)).fetchone()[0] for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall()])
