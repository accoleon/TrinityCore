import sqlite3,json,collections,sys
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); print(db)
    for k,inst,s0,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=2 order by route,instance_id').fetchall():
        h=[g for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(k,)) if 'heal' in r][0]
        ev=c.execute("select t,feature,type,payload from event_row where run_id=2 and guid=? and t between ? and ? and feature in('spacing','rotation','heal','encounter') order by t",(h,s0,s0+200000)).fetchall()
        stand=0;st=None;ns=0;C=collections.Counter();gaps=0;last=None
        for t,f,ty,d in ev:
            d=json.loads(d); w=d.get('what')
            if w=='way_heal_stand': st=t;ns+=1
            if w=='way_heal_stand_end' and st: stand+=t-st;st=None
            if ty=='blow_heal': C['blow_'+str(w)]+=1
            if f=='heal' and ty=='cast': C['heal']+=1
            if ty=='move_ability': C['mv:'+str(d.get('name'))+':'+str(d.get('why'))]+=1
        ht=sorted({t for t, in c.execute("select t from heal_done where run_id=2 and guid=? and t between ? and ?",(h,s0,s0+200000))})
        print(rt[-8:],inst,'stands',ns,round(stand/1000),'s',dict(C.most_common(8)))
