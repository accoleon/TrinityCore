import pickle,json,collections,bisect,sec,t2
ALL=pickle.load(open('sec_ours.pkl','rb')); PP={}
for s in('df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
c=collections.Counter(); lenc=collections.Counter(); ex=[]; low=collections.Counter()
for o in ALL:
    if o['set']=='dd': continue
    k=(o['set'],o['run'],o['suf']); P=PP[k]; 
    B,_=sec.our_casts(P); U=sec.union(B); comb={r['t']//1000:r for r in t2.clean(o)}
    for (a,b),(a2,b2) in zip(U,U[1:]):
        g=a2-b
        r=comb.get(o['t0']//1000*0+ (b//1000)) or next((comb[x] for x in (b//1000,b//1000+1) if x in comb),None)
        if not r: continue
        n=sum(1 for x in range(b//1000,a2//1000+1) if x in comb)
        if n*1000<g*0.6: continue
        v=(r['v'] or 0)>2; L=[h for m,h in r['hp'].items() if h is not None and (m in r['d'] or m=='healer')]; lo=min(L,default=100)
        kb='<0.3' if g<300 else '0.3-1' if g<1000 else '1-3' if g<3000 else '>3'
        lenc[(kb,'moving' if v else 'standing')]+=g/1000; low[(kb,'moving' if v else 'standing')]+=g/1000*(lo<80)
        if g>=1000 and not v and lo<80: ex.append((g,k,(b-P['t0'])/1000,round(lo),b,a2))
for a,b in sorted(lenc.items()): print(a,round(b),'member<80%',round(low[a]))
print(len(ex)); ex.sort(reverse=True)
for g,k,s,lo,b,a2 in ex[:14]:
    P=PP[k]; print('##',k,round(s,1),'gap',round(g/1000,1),'lowest',lo)
    for t,ro,f,ty,pl in P['ev']:
        if ro=='healer' and b-300<=t<=a2+100 and f in('rotation','heal','avoid','owner','controller','encounter','consumable'):
            d=json.loads(pl); print('    ',round((t-P['t0'])/1000,1),f,ty,{a:d[a] for a in('what','spell','why','gate','result','kind','state','reason','target','now_pct') if a in d})
