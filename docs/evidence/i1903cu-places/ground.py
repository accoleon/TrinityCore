# hits a place answers, a living member-minute, key start to 560 s. usage: ground.py label=db:run ...
import sqlite3,sys,collections
for a in sys.argv[1:]:
  lab,db=a.split('='); db,run=db.split(':'); run=int(run); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); H=collections.Counter(); K=collections.Counter(); pct=collections.Counter(); al=0; T=collections.Counter()
  for kid,ins,s in c.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(run,)).fetchall():
    mem={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(kid,))}; e=s+560000
    al+=len({(g,t//1000) for g,t,hp in c.execute('select guid,t,hp from member_sample where run_id=? and instance_id=? and t between ? and ?',(run,ins,s,e)) if g in mem and hp>0})
    for g,sp,src,x,ab,m,k in c.execute('select d.guid,spell,u.name,damage,absorbed,max_hp,killed from damage_taken d left join unit u on u.id=d.source where run_id=? and instance_id=? and t between ? and ?',(run,ins,s,e)):
      if g in mem and x+ab>0:
        T[g in mem]+=(x+ab)/max(1,m)
        if sp in(1297701,1234846,1235405): H[sp,mem[g].startswith('tank')]+=1; pct[sp]+=(x+ab)/max(1,m); K[sp]+=bool(k)
  am=al/60; print(lab,f'{am:.0f} member-min',{n:(round(H[sp,False]/am,3),'tank',round(H[sp,True]/am,3),'health/min',round(pct[sp]/am,3),'kills',K[sp]) for sp,n in((1297701,'Rotten Ground'),(1234846,'boss 1234846'),(1235405,'boss 1235405'))},'all damage health/min',round(T[True]/am,2))
