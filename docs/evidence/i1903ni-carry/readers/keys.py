import sqlite3,json,sys
for s in ('mb','nd'):
    d=sqlite3.connect(s+'.db')
    print('==',s,d.execute("select run_id,started_ms,build from run").fetchall())
    bossu=[r[0] for r in d.execute("select id from unit where entry=241812")]
    for k in d.execute("select id,run_id,instance_id,level,party,route,started_ms,result,deaths,forces from keystone_run where map=(select map from keystone_run group by map order by count(*) desc limit 1) order by started_ms"):
        inst=k[2]; st=k[6]
        cc=d.execute("select c.begin_ms,c.end_ms,c.end_by,c.begin_hp*1.0/c.max_hp,c.end_hp*1.0/c.max_hp from creature_combat c join unit u on u.id=c.unit where c.instance_id=? and u.entry=241812 order by 1",(inst,)).fetchall()
        print(k[1:6],k[7:], [(round((a-st)/1000),round((b-st)/1000) if b else None,e,round(eh or 0,2)) for a,b,e,h,eh in cc])
        for t,p in d.execute("select t,payload from event_row where instance_id=? and subsystem='Group' and feature='pull' and type='carry' and t>=? order by t",(inst,st)):
            j=json.loads(p)
            if j.get('boss')==241812 and j['result'] not in('neighbour_waits','pull_in','pull_in_failed','defer'):
                print('   ',round((t-st)/1000),{a:b for a,b in j.items() if a not in('group','instance','boss','key_level','carry','found')})
