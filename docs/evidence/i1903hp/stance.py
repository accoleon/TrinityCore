"""stance.py DB RUNS: Defensive Stance 386208 at every bellow the warrior takes: on, or OFF and the seconds since it was left; the hit before absorbs in thousands."""
import sqlite3, sys
c = sqlite3.connect(sys.argv[1])
# at each bellow hit on an Arms: seconds since Defensive Stance was applied/removed
for run,name,g in c.execute("select distinct en.run_id,p.name,p.guid from encounter en join encounter_player p on p.encounter=en.id where en.run_id in("+sys.argv[2]+") and p.name like 'Tretrarrei%' order by 1,2").fetchall():
    o=c.execute("select min(opened_ms) from encounter en join encounter_player p on p.encounter=en.id where en.run_id=? and p.name=?",(run,name)).fetchone()[0]
    out=[]
    for t,d,orig in c.execute("select t,json_extract(payload,'$.damage'),json_extract(payload,'$.original') from event where run_id=? and guid=? and type='taken' and t>? and (payload like '%\"spell\":1235125,%' or payload like '%\"spell\":1234681,%') and payload like '%\"kind\":\"spell\"%' order by t",(run,g,o)):
        a=c.execute("select t,json_extract(payload,'$.what') from event where run_id=? and guid=? and type='aura' and payload like '%\"spell\":386208,%' and t<=? order by t desc limit 1",(run,g,t)).fetchone()
        out.append(f"{(t-o)/1e3:.0f}:{'on' if a and a[1]=='apply' else 'OFF '+str(round((t-a[0])/1e3,1) if a else '-')} {orig//1000}")
    print(run,name[-2:],' | '.join(out))
