"""The logged overlaps: damage on the old creatures and on all by 5 s from the tank's leaving, over the 8 s before; positions."""
import sys,re,math,collections
sys.argv=[sys.argv[0]]+sys.argv[1:]
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src,globals())
import statistics as st
rowsW=[];rowsA=[]
for r in sys.argv[1:]:
    x=ref(r); ev=x.events('DamageDone','Friendlies',-5,None,check=False); T=cor.tracks(x); tk=sorted(T[x.by_role('tank')[0]])
    try: D=[sorted(T[g]) for g in x.by_role('dps')]
    except Exception: D=[]
    C=collections.defaultdict(list)
    for e in ev:
        if e.get('resourceActor')==2 and e.get('maxHitPoints',0)>1e6: C[(e['targetID'],e.get('targetInstance',0))].append((x.fs(e['timestamp']),e['hitPoints'],e['maxHitPoints'],e['x']/100,e['y']/100,e.get('amount',0)))
    first={k:v[0][0] for k,v in C.items()}; last={k:v[-1][0] for k,v in C.items()}
    def at(tr,t):
        b=[p for p in tr if p[0]<=t]; return b[-1][1:3] if b else tr[0][1:3]
    seen=-99
    for k,t in sorted(first.items(),key=lambda q:q[1]):
        if t-seen<4: seen=t; continue
        seen=t; d=t
        while d>t-25 and math.dist(at(tk,d),at(tk,d-2))>5: d-=.5
        yd=math.dist(at(tk,d),at(tk,t))
        if yd<25: continue
        old=[u for u in C if first[u]<=d<last[u] and d-max(q[0] for q in C[u] if q[0]<=d)<=25]
        if len(old)<1: continue
        hp=[ (lambda s:(s[-1][1],s[-1][2]))([q for q in C[u] if q[0]<=d]) for u in old]
        if sum(a/b for a,b in hp)/len(hp)>.9: continue
        w=lambda U,a,b: sum(q[5] for u in U for q in C[u] if a<q[0]<=b)/max(.1,b-a)
        base=max(1,w(old,d-8,d)); new=[u for u in C if first[u]>d]
        ends=sorted(last[u]-d for u in old); real=ends[max(0,math.ceil(.75*len(ends))-1)]
        lh=sorted(a for a,b in hp)
        if len(old)<3: continue
        arr=t-d; news=sorted(first[u]-d for u in new if first[u]-d<45); far=yd>40
        draw=arr; 
        for q in news:
            if q-draw<12: draw=max(draw,q)
        h=[a for a,b in hp]; n0=len(h); D=[200]*n0; u_=0; A=.66
        while u_<200 and any(v>0 for v in h):
            live=[j for j in range(n0) if h[j]>0]; stand=u_>=draw+4
            n=len(live)+(sum(q<=draw for q in news) if stand else 0)
            wt=1 if stand or not far else .8 if u_<arr/2 else .6 if u_<arr else .3
            dm=base*(n/n0)**A*wt*.5; big=max(live,key=lambda j:h[j])
            for j in live: h[j]-=dm*.7/n
            if not stand: h[big]-=dm*.3
            u_+=.5
            for j in live:
                if h[j]<=0: D[j]=u_
        p=sorted(D)[math.ceil(.75*n0)-1]; rowsW.append((r,d,p,real,arr))
        print(f"{r} {d:5.0f} n {n0:2d} pct {round(100*sum(a/b for a,b in hp)/n0):3d} yd {yd:4.0f} arrival {arr:4.1f} | projected {p:5.1f} real {real:5.1f} | after arrival {p-arr:5.1f} / {real-arr:5.1f} | rule {'goes' if p-arr<=(10 if yd<=40 else 5) else 'waits'}")
E_=[abs(a[2]-a[3]) for a in rowsW]; print('cases',len(E_),'median error %.1f s, worst %.1f s'%(st.median(E_),max(E_)))
G=[a for a in rowsW if a[3]-a[4]<=5]; print('dead within 5 s of the arrival',len(G),'of them the rule goes',sum(a[2]-a[4]<=5 for a in G))
