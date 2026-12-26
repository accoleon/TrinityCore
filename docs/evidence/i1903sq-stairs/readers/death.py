import sqlite3,json,sys
db,name,back=sys.argv[1],sys.argv[2],float(sys.argv[3]) if len(sys.argv)>3 else 6
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
g,k=c.execute('select guid,keystone_run from keystone_member where name=?',(name,)).fetchone()
st=c.execute('select started_ms from keystone_run where id=?',(k,)).fetchone()[0]
u=dict(c.execute('select id,name from unit'))
for (t,) in c.execute('select t from damage_taken where guid=? and killed=1 and t>? order by t',(g,st)).fetchall():
    print('==',name,'dies',round((t-st)/1000,2))
    for r in c.execute('select t,source,spell,kind,original,health_removed,absorbed,hp,max_hp,x,y from damage_taken where guid=? and t between ? and ? order by t',(g,t-back*1000,t+50)): print('  ',round((r[0]-t)/1000,2),u.get(r[1]),r[2],r[3],'orig',r[4],'took',r[5],'abs',r[6],'hp',r[7],f'{100*(r[7] or 0)/r[8]:.0f}%',(r[9]/100,r[10]/100))
    for r in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and (type like 'defensive%' or type in ('hazard','step_back','heal_pick','cast_verified') ) order by t",(g,t-back*1000,t+300)): print('     .',round((r[0]-t)/1000,2),r[1],r[2],r[3][:330])
