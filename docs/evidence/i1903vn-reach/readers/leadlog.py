"""leadlog.py [RUN...]: every span to second 300 of a log's key in which the tank is more than 30 yd from the healer while it fights: length, greatest distance,
the seconds the tank stands in it, the seconds the healer stands, and every cast of the healer in it."""
from logs import *
ids=[a for a in sys.argv[1:] if a.isdigit()] or sorted(p[:-5] for p in os.listdir("/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk") if p.endswith(".json") and p[:-5].isdigit())
al=[]
for run in ids:
    try: r,pl,tr,act,healer,tank=read(run)
    except (Exception,SystemExit): continue
    ts={g:[p[0] for p in v] for g,v in tr.items()}; first=min(v[0] for v in act.values()); _,ab=r.master(); sp=[]
    for t in range(int(first),int(first)+300):
        h,a=at(tr[healer],ts[healer],t),at(tr[tank],ts[tank],t)
        if not h or not a or not fights(act,tank,t): continue
        d=math.dist(h[1:3],a[1:3])
        if d<=30: continue
        n,m=at(tr[tank],ts[tank],t+1),at(tr[healer],ts[healer],t+1)
        st=bool(n) and math.dist(n[1:3],a[1:3])<2; hs=bool(m) and math.dist(m[1:3],h[1:3])<2
        if sp and t-sp[-1][1]<=3: c=sp[-1]; c[1]=t; c[2]=max(c[2],d); c[3]+=st; c[4]+=hs
        else: sp.append([t,t,d,int(st),int(hs)])
    cs=[(r.fs(e["timestamp"]),str(ab.get(e["abilityGameID"],e["abilityGameID"]))) for e in r.events("Casts","Friendlies") if e["type"]=="cast" and e.get("sourceID")==healer and r.fs(e["timestamp"])<first+305]
    for b,e,d,st,hs in sp:
        if e-b<3: continue
        al.append((e-b+1,d,st,hs)); print(run,f"+{r.record.get('mythic_level')} {pl[healer]['spec']} {b}-{e} s ({e-b+1}) max {d:.0f} yd, tank stands {st} s, healer stands {hs} s:",", ".join(n for t,n in cs if b<=t<=e+1))
print("spans",len(al),"median length",statistics.median(x[0] for x in al),"max yd median",round(statistics.median(x[1] for x in al)),"tank stands median",statistics.median(x[2] for x in al),"healer stands median",statistics.median(x[3] for x in al))
