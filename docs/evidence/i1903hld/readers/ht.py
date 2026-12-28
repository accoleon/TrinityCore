import sqlite3,json,collections,statistics as S
J='/home/accoleon/.claude-personal/jobs/dfafac33/tmp/'
for db in ('zbh','zbi','zbj'):
    c=sqlite3.connect(f'file:{J}{db}.sqlite?mode=ro',uri=True)
    st=dict(c.execute("select instance_id,started_ms from keystone_run"))
    agg=collections.defaultdict(list)
    for sp in (108280,98008,31821,97462):
      for t,i,p in c.execute("select t,instance_id,payload from event_row where feature='cooldown' and type='cast' and json_extract(payload,'$.spell')=?",(sp,)).fetchall():
        if i not in st or t<st[i]: continue
        d=json.loads(p)
        mem=[g for g, in c.execute("select m.guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.instance_id=?",(i,))]
        hp=[];lost=0
        for g in mem:
            r=c.execute("select 100.0*hp/max_hp from member_sample where guid=? and t<=? order by t desc limit 1",(g,t)).fetchone()
            if r: hp.append(r[0])
            q=c.execute("select sum(health_removed*100.0/max_hp),min(hp*100.0/max_hp) from damage_taken where guid=? and t between ? and ?",(g,t,t+10000)).fetchone()
            lost+=q[0] or 0
        agg[(sp,'plan' if d['line']==1 else 'react')].append((min(hp),sum(100-h for h in hp),lost))
    for k,v in sorted(agg.items()):
        full=[x for x in v if x[0]>=85]
        print(db,k,'n',len(v),'median lowest',round(S.median(x[0] for x in v)),'missing',round(S.median(x[1] for x in v)),'lost next 10s',round(S.median(x[2] for x in v)),'| pressed with everybody >=85%:',len(full),'their loss next 10 s',[round(x[2]) for x in sorted(full,key=lambda x:x[2])][:30])
