import sqlite3,json,collections as C
N={264:'RSham',62:'Arcane',261:'Sub',104:'Guard',71:'Arms'}
for db,k in (('pd',6),('pd',10),('pg',9),('oj',11),('os',11)):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    M={g:N[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
    print('=====',db,k)
    # the patrol's units = Spirit units; nearest in first damage/aggro
    S=[(u,g,b) for u,g,b in d.execute("select unit,u.guid,begin_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and instance_id=? and entry=245855 and begin_ms between ? and ? order by begin_ms",(rn,i,st+80000,st+240000))]
    last={}
    for t,f,ty,g,p in d.execute("select t,feature,type,guid,payload from event_row where run_id=? and instance_id=? and payload like '%11000565%' and t between ? and ? order by t",(rn,i,st+80000,st+150000)):
        j=json.loads(p); key=(f,ty,j.get('result'),j.get('why'),j.get('reason')); 
        if last.get(key,0)+1000>t: continue
        last[key]=t; print(round((t-st)/1000,1),M.get(g),f,ty,p[:420])
    for u,g,b in S:
        print('  unit',u,g[-10:],'begin',round((b-st)/1000,1),'first hits',[(round((t-st)/1000,2),M.get(q),s,am) for t,q,s,am in d.execute('select t,guid,spell,amount from damage_done where run_id=? and instance_id=? and target=? and t>? order by t limit 4',(rn,i,u,b-3000))])
        pos=d.execute('select x/100.0,y/100.0 from creature_sample where run_id=? and instance_id=? and unit=? and t<=? order by t desc limit 1',(rn,i,u,b)).fetchone(); print('     at',pos)
        for q in M: 
            z=d.execute('select x/100.0,y/100.0,t from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,q,b)).fetchone()
            if pos: print('       ',M[q],z[:2],round(((z[0]-pos[0])**2+(z[1]-pos[1])**2)**.5,1))
