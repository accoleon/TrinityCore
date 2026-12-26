"""leaving.py ARCHIVE [PREFIX]: the end of the snow field per key: deaths of its last three creatures (seconds of the key, their health 10 s before), the passage's steps, and the storm that comes next."""
import sys,json,sqlite3
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for k,run,ins,s0 in c.execute('select id,run_id,instance_id,started_ms from keystone_run order by instance_id').fetchall():
    m=c.execute("select guid,name from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
    if not m: continue
    P=[(t,ty,json.loads(p)) for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='passage' order by t",(run,ins))]
    e=next((t for t,ty,p in P if ty=='result' and p.get('result')=='passed' and p.get('before_pull') in(25,24,26)),None)
    if not e: continue
    S=lambda t:round((t-s0)/1000)
    K=c.execute("select unit,end_ms from creature_combat where run_id=? and instance_id=? and end_ms between ? and ? and begin_ms<? order by end_ms desc limit 3",(run,ins,e-90000,e,e)).fetchall()
    L=[]
    for u,x in reversed(K):
        h=c.execute('select 100.0*hp/max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1',(run,ins,u,x-10000)).fetchone()
        L.append((S(x),c.execute('select name from unit where id=?',(u,)).fetchone()[0],h and round(h[0])))
    st=[(S(t),ty,p.get('step') or p.get('result') or '',p.get('ms')) for t,ty,p in P if e-80000<t<=e and ty in('begin','step','hazard','settle','result','near')]
    st2=[];[st2.append(x) for x in st if not st2 or st2[-1][1:3]!=x[1:3]]
    w=sorted({S(t+json.loads(p)['ms_until_wind']) for t,p in c.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='shelter' and type='phase' and t between ? and ?",(run,ins,e-70000,e+45000)) if json.loads(p).get('ms_until_wind')})
    print(m[1][-2:],'| last',L,'| passage',st2,'| storms',w)
