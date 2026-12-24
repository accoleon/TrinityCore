"""Every Spirit of Hunger / walking Glacial Revenant fight of a set: when and where it began, the tank, the nearest member, the last chain rows."""
import sqlite3,json,sys,math
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); lo=int(sys.argv[2]); E=set(map(int,sys.argv[3].split(",")))
un={i:(n,e,l) for i,n,e,l in q.execute("select id,name,entry,low from unit")}
SP={250:"DK",65:"Pal",71:"Arms",262:"Ele",261:"Sub"}
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=4").fetchall():
    mem={g:SP[sp] for g,sp in q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}
    d=[(round((t-s)/1000),mem[g]) for t,g in q.execute("select t,guid from event_row where run_id=4 and type='died' and instance_id=? order by t",(i,)) if g in mem]
    print("KEY",kid,"deaths",d)
    for u,b,e,x,y,r in q.execute("select unit,begin_ms,end_ms,begin_x,begin_y,reason from creature_combat where run_id=4 and instance_id=? order by begin_ms",(i,)).fetchall():
        if un[u][1] not in E or (b-s)/1000<lo: continue
        pos=[]
        for g in mem:
            a=q.execute("select x/100.0,y/100.0,t from member_sample where run_id=4 and guid=? and t between ? and ? order by abs(t-?) limit 1",(g,b-2500,b+2500,b)).fetchone()
            if a: pos.append((round(math.dist(a[:2],(x,y))),mem[g],round(a[0]),round(a[1])))
        ch=[(round((t-s)/1000,1),json.loads(p).get("result"),json.loads(p).get("chain"),json.loads(p).get("kind","")) for t,p in q.execute("select t,payload from event_row where run_id=4 and instance_id=? and type='chain' and t<? order by t desc limit 40",(i,b+300)) ]
        ch=[c for c in ch if c[1] in("begin","draw","stand","collapsed","gathered","ended","lost","left")][:4][::-1]
        nf=q.execute("select count(*) from creature_combat where run_id=4 and instance_id=? and begin_ms<? and (end_ms is null or end_ms>?)",(i,b-500,b)).fetchone()[0]
        print(f"  {(b-s)/1000:.1f}-{((e or b)-s)/1000:.0f} {un[u][0]} low {un[u][2]} at ({x:.0f},{y:.0f}) {r} fighting {nf}",sorted(pos),ch)
