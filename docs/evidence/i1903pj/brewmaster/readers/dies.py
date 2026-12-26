import sqlite3,json,collections as C,statistics as S
d=sqlite3.connect('pj.sqlite'); O=C.defaultdict(list)
for inst,st,ki,ru in d.execute('select instance_id,started_ms,id,run_id from keystone_run').fetchall():
    g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
    f=[t for t, in d.execute('select t from member_aura where guid=? and spell=120954 and what=0',(g,))]
    for t,p in d.execute("select t,payload from event_row where guid=? and type='wall_free' and t<?",(g,st+130000)):
        j=json.loads(p); w='pressed' if any(-100<=x-t<600 for x in f) else 'stands' if any(0<t-x<15000 for x in f) else 'none ready'
        k=d.execute('select min(t) from damage_taken where guid=? and killed=1 and t>=?',(g,t)).fetchone()[0]
        m=lambda q:0 if k and k<=t+q else min([x[0] for x in d.execute('select 100.0*hp/max_hp from member_sample where guid=? and t between ? and ?',(g,t,t+q))]+[x[0] for x in d.execute('select 100.0*hp/max_hp from damage_taken where guid=? and max_hp>0 and t between ? and ?',(g,t,t+q))] or [100])
        O[j['why'],w].append((round(j['hp_pct']),round(j['pool_pct']),round(m(2000)),round(m(4000))))
for k,v in sorted(O.items()): print(k,len(v),'median lowest health in 2 s',S.median(x[2] for x in v),'in 4 s',S.median(x[3] for x in v),'dead in 4 s',sum(x[3]<=0 for x in v),'under 20:',sum(x[3]<20 for x in v)); print('    (health, pool, lowest 2 s, lowest 4 s)',v)
