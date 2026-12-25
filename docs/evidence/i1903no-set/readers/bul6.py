import sqlite3,collections
db=sqlite3.connect('file:/tmp/nl/w/bots-events.sqlite?mode=ro',uri=True)
run=db.execute('select max(run_id) from keystone_run').fetchone()[0]
for i,s,k,rt in db.execute("select instance_id,started_ms,id,route from keystone_run where run_id=?",(run,)).fetchall():
    M={g:(sp) for g,sp in db.execute("select guid,spec from keystone_member where keystone_run=?",(k,))}
    P=[sp for sp in M.values() if sp in(65,66)]
    if not P: continue
    A=db.execute("select t,guid,spell,duration_ms,caster from member_aura where run_id=? and instance_id=? and what=0 and spell in (432496,432502) and t between ? and ? order by t",(run,i,s,s+300000)).fetchall()
    c=collections.defaultdict(list)
    for t,g,sp,d,ca in A: c[ca].append(((t-s)/1000,M.get(g),sp))
    U=dict(db.execute('select id,name from unit where id in (%s)'%','.join(str(x) for x in c if x) ).fetchall()) if c else {}
    for ca,l in c.items():
        ev=sorted({(round(t),sp) for t,g,sp in l}); print(rt[-8:],i,P,'caster',M.get(ca,U.get(ca,ca)),'events 300 s:',len(ev),ev[:26])
