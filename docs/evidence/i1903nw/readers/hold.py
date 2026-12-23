# replay: a finisher or area hit at under half the pack held until the rogue's own next area hits cover it (at most W s)
import sys; sys.path[:0]=['/tmp/nw/r']
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): from blade_avail import *
s='Rogue-Subtlety'
for ids,nm in(({319175,319190,1269565},'Black Powder'),({282449,280720,1269560},'Secret Technique'),({197835},'Shuriken Storm')):
    n=0;W=C.Counter();str_=C.Counter();tot=0;lost=0;N8=0
    for X in D['ours'].values():
        alld=sorted((x[0],x[4]) for p in X.values() for x in p['d'] if x[5] not in BOSS); T=[a[0] for a in alld]
        av=lambda t,e:len({a[1] for a in alld[bisect.bisect_left(T,t-1):bisect.bisect_right(T,max(e,t+2)+1)]})
        A=[]
        for i in({319175},{197835},{282449}): A+=[(t,len({x[4] for x in w})) for t,e,w in series(X[s],i,.3,.4)]
        A.sort()
        S_=[(t,e,w,len({x[4] for x in w}),av(t,e)) for t,e,w in series(X[s],ids,.6,1.4) if not any(x[5] in BOSS for x in w)]
        big=[z for z in S_ if z[4]>=8]; full=[sum(x[2] for x in z[2])/z[3] for z in big if z[3]>=.75*z[4]]; N8+=len(big)
        for t,e,w,c,m in big:
            dm=sum(x[2] for x in w)/1e6; tot+=dm
            if c>=.5*m: continue
            n+=1; str_[min(c,6)]+=1
            q=[u-t for u,k in A if t+.3<u<t+12 and k>=.7*m]
            W['none within 12 s' if not q else '<=2 s' if q[0]<=2 else '<=4 s' if q[0]<=4 else '<=8 s' if q[0]<=8 else '<=12 s']+=1
            if q and q[0]<=8: lost+=S.median(full)*.75*m/1e6*1-dm if full else 0
    print(nm,'casts',N8,'under half',n,'creatures struck there',dict(sorted(str_.items())),'pack covered again',dict(W),'damage %.0f M, held casts would add %.0f M (%.1f%%)'%(tot,lost,100*lost/tot))
