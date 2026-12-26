import sqlite3,json,sys,bisect,collections as C,statistics as S
A=C.defaultdict(list); X=C.defaultdict(list)
for f in sys.argv[1:]:
    c=sqlite3.connect(f); H=C.defaultdict(list)
    for t,g,sp,p in c.execute('select t,guid,spell,100.0*(health_removed+absorbed+blocked)/max_hp from damage_taken where max_hp>0 order by t'): H[g].append((t,sp,p or 0))
    T={g:[x[0] for x in v] for g,v in H.items()}
    for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where type in('burn_ahead','carried_ahead')"):
        j=json.loads(p); at=t+j['lands_in_ms']; a=bisect.bisect_left(T.get(g,[]),at-1500); L=0; by=C.Counter()
        while a<len(T.get(g,[])) and T[g][a]<=at+1500: by[H[g][a][1]]+=H[g][a][2]; a+=1
        k=(ty,j['spell'],j['source'],j['bearer']==g); A[k].append((j['ahead_pct'],sum(by.values()),j['lands_in_ms'])); X[k]+=[s for s in by]
for k,v in sorted(A.items(),key=lambda x:-len(x[1]))[:24]:
    print(k,len(v),'ahead',[round(q) for q in S.quantiles([x[0] for x in v],n=4)] if len(v)>3 else v,'landed all',round(S.mean(x[1] for x in v)),'lead s',round(S.median(x[2] for x in v)/1000,1),C.Counter(X[k]).most_common(3))
