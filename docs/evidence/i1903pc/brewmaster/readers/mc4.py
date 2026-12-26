import random,heapq,sys,json
exec(open('mc.py').read().split('def sim(')[0])
MX=1.289e6
def sim(rng,sw,p,eod='new',land=.42,heal=330e3,gcd=1.7,fort=None,ci=None,bob=None,pb=None,loh=.3,stun=None):
    hp=MX; pool=.4*MX; t0=36; ev=[(t,0,abs(o),c) for t,c,o in sw]+[(t0+.5*i,1,0,0) for i in range(148)]
    heapq.heapify(ev); fend=0; fused=0; clr=[]; eodcd=0; eodsh=0; eodend=0; cish=0; ciend=0; cicd=t0; bobcd=t0; ch=2.; pot=1; hs=1; eh=0; hn=t0; lused=0; lt=0; gc=0; low=1; ptl=0
    while ev:
        t,k,o,c=heapq.heappop(ev); x=0
        if k==0:
            if rng.random()<land: x=o*rng.uniform(.9,1.1); s=rng.uniform(.72,.79); f=.8 if t<fend else 1; x*=f; pool+=s*x; x=max(0,(1-s)*x-rng.random()*20e3)
        else:
            tick=pool/20; pool-=tick; x=tick*rng.uniform(.8,1)
        if x:
            if t<ciend and cish>0: a=min(cish,.3*x); cish-=a; x-=a
            if t<eodend and eodsh>0: a=min(eodsh,x); eodsh-=a; x-=a
            hp-=x
            if hp<=0: return t
            if hp<.4*MX and t>=eodcd:
                eodcd=t+15; eodend=t+15; eodsh=max(.08*MX,.3*sum(c for u,c in clr if t-u<=10)) if eod=='old' else 1.68*max(.08*MX,.3*(clr[-1][1] if clr else 0))
        if k==0: continue
        M=MX*(1.2 if t<fend else 1); hp=min(M,hp+p*.5*rng.uniform(.3,1.7)); q=hp/M; pl=pool/MX
        ch=min(2,ch+.5/6.); 
        if fort and not fused and fort(t,q,pl): fused=1; fend=t+15; hp+=.2*MX; M=1.2*MX
        if ch>=1 and t-ptl>=1 and pb(t,q,pl,ch): ch-=1; ptl=t; cc=.6*pool; pool-=cc; clr.append((t,cc)); hp=min(M,hp+.2*cc)
        if t>=cicd and cish<=0 or t>=cicd and t>ciend:
            if ci(t,q,pl): cicd=t+27; cish=700e3; ciend=t+15
        if t>=bobcd and ch<1 and t<cicd and (cish<=0 or t>ciend) and bob(t,q,pl): bobcd=t+58; ch=2; cicd=t
        if q<.45 and pot: pot=0; hp+=480e3
        elif q<.45 and hs and rng.random()<.5: hs=0; hp+=330e3
        if q<.5 and t>=eh: eh=t+15; hp+=200e3
        if t>=hn and q<.85: hn=t+gcd*rng.uniform(.8,1.4); hp+=heal*rng.uniform(.7,1.4)
        if not lused:
            if not lt and q<loh: lt=t+.5
            if lt and t>=lt: lused=1; hp+=890e3
        hp=min(M,hp)
    return None
def run(p,n=100,**kw):
    rng=random.Random(1); d=0
    for sw,_,_ in ST:
        for i in range(n): d+=sim(rng,sw,p,**kw) is not None
    return d/n/len(ST)
F70=lambda t,q,l:t>50 and q<.68
F40=lambda t,q,l:q<.4
PBo=lambda t,q,l,c:l>=2 or (l>=1 and(c>=2 or q<=.5)) or q<=.35
CIo=lambda t,q,l:True
BOo=lambda t,q,l:True
if __name__=='__main__':
    C={'now':{}, 'fort40':dict(fort=F40),'fort50':dict(fort=lambda t,q,l:q<.5),'fort30':dict(fort=lambda t,q,l:q<.3),
     'ci80':dict(fort=F40,ci=lambda t,q,l:q<.8),'ci70':dict(fort=F40,ci=lambda t,q,l:q<.7),'ci60':dict(fort=F40,ci=lambda t,q,l:q<.6),'ci50':dict(fort=F40,ci=lambda t,q,l:q<.5),
     'bob70':dict(fort=F40,bob=lambda t,q,l:q<.7),'bob50':dict(fort=F40,bob=lambda t,q,l:q<.5),'bob50 ci70':dict(fort=F40,bob=lambda t,q,l:q<.5,ci=lambda t,q,l:q<.7),
     'pb asap':dict(fort=F40,pb=lambda t,q,l,c:l>=.5),'pb 1.0':dict(fort=F40,pb=lambda t,q,l,c:l>=1),'pb1.5':dict(fort=F40,pb=lambda t,q,l,c:l>=1.5 or q<.4),'pb hp70':dict(fort=F40,pb=lambda t,q,l,c:c>=2 and l>=.8 or l>=.8 and q<.7),'pb hp50':dict(fort=F40,pb=lambda t,q,l,c:c>=2 and l>=1 or l>=1 and q<.5), 'pb lastkeep':dict(fort=F40,pb=lambda t,q,l,c:c>=2 and l>=1 or l>=1.5 and q<.6 or q<.4),
     'all':dict(fort=F40,bob=lambda t,q,l:q<.6,ci=lambda t,q,l:q<.75,pb=lambda t,q,l,c:c>=2 and l>=.8 or l>=.8 and q<.7)}
    for p in map(float,sys.argv[1:] or (130e3,160e3,190e3)):
        base=dict(fort=F70,ci=CIo,bob=BOo,pb=PBo)
        print(int(p/1e3),{'old':round(run(p,eod='old',**base),2)},{k:round(run(p,**{**base,**v}),2) for k,v in C.items()})
