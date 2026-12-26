# every creature that began to fight before the stand and whose first victim was a damage dealer, by route
import sqlite3,json,sys
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; print('#',sys.argv[2]); n=0
for ki,inst,st,r in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by route,2',(run,)).fetchall():
    M={a:s for a,s in d.execute("select name,role from keystone_member where keystone_run=?",(ki,))}
    s=d.execute("select min(t) from event_row where run_id=? and instance_id=? and type='burst_window' and payload like '%\"stood\"%' and t>?",(run,inst,st)).fetchone()[0] or st+60000
    for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='engaged' and t between ? and ? order by t",(run,inst,st,s)):
        j=json.loads(p)
        if 'amage' in str(M.get(j.get('victim'))) or str(M.get(j.get('victim'))).lower() in('dps','dd'): n+=1; print(' ',r,'key',inst,round((t-st)/1000,1),j.get('name'),j.get('entry'),'spawn',j.get('spawn_id'),'victim',j['victim'],'in_pack',bool(j.get('in_pack')))
print(n, sorted(set(M.values())))
