"""Our Nalorakk pulls: his place, the party's casts between his casts, the deaths."""
import sqlite3,json,sys,collections
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
N={1242860:"Maul",1297792:"Onslaught",1297797:"Slam",1243011:"Fury"}
rows=db.execute("select t,json_extract(payload,'$.instance_id'),json_extract(payload,'$.spell'),json_extract(payload,'$.caster_x'),json_extract(payload,'$.caster_y'),guid,feature,type from event where run_id=3 and payload like '{\"caster_entry\":246404,%' order by t").fetchall()
print(len(rows),rows[:2])
by=collections.defaultdict(dict)
for t,i,s,x,y,g,f,ty in rows:
    if s in N and x is not None: by[i].setdefault((round(t/1500),s),(t,x,y,N[s]))
for i,d in by.items():
    v=sorted(d.values()); o=[]
    for a in v:
        if not o or a[0]-o[-1][0]>2500 : o.append(a)
    t0=o[0][0]
    print(i,' '.join(f"{n[0]}{(t-t0)/1000+5:.0f}({x:.0f},{y:.0f})" for t,x,y,n in o))
CD=[98008,108280,114050,114051,114052,97462,31821,51052,325197,322118,115310,116849,102342,740,2825,32182,390386,386208]
print("cooldown rows")
names=dict(db.execute("select guid,name from bot"))
for i,d in by.items():
    v=sorted(d.values()); t0=v[0][0]-5000; t1=v[-1][0]+12000
    c=collections.Counter(); L=[]
    for t,g,p in db.execute("select t,guid,payload from event where run_id=3 and subsystem='Combat' and feature='cooldown' and type='cast' and t between ? and ? order by t",(t0-6000,t1)):
        q=json.loads(p); L.append((round((t-t0)/1000),names[g][:-2] if 0 else names[g],q.get('name') or q.get('spell'),q.get('reason') or q.get('kind') or q.get('for')))
    if i==min(by): print(json.dumps(q)[:600])
    print('==',i,len(L)); print(' '.join(f"{a}:{b}:{n}" for a,b,n,r in L)[:3500])
