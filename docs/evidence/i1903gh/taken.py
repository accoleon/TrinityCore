import sqlite3,json,sys,collections
DB=sys.argv[1]
c=sqlite3.connect(f"file:{DB}?mode=ro",uri=True); nm=dict(c.execute("select guid,name from bot"))
for run in map(int,sys.argv[2:]):
    P={};X={}
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='pull' and type='prepull' order by t",(run,)):
        if json.loads(p)['result']=='pull': P.setdefault(nm[g][-2:],t)
    for t,g in c.execute("select t,guid from event where run_id=? and feature='death' and type='died' order by t",(run,)):
        s=nm[g][-2:]
        if s in P and t>P[s]: X.setdefault(s,t)
    A=collections.defaultdict(lambda:collections.defaultdict(float)); T=sum((X[s]-P[s])/1000 for s in X)
    H=collections.defaultdict(collections.Counter)
    for t,g,p in c.execute("select t,guid,payload from event where run_id=? and feature='damage' and type='taken'",(run,)):
        n=nm.get(g,'');s=n[-2:]
        if s in X and P[s]<=t<X[s]:
            p=json.loads(p); A[p['spell']][n[:2]]+=p['damage']; H[p['spell']][n[:2]]+=1
    print(run,'seconds',round(T))
    for k,v in sorted(A.items(),key=lambda x:-sum(x[1].values()))[:9]: print(k,round(sum(v.values())/T/1e3),'k/s',{a:(round(b/T/1e3,1),round(H[k][a]/T*60,1)) for a,b in v.items()})
