import sqlite3,sys
c=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
for k,run,a,b in c.execute('select id,run_id,started_ms,ended_ms from keystone_run').fetchall():
    b=b or a+2100000
    G=','.join(str(g) for g, in c.execute('select guid from keystone_member where keystone_run=?',(k,)))
    n=c.execute('select name from keystone_member where keystone_run=? limit 1',(k,)).fetchone()[0][-2:]
    ts=sorted({t for q in ('member_sample','damage_taken','damage_done') for t, in c.execute(f'select t from {q} where run_id={run} and guid in ({G}) and t between {a} and {b}')})
    g=[((x-a)/1000,y-x) for x,y in zip(ts,ts[1:]) if y-x>=1000]
    if g: print(n,'gaps (second, ms)',g)
