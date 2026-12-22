import sqlite3,json,time,collections as C,sys
c=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/evidence/i1903kd/work/js/kd2.sqlite?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot'))
for t,g in c.execute("select t,guid from event where run_id=8 and type='died' order by t").fetchall():
    h=C.Counter()
    for p, in c.execute("select payload from event where run_id=8 and guid=? and type='taken' and t between ? and ?",(g,t-6000,t+60)):
        d=json.loads(p); 
        if d.get('damage'): h[d['source'],d['spell']]+=round(d['damage']/1e3)
    near=[json.loads(p) for p, in c.execute("select payload from event where run_id=8 and type='kick_left_to_reflect' and t between ? and ?",(t-15000,t))]
    print(time.strftime('%H:%M:%S',time.localtime(t/1000)),N[g],h.most_common(4),'left',len(near))
print(c.execute("select count(*) from event where run_id=8 and type='kick_left_to_reflect'").fetchone(), c.execute("select json_extract(payload,'$.caster_entry'),json_extract(payload,'$.spell'),count(*) from event where run_id in(7,8) and type='kick_left_to_reflect' group by 1,2").fetchall(), c.execute("select json_extract(payload,'$.outcome'),json_extract(payload,'$.spell'),count(*) from event where run_id in(7,8) and type='taken' and payload like '%reflect%' group by 1,2").fetchall())
