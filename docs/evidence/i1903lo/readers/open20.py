"""open20.py DB RUN|last [-t BOT] - lone Arms Warriors on `.bots dummies`: damage of the first 20 s and of 60 s from each bot's own first strike (mean, error of the mean, worst),
hits and damage per ability over the 20 s, presses with their first second, Rage at the presses; -t prints one bot's casts, buffs and hits in order"""
import sqlite3,sys,json,statistics as st,collections as C
db,run=sys.argv[1:3]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); B=dict(c.execute('select guid,name from bot'))
if run=='last': run=c.execute("select max(run_id) from event where type='dummies'").fetchone()[0]
W=[(g,t,json.loads(p)['count']) for t,g,p in c.execute("select t,guid,payload from event where run_id=? and type='dummies' order by t",(run,))]
W=[w for w in W if w[1]>max(x[1] for x in W)-30000]  # the run's last round
one=sys.argv[4] if len(sys.argv)>4 else None
K=C.defaultdict(list); H=C.defaultdict(C.Counter); D=C.defaultdict(C.Counter); P=C.defaultdict(lambda:C.defaultdict(list)); cap=C.Counter(); n=C.Counter()
for g,t0,cnt in W:
    r=[(t,f,y,json.loads(p)) for t,f,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t",(run,g,t0-3000,t0+66000))]
    hit=[(t,d) for t,f,y,d in r if f=='damage' and y in('done','white') and d.get('target_entry')==225982 and d.get('amount')]
    if not hit: print(B.get(g),'no hit'); continue
    a=hit[0][0]; n[cnt]+=1
    K[cnt].append((B.get(g),sum(d['amount'] for t,d in hit if t<a+20000)/1e6,sum(d['amount'] for t,d in hit if t<a+60000)/1e6))
    for t,d in hit:
        if t<a+20000: H[cnt][d.get('spell') or 0]+=1; D[cnt][d.get('spell') or 0]+=d['amount']/1e6
    L=[]
    for t,f,y,d in r:
        s=(t-a)/1000
        if f=='rotation' and y in('cast_verified','cast_unverified'):
            s-=(d.get('read_ms') or 0)/1000
            if s<20: P[cnt][int(d['spell'])].append(s)
            L.append((s,f"CAST {d['spell']} rage {d.get('power_before',0)/10:.0f}{' (no effect seen)' if y=='cast_unverified' else ''}"))
        elif f=='metrics' and y=='aura': L.append((s,f"    {d['what']} {d['spell']} x{d.get('stacks')}"))
        elif f=='damage' and y in('done','white'): L.append((s,f"        {d.get('spell') or 'swing'} {'CRIT ' if d.get('crit') or d.get('outcome')=='crit' else ''}{d.get('amount',d.get('original'))}"))
        elif f in('cooldown','consumable','facing') : L.append((s,f"  {f}/{y} {json.dumps(d)[:150]}"))
    if one and B.get(g)==one:
        for s,x in sorted(L): print(f"{s:7.2f} {x}")
if not one:
    sem=lambda z: st.stdev(z)/len(z)**.5 if len(z)>1 else 0
    for k,v in K.items():
        a=[x[1] for x in v]; b=[x[2] for x in v]
        print(f"{k} dummies, {len(v)} bots: first 20 s {st.mean(a):.2f} +- {sem(a):.2f} M, worst {min(a):.2f}; 60 s {st.mean(b):.2f} +- {sem(b):.2f} M, worst {min(b):.2f}",[(x[0][-1],round(x[1],2),round(x[2],1)) for x in v])
        for s,x in D[k].most_common(20): print(f"   {s:>8} {x/n[k]:.3f} M {H[k][s]/n[k]:5.1f} hits")
        print('   presses in 20 s (mean count, median first second)',{s:(round(len(x)/n[k],1),round(st.median(sorted(x)[:n[k]]),1)) for s,x in sorted(P[k].items(),key=lambda z:-len(z[1]))})
