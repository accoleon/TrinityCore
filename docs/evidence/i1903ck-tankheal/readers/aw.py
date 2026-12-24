import sys; sys.path.insert(0,'/tmp/ck/r')
from common import load; m=load()
from collections import defaultdict,Counter
import statistics as S
wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); sp=m.Spells({})
def q(x): 
    x=sorted(v for v in x if v is not None)
    return [round(x[int(len(x)*f)]) for f in(.1,.25,.5,.75,.9)] if len(x)>4 else x
def show(lbl,n,C,L):
    print(lbl,'AW',n,{k:round(v/n,2) for k,v in C.most_common(18)})
    for k in L: print('   lowest member % at',k,q(L[k]),'n',len(L[k]))
def go(casts,aws,low):
    C=Counter(); L=defaultdict(list); O=defaultdict(list)
    for t,s in casts:
        i=any(a-.1<=t<=a+18 for a in aws); nm=sp.name(s)
        if i: C[nm]+=1
        if s in(415091,85673): L[(nm,'AW' if i else 'no')].append(low(t))
    return C,L
for ref in ('26968381','22980036'):
    r=m.resolve_ref(ref,wc); pl=r.players(); a=[k for k,v in pl.items() if v['spec']=='Paladin-Holy'][0]
    cs=[(t,s) for t,s,*_ in m.ref_player_casts(r,0,r.fs(r.end_ms))[a]]
    aws=[t for t,s in cs if s==31884]
    def low(t):
        v=[]
        for p in pl:
            x=r.near(f'{p}.0',t,1.5)
            if x and x[5]: v.append(100*x[4]/x[5])
        return min(v) if v else None
    show(ref,len(aws),*go(cs,aws,low))
TC=Counter();TL=defaultdict(list);TN=0;nboss=0
for db in('a15','a17'):
    o=m.Ours(f'/tmp/ck/{db}/be.sqlite')
    for P in o.parties(24):
        g=[k for k,v in P.members.items() if v['spec']=='Paladin-Holy'][0]
        cs=[(t/1000,s) for t,s,*_ in m.dedupe_casts(m.our_casts(P,g,P.start,P.last,m.ALL_SOURCES))]
        aws=[t for t,s in cs if s==31884]
        al={p:[(t/1000,h,mx) for t,h,mx in o.q('select t,hp,max_hp from member_sample where guid=? and run_id=? and t>=? order by t',p,P.run,P.start)] for p in P.members}
        import bisect
        ts={p:[x[0] for x in al[p]] for p in al}
        def low(t):
            v=[]
            for p in al:
                i=bisect.bisect_right(ts[p],t)-1
                if i>=0 and al[p][i][2] and al[p][i][1]>0: v.append(100*al[p][i][1]/al[p][i][2])
            return min(v) if v else None
        C,L=go(cs,aws,low); TC+=C; TN+=len(aws)
        for k in L: TL[k]+=L[k]
show('ours',TN,TC,TL)
