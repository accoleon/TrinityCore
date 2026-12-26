import sqlite3,json,sys
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903sq/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
now=c.execute('select max(t) from member_sample').fetchone()[0]
for k,st,inst in c.execute('select id,started_ms,instance_id from keystone_run order by id').fetchall():
    m=dict((g,n) for g,n in c.execute('select guid,name from keystone_member where keystone_run=?',(k,)))
    G=','.join(map(str,m))
    fig=c.execute(f"select u.name,cc.begin_ms,cc.end_ms,cc.end_by from creature_combat cc join unit u on u.id=cc.unit where cc.instance_id=? and cc.begin_ms>=? order by begin_ms",(inst,st)).fetchall()
    g=[r for r in c.execute(f"select t,guid,hp,x,y from member_sample where guid in ({G}) and t>? group by guid having t=max(t)",(now-3000,))]
    d=[(m[a],round((t-st)/1000),s) for t,a,s in c.execute(f"select t,guid,spell from damage_taken where guid in ({G}) and killed=1 and t>? order by t",(st,))]
    nan=[(round((b-st)/1000),e and round((e-st)/1000),by) for n,b,e,by in fig if n=='Loa Speaker Nanea']
    war=[(round((b-st)/1000)) for n,b,e,by in fig[:1]]
    e1=[r for r in fig if r[2] and r[0]!='Loa Speaker Nanea']
    print(m[min(m)][-3:],'age',round((now-st)/1000),'at',[(round(x/100),round(y/100)) for _,_,_,x,y in g][:1],'first fight',war,'creatures',len(fig),'open',sum(1 for r in fig if not r[2]),'nanea',nan,'deaths',d)
