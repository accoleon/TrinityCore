"""after.py ARCHIVE LABEL..: a key after its Frigid Maulers' first hit, every 15 s: the tank's place, living members, creatures in a fight; the puller's orders between."""
import sys,sqlite3,json
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
for k,run,ins,a,route in c.execute('select id,run_id,instance_id,started_ms,route from keystone_run order by instance_id').fetchall():
    ms=c.execute('select guid,name,spec from keystone_member where keystone_run=?',(k,)).fetchall();n=ms[0][1][-2:]
    if n not in sys.argv[2:]: continue
    tk=next(g for g,_,s in ms if s==250);print('==',n,route)
    for s in range(270,641,15):
        t=a+s*1000
        p=c.execute('select x,y,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t limit 1',(run,tk,t,t+3000)).fetchone()
        f=c.execute('select u.name,count(*) from creature_combat x join unit u on u.id=x.unit where x.run_id=? and x.instance_id=? and begin_ms<=? and ifnull(end_ms,9e15)>? group by 1',(run,ins,t,t)).fetchall()
        ev=[]
        for ty,q in c.execute("select type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and guid=? and type not in('stand_pack','stand_reason') order by t",(run,ins,t,t+15000,tk)):
            d=json.loads(q or '{}');w=d.get('result') or d.get('why') or ''
            x=f"{ty}:{w}"[:34]
            if w and x not in ev: ev.append(x)
        print(s,p and (p[0]//100,p[1]//100),dict(f),'|',' '.join(ev[:12]))
