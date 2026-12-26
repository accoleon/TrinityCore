"""deaths.py DB [CUT]: every death with its second, member, the three largest hits of its last 3 s and the row the log wrote for it."""
import sqlite3,sys,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); CUT=float(sys.argv[2]) if len(sys.argv)>2 else 420
U={i:n for i,n in c.execute('select id,name from unit')}
for k,run,st in c.execute('select id,run_id,started_ms from keystone_run').fetchall():
    M={g:(n,s) for g,n,s in c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,))}
    for t,g,f,p in c.execute(f"select t,guid,feature,payload from event_row where run_id=? and type='died' and guid in ({','.join(map(str,M))}) and t between ? and ? order by t",(run,st,st+CUT*1000)).fetchall():
        b=[(U.get(s),sp,a,round((x-t)/1000,1)) for x,s,sp,a in c.execute('select t,source,spell,damage from damage_taken where run_id=? and guid=? and t between ? and ? order by damage desc limit 3',(run,g,t-3000,t+50))]
        print(round((t-st)/1000,1),*M[g],b,f,p)
