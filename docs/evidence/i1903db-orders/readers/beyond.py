"""Per key: every Spirit of Hunger 245855 fought that is on no pull of the key's route, and every Keen-Eyed Striker 241816/245752 whose fight begins after 200 s:
its spawn, when and where, who struck it first, and the members' places then.
usage: beyond.py ARCHIVE [UNTIL_S]"""
import sqlite3,sys,json,math,re
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); until=float(sys.argv[2]) if len(sys.argv)>2 else 1e9
run=q.execute("select max(run_id) from member_sample").fetchone()[0]
own=set(int(x) for l in open("/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide") if l.startswith("route keystone/blood ") for x in re.search(r"spawn ([\d,]+)",l)[1].split(","))
S={250:"T",66:"T",65:"Holy",71:"Arms",262:"Ele",261:"Sub"}; tot=[0,0]
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
    m={g:S.get(x,x) for g,x in q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}; o=[]
    sp={}
    for p, in q.execute("select payload from event_row where run_id=? and instance_id=? and type='engaged' and t>=?",(run,i,s)):
        e=json.loads(p); sp[int(e["guid"].split("-")[-1],16)]=e.get("spawn_id",0)
    for u,low,entry,name,b,e,by,x,y in q.execute("select c.unit,u.low,u.entry,u.name,begin_ms,end_ms,end_by,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry in(245855,241816,245752) and begin_ms between ? and ? order by begin_ms",(run,i,s,s+until*1000 if until<1e8 else s+10**8)).fetchall():
        spirit=entry==245855; sid=sp.get(low,0)
        if spirit and sid in own or not spirit and b-s<200000: continue
        tot[0 if spirit else 1]+=1
        h=q.execute("select t,guid,spell from damage_done where run_id=? and instance_id=? and target=? and t between ? and ? order by t limit 1",(run,i,u,b-1500,b+3000)).fetchone()
        pl=[]
        for g,n in m.items():
            r=q.execute("select x,y from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,b)).fetchone()
            if r: pl.append((math.dist((r[0]/100,r[1]/100),(x,y)),n))
        o.append(f"   {(b-s)/1000:.0f} s {name} spawn {sid} {'on the route' if sid in own else 'on no pull'} ({x:.0f},{y:.0f}), ended {by} {e and round((e-s)/1000)}; first hit "+(f"{m.get(h[1],h[1])} {h[2]} at {(h[0]-b)/1000:+.1f} s" if h else "none")+"; members "+" ".join(f"{n} {d:.0f}" for d,n in sorted(pl)))
    print(f"key {kid}: {len(o)}"); print("\n".join(o)) if o else None
print(f"Spirits beyond the route {tot[0]}, Strikers after 200 s {tot[1]}")
