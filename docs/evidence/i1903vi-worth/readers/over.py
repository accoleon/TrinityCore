# over-forecast: which driver a member was warned of in the 8 s after a forecast of 90% and more, and what landed of it
import sqlite3,json,sys,bisect,collections as C,statistics as S
N={}
for f in sys.argv[1:]:
    c=sqlite3.connect(f); H=C.defaultdict(list); role=dict(c.execute('select guid,role from keystone_member')); K=dict(c.execute('select k.id,k.instance_id from keystone_run k')); s0=dict(c.execute('select instance_id,started_ms from keystone_run'))
    for t,g,p,sp in c.execute('select t,guid,100.0*(health_removed+absorbed+blocked)/max_hp,spell from damage_taken where max_hp>0 order by t'): H[g].append((t,p or 0,sp))
    T={g:[x[0] for x in v] for g,v in H.items()}
    D=C.defaultdict(list)
    for t,g,p in c.execute("select t,guid,payload from event_row where type in('burn_ahead','carried_ahead')"):
        j=json.loads(p); D[g].append((t,j['spell'],j['ahead_pct']))
    CS=C.defaultdict(list)
    for t,g,i,p in c.execute("select t,guid,instance_id,payload from event_row where type='defensive_forecast'"):
        if role.get(g)=='tank' or g not in H: continue
        j=json.loads(p)
        if j['ahead_pct']<90: continue
        a=bisect.bisect_left(T[g],t); b=bisect.bisect_left(T[g],t+8000); got=C.Counter()
        for x in H[g][a:b]: got[x[2]]+=x[1]
        L=sum(got.values()); top=got.most_common(1)[0][0] if got else 0
        CS[i].append((t,j['ahead_pct'],j['ahead_3s_pct'],L,top,{s for u,s,_ in D[g] if t-2000<=u<=t+8000}))
    for i,v in CS.items():
        for t,e,e3,L,top,ds in v:
            sec=(t-s0.get(i,t))/1000; k=(int(sec//60)); N.setdefault((k),[]).append((e,e3,L,top,tuple(sorted(ds))))
for k,v in sorted(N.items()):
    if len(v)>15: print(k,'min',len(v),'expected',round(S.mean(x[0] for x in v)),'3s',round(S.mean(x[1] for x in v)),'landed',round(S.mean(x[2] for x in v)),C.Counter(x[3] for x in v).most_common(3),C.Counter(y for x in v for y in x[4]).most_common(3))
