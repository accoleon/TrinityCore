"""order.py [PRIORITY ENTRY]: per key and log, over the pulls that hold the entry (Earthwhisper Tender 241814) and another creature of comparable health: the entry's life from its first hit over the
median life of the others of its fight; the dealers' single-target damage (an ability second that struck one creature while three or more fought) on it over an even share of it among the
creatures fighting, the same for Thornclaw Gatherers 241813; and the area damage a second on one of each."""
import pickle, glob, collections as C, statistics as S, sys
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/w'; ENT=int(sys.argv[1]) if len(sys.argv)>1 else 241814; CMP=int(sys.argv[2]) if len(sys.argv)>2 else 241813
def one(fn):
    P=pickle.load(open(fn,'rb')); D=P['dmg']; L={}
    for t,sp,ro,s,u,e,a,k in D:
        x=L.setdefault(u,[t,t,e,0,False]); x[1]=t; x[3]+=a; x[4]|=k
    hp={e:S.median([x[3] for x in L.values() if x[2]==e and x[1]-x[0]>2] or [0]) for e in {x[2] for x in L.values()}}
    big={u:x for u,x in L.items() if hp[x[2]]>.35*hp.get(ENT,1) and x[2] not in(241812,244100,246404)}
    # fraction of life: end of T against the ends of the comparison creatures of the same fight, both from the fight's stand (the first second three of them were struck)
    r=[];rk=[]
    for u,x in big.items():
        if x[2]!=ENT: continue
        o=[y for v,y in big.items() if y[2]==CMP and y[0]<x[1] and y[1]>x[0]]
        if len(o)<1: continue
        r.append((x[1]-x[0])/max(1,S.median([y[1]-y[0] for y in o]))); rk.append(sum(y[1]<x[1] for y in o)/len(o))
    ev=C.defaultdict(list)
    for t,sp,ro,s,u,e,a,k in D:
        if ro=='dps': ev[int(t*4),sp,s].append((u,a,t))
    ts=sorted((x[0],x[1],u) for u,x in big.items()); st=C.Counter(); even=C.Counter(); area=C.Counter(); sec=C.Counter(); tot=0; last=None; live=[]
    for (q,sp,s),v in sorted(ev.items()):
        if q!=last: last=q; t=q/4; live=[u for a,b,u in ts if a<=t<=b]; n=C.Counter(big[u][2] for u in live); act=len(live)>=3 and n[ENT]>0
        if act and not getattr(one,'x',None): pass
        if not act: continue
        us={x[0] for x in v}; am=sum(x[1] for x in v)
        if len(us)==1:
            u=next(iter(us)); e=L[u][2]
            if u in big:
                tot+=am; st[e]+=am
                for z,m in n.items(): even[z]+=am*m/len(live)
        else:
            for u,a,_ in v: area[L[u][2]]+=a
    for q in range(int(min(x[0] for x in L.values())*4),int(max(x[1] for x in L.values())*4)):
        t=q/4; n=C.Counter(big[u][2] for a,b,u in ts if a<=t<=b)
        if sum(n.values())>=3 and n[ENT]:
            for z,m in n.items(): sec[z]+=m/4
    f=lambda c,d,e:c[e]/d[e] if d[e] else 0
    g=lambda e:sum(L[u][3] for u in L if L[u][2]==e)/1e6
    return P['key'],len(r),S.median(r) if r else 0,S.median(rk) if rk else 0,f(st,even,ENT),f(st,even,CMP),f(area,sec,ENT)/1e3,f(area,sec,CMP)/1e3,f(st,sec,ENT)/1e3,f(st,sec,CMP)/1e3,hp.get(ENT,0)/1e6,hp.get(CMP,0)/1e6
print('key | entries | life over the others\' median | share of the others dead before it | single-target over even: it, others | area k/s on one: it, others | single k/s on one: it, others | health M')
R={'log':[],'ours':[]}
for k in('log','ours'):
    for fn in sorted(glob.glob(f'{W}/{k}_*.pkl')):
        x=one(fn); R[k].append(x); print('%-22s %3d | %.2f | %.2f | %.2f %.2f | %4.0f %4.0f | %4.0f %4.0f | %.0f %.0f'%x)
    print(k,'median',' '.join('%.2f'%S.median([x[i] for x in R[k]]) for i in range(2,10)))
