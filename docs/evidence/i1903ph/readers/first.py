# first.py DB RUN INST ENTRY-LOWS(hex,..) A B: first contacts party->unit, with caster position
import sys,sqlite3
a=sys.argv; d=sqlite3.connect(f'file:{a[1]}?mode=ro',uri=True); st,=d.execute('select started_ms from keystone_run where run_id=? and instance_id=?',a[2:4]).fetchone(); N=dict(d.execute('select guid,spec from keystone_member'))
for lo in a[4].split(','):
    for r in d.execute("select t,d.guid,spell,amount,d.x/100.0,d.y/100.0 from damage_done d join unit u on u.id=target where run_id=? and instance_id=? and u.guid like '%'||? and t between ? and ? order by t limit 4",(a[2],a[3],lo,st+float(a[5])*1000,st+float(a[6])*1000)): print(lo,'%.1f'%((r[0]-st)/1000),N[r[1]],r[2:])
    for r in d.execute("select t,d.guid,spell,outcome,d.x/100.0,d.y/100.0 from damage_taken d join unit u on u.id=source where run_id=? and instance_id=? and u.guid like '%'||? and t between ? and ? order by t limit 2",(a[2],a[3],lo,st+float(a[5])*1000,st+float(a[6])*1000)): print('   took',lo,'%.1f'%((r[0]-st)/1000),N[r[1]],r[2:])
