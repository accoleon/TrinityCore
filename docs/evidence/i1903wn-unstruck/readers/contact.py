"""contact.py FILE.sqlite...: the first two gathers, both sides. A creature's contact: the first swing of it at any member or the first damage of any member on it, whichever is sooner. Seconds from contact to the tank's
first damage; seconds and share with the first swing before the tank's blow; the tank's first ability on each creature; first heal of the healer after contact beside the tank's blow; healer to tank and to creatures (yards) then."""
from unstruck import *
from lows import nm
def heals(K):
    p=W+'heal-'+K['label'].replace(' ','_')+'.pkl'
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    he=next((g for g in K['members'] if K['members'][g][2]=='healer'),None)
    if 'ev' in K:
        c=sqlite3.connect(f"file:{os.environ['VF_WORK']}/{K['label'].split()[0]}.sqlite?mode=ro",uri=True)
        pn={i:g for g in K['members'] for i,(e,n) in K['unit'].items() if n==K['members'][g][0]}
        H=[((t-K['start'])/1000,sp,pn.get(tg,tg),(ef or 0)) for t,sp,tg,ef in c.execute('select t,spell,target,effective from heal_done where run_id=? and guid=? and t between ? and ? order by t',(K['run'],he,K['start'],K['start']+400000))]
    else:
        m=MC();r=m.resolve_ref(K['route'],m.WclCache(pathlib.Path('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')));ow=r.owner()
        H=[(r.fs(e['timestamp']),e['abilityGameID'],e.get('targetID'),e.get('amount') or 0) for e in r.events('Healing','Friendlies',-60,700,check=False) if e['type']=='heal' and ow.get(e.get('sourceID'),e.get('sourceID'))==he and r.fs(e['timestamp'])<400]
    pickle.dump(H,open(p,'wb'));return H
if __name__=='__main__':
    def row(n,L):
        N=2*len(L);d=[];sw=[];ab=C.Counter();nc=0;un=0;hb=0;ht=[];hy=[];hs=0;never=0;hu=[];big=0
        for K in L:
            hi=end2(K);F,A=first(K);tk=tankof(K);he=next(g for g in K['members'] if K['members'][g][2]=='healer');H=heals(K)
            X={}
            for x in K['taken']:
                if x[4]==0 and x[3]: X.setdefault(x[2],x[0])
            tf={}
            for t,g,u,e,sp,am in sorted(K['dealt'],key=lambda x:x[0]):
                if g==tk and am>0: tf.setdefault(u,sp)
            iv=[]
            for u in set(A)|set(X):
                if K['unit'].get(u,(0,))[0] in(0,245567) : continue
                c0=min([t for t,_ in A.get(u,{}).values()]+[X.get(u,9e9)])
                if not 0<=c0<=hi: continue
                nc+=1;f=F.get(u)
                if f is None: never+=1;continue
                d.append(f-c0);ab[nm(K,tf[u])]+=1
                if u in X and X[u]<f: sw.append(f-X[u]);iv.append((X[u],f))
            # effective healing of the healer in seconds with creatures that swing and carry no blow of the tank
            for t,sp,tg,ef in H:
                if 0<=t<=hi:
                    k=sum(a<=t<=b for a,b in iv)
                    if k: hu.append(k);hs+=ef/1e6
            big+=sum(1 for i in range(int(hi)) if sum(a<=i<=b for a,b in iv)>=3)
        print(f"{n}: {len(L)} plays, creatures a gather {nc/N:.1f}, never struck by the tank {never/N:.2f} | contact to the tank's blow: median {q(d):.2f} p75 {q(d,.75):.1f} p90 {q(d,.9):.1f} s | swung before the tank's blow {len(sw)/N:.1f} a gather, for median {q(sw):.1f} p90 {q(sw,.9):.1f} s; seconds a gather with 3+ such at once {big/N:.2f} | healer's heals while such a creature swings {len(hu)/N:.1f} a gather ({hs/N:.2f} M effective) | tank's first ability: "+', '.join(f'{k} {v/nc:.0%}' for k,v in ab.most_common(9)))
    L=[K for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=18]
    row('logs +18 and above',L);row('logs with Blood',[K for K in L if any('Blood' in str(m[1]) for m in K['members'].values())])
    for f in sys.argv[1:]:
        row(pathlib.Path(f).stem,[K for K in keys(f) if not(pathlib.Path(f).stem=='wm' and K['label'].split()[1][0] in 'rv')])
