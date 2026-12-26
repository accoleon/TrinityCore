"""The capacity decisions on the way and at the start: decide.py DB RUN|0 ROUTE"""
import sqlite3,sys,json
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]) or d.execute('select max(run_id) from keystone_run').fetchone()[0]
for i,st in d.execute('select instance_id,started_ms from keystone_run where run_id=? and route=?',(run,sys.argv[3])).fetchall():
    b=[d.execute("select min(begin_ms),max(end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=?",(run,i,e)).fetchone() for e in (241812,244100)]
    f=lambda t:(t-st)/1000 if t else 0
    print('## key',i,'hoardmonger',f(b[0][0]),f(b[0][1]),'sentinel',f(b[1][0]))
    a=f(b[0][1])
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='capacity' and feature='pull' order by t",(run,i)):
        j=json.loads(p)
        if j['result']=='decide': print(f"  {f(t):6.0f} (+{f(t)-a:.0f}) DEC {j['route_pulls']} n{j['chosen']} beside {j['beside']} fought {j['fought_s']:.0f} arrive {j['arrive_s']:.0f} kill {j['proj_kill_s']:.0f} {j['reason']} {j['spare_why']} spare {j['spare_s']:.0f} cand [{j['candidates']}] refused [{j['refused']}] parts {j['parts']}")
        elif j['result']=='none_beside': print(f"  {f(t):6.0f} (+{f(t)-a:.0f}) NONE cand [{j['candidates']}] refused [{j['refused']}]")
        elif j['result']=='outcome': print(f"  {f(t):6.0f} (+{f(t)-a:.0f})    out {j['outcome']} chosen {j['chosen']} alive {j['alive']} fight {j['fight_s']:.0f} proj {j['proj_kill_s']:.0f}")
