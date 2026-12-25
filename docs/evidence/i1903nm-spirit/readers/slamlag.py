# ms from the slam's cast order/creature sample end to its damage, and every cone_stand end
import sqlite3
for f in('w2.db','w3.db'):
    d=sqlite3.connect(f); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]
    for i,t,s,g in d.execute("select instance_id,t,spell,guid from damage_taken where run_id=? and spell in(1235129,1234021)",(r,)).fetchall():
        bs=d.execute("select t,spell from creature_sample c join unit u on u.id=c.unit where run_id=? and instance_id=? and u.entry=241812 and t between ? and ? order by t",(r,i,t-6000,t)).fetchall()
        c=[a for a,b in bs if b==s]; print(f,i,s,'first cast sample',c and c[0]-t,'last',c and c[-1]-t)
