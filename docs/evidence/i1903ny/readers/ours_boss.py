"""ours_boss.py ENCOUNTER ENTRY[,ENTRY]: every cast begun and landed of our pulls (run 3 of the i1903no archive), s from the pull."""
import sqlite3, json, sys
DB="/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite"
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True)
enc=int(sys.argv[1]); ent={int(x) for x in sys.argv[2].split(",")}
for i,inst,lo,hi,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=3 and encounter_id=? order by opened_ms",(enc,)).fetchall():
    mh=c.execute("select max(max_health) from encounter_target where encounter=? and entry in (%s)"%",".join(map(str,ent)),(i,)).fetchone()[0]
    out=[]
    for t,y,p in c.execute("select t,type,payload from event where run_id=3 and feature='timeline' and type in ('enemy_cast_begin','enemy_cast') and t between ? and ? order by t",(lo-3000,hi)):
        d=json.loads(p)
        if d["instance_id"]==inst and d["caster_entry"] in ent and (y=="enemy_cast_begin"): out.append(f"{d['spell']} {(t-lo)/1000:.1f}" + (f"({d['caster_health_pct']:.0f})" if 'caster_health_pct' in d else ""))
    print(f"i{inst} {res} {(hi-lo)/1000:.0f}s maxhp {mh}:"," ".join(out[:40]))
p=c.execute("select payload from event where run_id=3 and type='enemy_cast_begin' limit 1").fetchone(); print(p)
p=c.execute("select payload from event where run_id=3 and type='enemy_cast' limit 1").fetchone(); print(p)
