"""order_entries.py: per creature entry, the dealers' single-target damage on it over an even share among the creatures fighting, while three or more fight and a creature with the entry 241814 is among them; and for the pairs
(241814 against X), the share of the single-target damage on the two that went to 241814 over its share of their number. Medians over the logs and over our keys."""
import pickle, glob, collections as C, statistics as S
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/w'; BOSS={241812,244100,246404}; T=241814; R={'log':[],'ours':[]}
for k in R:
    for fn in sorted(glob.glob(f'{W}/{k}_*.pkl')):
        D=pickle.load(open(fn,'rb'))['dmg']; L={}
        for t,sp,ro,s,u,e,a,kd in D: x=L.setdefault(u,[t,t,e,0]); x[1]=t; x[3]+=a
        big={u for u,x in L.items() if x[2] not in BOSS and x[3]>5e6}; iv=C.defaultdict(list)
        for u in big:
            for q in range(int(L[u][0]*4),int(L[u][1]*4)+1): iv[q].append(u)
        ev=C.defaultdict(list)
        for t,sp,ro,s,u,e,a,kd in D:
            if ro=='dps': ev[int(t*4),sp,s].append((u,a))
        st=C.Counter(); even=C.Counter(); ps=C.defaultdict(lambda:[0,0,0])
        for (q,sp,s),v in ev.items():
            us={x[0] for x in v}; live=iv.get(q,[])
            if len(us)!=1 or len(live)<3 or not next(iter(us)) in big: continue
            n=C.Counter(L[u][2] for u in live)
            if not n[T]: continue
            am=sum(x[1] for x in v); e=L[next(iter(us))][2]; st[e]+=am
            for z,m in n.items():
                even[z]+=am*m/len(live)
                if z!=T and e in(z,T): p=ps[z]; p[0]+=am*(e==T); p[1]+=am; p[2]+=am*n[T]/(n[T]+m)
        R[k].append(({e:st[e]/even[e] for e in even if even[e]>2e6},{z:(p[0]/p[1],p[2]/p[1]) for z,p in ps.items() if p[1]>5e6}))
for i,h in ((0,'single-target over even'),(1,'share of the pair\'s single-target damage on 241814 | even share')):
    print(h)
    for e in sorted({e for k in R for x in R[k] for e in x[i]}):
        r=[]
        for k in R:
            v=[x[i][e] for x in R[k] if e in x[i]]
            r.append('%s n %d '%(k,len(v))+('-' if not v else '%.2f (%.2f-%.2f)'%(S.median(v),min(v),max(v)) if i==0 else '%.2f | %.2f  per key %s'%(S.median([x[0] for x in v]),S.median([x[1] for x in v]),' '.join('%.2f'%x[0] for x in v))))
        print('  ',e,' || '.join(r))
