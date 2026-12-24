"""Members' distance to the tank per stage of the fetch of route pull 8's pack beside the Spirit of Hunger 11000565, the log of route blood beside our keys.
Second 0 is the pack's first fight. A cell is yards to the tank / yards to the Spirit's whole walk.
usage: stages.py ARCHIVE [UNTIL_S]"""
import sqlite3,sys,math,statistics
from logs import *
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); until=float(sys.argv[2]) if len(sys.argv)>2 else 1e9
run=q.execute("select max(run_id) from member_sample").fetchone()[0]
STAGE=((-10,"waits"),(-4,"tank sets out"),(0,"first fight"),(4,"in the pack"),(8,"turned"),(12,"on the way back"),(18,"on the way back"),(24,"at the stand"),(32,"stands"))
N={250:"Blood",65:"Holy",71:"Arms",262:"Elemental",261:"Subtlety"}; ORDER=("Holy","Arms","Elemental","Subtlety")
L=Log("26968381"); T0=min(L.spawn[s].t for s in (11000505,11000535,11000529,11000525,11000530) if s in L.spawn); by={L.spec[a].split("-")[1]:a for a in L.members}
ref={}
for d,_ in STAGE:
    tk=L.at(L.tank,T0+d)
    for n in ORDER:
        p=L.at(by[n],T0+d); ref[d,n]=(math.dist(p,tk),seg(p,SPIRIT)) if p and tk else None
ours={}
for kid,i,s in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
    m={N[x]:g for g,x in q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,))}
    t=[(b-s)/1000 for b, in q.execute("select begin_ms from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name in('Curious Yearling','Thornclaw Gatherer','Territorial Matriarch','Earthwhisper Tender') and begin_x between 4180 and 4210 and begin_y between -5080 and -5045 and begin_ms>?",(run,i,s+150000))]
    if not t: print(f"key {kid}: the pack is not fetched by {until:.0f} s"); continue
    t0=min(t)
    def at(g,sec):
        r=q.execute("select x,y,t from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1",(run,g,s+(sec-2)*1000,s+(sec+2)*1000,s+sec*1000)).fetchone(); return (r[0]/100,r[1]/100) if r else None
    print(f"key {kid}: first fight {t0:.0f} s")
    for d,_ in STAGE:
        if t0+d>until: continue
        tk=at(m["Blood"],t0+d)
        for n in ORDER:
            p=at(m[n],t0+d)
            if p and tk: ours.setdefault((d,n),[]).append((math.dist(p,tk),seg(p,SPIRIT)))
print(f"{'second':>6} {'stage':16} "+" ".join(f"{n+' log':>16} {'ours':>16}" for n in ORDER))
f=lambda v:"-" if not v else f"{v[0]:.0f}/{v[1]:.0f}"
for d,name in STAGE:
    print(f"{d:6d} {name:16} "+" ".join(f"{f(ref[d,n]):>16} {(lambda v:'-' if not v else f'{statistics.median(x[0] for x in v):.0f}({min(x[0] for x in v):.0f}-{max(x[0] for x in v):.0f})/{min(x[1] for x in v):.0f}')(ours.get((d,n))):>16}" for n in ORDER))
