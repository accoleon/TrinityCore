from ev import *
L,O=allsets()
print('fight | Avatar life | pack end after its first blow | tomb casts | Pulverize casts | tombs, median and p90 length, ticks | Pulverize hits (off tank) | deaths in it')
acc={}
for nm,X in(('log',L),('our',O)):
    T=C.defaultdict(list)
    for n,S in X:
        lo,hi,end=fight(S);w=[x for x in waves(S) if lo-2<=x[0]<=hi+12]
        ln=[m[1]-m[0] for _,ms in w for m in ms.values()];tk=[m[2] for _,ms in w for m in ms.values()]
        p=[r for r in S['taken'] if r[4]==1240280 and lo-2<=r[0]<=hi+5]
        tc,pc=[t for t in casts(S,1241463) if lo-5<=t<=hi+1],[t for t in casts(S,1240280) if lo-5<=t<=hi+1]
        d=[(round(t),S['members'][g][0]) for t,g in S['dead'] if lo-5<=t<=end+3]
        q=lambda v,f:sorted(v)[int(f*len(v))] if v else 0
        print(n,round(hi-lo),round(end-lo),len(tc),len(pc),len(w),f"{len(ln)} {q(ln,.5):.1f} {q(ln,.9):.1f} {sum(tk)/max(1,len(w)):.1f}",len(p),sum(r[1]!=S['tank'] for r in p),d)
        for k,v in dict(life=hi-lo,end=end-lo,tomb=len(tc),pul=len(pc),waves=len(w),off=sum(r[1]!=S['tank'] for r in p),tank=sum(r[1]==S['tank'] for r in p),deaths=len(d),members=len(ln)/max(1,len(w))).items(): T[k].append(v)
        T['len']+=ln;T['ticks']+=tk
        T['tint']+=[b-a for a,b in zip(tc,tc[1:])];T['pint']+=[b-a for a,b in zip(pc,pc[1:])];T['t2p']+=[min((y-x for y in pc if y>x),default=99) for x in tc]
    print(nm,len(X),{k:(round(st.median(v),1),round(st.mean(v),2)) for k,v in T.items()})
