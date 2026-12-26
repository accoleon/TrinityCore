"""trail_case.py DB KEY SEC ENTRYNAME: per second the tank's place and yards to the creature nearest the event of that name, what it casts, who hit it directly."""
import sqlite3,sys,math,json
d,k,s,nm=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),sys.argv[4]; b=float(sys.argv[5]) if len(sys.argv)>5 else 25
c=sqlite3.connect(f'file:{d}.sqlite?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
i,st=c.execute('select instance_id,started_ms from keystone_run where id=?',(k,)).fetchone();M={g:(n,r) for g,n,r in c.execute('select guid,name,role from keystone_member where keystone_run=?',(k,))}
tk=[g for g,v in M.items() if v[1]=='tank'][0]
ev=[json.loads(p) for p, in c.execute("select payload from event_row where run_id=? and instance_id=? and feature='pull' and type='area_hit' and abs(t-?)<700",(R,i,st+s*1000))]
hit=[t for t, in c.execute("select t from event_row where run_id=? and instance_id=? and feature='pull' and type='area_hit' and abs(t-?)<700",(R,i,st+s*1000))]
U={x:(n,g) for x,n,g in c.execute('select id,name,guid from unit')}
c1=[u for u, in c.execute('select distinct target from damage_done where run_id=? and instance_id=? and abs(t-?)<60',(R,i,hit[0])) if U.get(u,('',))[0].startswith(nm)]
u=c1[0]; print(ev[0]['target'],ev[0]['spell'],'creature',U[u][0],u)
dr=c.execute('select t,guid,spell,kind from damage_done where run_id=? and target=? and t between ? and ? and kind<>2 order by t',(R,u,st+(s-b)*1000,st+(s+1)*1000)).fetchall()
P=0
for q in range(int(s-b),int(s)+2):
    t=st+q*1000; w=c.execute('select x/100.,y/100.,spell,target,hp,max_hp from creature_sample where run_id=? and instance_id=? and unit=? and t between ? and ? order by abs(t-?) limit 1',(R,i,u,t-700,t+700,t)).fetchone(); m=c.execute('select x/100.,y/100.,hp*100/max_hp from member_sample where run_id=? and guid=? order by abs(t-?) limit 1',(R,tk,t)).fetchone()
    h=[(M.get(g,('oth',))[0][:5],sp) for tt,g,sp,kd in dr if t-500<=tt<t+500]
    n=c.execute('select count(distinct unit) from creature_sample where run_id=? and instance_id=? and t between ? and ? and target=?',(R,i,t-500,t+500,-1)).fetchone()[0]
    print(q,'creature',w and (round(w[0]),round(w[1])),'casts',w and w[2],'on',w and U.get(w[3],(M.get(w[3],('?',))[0],))[0][:12],'hp',w and round(100*w[4]/max(w[5],1)),'tank',(round(m[0]),round(m[1])),'yd',w and round(math.dist(w[:2],m[:2])),'direct',h[:5])
