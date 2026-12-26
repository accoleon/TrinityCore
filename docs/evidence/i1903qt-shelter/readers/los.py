"""los.py DB..: casts of the healer refused for line of sight between a wind's start and its end, per wind of the ridge"""
import sys,sqlite3,json
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=c.execute('select max(run_id) from keystone_run').fetchone()[0]; n=0; hit=[]
    for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(R,)).fetchall():
        h=c.execute("select guid from keystone_member where keystone_run=? and role='healer'",(k,)).fetchone()[0]; W={}
        for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='hold' order by t",(R,i)):
            p=json.loads(p); W.setdefault(p['cycle'],t-(11200-p['ms_until_calm']))
        for q,w in W.items():
            n+=1; m=c.execute("select count(*),min(t) from event_row where run_id=? and guid=? and t between ? and ? and payload like '%LINE_OF_SIGHT%'",(R,h,w,w+11200)).fetchone()
            if m[0]: hit.append((i,q,round((w-s)/1e3),m[0]))
    print(f,'winds',n,'with a refusal for line of sight (key, wind, second, refusals)',hit)
