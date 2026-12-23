from pulls import *
import sys
for s,r,db,e,pl in load():
    if e[2]!='Sentinel of Winter': continue
    cx,cy,R,sp=BOSS[e[2]]; t0=e[3]
    ks=db.execute("select min(t) from event where run_id=? and map=2825",(r,)).fetchone()[0]
    print(f"== {s} inst {e[1]} +{(t0-ks)/1000:.0f}s {e[5]} {(e[4]-t0)/1000:.0f}s")
    for g,n,role,spec in sorted(pl,key=lambda x:x[2]):
        P=pos(db,r,g,t0-40000,t0+15000)
        row=[]
        for dt in (-30,-20,-15,-10,-8,-6,-4,-2,0,1,2,3,4,6,8):
            q=at(P,t0+dt*1000); row.append('  ? ' if q is None else f"{math.hypot(q[0]-cx,q[1]-cy):4.0f}")
        q=at(P,t0)
        tk=db.execute("select t,payload from event where guid=? and run_id=? and subsystem='Combat' and feature='damage' and type='taken' and t between ? and ?",(g,r,t0-1000,t0+20000)).fetchall()
        w=[(round((t-t0)/1000,1)) for t,p in tk if json.loads(p).get('spell')==sp]
        print(f"  {n[:9]:9} {role[:6]:6} {' '.join(row)} | at {q and tuple(round(v) for v in q)} ticks {w}")
