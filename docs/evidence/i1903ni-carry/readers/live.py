# state of every key of the live archive: gate, carry, boss, deaths
import sqlite3,json,sys
A=sys.argv[1]; d=sqlite3.connect(f"file:{A}?mode=ro",uri=True)
run=d.execute("select max(run_id) from keystone_run").fetchone()[0]
mx=d.execute("select max(t) from event_row").fetchone()[0]
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    ev=d.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and subsystem='Group' and feature in('gate','pull') order by t",(run,inst)).fetchall()
    sp=ga=0; car=[]; done=None
    for t,f,ty,p in ev:
        if f=='gate' and ty=='use':
            j=json.loads(p)
            if j.get('result')=='used':
                if j['use_entry']==245821: sp+=1
                else: ga+=1
        elif f=='gate' and ty=='done': done=round((t-st)/1000)
        elif f=='pull' and ty=='carry':
            j=json.loads(p); car.append(f"{j['result']}@{(t-st)//1000}")
    c=d.execute("select u.name,(c.begin_ms-?)/1000,(c.end_ms-?)/1000 from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? order by c.begin_ms",(st,st,run,inst)).fetchall()
    k=[(t-st)//1000 for t, in d.execute("select distinct t from damage_taken where run_id=? and instance_id=? and killed=1",(run,inst))]
    print(f"{route} i{inst} clock {(mx-st)//1000} gathered {ga} placed {sp} gate {done} | carry {car[-6:]} | deaths {k}\n    ",'; '.join(f"{n[:12]} {a}..{b}" for n,a,b in c[:22]))
