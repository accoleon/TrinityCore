# deaths before the first boss fight up to 150 s and 400 s of the key, by route, and members per wave
import sqlite3,sys,os
for f in sys.argv[1:]:
    db=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=db.execute("select max(run_id) from keystone_run").fetchone()[0]; out=[]
    for i,r,s in db.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route",(R,)).fetchall():
        if not s: continue
        e=db.execute("select min(opened_ms) from encounter where run_id=? and instance_id=? and name like '%Hoard%'",(R,i)).fetchone()[0] or 1<<60
        d=[(t-s)/1000 for (t,) in db.execute("select t from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t<?",(R,i,e))]
        end=(db.execute("select max(t) from event_row where run_id=? and instance_id=?",(R,i)).fetchone()[0]-s)/1000
        out.append((r,sum(x<=130 for x in d),sum(x<=400 for x in d),round(end)))
    print(os.path.basename(f),'deaths by 130 s:',sum(x[1] for x in out),'by 400 s:',sum(x[2] for x in out)); [print('    ',*x) for x in out]
