import sqlite3,collections as C
B=C.defaultdict(lambda:[0]*6)
for db in('oq','or','pc'):
    d=sqlite3.connect(db+'.sqlite')
    for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
        g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
        k=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1',(ru,g)).fetchone()[0] or st+130000
        rel=[t for t, in d.execute("select t from event_row where instance_id=? and type='stand' and payload like '%relief_run%'",(inst,))]
        for s in range(50,110):
            a=st+s*1000
            if a+1000>k: break
            z=next((int((a-t)//3000) for t in rel if 0<=a-t<15000),None)
            key='none in 15 s' if z is None else f'{z*3:2d}-{z*3+3} s after'
            n,l,h=d.execute("select count(*),coalesce(sum(original>0),0),coalesce(sum(original),0) from damage_taken where run_id=? and guid=? and spell=0 and t>=? and t<?",(ru,g,a,a+1000)).fetchone()
            x=d.execute("select coalesce(sum(amount),0) from damage_done where run_id=? and guid=? and t>=? and t<?",(ru,g,a,a+1000)).fetchone()[0]
            hr=d.execute("select coalesce(sum(health_removed),0) from damage_taken where run_id=? and guid=? and t>=? and t<?",(ru,g,a,a+1000)).fetchone()[0]
            for i,v in enumerate((1,n,l,h/1e3,hr/1e3,x/1e3)): B[key][i]+=v
print('seconds swings landed swing-k health-k tank dps-k')
for k in sorted(B): v=B[k]; print(f'{k:14}',v[0],*(round(q/v[0],2) for q in v[1:]))
