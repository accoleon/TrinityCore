# blow orders in his fights by driver and end, blow_heal casts within 6 s after a bellow, healer mana, moves of the healer after a strike
import sqlite3,sys,json,collections as C
for f in sys.argv[1:]:
    db=sqlite3.connect(f'file:{f}?mode=ro',uri=True); R=db.execute("select max(run_id) from keystone_run").fetchone()[0]
    ends=C.Counter(); after=C.Counter(); n=0; print('==',f.split('/')[-1])
    for k,(kid,i) in enumerate(db.execute("select id,instance_id from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
        g=[x for x,s in db.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)) if s in(264,65)][0]
        for a,b in db.execute("select opened_ms,ended_ms from encounter where run_id=? and instance_id=? and name like '%Hoard%'",(R,i)).fetchall():
            b=b or db.execute("select max(t) from event_row where run_id=?",(R,)).fetchone()[0]
            last={}
            for t,p in db.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t between ? and ? and json_extract(payload,'$.kind')='blow' order by id",(R,i,a,b)):
                d=json.loads(p); last[d['order_id']]=(t,d)
            for t,d in last.values(): ends[(d['driver_spell'],d['state'],d.get('reason'),bool(d.get('beyond')))]+=1
            bl=[]
            for (t,) in db.execute("select t from damage_taken where run_id=? and instance_id=? and spell in(1235125,1234681) and t between ? and ? order by t",(R,i,a,b)):
                if not bl or t-bl[-1]>20000: bl.append(t)
            for w in bl:
                n+=1; after['bellows with a blow_heal in 0-6 s after']+=bool(db.execute("select count(*) from event_row where run_id=? and guid=? and type='blow_heal' and t between ? and ?",(R,g,w,w+6000)).fetchone()[0])
                after['with a cone_stand interrupt']+=bool(db.execute("select count(*) from event_row where run_id=? and guid=? and type='move_interrupt' and t between ? and ?",(R,g,w,w+6000)).fetchone()[0])
            np=db.execute("select count(*) from event_row where run_id=? and guid=? and t between ? and ? and payload like '%NO_POWER%'",(R,g,a,b)).fetchone()[0]
            print(' key',k,'fight',round((b-a)/1000),'healer NO_POWER rows',np)
    print(' bellows',n,dict(after)); [print('  ',v,*x) for x,v in ends.most_common(14)]
