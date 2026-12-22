"""Bladestorm 50622 in our archives: share of the Arms damage and strikes per cast; Spinning Crane Kick and Killing Spree shares.\nUsage: bladestorm-share.py ARCHIVE.sqlite..."""
import sqlite3,json,collections,sys
for a in sys.argv[1:]:
    d=sqlite3.connect(a)
    tot=collections.Counter();bs=collections.Counter();T=collections.defaultdict(list)
    sck=collections.Counter(); ks=collections.Counter()
    for g,t,p in d.execute("select guid,t,payload from event where subsystem='Combat' and feature='damage' and type='done' order by t"):
        p=json.loads(p); s=p.get("spell"); m=p.get("amount") or 0; tot[g]+=m
        if s==50622: bs[g]+=m; T[g].append(t)
        if s==107270: sck[g]+=m
        if s in(57841,57842): ks[g]+=m
    c=collections.Counter()
    for g,ts in T.items():
        run=[]
        for t in ts+[1<<60]:
            if run and (t-run[0]>6900 or t-run[-1]>1300): 
                if len(run)>=5:c[len(run)]+=1
                run=[]
            if not run or t-run[-1]>60: run.append(t)
    A=sum(tot[g] for g in bs); print(a.rsplit("/",1)[-1],"Bladestorm share of Arms %.3f"%(sum(bs.values())/A),"strikes mean %.2f"%(sum(k*v for k,v in c.items())/sum(c.values())),sorted(c.items()),
      "SCK share of its casters %.4f"%(sum(sck.values())/max(1,sum(tot[g] for g in sck))),"KS share %.3f"%(sum(ks.values())/sum(tot[g] for g in ks)))
