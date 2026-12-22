"""solo.py DB:RUN SECONDS [FROM_MS] - solo dealers on `.bots dummies` (dummies.sh): per spec, k/s of each bot and round over SECONDS from its first strike, the mean, the error of the
mean and the worst; per ability k/s, hits a minute, and the crits over the plain hits of the same second and creature"""
import sqlite3,sys,json,statistics as st,collections as C
db,run=sys.argv[1].split(':'); L=float(sys.argv[2]); fr=int(sys.argv[3]) if len(sys.argv)>3 else 0
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); B={g:n for g,n in c.execute('select guid,name from bot')}
S={'Tretrar':'Arms','Saedrag':'Outlaw','Tuflash':'Feral'}; K=C.defaultdict(list); A=C.defaultdict(C.Counter); H=C.defaultdict(C.Counter); X=C.defaultdict(list); P=C.defaultdict(C.Counter)
W=C.defaultdict(list)
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and type='dummies' and t>=? order by t",(run,fr)):
    if not W[g] or t-W[g][-1]>20000: W[g].append(t)
for g,ws in W.items():
    sp=S.get(B[g][:7]); 
    if not sp: continue
    for t0 in ws:
        d=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type in('done','white') and t between ? and ? order by t",(run,g,t0,t0+int(L*1000)+20000))]
        d=[(t,x) for t,x in d if x.get('target_entry')==225982 and x.get('amount')]
        if not d: continue
        a=d[0][0]; d=[x for x in d if x[0]<a+L*1000]; K[sp].append((B[g],sum(x['amount'] for _,x in d)/L/1e3,(d[-1][0]-a)/1000))
        plain=C.defaultdict(list)
        for t,x in d:
            s=x.get('spell') or 0; A[sp][s]+=x['amount']/L/1e3; H[sp][s]+=60/L
            if not x.get('crit'): plain[s,x['target_guid']].append((t,x['amount']))
        for t,x in d:
            s=x.get('spell') or 0
            if x.get('crit'):
                n=min(((abs(u-t),v) for u,v in plain[s,x['target_guid']]),default=(9e9,1))
                if n[0]<1200: X[sp,s].append(x['amount']/n[1])
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,g,a-1000,a+int(L*1000))): P[sp][json.loads(p)['spell']]+=60/L
for sp,r in sorted(K.items()):
    k=[x[1] for x in r]; n=len(k); print(f"{sp}: {n} fights, k/s mean {st.mean(k):.1f} +- {st.stdev(k)/n**.5 if n>1 else 0:.1f}, worst {min(k):.1f}, best {max(k):.1f}; shortest {min(x[2] for x in r):.0f} s",[(b[-2:],round(v)) for b,v,_ in r])
    for s,v in A[sp].most_common(18): q=X[sp,s]; print(f"   {s:>8} {v/n:7.1f} k/s {H[sp][s]/n:6.1f} hits/min  crit ratio {st.median(q) if q else 0:.2f} ({len(q)})")
    print('   presses/min',{s:round(v/n,1) for s,v in P[sp].most_common(22)})
