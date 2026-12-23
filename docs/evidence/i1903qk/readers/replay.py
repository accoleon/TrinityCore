"""replay.py: every carried pull of the Sentinel. At the pull (the first Blizzard check with the boss in combat: the encounter's open): each
member's yards off the floor (radius 29) and its Blizzard's Wrath ticks in 10 s. Then the new rule on the recorded walk: the member's place on the
floor, its yards to it as the puller turned back (`regroup`), the seconds the puller had from there to its stand, and by how much a
member that leaves then at 7 yd/s would be late at the stand's start."""
from pulls import *
PL=(4571.2,-5228.1); out=[]
tot=C.Counter()
for s,r,db,e,pl in load():
    if e[2]!='Sentinel of Winter': continue
    cx,cy,R,sp=BOSS[e[2]]; t0=e[3]; nm={g:(n,role) for g,n,role,_ in pl}
    ks=1798011705530 if s=='qf' else db.execute("select min(t) from event where run_id=? and map=2825",(r,)).fetchone()[0]
    lv=20 if e[1]<=4 else 24
    j=reg=std=None
    for t,g,p in db.execute("select t,guid,payload from event where run_id=? and subsystem='Group' and feature='pull' and type in('leftover','chain') and t between ? and ? order by t",(r,t0-45000,t0+1500)):
        if g not in nm: continue
        d=json.loads(p)
        if d['result']=='boss_joined': j=d
        if d['result']=='regroup': reg=t
        if d['result']=='stand': std=t
    off=[];tick=[];late=[]
    T=t0
    for g,(n,role) in sorted(nm.items(),key=lambda x:x[1][1]=='tank'):
        P=pos(db,r,g,t0-60000,t0+5000); q=at(P,T)
        off.append(max(0,round(math.hypot(q[0]-cx,q[1]-cy)-R)))
        k=sum(1 for (p,) in db.execute("select payload from event where guid=? and run_id=? and subsystem='Combat' and feature='damage' and type='taken' and t between ? and ?",(g,r,t0-1000,t0+10000)) if json.loads(p).get('spell')==sp); tick.append(k)
        if reg and std and role!='tank':
            a=at(P,reg); y=math.hypot(a[0]-PL[0],a[1]-PL[1]); late.append((round(y),round(y*1.05/7-(std-reg)/1000,1)))
    if s!='no' or 1:
        tot[(s,lv,'ticks')]+=sum(tick)
    dead=[(t-t0)/1000 for g in nm for (t,) in db.execute("select t from event where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?",(r,g,t0-1000,t0+10000))]
    print(f"{s} +{lv} i{e[1]} {(t0-ks)/1000:.0f}s | beside {j['creatures'] if j else 0} | off floor {off} | ticks {tick} | deaths to 10 s {len(dead)} | {e[5]} {(e[4]-t0)/1000:.0f}s | walk back {((std-reg)/1000) if reg and std else None}: yd,late {late}")
print(dict(tot))
