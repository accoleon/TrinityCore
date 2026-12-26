import sqlite3,json,sys
name=sys.argv[1]; back=float(sys.argv[2])
c=sqlite3.connect('file:/tmp/sq/w.sqlite?mode=ro',uri=True)
g,k=c.execute('select guid,keystone_run from keystone_member where name=?',(name,)).fetchone()
st=c.execute('select started_ms from keystone_run where id=?',(k,)).fetchone()[0]
t=c.execute('select min(t) from damage_taken where guid=? and killed=1 and t>?',(g,st)).fetchone()[0]
D={118038:'Die by the Sword',97462:'Rallying Cry',23920:'Spell Reflection',190456:'Ignore Pain',202168:'Impending Victory',34428:'Victory Rush',184364:'Enraged',6552:'Pummel',386208:'DefStance'}
print('=',name,'last uses before death:',{n:[round((x-t)/1000) for (x,p) in c.execute("select t,payload from event_row where guid=? and type in('cast_verified','cast_unverified') and t between ? and ?",(g,st,t+20)) if json.loads(p).get('spell')==s][-3:] for s,n in D.items()})
for r,f,y,p in c.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? order by t",(g,t-back*1000,t+20)):
    if f in('metrics','spacing','facing','owner') or y in('cast_verified','cast_unverified','reach_seen','burn_ahead'): continue
    if y=='cast' and json.loads(p).get('what') in('override',): continue
    print('  ',round((r-t)/1000,2),f,y,p[:int(sys.argv[3])])
