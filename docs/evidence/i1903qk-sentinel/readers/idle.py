"""idle.py DB RUN: per key the longest time with no creature in a fight with the party, and when it began."""
import sqlite3,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2])
end=d.execute('select max(t) from member_sample where run_id=?',(run,)).fetchone()[0]
for i,r,s,e in d.execute('select instance_id,route,started_ms,ended_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
    last,best,at=s,0,0
    for b,f in d.execute('select begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms>=? order by begin_ms',(run,i,s)).fetchall()+[(e or end,None)]:
        if b-last>best: best,at=b-last,last-s
        last=max(last,f or b)
    print(f'i{i}',r,'longest without a fight %.0f s, from %.0f s'%(best/1000,at/1000))
