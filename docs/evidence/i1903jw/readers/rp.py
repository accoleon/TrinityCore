import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); run=int(sys.argv[2]); B=dict(c.execute('select guid,name from bot'))
K={}
for t,g,f,ty,p in c.execute("select t,guid,feature,type,payload from event where run_id=? and ((feature='run' and type like 'keystone%') or (feature='pull' and type in ('route_pull','carry','boss_ready')) or feature in('gate','offering','boon')) order by t,id",(run,)):
    d=json.loads(p); n=B.get(g,'?')
    if f=='run':
        if n not in K and ty in('keystone','keystone_start'): K[n]=t
        continue
    if sys.argv[3] not in n: continue
    s=(t-K.get(n,t))/1000 if n in K else -1
    if n not in K:
        k=[v for a,v in K.items() if a[-2:]==n[-2:]]; s=(t-k[0])/1000 if k else -1
    print(f'{s:7.1f} {n[:4]} {f}.{ty}',' '.join(f'{a}={round(b,1) if isinstance(b,float) else b}' for a,b in d.items() if a not in('group','instance_id'))[:300])
