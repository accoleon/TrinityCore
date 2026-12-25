# the ridge fight of each damage dealer second by second: dead, no damage for 2 s by the distance to the nearest fighting creature, and what the member's rows say in those seconds. The logs' share of seconds without damage beside. usage: uptime.py DB RUN
import sqlite3,sys,json,pickle,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}; K=pickle.load(open('casts.pkl','rb'))
def gone(ts,a,b): 
    s=set(int(t) for t in ts); return [q for q in range(int(a),int(b)) if not any(q+i in s for i in(-1,0))]
for route in ('blood','log-23320902','log-23351536','log-24460440','log-24953478'):
    rn=logrun(route); b=log(route,refs)['b']; o={}
    for p,(sp,ro) in K[rn]['pl'].items():
        if ro=='dps': o[sp]=f"{len(gone([c[0] for c in K[rn]['casts'] if c[1]==p and c[3]=='cast' and c[2]!=1],b[3],b[4]))/(b[4]-b[3]):.2f}"
    print('LOG',route,o)
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); T=C.Counter(); Q=C.Counter(); R=C.Counter()
for kid,inst,route,st in d.execute("select id,instance_id,route,started_ms from keystone_run where run_id=?",(run,)).fetchall():
    x=ours(d,run,inst,route,st)
    if not x or not x['b'][3]: continue
    A,Z=x['b'][3],x['b'][4] or min(x['now'],607+x['b'][0])
    pos=C.defaultdict(dict)
    for t,u,a,b in d.execute("select c.t,c.unit,c.x,c.y from creature_sample c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and c.t between ? and ? and c.hp>0 and u.guid like 'Creature%' and exists(select 1 from creature_combat q where q.run_id=c.run_id and q.unit=c.unit and q.begin_ms<=c.t and (q.end_ms is null or q.end_ms>=c.t))",(run,inst,st+A*1000,st+Z*1000)): pos[int((t-st)/1000)][u]=(a/100,b/100)
    for g,sp in d.execute("select guid,spec from keystone_member where keystone_run=? and role='dps'",(kid,)).fetchall():
        me={int((t-st)/1000):(a/100,b/100,hp) for t,a,b,hp in d.execute("select t,x,y,hp from member_sample where run_id=? and guid=? and t between ? and ?",(run,g,st+A*1000,st+Z*1000))}
        ts=[(t-st)/1000 for t, in d.execute("select t from damage_done where run_id=? and guid=? and t between ? and ? and source is null or run_id=? and guid=? and t between ? and ?",(run,g,st+A*1000,st+Z*1000,run,g,st+A*1000,st+Z*1000))]
        cs=[(t-st)/1000 for t, in d.execute("select t from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?",(run,g,st+A*1000,st+Z*1000))]
        ev=C.defaultdict(set)
        for t,f,y,p in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ?",(run,g,st+A*1000,st+Z*1000)):
            j=json.loads(p); ev[int((t-st)/1000)].add((f,y,str(j.get('why') or j.get('reason') or j.get('result') or j.get('owner') or '')[:40]))
        G=set(gone(cs,A,Z))
        for q in range(int(A),int(Z)):
            m=me.get(q)
            if m and m[2]==0: T[sp,'dead']+=1; continue
            if q not in G: T[sp,'works']+=1; continue
            c=pos.get(q) or {}
            r=min((((a-m[0])**2+(b-m[1])**2)**.5 for a,b in c.values()),default=999) if m else -1
            k='no creature fights' if r==999 else 'within 8 yd' if r<=8 else '8 to 40 yd' if r<=40 else 'over 40 yd'; T[sp,k]+=1; Q[k]+=1
            for z in ev[q]: R[(k,)+z]+=1
for sp in sorted({k[0] for k in T}): n=sum(v for k,v in T.items() if k[0]==sp); print(sp,n,{k[1]:f"{v/n:.2f}" for k,v in sorted(T.items(),key=lambda z:-z[1]) if k[0]==sp})
for k in Q: print('##',k,Q[k]); [print('   ',v,z[1:]) for z,v in R.most_common(4000) if z[0]==k and v>Q[k]*.045]
