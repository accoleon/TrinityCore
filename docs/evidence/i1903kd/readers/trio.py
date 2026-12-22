"""trio.py DB:RUN SECONDS [FROM_MS] - the trios' damage on `.bots dummies`: per spec, enemies and variant letter: k/s from the trio's first strike over SECONDS, mean, error of the mean,
worst bot, and beside letter A the difference with its error; -v adds abilities and presses"""
import sqlite3,sys,json,statistics as st,collections as C
v='-v' in sys.argv; a=[x for x in sys.argv[1:] if x!='-v']; db,run=a[0].split(':'); L=float(a[1]); fr=int(a[2]) if len(a)>2 else 0
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); B={g:n for g,n in c.execute('select guid,name from bot')}; ix={n:g for g,n in B.items()}
S={'Tretrar':'Arms','Saedrag':'Outlaw','Tuflash':'Feral'}; W=C.defaultdict(list)
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and type='dummies' and t>=? order by t",(run,fr)):
    w=W[B[g][-2:]]; n=json.loads(p)['count']
    if w and t-w[-1][0]<20000: w[-1][1]+=n
    else: w.append([t,n])
K=C.defaultdict(list); A=C.defaultdict(C.Counter); P=C.defaultdict(C.Counter)
for s,ws in W.items():
    for t0,n in ws:
        D={}
        for q,sp in S.items():
            g=ix.get(q+s)
            if g: D[sp,g]=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type in('done','white') and t between ? and ? order by t",(run,g,t0,t0+int(L*1000)+15000))]
        D={k:[(t,x) for t,x in d if x.get('target_entry')==225982 and x.get('amount')] for k,d in D.items()}
        if not any(D.values()): continue
        a0=min(d[0][0] for d in D.values() if d)
        for (sp,g),d in D.items():
            d=[x for x in d if x[0]<a0+L*1000]; k=(sp,n,s[0]); K[k].append((B[g],sum(x['amount'] for _,x in d)/L/1e3,(d[-1][0]-a0)/1000 if d else 0))
            for t,x in d: A[k][x.get('spell') or 0]+=x['amount']/L/1e3
            for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,g,a0-1500,a0+int(L*1000))): P[k][json.loads(p)['spell']]+=60/L
for k,r in sorted(K.items()):
    x=[q[1] for q in r]; n=len(x); m=st.mean(x); e=st.stdev(x)/n**.5 if n>1 else 0; b=[q[1] for q in K.get((k[0],k[1],'a'),[])]
    d=f"  against a {100*(m/st.mean(b)-1):+.1f} +- {100*(e*e+st.variance(b)/len(b))**.5/st.mean(b):.1f} %" if len(b)>1 and k[2]!='a' else ''
    per=C.defaultdict(list); [per[q[0]].append(q[1]) for q in r]
    print(f"{k[0]:6} x{k[1]} {k[2]}: {n} fights, k/s {m:.1f} +- {e:.1f}, worst bot {min(st.mean(z) for z in per.values()):.0f}, shortest {min(q[2] for q in r):.0f} s{d}")
    if v: print('    k/s',{s:round(q/n,1) for s,q in A[k].most_common(14)}); print('    presses/min',{s:round(q/n,1) for s,q in P[k].most_common(16)})
