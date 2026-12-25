# the seconds before a wipe: orders, freeing casts, dispels, each member's health every 5 s and what took it. usage: wipe.py DB RUN KEY FROM TO
import sqlite3,json,sys,collections as C
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run,inst,a,z=map(int,sys.argv[2:6])
kid,st=d.execute("select id,started_ms from keystone_run where run_id=? and instance_id=?",(run,inst)).fetchone(); R=[]
cols=[c[1] for c in d.execute("pragma table_info(damage_taken)")]; A='amount' if 'amount' in cols else next(c for c in cols if 'dam' in c or 'taken' in c or 'total' in c)
for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and t between ? and ? and (instance_id=? or type='root_wave') and type in('root_wave','root_free','dispel_cast') order by t",(run,st+a*1000,st+z*1000,inst)):
    j=json.loads(p)
    if ty=='root_wave' and j['instance_id']!=inst: continue
    R.append((round((t-st)/1000,1),ty,{k:j[k] for k in('name','spell','target','both','held','strike_ms','ready') if k in j}))
for g,n,ro in d.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,)).fetchall():
    for s in range(a,z,5):
        q=d.execute("select hp,max_hp from member_sample where run_id=? and guid=? and t>=? order by t limit 1",(run,g,st+s*1000)).fetchone()
        dm=C.Counter({k:v for k,v in d.execute(f"select spell,sum({A}) from damage_taken where run_id=? and guid=? and t between ? and ? group by 1",(run,g,st+s*1000,st+s*1000+4999))})
        R.append((s,'hp',n[:7],ro,q and q[1] and round(100*q[0]/q[1]),{k:f'{v/q[1]:.0%}' for k,v in dm.most_common(4)} if q and q[1] else ''))
for r in sorted(R,key=lambda r:r[0]): print(*r)
