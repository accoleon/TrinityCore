import sqlite3
d=sqlite3.connect('file:sy.sqlite?mode=ro',uri=True)
for i in (4,7,8,9):
    r=d.execute('select min(t) from damage_done where instance_id=? and amount>0 and target in (select id from unit where entry=246404)',(i,)).fetchone()[0]
    tank=d.execute("select guid from keystone_member where keystone_run=? and spec=250",(i,)).fetchone()[0]
    print(i,[(s,)+tuple(round(v/100) for v in d.execute('select x,y from member_sample where guid=? and t>=? order by t limit 1',(tank,r+s*1000)).fetchone()) for s in (-22,-15,-10,-5,-2,0,4)])
    out=[]
    for u, in d.execute('select distinct unit from creature_sample where instance_id=? and t between ? and ?',(i,r-22000,r)):
        n=d.execute('select name from unit where id=?',(u,)).fetchone()[0]
        p=[d.execute('select x,y,hp from creature_sample where instance_id=? and unit=? and t between ? and ? order by t limit 1',(i,u,r+s*1000,r+s*1000+1500)).fetchone() for s in (-20,-12,-5,0,4,8)]
        if any(p): out.append((n[:10],[(round(a[0]/100),round(a[1]/100)) if a else None for a in p]))
    for o in out[:7]: print('  ',*o)
