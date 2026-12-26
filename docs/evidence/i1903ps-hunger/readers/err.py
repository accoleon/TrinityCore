import sqlite3,json,collections as C
N={264:'RSham',62:'Arcane',261:'Sub',104:'Guard',71:'Arms'}
for db,k in (('oj',10),('oj',11),('on',13),('os',11),('ov',11),('ox',11),('oy',11),('pd',4),('pd',6),('pd',9),('pd',10),('pg',9)):
    d=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    M={g:N[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
    print('==',db,k)
    for t,g,ty,p in d.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and feature='gate' and t between ? and ? order by t",(rn,i,st+60000,st+205000)):
        j=json.loads(p); j.pop('group',0); j.pop('instance_id',0); print('  ',round((t-st)/1000,1),M.get(g),ty,json.dumps(j)[:330])
    for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='stand' and t between ? and ? order by t",(rn,i,st+80000,st+205000)):
        j=json.loads(p)
        if j.get('result') in('stands','reached','step_cut') : continue
        print('      stand',round((t-st)/1000,1),j.get('result'),j.get('seconds'))
