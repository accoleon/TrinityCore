"""Our Fractured Shivercores (run 3): begins of Winter's Shroud, life, kicks."""
import sqlite3,json
from collections import defaultdict
c=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro",uri=True)
for i,inst,lo,hi in c.execute("select id,instance_id,opened_ms,ended_ms from encounter where run_id=3 and encounter_id=3208").fetchall():
    U=defaultdict(lambda:dict(b=[],h=[])); 
    for t,p in c.execute("select t,payload from event where run_id=3 and type='enemy_cast_begin' and t between ? and ?",(lo,hi)):
        d=json.loads(p)
        if d["instance_id"]==inst and d["caster_entry"]==244759: U[d["caster_guid"]]["b"].append((t-lo)/1000)
    ps=[g for g,in c.execute("select guid from encounter_player where encounter=?",(i,))]
    for t,p in c.execute(f"select t,payload from event where run_id=3 and feature='damage' and type in('done','white') and t between ? and ? and guid in ({','.join(map(str,ps))}) order by t",(lo,hi)):
        if '"target_entry":244759' in p and 'target_guid' in p:
            d=json.loads(p); U[int(d["target_guid"].split("-")[-1],16)]["h"].append((t-lo)/1000)
    mh=c.execute("select max(max_health) from encounter_target where encounter=? and entry=244759",(i,)).fetchone()
    nb=sum(len(u["b"]) for u in U.values()); life=sorted(u["h"][-1]-(u["b"][0] if u["b"] else u["h"][0]) for u in U.values() if u["h"])
    gaps=sorted(round(b-a,1) for u in U.values() for a,b in zip(u["b"],u["b"][1:]))
    print(f"i{inst} {(hi-lo)/1000:.0f}s cores {len(U)} shrouds {nb} = {nb/max(1,len(U)):.1f} a core, health {mh}, life med {life[len(life)//2] if life else None}, gaps {gaps[:30]}")
    for k,u in sorted(U.items(),key=lambda x:(x[1]['h'] or [0])[0])[:4]: print("    core first hit",round((u['h'] or [-1])[0],1),"begins",[round(x,1) for x in u['b']],"last hit",round((u['h'] or [-1])[-1],1))
