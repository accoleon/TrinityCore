"""solos.py DB:RUN SECONDS BASELETTER [-v] - lone dealers on `.bots dummies` (solos.sh), the variant is the letter before last of the name: k/s from each bot's own first strike over SECONDS;
the mean over all fights, the error of the mean from the bots' own means, the worst bot, and the difference from BASELETTER. A fight that stops striking 10 s before the end is left out and counted"""
import sqlite3,sys,json,statistics as st,collections as C
v='-v' in sys.argv; a=[x for x in sys.argv[1:] if x!='-v']; db,run=a[0].split(':'); L=float(a[1]); base=a[2]
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); B={g:n for g,n in c.execute('select guid,name from bot')}
S={'Tretrar':'Arms','Saedrag':'Outlaw','Tuflash':'Feral'}; W=C.defaultdict(list); K=C.defaultdict(lambda:C.defaultdict(list)); A=C.defaultdict(C.Counter); P=C.defaultdict(C.Counter); short=C.Counter()
for t,g,p in c.execute("select t,guid,payload from event where run_id=? and type='dummies' order by t",(run,)):
    w=W[g]; n=json.loads(p)['count']
    if w and t-w[-1][0]<20000: w[-1][1]+=n
    else: w.append([t,n])
for g,ws in W.items():
    sp=S.get(B[g][:7])
    if not sp: continue
    for t0,n in ws:
        k=(sp,n,B[g][-2]); d=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type in('done','white') and t between ? and ? order by t",(run,g,t0,t0+int(L*1000)+15000))]
        d=[(t,x) for t,x in d if x.get('target_entry')==225982 and x.get('amount')]
        if not d: short[k]+=1; continue
        a0=d[0][0]; d=[x for x in d if x[0]<a0+L*1000]
        if d[-1][0]<a0+(L-10)*1000: short[k]+=1; continue
        K[k][B[g]].append(sum(x['amount'] for _,x in d)/L/1e3)
        for t,x in d: A[k][x.get('spell') or 0]+=x['amount']/L/1e3
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='rotation' and type='cast_verified' and t between ? and ?",(run,g,a0-1500,a0+int(L*1000))): P[k][json.loads(p)['spell']]+=60/L
q={k:[st.mean(x) for x in r.values()] for k,r in K.items()}; e=lambda z:(st.variance(z)/len(z))**.5 if len(z)>1 else 0
for k in sorted(K):
    z=q[k]; m=st.mean(z); n=sum(map(len,K[k].values())); b=q.get((k[0],k[1],base)); d=''
    if b and k[2]!=base: d=f"  against {base} {100*(m/st.mean(b)-1):+.1f} +- {100*(e(z)**2+e(b)**2)**.5/st.mean(b):.1f} %"
    print(f"{k[0]:6} x{k[1]} {k[2]}: {n} fights of {len(z)} bots ({short[k]} left out), k/s {m:.1f} +- {e(z):.1f}, worst bot {min(z):.0f}{d}")
    if v: print('    k/s',{s:round(x/n,1) for s,x in A[k].most_common(16)}); print('    presses/min',{s:round(x/n,1) for s,x in P[k].most_common(18)})
for k in short:
    if k not in K: print(k,'none kept,',short[k],'left out')
