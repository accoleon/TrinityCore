# nopath.py DIR...: members whose walk to the cover had no path at the first Onslaught (12-24 s), by pull
import sqlite3,sys
for w in sys.argv[1:]:
    c=sqlite3.connect(f"file:{w}/bots-events.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from run").fetchone()[0]; seen=set(); o=[]
    for inst,a in c.execute("select instance_id,opened_ms from encounter where run_id=? and name='Nalorakk' order by opened_ms",(run,)).fetchall():
        if inst in seen: continue
        seen.add(inst)
        o+=[n for n, in c.execute("select distinct b.name from event e join bot b on b.guid=e.guid where e.run_id=? and e.t between ? and ? and feature='encounter' and payload like '%\"why\":\"cover\"%' and payload like '%\"path_type\":8%' and payload like '%\"spot_yd\":4%' ",(run,a+15000,a+24000))]
        o+=[n for n, in c.execute("select distinct b.name from event e join bot b on b.guid=e.guid where e.run_id=? and e.t between ? and ? and feature='encounter' and payload like '%\"why\":\"cover\"%' and payload like '%\"path_type\":8%' and payload like '%\"spot_yd\":5%'",(run,a+15000,a+24000))]
    print(w.split("/")[-1],len(seen),"pulls",len(set(o)),"members",sorted(set(o)))
