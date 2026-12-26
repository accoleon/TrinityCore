"""patrol.py DB: the walking pair at the ridge pull: where it stood when the first Frigid Mauler was struck, and which spells the tank cast in the 2 s before."""
import sqlite3,json,sys,math
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
U={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    T,lab=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone();lab=lab[-2:]
    o=c.execute('select min(begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and begin_x between 4455 and 4540 and begin_y between -5432 and -5285',(R,i,s)).fetchone()[0]
    d=c.execute('select t,spell,target from damage_done where run_id=? and guid=? and t between ? and ? order by t limit 8',(R,T,o-600,o+900)).fetchall()
    cs=[json.loads(p).get('spell') for p, in c.execute("select payload from event_row where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(R,T,o-2500,o+1200))]
    print(lab,round((o-s)/1000),'blows',[(round((t-o)/1000,1),sp,U.get(u,(0,'?'))[1]) for t,sp,u in d],'casts',cs)
