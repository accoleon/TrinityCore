"""whole.py DB: whole keys: the route's last snow field fights, where the tank stood each 5 s from the pull of the Frostfangs before the ridge to the ridge, and what joined."""
import sqlite3,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(R,)).fetchall():
    T,lab=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone();lab=lab[-2:]
    o=c.execute('select min(begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? and begin_x between 4455 and 4540 and begin_y between -5432 and -5285',(R,i,s)).fetchone()[0]
    if not o: print(lab,'no ridge');continue
    f=c.execute('select round((c.begin_ms-?)/1000.0),u.name,round(begin_x),round(begin_y),end_by,(end_ms-?)/1000 from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and begin_ms between ? and ? and begin_x>4400 and u.entry in(241876,241911,241874,241869,241872) order by begin_ms',(o,o,R,i,o-150000,o+3000)).fetchall()
    print('==',lab,'ridge',(o-s)//1000,' | '.join(f"{a:.0f} {n} ({x:.0f},{y:.0f}) {b} {e}" for a,n,x,y,b,e in f))
    p=c.execute('select (t-?)/1000,x/100,y/100 from member_sample where run_id=? and guid=? and t between ? and ? group by t/5000',(o,R,T,o-90000,o)).fetchall()
    print('   tank',' '.join(f"{t}:({x},{y})" for t,x,y in p))
