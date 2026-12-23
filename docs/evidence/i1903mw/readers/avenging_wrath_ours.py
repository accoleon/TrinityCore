import sqlite3,json,sys,collections as C
db=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
print(db.execute("select subsystem,feature,type,count(*) from event where feature='cooldown' group by 1,2,3").fetchall())
rows=db.execute("select run_id,guid,t,payload from event where feature='cooldown' and type='reserve' and payload like '%31884%'").fetchall()
print(len(rows),rows[:2]); print(C.Counter((json.loads(p).get('why') or json.loads(p).get('reason')) for *_,p in rows))
for run,g in db.execute("select distinct run_id,guid from event where feature='metrics' and type='aura' and payload like '%\"spell\":31884,%'").fetchall():
    n=sum(json.loads(p)['what']=='apply' for p, in db.execute("select payload from event where run_id=? and guid=? and feature='metrics' and type='aura' and payload like '%\"spell\":31884,%'",(run,g)))
    a,b=db.execute("select min(t),max(t) from event where run_id=? and guid=? and feature='damage' and type='done'",(run,g)).fetchone()
    print(run,g,'uses',n,'seconds',(b-a)//1000,'per min',round(n*60000/(b-a),2),'reserve rows',sum(1 for r in rows if r[0]==run and r[1]==g))
