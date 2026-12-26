# every death of the keys: key second, member, what killed it, its place.   deaths.py DB [FROM_SECOND]
import sqlite3,sys
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); lo=float(sys.argv[2]) if len(sys.argv)>2 else 0
for k,run,i,st in d.execute("select id,run_id,instance_id,started_ms from keystone_run where route='log-23320902' order by instance_id").fetchall():
    q=d.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=241812 and killer is not null",(run,i)).fetchone()[0]
    s=d.execute("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=244100",(run,i)).fetchone()[0]
    f=lambda t:'-' if not t else f'{(t-st)/1000:.0f}'
    print(f'key {i}: The Hoardmonger dead {f(q)}, Sentinel of Winter pulled {f(s)}')
    for t,n,ro,u,sp,x,y in d.execute("""select t,(select name from keystone_member where keystone_run=? and guid=x.guid),(select role from keystone_member where keystone_run=? and guid=x.guid),
        (select name from unit where id=source),spell,x/100,y/100 from damage_taken x where run_id=? and instance_id=? and killed=1 order by t""",(k,k,run,i)):
        if (t-st)/1000>=lo: print(f'  {(t-st)/1000:7.1f} {n} {ro} {sp or "melee"} {u} {x},{y}')
