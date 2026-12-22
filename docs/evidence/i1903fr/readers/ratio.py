"""Every damage taken aura the archives name on a hit (`taken_auras`, id:amount), and whether the hit is smaller by that amount: the
median size against the same run's and source's hits whose auras are the same but for this one.
Usage: ratio.py [set ...], on the files of ../../i1903fm/readers/extract.py."""
import pickle,collections,statistics as st,sys,re
DIR='/tmp/i1903fm'; CLS={10:'tank',7:'healer',1:'arms',4:'outlaw',11:'feral'}
G=collections.defaultdict(list); SEEN=collections.Counter()
for s in sys.argv[1:] or ('dd','df','dg','dn','dj'):
    d=pickle.load(open(f'{DIR}/h_{s}.pkl','rb')); b=d['bots']
    for h in d['H']:
        if h[8]<=0: continue
        au=dict((a,x) for a,x in re.findall(r'(\d+):(-?[\d.]+)',h[12])); ro=CLS.get(b[h[2]][1])
        for a,x in au.items(): SEEN[(ro,a,x)]+=1
        G[(ro,(s,h[0],h[4]),h[5],h[7],frozenset(au.items()))].append(h[8])
R=collections.defaultdict(list)
for (ro,src,sp,kd,au),L in G.items():
    if len(L)<3: continue
    for p in au:
        o=G.get((ro,src,sp,kd,au-{p}))
        if o and len(o)>=3 and float(p[1]): R[(ro,)+p].append((min(len(L),len(o)),st.median(L)/st.median(o)))
print('role, aura, its amount, hits that name it, weighted ratio with it over without it (pairs of equal other auras), expected')
for (ro,a,x),n in sorted(SEEN.items(),key=lambda z:(z[0][0],-z[1])):
    v=R.get((ro,a,x))
    if v: print(ro,a,x,n,f'{sum(w*r for w,r in v)/sum(w for w,_ in v):.3f}',f'{1+float(x)/100:.3f}',sep='\t')
