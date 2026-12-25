# waves by what the plan had and did: held members, ready releases, the first cast, waves with no order, and why
import sqlite3,json,sys,collections as C,statistics as S
from parts import *
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); W=[]
name=dict(d.execute("select guid,name from keystone_member"))
for kid,inst,route,st in d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x: continue
    a=st+x['b'][0]*1000; z=min(st+x['b'][-1]*1000 if x['b'][-1] else 9e15,a+607000)
    # root_wave rows carry the instance in the payload
    for t,p in d.execute("select t,payload from event_row where run_id=? and type='root_wave' and json_extract(payload,'$.instance_id')=? and t between ? and ? order by t",(run,inst,a,z)):
        j=json.loads(p); f=[(t2-t,json.loads(q)) for t2,q in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='root_free' and t between ? and ? order by t",(run,inst,t,t+9000))]
        W.append((route,j,[q for q in f if q[1]['name'] not in('Shimmer','Ice Cold')]))   # neither ends a root
n=len(W); c=[f[0][0] for r,j,f in W if f]; print('waves',n,'with a cast',len(c),'first cast ms median',S.median(c),'at most 2 s',sum(x<=2000 for x in c),'members freed by casts',sum((2 if q['both'] else 1) for r,j,f in W for t,q in f if q['name']!='Shimmer'))
print('waves with nothing ready',sum(not j['ready'] for r,j,f in W),'without a cast though something was ready',[(r,j['held'],j['in_strike'],j['strike_ms'],j['ready']) for r,j,f in W if j['ready'] and not f][:12])
B=C.defaultdict(list)
for r,j,f in W:
    for t,q in f: B[q['name']].append(t)
for k,v in sorted(B.items(),key=lambda x:-len(x[1])): print(f"{k:22s} {len(v):3d} casts, median {S.median(v)/1000:.1f} s, at most 2 s {sum(x<=2000 for x in v)}")
