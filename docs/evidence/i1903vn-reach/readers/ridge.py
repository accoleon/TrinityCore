"""ridge.py ARCHIVE: ridgelog.py on our keys: from 80 s before Sentinel of Winter's fight to it, how far each member runs ahead of the healer
(nearer the boss's place than it, 2-D), the dealers' seconds beyond 40 yd, the stops (`pull.chain` closes_up) and how long the puller waited for the boss's floor."""
from reach import *
pool=[]
for k,(l,run,inst,s,e) in KEYS.items():
    b=c.execute("select begin_ms,begin_x,begin_y from creature_combat cc join unit u on u.id=cc.unit where u.entry=244100 and cc.instance_id=? and cc.run_id=? order by begin_ms limit 1",(inst,run)).fetchone()
    if not b or not guids(k,65): print(l,'no boss'); continue
    t0,bx,by=b; h=guids(k,65)[0]; tk=guids(k,250); tk=tk[0] if tk else None; S={g:series(k,g) for g in guids(k)}; T={g:[r[0] for r in S[g]] for g in S}
    mx=collections.Counter(); wh={}; far=collections.Counter(); hp={}
    for t in range(t0-80000,t0,1000):
        a=at(S[h],T[h],t)
        if not a or not a[6]&1: continue
        hy=math.dist(a[1:3],(bx,by))
        for g in S:
            m=at(S[g],T[g],t)
            if g==h or not m or not m[6]&1: continue
            d=math.dist(m[1:3],a[1:3])
            if math.dist(m[1:3],(bx,by))<hy:
                if d>mx[g]: mx[g]=d; wh[g]=round((t-t0)/1000)
                if d>40: far[g]+=1; hp[g]=min(hp.get(g,100),100*m[4]/max(1,m[5]))
    ds=[g for g in S if g not in(h,tk)]; m=max(mx[g] for g in ds); f=sum(far[g] for g in ds)
    cu=[p.get('apart_yd',0) for t,g,p in rows(k,'pull','chain',t0-80000,t0) if p.get('result')=='closes_up']
    fl=[p.get('waited_s') for t,g,p in rows(k,'pull','carry',t0-80000,t0+1000) if p.get('result') in('floor_ready','floor_spent')]
    pool.append((m,f)); print(l,f"boss at {sec(k,t0):.0f} | dealers ahead max {m:.0f} yd, beyond 40 {f} s, lowest health there {min([hp[g] for g in ds if g in hp],default=100):.0f} % | "+", ".join(f"{SPEC.get(MEMBERS[g][2],MEMBERS[g][2])} {mx[g]:.0f}@{wh.get(g,0)}" for g in S if g!=h)+f" | closes_up {len(cu)} | floor wait {fl}")
import statistics
print("n",len(pool),"median max ahead",round(statistics.median(x[0] for x in pool)),"over 60:",sum(x[0]>60 for x in pool),"median dealer-seconds beyond 40:",statistics.median(x[1] for x in pool))
