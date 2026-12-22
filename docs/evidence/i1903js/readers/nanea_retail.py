"""nanea_retail.py RETAIL.json [LO HI]: Loa Speaker Nanea 244889's fights of the stored retail runs: seconds, casts per minute and their seconds, hits a cast, sizes before and after mitigation, patch ticks a player, totem life"""
import json,sys,collections as C,statistics as st
R=json.load(open(sys.argv[1])); lo,hi=(int(x) for x in sys.argv[2:4]) if len(sys.argv)>3 else (20,25)
med=lambda v: round(st.median(v),2) if v else None
F=[];B=C.Counter();D=C.Counter();I=C.Counter();raw=C.defaultdict(list);amt=C.defaultdict(list);first=C.defaultdict(list);gap=C.defaultdict(list);tot=C.defaultdict(float);lf=[];hp=[];per=C.Counter();ticks=[];n=0;secs=0;tl=[]; lands=C.Counter(); imm=C.Counter()
for x in R['units']:
    r=R['runs'][x['run']]
    if x['entry']!=244889 or not lo<=r['level']<=hi or len(x['casts'])<8: continue
    ts=[c[0] for c in x['casts']]+[h[0] for h in x['hits']]; a,b=x['taken'] if x['taken'][0] is not None else (min(ts),max(ts))

    if b-a<20: continue
    n+=1; F.append(b-a); secs+=b-a; hp.append(x['maxhp'])
    for sp in (1290205,1296722,1309925):
        q=[c[0] for c in x['casts'] if c[1]==sp and c[2]=='begin']; d=[c[0] for c in x['casts'] if c[1]==sp and c[2]=='cast']
        B[sp]+=len(q); D[sp]+=len(d)
        if q: first[sp].append(q[0]-a); gap[sp]+=[v-u for u,v in zip(q,q[1:])]
    L=[h[0] for h in x['hits'] if h[1]==1247366]; g0=[c[0] for c in x['casts'] if c[1]==1296722 and c[2]=='cast']
    for e in g0: lands[len({h[3] for h in x['hits'] if h[1]==1247366 and -.3<h[0]-e<1.5})]+=1
    for t,k,s in x['ints']: I[s]+=1
    for h in x['hits']: 
        imm[h[1]]+=h[7] in(0,10); (h[4] and (raw[h[1]].append(h[4]), amt[h[1]].append(h[5]+h[6]))); tot[h[1]]+=h[4]
    ticks.append(sum(1 for h in x['hits'] if h[1]==1247367)); 
    T=[u for u in R['units'] if u['entry']==272074 and u['run']==x['run'] and any(a-1<h[0]<b+5 for h in u['hits'])]
    for u in T:
        h=[h for h in u['hits'] if h[1]==1309931]; raw[1309931]+=[q[4] for q in h if q[4]]; amt[1309931]+=[q[5]+q[6] for q in h if q[4]]; imm[1309931]+=sum(not q[4] for q in h); tot[1309931]+=sum(q[4] for q in h); lf.append((u['taken'][1]-u['taken'][0]) if u['taken'] and u['taken'][0] is not None else None); per[max(C.Counter(q[3] for q in h).values())]+=1; tl.append(u['maxhp'])
print(f'+{lo}..{hi}: {n} fights, seconds median {med(F)} {sorted(round(f) for f in F)}, her health {med(hp)/1e6:.1f}M totem {med([t for t in tl if t])/1e6:.2f}M')
for sp,nm in ((1290205,'Lightning Bolt'),(1296722,'Earthquake'),(1309925,'Volatile Totem')): print(f'{nm} begun {B[sp]} done {D[sp]} interrupts {I[sp]} first {med(first[sp])} gap {med(gap[sp])} p10-90 {sorted(gap[sp])[len(gap[sp])//10] if gap[sp] else 0:.1f}-{sorted(gap[sp])[len(gap[sp])*9//10] if gap[sp] else 0:.1f}')
for sp in raw: print(f'{sp} hits {len(raw[sp])} ({60*len(raw[sp])/secs:.1f} a minute, no damage {imm[sp]}) raw {med(raw[sp])/1e3:.0f}k taken+absorbed {med(amt[sp])/1e3:.0f}k; raw total a minute {60*tot[sp]/secs/1e6:.2f}M')
print('patch ticks a fight',sorted(ticks),'totem hits a player',sorted(per.items()),'totem struck first to last s',med([l for l in lf if l is not None]))
print('players an Earthquake lands on',sorted(lands.items()))
