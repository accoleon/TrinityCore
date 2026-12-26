import sqlite3,json
from pblog import show
for dbs in(('oq','or'),('pc',)):
    rows=[];sec=0
    for db in dbs:
        d=sqlite3.connect(db+'.sqlite')
        for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
            g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
            sec+=d.execute('select count(distinct t/1000) from damage_taken where guid=? and run_id=? and spell=124255 and t between ? and ?',(g,ru,st,st+130000)).fetchone()[0]; last=None
            for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' and t between ? and ? order by t",(ru,g,st,st+130000)):
                h,m=d.execute('select 100.0*hp/max_hp,max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(ru,g,t)).fetchone()
                rows.append((h,100*json.loads(p)['pool_before']/m,(t-last)/1e3 if last else None,t)); last=t
    show('+'.join(dbs),rows,None,sec/60)
