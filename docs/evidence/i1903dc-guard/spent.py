# guard_spent rows: what the member met in the 6 s after (lowest health, death), to judge the "dies" rule
import sqlite3,sys,json,collections
db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
r=db.execute("select max(run_id) from keystone_run").fetchone()[0]
C=collections.Counter(); byhp=collections.Counter()
for t,g,i,p in db.execute("select t,guid,instance_id,payload from event_row where run_id=? and type='guard_spent'",(r,)).fetchall():
    d=json.loads(p)
    lo=db.execute("select min(100.0*hp/max_hp) from member_sample where run_id=? and guid=? and t between ? and ? and max_hp>0",(r,g,t,t+4000)).fetchone()[0]
    pre=db.execute("select count(*) from event_row where run_id=? and guid=? and type in('defensive_order','external_order','cast') and t between ? and ?",(r,g,t-300,t+50)).fetchone()[0]
    fired=db.execute("select count(*) from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and json_extract(payload,'$.kind')='guard' and json_extract(payload,'$.state')='fired' and json_extract(payload,'$.spell')=?",(r,i,t-600,t+50,d['spell'])).fetchone()[0]
    who=db.execute("select group_concat(json_extract(payload,'$.kind')||':'||json_extract(payload,'$.state')) from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and json_extract(payload,'$.kind') in('defensive','external','cooldown') and json_extract(payload,'$.state')='fired' and json_extract(payload,'$.spell')=?",(r,i,t-600,t+300,d['spell'])).fetchone()[0]
    C['by plan itself' if fired else (who or 'row')]+=1
    if not fired: byhp[('hp>=90' if d['hp_pct']>=90 else 'hp60-90' if d['hp_pct']>=60 else 'hp<60','low<25' if lo is not None and lo<25 else 'low25-50' if lo is not None and lo<50 else 'low>=50', 'due<15s' if d['planned_in_ms']<15000 else 'later')]+=1
print(C); print(*sorted(byhp.items()),sep='\n')
