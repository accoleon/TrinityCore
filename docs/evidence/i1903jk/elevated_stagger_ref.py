"""The Stagger pool (% of maximum health) at which the reference's Elevated Stagger 1260619 goes up and falls."""
import json,bisect,statistics as st,collections
o=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ei/ref-Rq8vjW6TXLaMwYPA.json')); T=o['tank'][0]
bf=sorted((e['timestamp'],e['type']) for e in o['bf'] if e['abilityGameID']==1260619 and e['targetID']==T)
print(collections.Counter(t for _,t in bf))
tick=[(d['timestamp'],d.get('unmitigatedAmount') or d.get('amount',0)+d.get('absorbed',0),d.get('maxHitPoints')) for d in o['dt'] if d['abilityGameID']==124255 and d['targetID']==T]
tick.sort(); print('ticks',len(tick))
iv=[];s=None
for t,ty in bf:
    if ty=='applybuff': s=t
    elif ty=='removebuff' and s: iv.append((s,t)); s=None
mh=[m for _,_,m in tick if m]; M=st.median(mh) if mh else 1.33e6; print('maxhp',M)
q=lambda v:[round(z,1) for z in st.quantiles(v,n=10)]
print('band length s',q([(b-a)/1000 for a,b in iv]))
up=[x/M*2000 for t,x,m in tick if any(a+30<t<=b-30 for a,b in iv)]
dn=[x/M*2000 for t,x,m in tick if not any(a-600<t<b+600 for a,b in iv)]
print('pool % of max health, deciles while up',q(up)); print('while down',q(dn))
ts=[t for t,_,_ in tick]; pre,post,rem=[],[],[]
for a,b in iv:
    i=bisect.bisect_left(ts,a)
    if 0<i<len(ts): pre.append(tick[i-1][1]/M*2000); post.append(tick[i][1]/M*2000)
    j=bisect.bisect_left(ts,b)
    if 0<j<len(ts): rem.append(tick[j][1]/M*2000)
print('last tick before it goes up',q(pre)); print('first tick after',q(post)); print('first tick after it falls',q(rem))
# which hits put it up or refresh it: the staggered part of the hit, the staggered sum of the last seconds, the pool
hits=sorted(((d['timestamp'],s,tot) for d,s,tot in json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ei/hits-Rq8vjW6TXLaMwYPA.json')) if tot>0 and s>0))
ev=sorted(t for t,ty in bf if ty!='removebuff'); ht=[h[0] for h in hits]
near=lambda t: (lambda i: any(abs(ev[j]-t)<=15 for j in (i-1,i) if 0<=j<len(ev)))(bisect.bisect_left(ev,t))
print('hits',len(hits),'events with a hit within 15 ms',sum(any(abs(ht[j]-e)<=15 for j in (bisect.bisect_left(ht,e)-1,bisect.bisect_left(ht,e)) if 0<=j<len(ht)) for e in ev),'of',len(ev))
gaps=[b-a for a,b in zip(ev,ev[1:])]; print('ms between applications/refreshes',q(gaps))
def pool(t):
    i=bisect.bisect_right(ts,t); return tick[i][1]/M*2000 if i<len(ts) else 0
F=collections.defaultdict(lambda:([],[]))
for k,(t,s,tot) in enumerate(hits):
    y=near(t)
    for w in (0,1000,3000,5000,10000):
        F[f'staggered last {w} ms'][y].append(sum(h[1] for h in hits[max(0,k-150):k+1] if t-h[0]<=w)/M*100)
    F['pool'][y].append(pool(t))
for name,(n,y) in F.items():
    # best single cut
    best=max(((sum(v>=c for v in y)/len(y)+sum(v<c for v in n)/len(n))/2,c) for c in [x*.5 for x in range(1,400)])
    print(f'{name}: with {q(y)} without {q(n)} best cut {best[1]} balanced accuracy {best[0]:.2f}')
# relative rules: the hit against the recent average of the hits or of the pool, the tick it causes, the whole hit, health left
brews=sorted(c['timestamp'] for c in o.get('ca',o.get('casts',[])) if c.get('abilityGameID') in (119582,1241059) and c.get('sourceID')==T and c['type']=='cast') if any(k in o for k in ('ca','casts')) else []
print('keys',list(o)); G=collections.defaultdict(lambda:([],[]))
hp=sorted((d['timestamp'],d['hitPoints']/d['maxHitPoints']) for d in o['dt'] if d['targetID']==T and d.get('maxHitPoints')); hpt=[x[0] for x in hp]
for k,(t,s,tot) in enumerate(hits):
    y=near(t); p=pool(t)
    def avgpool(w):
        a=bisect.bisect_left(ts,t-w); b=bisect.bisect_left(ts,t); v=[x[1]/M*2000 for x in tick[a:b]]; return st.mean(v) if v else 1
    for w in (3000,5000,10000,20000,60000): G[f'pool over its {w} ms average'][y].append(p/max(1,avgpool(w)))
    prev=[h[1] for h in hits[max(0,k-40):k] if t-h[0]<30000]
    G['hit over the mean hit of 30 s'][y].append(s/st.mean(prev) if prev else 9)
    G['hit over the pool before it'][y].append(s/M*100/max(1,pool(t-600)))
    G['whole hit'][y].append(tot/M*100); i=bisect.bisect_right(hpt,t)
    G['health'][y].append(-100*hp[i-1][1] if i else 0)
    G['since the last event'][y].append(min([t-e for e in ev if e<t-15],default=99999)/1000)
for name,(n,y) in G.items():
    cs=sorted(n+y)[::10]; best=max(((sum(v>=c for v in y)/len(y)+sum(v<c for v in n)/len(n))/2,c) for c in cs)
    print(f'{name}: with {q(y)} without {q(n)} best cut {best[1]:.2f} balanced accuracy {best[0]:.2f}')
# the rule "a hit leaves the pool at c or more of its w average": uptime and share of Purifying Brews with the marker up, against the log
print({k:(type(v).__name__,len(v) if hasattr(v,'__len__') else v) for k,v in o.items() if k in('cs','info')})
cs=o['cs'] if isinstance(o['cs'],list) else sum((v for v in o['cs'].values() if isinstance(v,list)),[])
br=sorted(c['timestamp'] for c in cs if c.get('abilityGameID')==119582 and c.get('sourceID')==T and c['type']=='cast')
isup=lambda t,I:any(a<=t-30<b+60 for a,b in I)
span=sum(1 for a,b in zip(ts,ts[1:]) if b-a<2000); inn=lambda I:sum(isup(t,I) for t in ts)/len(ts)
print('log: uptime while damage is staggered %.2f'%inn(iv),'brews',len(br),'with the marker up %.2f'%(sum(isup(t,iv) for t in br)/max(1,len(br))))
for w in (3000,5000,10000):
    for c in (1.1,1.2,1.3,1.4,1.5):
        I=[]
        for t,s,tot in hits:
            a=bisect.bisect_left(ts,t-w); b=bisect.bisect_left(ts,t); v=[x[1]/M*2000 for x in tick[a:b]]
            if v and pool(t)>=c*st.mean(v):
                if I and I[-1][1]>=t: I[-1][1]=t+5000
                else: I.append([t,t+5000])
        agree=sum(isup(t,I)==isup(t,iv) for t in ts)/len(ts); ag=sum(isup(t,I)==isup(t,iv) for t in br)/max(1,len(br))
        print(f'rule {w} ms x{c}: uptime {inn(I):.2f}, brews with it {sum(isup(t,I) for t in br)/max(1,len(br)):.2f}, ticks that agree {agree:.2f}, brews that agree {ag:.2f}')
