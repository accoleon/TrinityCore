import sqlite3,json,sys
db=sys.argv[1]; R=int(sys.argv[2])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
nm={244941:'bush',245638:'salmon',245698:'salmon',245716:'barrel',245750:'berry',245821:'URN'}
cl={1:'War',2:'Pal',4:'Rog',6:'DK',7:'Sha'}
for n,(kid,inst,st) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
    mem=dict(c.execute("select guid,class from keystone_member where keystone_run=?",(kid,)))
    b=c.execute("select min(t) from damage_done where run_id=? and instance_id=? and target in (select id from unit where entry=241812) and amount+absorbed>0",(R,inst)).fetchone()[0]
    ev=[]
    for t,g,x,y,ty,p in c.execute("select t,guid,x,y,type,payload from event_row where run_id=? and instance_id=? and t<? and (feature='gate' or type in('chain','leftover')) order by t",(R,inst,b or st+420000)):
        d=json.loads(p); s=(t-st)/1000; r=d.get('result')
        if ty=='use' and r=='used': ev.append(f"{s:.0f} {cl.get(mem.get(g))} {nm[d['use_entry']]}{'' if d['use_entry']==245821 else d['spawn']-11000000}")
        if ty=='done' and d.get('value')==1: ev.append(f"{s:.0f} WAKES")
        if ty=='chain' and r=='stand': ev.append(f"[{s:.0f} stand {d.get('fighting')}]")
        if ty=='leftover' and r=='overlap': ev.append(f"{s:.0f} overlap {d.get('creatures')} ch{d.get('chance'):.2f}")
        if ty=='leftover' and r=='fight_death': ev.append(f"{s:.0f} fight_death")
    dl=[round((t-st)/1000) for t, in c.execute("select t from damage_taken where run_id=? and instance_id=? and killed=1 and guid in (%s) order by t"%','.join(map(str,mem)),(R,inst))]
    print(f"key {n} blow {b and round((b-st)/1000)} deaths {dl}\n   "+'; '.join(ev))
