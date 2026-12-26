"""passage.py ARCHIVE.sqlite: each party's passages (result, how long, who was ready), the walks blocked in them, the first strikes of the causeway's creatures; the casts finished or broken off in a hazard; the ticks of Earthquake's ground."""
import sqlite3,json,sys,collections as C
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True)
rn=c.execute('select max(run_id) from keystone_run').fetchone()[0]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall():
    g=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)).fetchall()); q=','.join(map(str,g)); tag=next(iter(g.values()))[-3:]
    na=c.execute("select cc.end_ms from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and u.name='Loa Speaker Nanea' and cc.begin_ms>?",(rn,i,s)).fetchone(); end=na[0] if na and na[0] else s+400000
    print('==',tag)
    for t,y,p in c.execute(f"select t,type,payload from event_row where run_id=? and guid in ({q}) and t between ? and ? and feature='passage' order by t",(rn,s,end)):
        d=json.loads(p); print('  passage',round((t-s)/1000,1),y,{x:v for x,v in d.items() if x not in('group','instance_id')})
    b=C.Counter(g[x] for x,p in c.execute(f"select guid,payload from event_row where run_id=? and guid in ({q}) and t between ? and ? and type='blocked' and subsystem='Travel'",(rn,s,end)) if json.loads(p).get('caller')=='passage')
    if b: print('  walks blocked in a passage',dict(b))
    print('  engaged',[(round((x[0]-s)/1000),x[1][:12]) for x in c.execute("select cc.begin_ms,u.name from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and cc.instance_id=? and cc.begin_ms between ? and ? and u.name not like '%Totem' order by 1",(rn,i,s+85000,end))])
    for t,x,y,p in c.execute(f"""select t,guid,type,payload from event_row where run_id=? and guid in ({q}) and t between ? and ? and type='hazard' and (payload like '%"finish_cast"%' or payload like '%"cancel_cast"%') order by t""",(rn,s,end)):
        d=json.loads(p); print('  ',d.pop('what'),round((t-s)/1000,1),g[x],{a:v for a,v in d.items() if a not in('group','instance_id')})
    for t,x,o,dm,hp,mx,src in c.execute(f"select t,guid,outcome,damage,hp,max_hp,kind from damage_taken where run_id=? and guid in ({q}) and spell=1247367 and t between ? and ?",(rn,s,end)): print('   ground tick',round((t-s)/1000,1),g[x],o,src,dm,f'{100*hp/mx:.0f}%')
