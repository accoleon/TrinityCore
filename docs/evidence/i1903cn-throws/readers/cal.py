import sys; sys.path.insert(0,'/tmp/i1903cn')
import sqlite3,collections,statistics as st
for n,run in (('lq17',4),('lq18',4),('w1',5)):
    q=sqlite3.connect(f"file:/tmp/i1903cn/{n}.sqlite?mode=ro",uri=True); D=collections.defaultdict(list)
    nm=dict(q.execute("select guid,substr(name,1,4) from keystone_member")); un={}
    unit={g:i for i,g in q.execute("select id,guid from unit")} if any(c[1]=='guid' for c in q.execute("pragma table_info(unit)")) else None
    name=dict(q.execute("select id,substr(name,1,4) from unit"))
    for t,i,g,d,a,mh in q.execute("select t,instance_id,guid,damage,absorbed,max_hp from damage_taken where run_id=? and spell=1234734 and damage+absorbed>0",(run,)).fetchall():
        r=[x for x in q.execute("select t,random_hit_pct,member from heal_projection where run_id=? and instance_id=? and t between ? and ?",(run,i,t-2500,t-50)) if name.get(x[2])==nm[g] and x[1]]
        if r: D[nm[g]].append((r[-1][1]/1000,100*(d+a)/mh,100*d/mh))
    print(n,{k:(len(v),'rnd med',round(st.median(x[0] for x in v)),'hit med',round(st.median(x[1] for x in v)),'health part med',round(st.median(x[2] for x in v)),'health part above rnd %',round(100*sum(x[2]>x[0] for x in v)/len(v)),'over by med',round(st.median(x[0]-x[2] for x in v),1)) for k,v in D.items() if k!='Kedr'})
q=sqlite3.connect("file:/tmp/i1903cn/w1.sqlite?mode=ro",uri=True)
for i in (6,1,3):
    print(i,[(round(100*(d+a)/m),round(m/1000)) for d,a,m in q.execute("select damage,absorbed,max_hp from damage_taken d join keystone_member k on k.guid=d.guid where spell=1234734 and instance_id=? and k.name like 'Goug%' order by t",(i,))])
