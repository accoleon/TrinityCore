import sqlite3,json,collections
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
t0=db.execute("select min(t) from event where run_id=3 and payload like '{\"caster_entry\":246404,%' and json_extract(payload,'$.instance_id')=3").fetchone()[0]-5000
nm=dict(db.execute("select guid,name from bot"))
P=[g for g,n in nm.items() if n.endswith('bc') or (n.endswith('c'))]
P=[g for g in P if nm[g] in('Kedrelac','Braevac','Tethouac','Gelveinac','Gouglorac')]
q=','.join(map(str,P))
print('t0',t0)
for t,g,x,y,ty,p in db.execute(f"select t,guid,x,y,type,payload from event where run_id=3 and guid in ({q}) and t between {t0} and {t0+185000} and (type like '%death%' or type='died' or (subsystem='Combat' and feature='damage' and type='taken' and json_extract(payload,'$.killed')=1)) order by t"):
    print(round((t-t0)/1000,1),nm[g],ty,round(x or 0),round(y or 0),p[:230])
s=collections.Counter()
for t,g,p in db.execute(f"select t,guid,payload from event where run_id=3 and guid in ({q}) and t between {t0} and {t0+185000} and type='taken'"):
    d=json.loads(p); s[(d['source_entry'],d['spell'])]+=d.get('health_removed') or 0
print([(k,v//1000) for k,v in s.most_common(10)])
for t,g,x,y in db.execute(f"select t,guid,x,y from event where run_id=3 and guid=(select guid from bot where name='Kedrelac') and x is not null and t between {t0} and {t0+175000} group by t/15000"): print(f"{(t-t0)//1000}:({x:.0f},{y:.0f})",end=' ')
print()
for r in db.execute(f"select feature,type,count(*),max(substr(payload,1,330)) from event where run_id=3 and guid=(select guid from bot where name='Kedrelac') and t between {t0} and {t0+100000} and payload like '%tank%' group by 1,2 order by 3 desc limit 8"): print(r)
print("-- boss hp by 15 s, and tank_at stands")
h={}
for t,p in db.execute(f"select t,payload from event where run_id=3 and guid in ({q}) and type='cast_verified' and t between {t0} and {t0+185000} and payload like '%\"target_entry\":246404%'"):
    d=json.loads(p); h[(t-t0)//15000]=d['hp_to']
print({k*15:round(v/183.367e4,1) for k,v in h.items()})
print(db.execute(f"select json_extract(payload,'$.kind'),count(*),min(t)-{t0},max(t)-{t0},max(substr(payload,1,300)) from event where run_id=3 and guid in ({q}) and t between {t0} and {t0+185000} and feature='encounter' and type='stand' group by 1").fetchall())
print(db.execute(f"select type,count(*),max(substr(payload,1,200)) from event where run_id=3 and t between {t0+160000} and {t0+400000} and guid in ({q}) and (type like '%dead%' or type like '%died%' or type like '%kill%' or feature like '%death%' or type like '%wipe%') group by 1").fetchall())
