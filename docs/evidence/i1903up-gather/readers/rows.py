"""rows.py DB PARTY FROM TO [WIDTH]: the pull, way, carry, lead and stand rows of a party between two seconds of its key, runs of alike rows counted."""
import sqlite3,sys,json
db,name,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); w=int(sys.argv[5]) if len(sys.argv)>5 else 260
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
k,run,inst,st=c.execute("select id,run_id,instance_id,started_ms from keystone_run where id in (select keystone_run from keystone_member where name like ?)",('%'+name,)).fetchone()
M={g:r for g,r in c.execute('select guid,role||substr(name,1,3) from keystone_member where keystone_run=?',(k,))}
last=None;n=0
for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (feature in ('pull','way') or (feature='lead') or (feature='step' and type='hold')) and type not in ('stand_pack','kill','engaged') order by t",(run,inst,st+a*1000,st+b*1000)):
    j=json.loads(p); [j.pop(q,None) for q in ('group','instance_id','guid','members')]
    key=(g,f,ty,j.get('result'),j.get('reason'),j.get('spawn_id'))
    if key==last: n+=1; continue
    if n: print(f"          ... {n} more")
    last=key;n=0
    print(f"{(t-st)/1000:6.1f} {M.get(g,g)} {f}.{ty} {json.dumps(j,separators=(',',':'))[:w]}")
