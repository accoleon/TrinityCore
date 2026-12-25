import sqlite3
from res import run
for f in('w2.db','w3.db'):
    d=sqlite3.connect(f); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]
    for x in run(f):
        i=x['inst']; st=d.execute("select started_ms from keystone_run where run_id=? and instance_id=?",(r,i)).fetchone()[0]
        o=[]
        for b,e,X,Y,by,g in d.execute("select begin_ms,end_ms,begin_x,begin_y,end_by,u.guid from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=245855 order by 1",(r,i)):
            if by=='evaded' and e-b<1000: continue
            s=(b-st)/1000; en=(e-st)/1000 if e else 9e9
            o.append(f"{g[-2:]}[{s:.0f}-{en:.0f}]"+('*' if s<x['pull'] and en>x['first']+2.5 else ''))
        print(f,x['route'],i,'first',x['first'],'pull',x['pull'],'window',x['window'],'d',x['deaths'],' '.join(o))
