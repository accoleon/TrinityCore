"""ourcrit.py DB:RUN CLASSNAME: our crits over plain hits by ability: medians of every crit and plain hit in the same target and 3 s"""
import sqlite3,json,sys,collections as C,statistics as st
db,run=sys.argv[1].split(':'); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); H=C.defaultdict(list)
q=[k for k,n in d.execute("select guid,name from bot") if n.startswith(sys.argv[2])]
for g in q:
    for t,ty,p in d.execute("select t,type,payload from event where run_id=? and guid=? and feature='damage' and type in('done','white')",(run,g)):
        p=json.loads(p)
        if 'amount' not in p: continue
        H[g,p.get('spell',0) if ty=='done' else 1,p.get('target_guid'),p.get('hand')].append((t,p['amount'],bool(p.get('crit')),p))
print(next(iter(H.values()))[0][3])
R=C.defaultdict(list)
for (g,s,*_),L in H.items():
    P=[(t,a) for t,a,c,_ in L if not c and a>0]
    for t,a,c,_ in L:
        if c:
            n=min(((abs(u-t),x) for u,x in P),default=None)
            if n and n[0]<2500: R[s].append(a/n[1])
for s,v in sorted(R.items(),key=lambda x:-len(x[1]))[:22]:
    m=C.Counter(round(x*20)/20 for x in v).most_common(5); print(s,len(v),'median',round(st.median(v),2),'geo',round(st.geometric_mean(v),2),m)
