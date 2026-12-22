import sqlite3,sys,json,pickle
db,run,out=sys.argv[1:4]
c=sqlite3.connect('file:%s?mode=ro&immutable=1'%db,uri=True)
names=dict(c.execute("select guid,name from bot"))
T=[];A={}
q="select t,guid,payload from event where run_id=? and subsystem='Combat' and feature='damage' and type='%s' and map=2825"
n=0
for t,g,p in c.execute(q%'taken',(run,)):
    d=json.loads(p)
    if n<2: print(d); n+=1
    s=d.get('source_guid','')
    if not s.startswith('Creature'): continue
    k=(names.get(g,'?')[-2:],s); a=A.setdefault(k,[t,t,d.get('source_entry')]); a[0]=min(a[0],t);a[1]=max(a[1],t)
    T.append((t,names.get(g,'?'),s,d.get('source_entry'),d.get('spell'),d.get('damage',0),d.get('absorbed',0),d.get('health_removed',0),d.get('original',0),d.get('max_hp',0),d.get('killed'),d.get('clean',0),d.get('kind')))
for t,g,p in c.execute(q%'done',(run,)):
    d=json.loads(p); s=d.get('target_guid','')
    if not s.startswith('Creature'): continue
    k=(names.get(g,'?')[-2:],s); a=A.setdefault(k,[t,t,d.get('target_entry')]); a[0]=min(a[0],t);a[1]=max(a[1],t)
pickle.dump((T,A),open(out,'wb')); print(len(T),len(A))
