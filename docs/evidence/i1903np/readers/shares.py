"""shares.py: how the party's damage falls on n creatures that live and are struck (4 s windows in which the set does not change), logs and ours.
1. beside a boss: the boss's part and one other creature's part of the damage; the projection's part of one other creature (0.7 / n, the boss having the most health).
2. trash: the part of the creature that takes the most single-target damage in the window, the part of one of the others, and the least-struck one's.
3. the part of one creature by its entry over an even part (trash, five and more)."""
import pickle, glob, collections as C, statistics as S
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/w'; BOSS={241812,244100,246404}; Q=4
for k in('log','ours'):
    B=C.defaultdict(list); T=C.defaultdict(list); E=C.defaultdict(list); X=C.defaultdict(list)
    for fn in sorted(glob.glob(f'{W}/{k}_*.pkl')):
        D=pickle.load(open(fn,'rb'))['dmg']; L={}
        for t,sp,ro,s,u,e,a,kd in D: x=L.setdefault(u,[t,t,e,0]); x[1]=t; x[3]+=a
        ok={u for u,x in L.items() if x[3]>3e6}; win=C.defaultdict(C.Counter); single=C.defaultdict(C.Counter); hit=C.defaultdict(list)
        for t,sp,ro,s,u,e,a,kd in D:
            if u in ok: win[int(t//Q)][u]+=a; hit[int(t//Q),int(t*4),sp,s].append((u,a))
        for (w,_,_,_),v in hit.items():
            if len({x[0] for x in v})==1:
                for u,a in v: single[w][u]+=a
        for w,c in win.items():
            a,b=w*Q,(w+1)*Q; live=[u for u in ok if L[u][0]<=b and L[u][1]>=a]
            if any(L[u][0]>a or L[u][1]<b for u in live) or any(not c[u] for u in live): continue
            n=len(live); tot=sum(c.values()); bs=[u for u in live if L[u][2] in BOSS]
            if len(bs)==1:
                B[n].append((c[bs[0]]/tot,(1-c[bs[0]]/tot)/max(1,n-1),tot/Q))
            elif not bs and n>1:
                f=max(live,key=lambda u:single[w][u]); T[n].append((c[f]/tot,(1-c[f]/tot)/(n-1),min(c[u] for u in live)/tot,tot/Q))
                if n>=5:
                    for u in live: E[L[u][2]].append(c[u]/tot*n)
    print('==',k,'beside a boss: creatures | windows | boss\'s part | one other\'s part | model\'s | total over the boss alone')
    one=S.median([x[2] for x in B[1]])
    for n in sorted(B):
        if len(B[n])>=4: v=B[n]; print('  %2d %4d | %.2f | %.3f | %.3f | %.2f'%(n,len(v),S.mean([x[0] for x in v]),S.mean([x[1] for x in v]) if n>1 else 0,.7/n,S.median([x[2] for x in v])/one))
    print('   trash: creatures | windows | the focus | one other | the least | model focus, other')
    for n in sorted(T):
        if len(T[n])>=8: v=T[n]; print('  %2d %4d | %.2f | %.3f | %.3f | %.2f %.3f | over even %.2f | k/s %.0f'%(n,len(v),*(S.mean([x[i] for x in v]) for i in range(3)),.3+.7/n,.7/n,S.mean([x[1] for x in v])*n,S.median([x[3] for x in v])/1e3))
    print('   entry over even',{e:'%.2f (%d)'%(S.mean(v),len(v)) for e,v in sorted(E.items()) if len(v)>20})
