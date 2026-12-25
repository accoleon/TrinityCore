from split import *
import statistics as st, sqlite3
b="/tmp/nn/w/nn"; O=pickle.load(open(b+'.pk','rb')); db=sqlite3.connect(b+'.sqlite')
for run,spec in(("23351536","Mage-Arcane"),("23320902","Mage-Arcane"),("24460440","Mage-Arcane"),("24953478","Rogue-Subtlety"),("24460440","Rogue-Subtlety"),("23320902","Rogue-Subtlety"),("23320902","Warrior-Arms")):
    R=refside(run); N=R['names']; S=set(R['members'].values()); K=[o for o in O if set(o['members'].values())==S]
    def side(o):
        m=next(g for g,s in o['members'].items() if s==spec); a=stack0(o['hits']); T=defaultdict(list); C=Counter(nm(c[2],N) for c in o['casts'] if c[1]==m and a<=c[0]<a+60)
        for h in o['hits']:
            if h[1]==m and a<=h[0]<a+60: T[nm(h[2],N)].append(h)
        ts=sorted(h[0]-a for x in T.values() for h in x); d=None
        if 'start' in o:
            q=[(t-o['start'])/1000-a for t, in db.execute("select t from event_row where feature='death' and type='died' and guid=? order by t",(m,))]; d=[round(x) for x in q if x<60]
        # party's damage by the seconds to the death of the pack: enemies struck a second
        en=[len({h[5] for h in o['hits'] if a+t<=h[0]<a+t+5}) for t in(5,20,35,50)]
        return T,C,d,en
    L,CL,_,eL=side(R); X=[side(o) for o in K]; t=lambda T:sum(h[3] for x in T.values() for h in x)/6e4
    print(f"\n## {run} {spec} log {t(L):.0f} ours {[round(t(x[0])) for x in X]} died {[x[2] for x in X]} enemies struck at 5,20,35,50 s: log {eL} ours {[x[3] for x in X]}")
    ks=sorted(set(L)|{k for x in X for k in x[0]},key=lambda k:-abs(sum(h[3] for h in L.get(k,[]))-st.mean(sum(h[3] for h in x[0].get(k,[])) for x in X)))[:7]
    for k in ks:
        nc=lambda H:st.mean([h[3] for h in H if not h[6]] or [0])/1e3; H=[h for x in X for h in x[0].get(k,[])]; l=L.get(k,[])
        print(f"   {k[:30]:31} k/s {sum(h[3] for h in l)/6e4:5.0f} / {sum(h[3] for h in H)/6e4/len(X):5.0f} | hits {len(l):4} / {len(H)/len(X):5.0f} | nc {nc(l):6.1f} / {nc(H):6.1f} | crit {100*sum(h[6] for h in l)/max(1,len(l)):3.0f} / {100*sum(h[6] for h in H)/max(1,len(H)):3.0f}")
    ks=[k for k,_ in (CL+sum((x[1] for x in X),Counter())).most_common(16)]
    print('   casts log/ours mean:',', '.join(f"{k} {CL[k]}/{st.mean(x[1][k] for x in X):.0f}" for k in ks))
