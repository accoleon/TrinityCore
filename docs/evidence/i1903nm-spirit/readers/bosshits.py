# hits of the boss's spells on members, ours
import sqlite3,sys,collections as C,statistics as S
B={241812}
for f in ('w2.db','w3.db'):
    d=sqlite3.connect(f); r=d.execute("select max(run_id) from keystone_run").fetchone()[0]
    fights=d.execute("select c.instance_id,min(c.begin_ms),max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where run_id=? and u.entry=241812 group by 1",(r,)).fetchall()
    tot=sum((e or b)-b for _,b,e in fights)/1000; A=C.defaultdict(list)
    for i,b,e in fights:
        if not e: continue
        for sp,en,ki,am,g,t in d.execute("select t.spell,u.entry,t.kind,t.health_removed+t.absorbed,t.guid,t.t from damage_taken t left join unit u on u.id=t.source where t.run_id=? and t.instance_id=? and t.t between ? and ?",(r,i,b,e)): A[(sp,en)].append((am or 0,g,t,ki))
    print(f,'fight s',round(tot))
    for k,v in sorted(A.items(),key=lambda z:-sum(a[0] for a in z[1]))[:16]: print('  ',k,v[0][3],'n/min',round(len(v)*60/tot,1),'median',round(S.median(a[0] for a in v)/1e3),'k max',round(max(a[0] for a in v)/1e3),'k dps',round(sum(a[0] for a in v)/tot/1e3),'k')
