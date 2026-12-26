"""live.py DB: per key now: clock, deaths, the tank's place, fights begun from the snow field on."""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0];now=c.execute('select max(t) from member_sample').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    M=c.execute('select guid,name,role,spec from keystone_member where keystone_run=?',(k,)).fetchall();T=next(m[0] for m in M if m[2]=='tank')
    p=c.execute('select x/100,y/100 from member_sample where guid=? and t<=? order by t desc limit 1',(T,now)).fetchone()
    f={}
    for t,n,e in c.execute('select begin_ms,u.name,u.entry from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and begin_ms>=? order by begin_ms',(R,i,s)): f.setdefault(''.join(w[0] for w in n.split()),[]).append((t-s)//1000)
    d=[((t-s)//1000,sp) for t,sp in c.execute("select t,(select spec from keystone_member m where m.guid=e.guid and keystone_run=?) from event_row e where run_id=? and instance_id=? and feature='death' and type='died'",(k,R,i)) if sp]
    print(M[0][1][-2:],(now-s)//1000,'tank',p,'dead',d,f)
