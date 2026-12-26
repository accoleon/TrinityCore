"""check.py DB: the wave against the task's check: stand, wait and joins per key, Blessing of Sacrifice presses a minute, who pressed it and the member's lowest health."""
import sqlite3,json,sys,statistics as S,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]; st_=[];mins=0;pr=[];wa=[];J=C.Counter()
for k,i,st,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
    last=d.execute('select max(t) from member_sample where run_id=? and instance_id=?',(rn,i)).fetchone()[0]
    end=max((e or last) for e, in d.execute('select end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(rn,i,st+60000)))
    stand=wait=0;join=[]
    for t,ty,p in d.execute("select t,type,payload from event_row where run_id=? and instance_id=? and feature='pull' and type in('chain','engaged') and t<? order by t",(rn,i,end)):
        j=json.loads(p)
        if j.get('result')=='stand' and not stand: stand=(t-st)/1000
        if j.get('result')=='trail_wait_end': wait+=j['wait_ms']/1000
        if ty=='engaged' and not j['in_pack'] and j['spawn_id']: join.append((round((t-st)/1000,1),j['name'],j['spawn_id'])); J[j['spawn_id']]+=1
    g=[x[0] for x in d.execute('select guid from keystone_member where keystone_run=?',(k,))]
    sac=[(round((t-st)/1000,1),json.loads(p)['target'],round(json.loads(p)['target_hp_pct'])) for t,p in d.execute(f"select t,payload from event_row where run_id=? and guid in ({','.join(map(str,g))}) and feature='rotation' and type='external_cast' and payload like '%\"spell\":6940,%' order by t",(rn,))]
    mins+=(last-st)/60000; pr+=sac
    if rt!='blood': st_.append(stand); wa.append(wait)
    print(k,rt,'stand',round(stand,1),'waited',round(wait,1),'end',round((end-st)/1000,1),'joined',join,'Sacrifice',sac)
print('stand median',S.median(st_),'max',max(st_),'wait median',S.median(wa),'joins by spawn',dict(J)); print('Blessing of Sacrifice',len(pr),'in',round(mins,1),'min =',round(len(pr)/mins,3),'a minute')
