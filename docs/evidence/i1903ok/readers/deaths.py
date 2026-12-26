# deaths to 130 s of key time by key with the killing blow and the largest source of the 6 s before; the tank's first death
import sqlite3,sys,json
db=sys.argv[1]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; N=dict(d.execute('select id,name from unit')); print('#',sys.argv[2]); tot={}
for ki,inst,st,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by 2',(run,)).fetchall():
    M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); G=','.join(map(str,M)); L={}; o=[]
    s=next((t for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t>=? order by t",(run,inst,st)) if json.loads(p)['result']=='stood'),None)
    for t,g,u,sp in d.execute(f'select t,guid,source,spell from damage_taken where run_id=? and killed=1 and guid in({G}) and t between ? and ? order by t',(run,st,st+130000)).fetchall():
        if t-L.get(g,-9e9)<8000: continue
        L[g]=t; x=d.execute('select source,spell,sum(health_removed) from damage_taken where run_id=? and guid=? and t between ? and ? group by 1,2 order by 3 desc limit 1',(run,g,t-6000,t)).fetchone()
        o.append(f"{(t-st)/1000:.0f} {M[g]} {N.get(u)} {sp} (most {N.get(x[0])} {x[1]} {round((x[2] or 0)/1000)}k)"+(' BEFORE THE STAND' if s and t<s else ''))
    tot[rt]=tot.get(rt,0)+len(o); print(' key',inst,rt[4:],len(o),'; '.join(o))
print(tot)
