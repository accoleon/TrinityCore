"""dipstats.py DB...: each time a gather's draw ended for the tank's health: its health 1, 2, 3 s later, the lowest in 10 s, and whether it died within 10 s. Every place of the dungeon."""
import sqlite3,sys,json,statistics as st
C="/home/accoleon/wowmidnight-runtime/cache/i1903cl/"; R=[]
for db in sys.argv[1:]:
    c=sqlite3.connect(f"file:{C}{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]
    for g,t,p in c.execute("select guid,t,payload from event_row where run_id=? and feature='pull' and type='chain' and payload like '%\"tank_health\"%'",(run,)).fetchall():
        p=json.loads(p)
        if p.get("result")!="stop": continue
        s=[((x-t)/1000,100*h/m) for x,h,m in c.execute("select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t",(run,g,t-3000,t+10000))]
        at=lambda d:next((h for x,h in s if x>=d),None)
        low=next((x for x,h in s if x>0 and h>=60),None)
        R.append((db,round(p["tank_hp_pct"]),*(at(d) and round(at(d)) for d in(-1,.5,1,2,3)),low,round(min(h for x,h in s if x>=0)),p["leg"],p["legs"])); 
print("db, hp at stop, hp at -1 +0.5 +1 +2 +3 s, s until 60 %, lowest in 10 s, leg, legs")
for r in R: print(*r)
b=[r[7] for r in R]; print(len(R),"stops; back at 60 % within 1 s",sum(x is not None and x<=1 for x in b),"1.5 s",sum(x is not None and x<=1.5 for x in b),"2 s",sum(x is not None and x<=2 for x in b),"3 s",sum(x is not None and x<=3 for x in b),"dead within 10 s",sum(r[8]==0 for r in R))
