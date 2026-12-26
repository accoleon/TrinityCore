import sqlite3,json,statistics as S
for db in('ol','om'):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; R=[]; A=[]
    for inst,st,g in d.execute("select k.instance_id,k.started_ms,m.guid from keystone_run k join keystone_member m on m.keystone_run=k.id where k.run_id=? and route='log-24460440' and m.spec=268",(run,)).fetchall():
        for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' and t between ? and ?",(run,g,st+30000,st+130000)):
            mx=d.execute('select max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,t)).fetchone()[0]
            k=d.execute('select health_removed+coalesce(absorbed,0) from damage_taken where run_id=? and guid=? and spell=124255 and t<? order by t desc limit 1',(run,g,t)).fetchone()
            pb=json.loads(p)['pool_before']; A.append(100*pb/mx)
            if k and k[0]: R.append(pb/(20*k[0]))
    print(db,'brews',len(A),'pool before, percent of max health p10/25/50/75/90',[round(S.quantiles(A,n=20)[i]) for i in(1,4,9,14,17)],'under 100:',sum(a<100 for a in A),'pool / 20 ticks',round(S.median(R),2))
