"""How each log's tank gets past the Glacial Revenants' walk (4453,-5487)-(4475,-5419): place per 2 s, fights then, buffs; and ours in lq23."""
import sqlite3
from pages import lib,LOGS,T
m=lib()
for rid in LOGS:
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); tk=r.by_role("tank")[0]; F=m.ref_fighters(r,0,1000); o=[]
    for t in range(640,960,2):
        a=r.near(f"{tk}.0",t,1.2)
        if a and -5500<-a[1]<-5400: o.append(f"{t}:({a[2]:.0f},{-a[1]:.0f}){sum(f[1]<=t<=f[2] for f in F)}")
    print(rid,o[::2][:26]); ff=[(round(f[1]),round(f[2])) for f in F if f[0]=="Frostfang" and f[1]>640]; print("   frostfangs after 640:",ff)
    pos=r.positions(); ac,_=r.master(); ids=[a for a,x in ac.items() if x.get("name")=="Frostfang"]; print("   first places",sorted((round(v[0][0]),round(v[0][2]),round(-v[0][1])) for k,v in pos.items() if int(k.split(".")[0]) in ids and v[0][0]>640))
q=sqlite3.connect(f"file:{T}lq23.sqlite?mode=ro",uri=True)
for i,s in q.execute("select instance_id,started_ms from keystone_run where run_id=4 limit 4").fetchall():
    g=q.execute("select guid from keystone_member m join keystone_run k on k.id=m.keystone_run where k.run_id=4 and k.instance_id=? and m.spec=250",(i,)).fetchone()[0]
    print("ours",i,[f"{(t-s)//1000}:({x//100},{y//100})" for t,x,y in q.execute("select t,x,y from member_sample where run_id=4 and guid=? and t-? between 640000 and 1300000 and y between -550000 and -540000 order by t",(g,s)).fetchall()[::12]][:24])
