"""Who woke each Spirit of a key: the first hits, the members and their places. woke.py DB KEY"""
import sqlite3,sys,json
p,k=sys.argv[1],int(sys.argv[2])
d=sqlite3.connect(f'file:../db/{p}.sqlite?mode=ro',uri=True)
rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
nm=dict(d.execute('select id,name from unit')); us=dict(d.execute("select id,guid from unit where name='Spirit of Hunger'"))
mem=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)))
for u,b in d.execute("select unit,begin_ms from creature_combat where run_id=? and instance_id=? order by begin_ms",(rn,i)).fetchall():
    if u not in us: continue
    print(us[u][-2:],(b-st)/1000,[(round((t-st)/1000,1),mem.get(g),sp) for t,g,sp in d.execute("select t,guid,spell from damage_done where run_id=? and instance_id=? and target=? and t between ? and ? order by t limit 3",(rn,i,u,b-1500,b+2500))])
    print('    ',[(mem.get(g),round(x/100),round(y/100)) for g,x,y in d.execute("select guid,x,y from member_sample where run_id=? and instance_id=? and t between ? and ? group by guid",(rn,i,b-600,b))])
    for t,f,ty,pl in d.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (type in ('area_hit','joined','open_hit') or feature in ('patrol_pass') or type in ('patrol_pass','hold_aside','stand_reason','route_pull','errand','chain'))",(rn,i,b-5000,b+500)):
        q=json.loads(pl); print('       ',round((t-st)/1000,1),f,ty,{a:v for a,v in q.items() if a in('spell','caster','target','spawn_id','result','reason','was','was_ms','route_pull','name','walk','why','use_entry','added')})
