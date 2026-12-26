"""ridgelog.py: per log, from 80 s before the first blow on Sentinel of Winter to it: how far each member runs ahead of the healer (nearer the boss's place than it, 2-D),
the seconds beyond 40 yd, the tank's lead, who is first at the stand, and the seconds in which a member at the front stands (moves under 2 yd in a second)."""
from logs import *
ids=[a for a in sys.argv[1:] if a.isdigit()] or sorted(p[:-5] for p in os.listdir("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk") if p.endswith(".json") and p[:-5].isdigit())
WIN=80; pooled=[]; waits=[]; verbose='--v' in sys.argv
for run in ids:
    try:
        r,pl,tr,act,healer,tank=read(run); npc=[i for i,a in r.actors().items() if a.get('gameID')==244100] if hasattr(r,'actors') else None
        if npc is None:
            m=r.master()[0]; npc=[i for i,a in m.items() if (a.get('gameID') if isinstance(a,dict) else None)==244100]
        t0=min(r.fs(e["timestamp"]) for e in r.events("DamageDone","Friendlies") if e.get("targetID") in npc)
    except (Exception,SystemExit) as e: print(run,'not read',type(e).__name__,str(e)[:100]); continue
    ts={g:[p[0] for p in v] for g,v in tr.items()}; b=at(tr[tank],ts[tank],t0,6)
    if not b: print(run,'no place'); continue
    dps=[g for g in pl if g not in(healer,tank)]; mx=collections.Counter(); far=collections.Counter(); wh={}; front=0
    for t in range(int(t0)-WIN,int(t0)):
        h=at(tr[healer],ts[healer],t)
        if not h: continue
        hy=math.dist(h[1:3],b[1:3])
        for g in dps+[tank]:
            a=at(tr[g],ts[g],t)
            if not a: continue
            d=math.dist(a[1:3],h[1:3]); ahead=math.dist(a[1:3],b[1:3])<hy
            if ahead:
                if d>mx[g]: mx[g]=d; wh[g]=int(t-t0)
                if d>40:
                    far[g]+=1
                    n=at(tr[g],ts[g],t+1)
                    if g!=tank and n and math.dist(n[1:3],a[1:3])<2: front+=1
    m=max((mx[g] for g in dps),default=0); pooled.append((m,sum(far[g] for g in dps),mx[tank],far[tank]))
    lv=r.record.get('mythic_level'); print(f"{run} +{lv} {pl[healer]['spec']}: dealers ahead max {m:.0f} yd | "+", ".join(f"{pl[g]['spec'].split('-')[-1]}{'(T)' if g==tank else ''} {mx[g]:.0f}@{wh.get(g,0)} far {far[g]} s" for g in [tank]+dps)+f" | dealers standing out there {front} s")
print("n",len(pooled),"median max ahead dealers",statistics.median(x[0] for x in pooled),"over 60:",sum(x[0]>60 for x in pooled),"median dealer-seconds beyond 40",statistics.median(x[1] for x in pooled),"tank ahead max",statistics.median(x[2] for x in pooled))
