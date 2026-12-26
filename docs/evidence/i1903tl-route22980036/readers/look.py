import sqlite3,json,sys
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903tl/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
key=int(sys.argv[1]); lo,hi=float(sys.argv[2]),float(sys.argv[3]); feats=sys.argv[4].split(','); skip=set(sys.argv[5].split(',')) if len(sys.argv)>5 else set()
s,=c.execute('select started_ms from keystone_run where id=?',(key,)).fetchone()
g=[r[0] for r in c.execute('select guid from keystone_member where keystone_run=?',(key,))]
nm=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(key,)))
last=None
for t,gu,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where t between ? and ? and guid in ({','.join(map(str,g))}) and feature in ({','.join('?'*len(feats))}) order by t",(s+lo*1000,s+hi*1000,*feats)):
    if f'{f}.{ty}' in skip or ty in skip: continue
    d=json.loads(p); d={k:v for k,v in d.items() if v not in ('',None,0,False) and k not in('group','instance','instance_id','class','spec_id','level')}
    l=f"{(t-s)/1000:6.1f} {nm[gu][:6]} {f}.{ty} "+' '.join(f"{k}={v if not isinstance(v,float) else round(v,1)}" for k,v in d.items())
    if l[7:]!=last: print(l[:420])
    last=l[7:]
