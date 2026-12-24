# offline bound of the hold-time rule: of the tombs of a run, how many still stand past it, and for how long; and dealers sent then
import sqlite3,collections,sys,math
for w in sys.argv[1:]:
    q=sqlite3.connect(f"file:{w}?mode=ro",uri=True); R=q.execute("select max(run_id) from keystone_run").fetchone()[0]; un={i:e for i,e in q.execute("select id,entry from unit")}
    n=late=0; sec=0; life=0
    for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=?",(R,)).fetchall():
        mem={g:ro for g,ro in q.execute("select guid,role from keystone_member where keystone_run=?",(kid,))}; F={}
        for t,u,x,y in q.execute("select t,unit,x,y from creature_sample where run_id=? and instance_id=? and hp>0 order by t",(R,i)):
            if un[u]==246591: F.setdefault(u,[t,x,y,t])[3]=t
        for u,(t,x,y,e) in F.items():
            b=None
            for g,ro in mem.items():
                r=q.execute("select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(R,g,t-1000,t+1000,t)).fetchone()
                if r and (b is None or math.hypot(r[0]-x,r[1]-y)<b[0]): b=(math.hypot(r[0]-x,r[1]-y),ro)
            if not b or b[0]>150: continue
            h=6 if b[1] in("tank","healer") else 8; n+=1; l=(e-t)/1000; life+=l
            if l>h: late+=1; sec+=l-h
    print(w,"tombs",n,"standing past the hold time",late,f"({100*late/n:.0f} %)","tomb seconds past it",round(sec),"of",round(life))
