"""what the party's summons and members struck in the seconds before a join, and its first fight. around.py SET KEY SEC BEF"""
import sqlite3,sys,json
s,k,sec,bef=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); c=sqlite3.connect(f'file:{s}.sqlite?mode=ro',uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
i,st=c.execute('select instance_id,started_ms from keystone_run where id=?',(k,)).fetchone(); U=dict(c.execute('select id,name from unit')); M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)))
print('==',s,k,sec)
seen={}
for t,g,sp,tg,src in c.execute("select t,guid,spell,target,source from damage_done where run_id=? and instance_id=? and t between ? and ? and source is not null order by t",(run,i,st+(sec-bef)*1000,st+(sec+1.5)*1000)):
    q=(U.get(src),U.get(tg),tg); seen.setdefault(q,[round((t-st)/1000,1),0]); seen[q][1]+=1
for q,v in list(seen.items())[:22]:
    p=c.execute("select x/100,y/100 from creature_sample where run_id=? and instance_id=? and unit=? order by abs(t-?) limit 1",(run,i,q[2],st+sec*1000)).fetchone(); print('  ',q[0],'->',q[1],p,v)
for t,g,pl in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='way' and t between ? and ? order by t",(run,i,st+(sec-10)*1000,st+(sec+1)*1000)):
    j=json.loads(pl); print('  way',round((t-st)/1000,1),M.get(g),{x:j[x] if not isinstance(j[x],float) else round(j[x],1) for x in ('result','walk','spawn_id','patrol','radius_yd','at_yd','creature_yd','goal_x','goal_y','way_x','way_y','in_combat')})
