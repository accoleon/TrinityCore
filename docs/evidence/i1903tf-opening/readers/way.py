import sqlite3,math,sys
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); e=int(sys.argv[2])
for i in map(int,sys.argv[3].split(',')):
    st=d.execute('select started_ms,run_id from keystone_run where instance_id=?',(i,)).fetchone()
    r=d.execute('select min(t) from damage_done where instance_id=? and amount>0 and target in (select id from unit where entry=?)',(i,e)).fetchone()[0]
    b=d.execute('select x,y from creature_sample where instance_id=? and unit in (select id from unit where entry=?) and t>=? order by t limit 1',(i,e,r-3000)).fetchone()
    m=d.execute('select guid,spec from keystone_member where keystone_run=(select id from keystone_run where instance_id=?)',(i,)).fetchall(); print('==',i)
    for s in range(*map(int,sys.argv[4].split(","))):
        p={sp:d.execute('select x,y from member_sample where guid=? and t between ? and ? order by t limit 1',(g,r+s*1000,r+s*1000+1500)).fetchone() for g,sp in m}
        c=d.execute('select unit,x,y,flags,target from creature_sample where instance_id=? and t between ? and ? and hp>0 group by unit',(i,r+s*1000,r+s*1000+1000)).fetchall()
        t=p[250]; D=lambda a,b:math.dist(a,b)/100
        q=sorted(round(D(t,x[1:3])) for x in c if D(t,x[1:3])<110 and x[4]) if t else []
        print(s,'tank-boss',round(D(t,b)) if t else None,'pack from tank',q[:8],'members from tank',[round(D(t,p[k])) for k in p if k!=250 and p[k]])
