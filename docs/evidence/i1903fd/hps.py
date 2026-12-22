from norm import *
R=[ref(c) for c,_ in REFS]
for r in R[:1]:
    a=[h['ci']/h['net'] for h in r['hits'] if h['ci'] and h['net']]; b=[h['ci']/(h['net']-h['stag']) for h in r['hits'] if h['ci'] and h['net']>h['stag']]; print('CI share of the hit',st.quantiles(a,n=4),'of the unstaggered',st.quantiles(b,n=4))
def win(L,name):
    hp=[]; out=collections.defaultdict(list); own=collections.defaultdict(list)
    for r in L:
        ev=sorted([(h['t'],h['hp']/h['mx']) for h in r['hits'] if h['hp'] and h['mx']]+[(x[0],x[2]/x[3]) for x in r['ticks'] if x[2] and x[3]]); 
        H=sorted((x[0],x[3],x[1]!='own') for x in r['heals']); import bisect; ts=[x[0] for x in H]; last=-9
        for t,f in ev:
            if t-last<4: continue
            last=t; b='<35' if f<.35 else '<60' if f<.6 else '<85' if f<.85 else 'full'
            i=bisect.bisect_left(ts,t); s=0;o=0
            while i<len(H) and H[i][0]<t+4: s+=H[i][1]*H[i][2]; o+=H[i][1]*(not H[i][2]); i+=1
            out[b].append(s/4); own[b].append(o/4)
    print(name,{b:(len(v),'other raw k/s mean %.0f median %.0f'%(st.mean(v)/1e3,st.median(v)/1e3),'own %.0f'%(st.mean(own[b])/1e3)) for b,v in out.items()})
for r,(c,n) in zip(R,REFS): win([r],n)
for s in('dd','df','dg','dn'): win(load([s]),s)
