# keys.py name=<archive>:<run>...: each key's end and its deaths to 2000 s
import sys,sqlite3,collections as C
for a in sys.argv[1:]:
    n,r=a.split('='); f,run=r.rsplit(':',1); d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); cols=[x[1] for x in d.execute('pragma table_info(keystone_run)')]; print(n)
    for row in d.execute('select * from keystone_run where run_id=? order by route,id',(run,)).fetchall():
        k=dict(zip(cols,row)); last={}; c=0
        for g,t in d.execute('select guid,t from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ? order by t',(run,k['instance_id'],k['started_ms'],k['started_ms']+2000000)):
            if t-last.get(g,-1e9)>5000 and d.execute('select 1 from keystone_member where keystone_run=? and guid=?',(k['id'],g)).fetchone(): c+=1; last[g]=t
        print('  ',k['route'],'key',k['id'],'deaths',c,{x:k[x] for x in k if x not in('id','run_id','instance_id','route','started_ms','map','level','payload') and k[x] is not None and not isinstance(k[x],bytes) and len(str(k[x]))<30})
