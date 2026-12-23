# usage: storm.py <db> <encounter> <guid> <from s> <to s> [features] : one member's rows with its distance to the storm's caster
import sqlite3,json,sys,math
c=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); eid,g,a,b=int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5])
i,o,e=c.execute('select instance_id,opened_ms,ended_ms from encounter where id=?',(eid,)).fetchone()
C=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where feature='timeline' and type='enemy_cast_begin' and t between ? and ? and payload like '%1235656%'",(o,e+30000))]
C=[(t,d['caster_x'],d['caster_y']) for t,d in C if d.get('instance_id')==i and d.get('spell')==1235656]
print('storm casts at',[round((t-o)/1000,1) for t,x,y in C])
skip={'metrics','heal','rotation','facing','damage'}
want=set(sys.argv[6].split(',')) if len(sys.argv)>6 else None
for t,s,f,ty,x,y,p in c.execute('select t,subsystem,feature,type,x,y,payload from event where guid=? and t between ? and ? order by t,id',(g,o+a*1000,o+b*1000)):
  if want is not None and f not in want or want is None and f in skip and not (f=='damage' and ty=='taken'): continue
  k=min(C,key=lambda q:abs(q[0]-t))
  d=math.hypot(x-k[1],y-k[2]) if x is not None else -1
  print('%7.2f %5.1fyd %s/%s %s'%((t-o)/1000,d,f,ty,p[:int(sys.argv[7]) if len(sys.argv)>7 else 330]))
