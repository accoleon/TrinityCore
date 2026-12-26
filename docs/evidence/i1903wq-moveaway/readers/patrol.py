"""Every Spirit of Hunger 245855 of each key: samples, the box of its places before its fight, share moving, second its fight began. patrol.py DB LAST_SECOND"""
import sqlite3,sys
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); L=int(sys.argv[2])*1000
for k,inst,st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
    lab,=c.execute("select substr(name,-2) from keystone_member where keystone_run=? limit 1",(k,)).fetchone(); o=[]
    for u,low in c.execute("select distinct u.id,u.low from unit u join creature_sample s on s.unit=u.id where s.instance_id=? and u.entry=245855",(inst,)).fetchall():
        b=c.execute("select begin_ms,begin_x,begin_y from creature_combat where unit=? and instance_id=? and begin_ms>=? order by 1 limit 1",(u,inst,st-20000)).fetchone()
        r=c.execute("select count(*),min(x)/100,max(x)/100,min(y)/100,max(y)/100,avg((flags&2)>0) from creature_sample where unit=? and instance_id=? and t between ? and ?",(u,inst,st,min(st+L,b[0] if b else st+L))).fetchone()
        o.append(f"low {low} n{r[0]} x{r[1]}..{r[2]} y{r[3]}..{r[4]} moving {r[5] or 0:.2f} fight {'%.0f s at (%d,%d)'%((b[0]-st)/1000,b[1],b[2]) if b else 'none'}")
    print(lab,*o,sep=" | ")
