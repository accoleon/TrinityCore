"""stalls.py FILE.sqlite...: the seconds of a key at which 1000 ms and more lie between two rows of its party, and how long."""
import sqlite3,sys,pathlib
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for k,run,s in c.execute('select id,run_id,started_ms from keystone_run').fetchall():
        m=c.execute('select guid,name from keystone_member where keystone_run=?',(k,)).fetchall();G=','.join(str(g) for g,_ in m)
        ts=sorted({t for q in('member_sample','damage_taken','damage_done') for t, in c.execute(f'select t from {q} where run_id={run} and guid in ({G}) and t between {s} and {s+340000}')})
        o=[(round((b-s)/1000),b-a) for a,b in zip(ts,ts[1:]) if b-a>=1000]
        if o: print(pathlib.Path(f).stem,m[0][1][-2:],o)
