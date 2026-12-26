import sqlite3,math,sys
d=sqlite3.connect('file:live.sqlite?mode=ro',uri=True); e=int(sys.argv[2])
for i in map(int,sys.argv[1].split(',')):
    r=d.execute('select min(t) from damage_done where instance_id=? and amount>0 and target in (select id from unit where entry=?)',(i,e)).fetchone()[0]
    print('==',i)
    for u,n in d.execute('select distinct s.unit,u.name from creature_sample s join unit u on u.id=s.unit where s.instance_id=? and s.t between ? and ? and u.entry in (241872,241874,244100)',(i,r-6000,r+6000)).fetchall():
        S=d.execute('select t,x,y,flags,spell,target from creature_sample where instance_id=? and unit=? and t between ? and ? order by t',(i,u,r-24000,r+16000)).fetchall()
        o=[]
        for a,b in zip(S[::2],S[2::2]):
            v=math.dist(a[1:3],b[1:3])/100/((b[0]-a[0])/1000); o.append(f'{round((a[0]-r)/1000)}:{v:.0f}'+(f'c{a[4]}' if a[4] else ''))
        print(n[:12],u,' '.join(o))
