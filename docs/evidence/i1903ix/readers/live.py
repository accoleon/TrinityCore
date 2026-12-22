"""live.py RUN: per party of the running wave: key seconds of the last kill of each route pull, wipes, deaths, the Sentinel's pull, the seconds now"""
import sqlite3,json,sys
import budget as B
c=sqlite3.connect(f'file:{B.W}/live.sqlite?mode=ro',uri=True); c.execute('pragma busy_timeout=8000'); r=int(sys.argv[1]); N=dict(c.execute('select guid,name from bot'))
B.ROUTE={int(a):int(b) for a,b in (l.split() for l in open(B.W+'/route.txt'))}
now=c.execute('select max(t) from event').fetchone()[0]; T0={}
for t,p in c.execute("select t,payload from event where run_id=? and type='keystone'",(r,)):
    d=json.loads(p)
    if d['result']=='running': T0[d['holder'][-2:]]=(t,d['level'])
for s,(t0,lv) in sorted(T0.items()):
    M=[g for g,n in N.items() if n[-2:]==s]; q=','.join(map(str,M)); K={}; w=[]; d=0; st=None
    for t,ty,p in c.execute(f"select t,feature||'.'||type,payload from event where run_id=? and guid in ({q}) and t>=? and (feature='pull' and type='kill' or feature='wipe' and type='wipe' or feature='death' and type='died' or type='afterboss') order by t",(r,t0)):
        d_=json.loads(p); x=(t-t0)/1000
        if ty=='pull.kill' and d_.get('spawn_id') in B.ROUTE: K[B.ROUTE[d_['spawn_id']]]=round(x)
        elif ty=='wipe.wipe': w.append(round(x))
        elif 'afterboss' in ty: st=round(x)
        elif 'died' in ty: d+=1
    e=[(n,round((a-t0)/1000),x) for n,a,x in c.execute(f"select e.name,e.opened_ms,e.result from encounter e where e.run_id=? and exists(select 1 from encounter_player p where p.encounter=e.id and p.guid in ({q}))",(r,))]
    h=[round((a-t0)/1000) for a,p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='pull' and type='engaged' and (payload like '%244100%' or payload like '%241812%')",(r,))]; print("him",h[:1],h[-1:],end=" "); print(s,lv,'staged',st,'now',round((now-t0)/1000),{k:v for k,v in sorted(K.items()) if k>15},'wipes',w,'deaths',d,e)
