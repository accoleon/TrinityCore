# every Earth Bolt cast left to the warrior's reflection: did it turn it back
import sqlite3,json,sys
for f in sys.argv[1:]:
    q=sqlite3.connect(f"file:{f}?mode=ro",uri=True); n=ok=0; miss=[]
    for i,t,g,p in q.execute("select instance_id,t,guid,payload from event_row where type='kick_left_to_reflect'").fetchall():
        d=json.loads(p); n+=1; end=t+d['end_in_ms']+300
        a=q.execute("select count(*) from member_aura where instance_id=? and guid=? and spell=23920 and what=0 and t between ? and ?",(i,g,t-5000,end)).fetchone()[0]
        ok+=a>0
        if not a:
            s=q.execute("select started_ms from keystone_run where instance_id=?",(i,)).fetchone()[0]
            h=q.execute("select max(damage) from damage_taken where instance_id=? and guid=? and spell=? and t between ? and ?",(i,g,d['spell'],t,end+1500)).fetchone()[0]
            last=q.execute("select max(t) from member_aura where instance_id=? and guid=? and spell=23920 and what=0 and t<?",(i,g,t)).fetchone()[0]
            cd=q.execute("select group_concat(json_extract(payload,'$.spell')||'@'||(t-?)) from event_row where instance_id=? and guid=? and type='cast_verified' and t between ? and ?",(t,i,g,t,end+300)).fetchone()[0]
            miss.append((i,round((t-s)/1000),d['spell'],d['end_in_ms'],h,last and (t-last)//1000,cd))
    print(f,n,"left",ok,"reflected"); [print("  ",x) for x in miss]
