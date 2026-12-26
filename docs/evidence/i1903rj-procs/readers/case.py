"""case.py DB KEY SEC BEFORE NAMEPREFIX: that member's damage rows with where the member and the victim stood."""
import sqlite3,sys
d,k,s,b,nm=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]
c=sqlite3.connect(f'file:{d}.sqlite?mode=ro',uri=True);r=c.execute('select max(run_id) from keystone_run').fetchone()[0]
i,st=c.execute('select instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
g=c.execute('select guid from keystone_member where keystone_run=? and name like ?',(k,nm+'%')).fetchone()[0]
U={x:(e,n) for x,e,n in c.execute('select id,entry,name from unit')}
for t,sp,tg,src in c.execute('select t,spell,target,source from damage_done where run_id=? and instance_id=? and guid=? and t between ? and ? order by t',(r,i,g,st+(s-b)*1000,st+(s+1.2)*1000)):
    p=c.execute('select x/100,y/100,z/100,t from creature_sample where run_id=? and instance_id=? and unit=? order by abs(t-?) limit 1',(r,i,tg,t)).fetchone()
    m=c.execute('select x/100,y/100,z/100,t from member_sample where run_id=? and guid=? order by abs(t-?) limit 1',(r,g,t)).fetchone()
    print(round((t-st)/1000,2),sp,U.get(tg),tg,'src',U.get(src),'victim at',p and p[:3],p and p[3]-t,'member',m[:3], round(((p[0]-m[0])**2+(p[1]-m[1])**2)**.5,1) if p else '')
