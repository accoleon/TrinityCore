import sqlite3,json,collections as C
N={264:'RSham',62:'Arcane',261:'Sub',104:'Guard',71:'Arms'}
for db,ks in (('oj',(10,11)),('on',(13,)),('os',(11,)),('ov',(11,)),('ox',(11,)),('oy',(11,)),('pd',(4,6,9,10)),('pg',(9,))):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    U={i:(n,e) for i,n,e in d.execute('select id,name,entry from unit')}
    for k in ks:
        rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)).fetchall())
        print('==',db,k)
        for u,b,x,e,h in d.execute("select unit,(begin_ms-?)/1000.0,(end_ms-?)/1000.0,end_by,end_hp from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? order by begin_ms",(st,st,rn,i,st+80000,st+240000)):
            if U[u][1]==245855: sp=d.execute('select payload from event_row where run_id=? and instance_id=? and feature="pull" and type in("add","engaged") and payload like "%245855%" and t between ? and ? limit 1',(rn,i,st+b*1000-2500,st+b*1000+2500)).fetchone(); print('   Spirit',round(b,1),round(x or 0,1),e,sp and [json.loads(sp[0]).get(q) for q in('spawn_id','link','nearest_member_yd','tank_yd','victim')])
        for t,g in d.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ? order by t",(rn,i,st+80000,st+260000)).fetchall():
            by=C.Counter()
            for a,q in d.execute('select spell,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?',(rn,g,t-6000,t+100)): by[a]+=q or 0
            mh=d.execute('select max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,g,t)).fetchone()[0]
            print('   died',round((t-st)/1000,1),N[M[g]],[(a,round(100*q/mh)) for a,q in by.most_common(4)])
