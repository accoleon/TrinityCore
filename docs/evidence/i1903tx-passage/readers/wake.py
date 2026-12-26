"""wake.py ARCHIVE [TAG...]: a Shroud passage second by second: members (progress place, hp, concealed), damage they take, the passed creatures' first fight."""
import sqlite3,json,sys
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); tags=sys.argv[2:]
rn=c.execute('select max(run_id) from keystone_run').fetchone()[0]
cols=[x[1] for x in c.execute('pragma table_info(member_sample)')]
for k,i,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by id',(rn,)).fetchall():
    g=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)).fetchall()); tag=next(iter(g.values()))[-2:]
    if tags and tag not in tags: continue
    q=','.join(map(str,g)); w=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event_row where run_id=? and guid in ({q}) and feature='passage' and type in('cast','result') order by t",(rn,))]
    for t0,d in w:
        if d.get('spell')!=114018: continue
        print('==',tag,'passage',d['passage'],'cast at',round((t0-s)/1000,1))
        for t,x,X,Y,Z,hp,mx,fl in c.execute(f"select t,guid,x,y,z,hp,max_hp,flags from member_sample where run_id=? and guid in ({q}) and t between ? and ? order by t,guid",(rn,t0-300,t0+3800)): print('  m',round((t-t0)/1000,2),g[x][:4],X/100,Y/100,Z/100,f'{100*hp/mx:.1f}%',fl)
        for t,x,src,sp,kd,dm,oc in c.execute(f"select d.t,d.guid,u.name,d.spell,d.kind,d.damage,d.outcome from damage_taken d left join unit u on u.id=d.source where run_id=? and d.guid in ({q}) and d.t between ? and ?",(rn,t0-300,t0+4500)): print('  TAKEN',round((t-t0)/1000,2),g[x][:4],src,sp,kd,dm,oc)
        for t,x,sp,wh,du in c.execute(f"select t,guid,spell,what,duration_ms from member_aura where run_id=? and guid in ({q}) and spell in(114018,115834,1292299) and t between ? and ?",(rn,t0-300,t0+4500)): print('  aura',round((t-t0)/1000,2),g[x][:4],sp,wh,du)
        for t,x,u,sp,a in c.execute(f"select d.t,d.guid,u.name,d.spell,d.amount from damage_done d left join unit u on u.id=d.target where run_id=? and d.guid in ({q}) and d.t between ? and ?",(rn,t0-300,t0+4500)): print('  DEALT',round((t-t0)/1000,2),g[x][:4],u,sp,a)
        for b,u,x,y in c.execute("select begin_ms,u.name,begin_x,begin_y from creature_combat cc join unit u on u.id=cc.unit where cc.run_id=? and instance_id=? and begin_ms between ? and ? order by 1",(rn,i,t0-300,t0+6000)): print('  FIGHTS',round((b-t0)/1000,2),u,round(x,1),round(y,1))
