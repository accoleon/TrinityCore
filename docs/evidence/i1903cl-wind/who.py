"""who.py DB KEY FROM TO: every 2 s each member's place, health; wind ticks by member; the killing hits of each death."""
import sqlite3,sys,json,collections
db,K,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); SN=(241874,241876,241872,241911)
c=sqlite3.connect(f"file:/home/accoleon/wowmidnight-runtime/cache/i1903cl/{db}.sqlite?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un={x:(y,z) for x,y,z in c.execute("select id,entry,name from unit")}
kid,i,s=c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id limit 1 offset ?",(run,K-1)).fetchone(); mem={g:n[:4] for g,n in c.execute("select guid,name from keystone_member where keystone_run=?",(kid,))}
t0=min(x for u,x in c.execute("select unit,begin_ms from creature_combat where run_id=? and instance_id=?",(run,i)) if un[u][0] in SN); T=lambda t:(t-t0)/1000
d=a
while d<=b:
    o=[]
    for g in mem:
        r=c.execute("select x/100,y/100,100*hp/max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,t0+d*1000)).fetchone(); o.append(f"{mem[g]} ({r[0]},{r[1]}) {r[2]}%")
    n=c.execute("select count(*) from creature_combat where run_id=? and instance_id=? and begin_ms<=? and (end_ms is null or end_ms>?)",(run,i,t0+d*1000,t0+d*1000)).fetchone()[0]
    print(f"{d:+.0f}  n{n}  "+"  ".join(o)); d+=2
w=collections.Counter(); 
for g,t in c.execute("select guid,t from damage_taken where run_id=? and spell=1252825 and t between ? and ?",(run,t0+a*1000,t0+b*1000)):
    if g in mem: w[mem[g]]+=1
print("wind ticks",dict(w))
for g in mem:
    for t,sp,src,h,k in c.execute("select t,spell,source,health_removed,killed from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?",(run,g,t0+a*1000,t0+b*1000)).fetchall():
        l=collections.Counter()
        for sp,src,h in c.execute("select spell,source,health_removed from damage_taken where run_id=? and guid=? and t between ? and ?",(run,g,t-5000,t)): l[(un.get(src,('','?'))[1],sp or "melee")]+=h or 0
        mh=c.execute("select max_hp from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1",(run,g,t)).fetchone()[0]
        print(f"{mem[g]} dies {T(t):+.1f}:",[(k,f"{100*v/mh:.0f}%") for k,v in l.most_common(5)])
