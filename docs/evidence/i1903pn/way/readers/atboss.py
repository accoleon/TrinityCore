# what else fought the party when the Sentinel of Winter (244100) was pulled, and when that died.  atboss.py DB [ROUTE]
import sqlite3,sys
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); route=sys.argv[2] if len(sys.argv)>2 else 'log-23320902'
for run,i,st in d.execute("select run_id,instance_id,started_ms from keystone_run where route=? order by instance_id",(route,)).fetchall():
    s=d.execute("select min(c.begin_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=244100",(run,i)).fetchone()[0]
    if not s: continue
    q=d.execute("select u.name,(c.begin_ms-?)/1000,(c.end_ms-?)/1000,begin_hp*100/max_hp,end_hp from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry!=244100 and u.guid like 'Creature%' and begin_ms<?+60000 and (end_ms is null or end_ms>?) order by begin_ms",(s,s,run,i,s,s)).fetchall()
    print(f'key {i}: Sentinel pulled {(s-st)/1000:.0f};',', '.join(f'{n} from {a} to {b}' for n,a,b,h,e in q) or 'alone')
