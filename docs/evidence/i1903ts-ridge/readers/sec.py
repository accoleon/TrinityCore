"""Second by second from the first ridge blow: creatures alive (first to last blow dealt to or by them), and of them those within 8 and 10 yd of the tank and of their own centre."""
import base,math,bisect,collections as C,statistics as st
def series(S):
    """unit -> (first,last) seconds of blows, creatures of the fight only"""
    b={};
    for t,g,u,e,sp,am in ((r[0],r[1],r[2],r[3],r[4],r[5]) for r in S['dealt']):
        if not S['from']-1<=t<=S['to'] or not am: continue
        a=b.get(u);b[u]=(a[0] if a else t,t)
    for r in S['taken']:
        if r[2] in b and S['from']-1<=r[0]<=S['to']: a=b[r[2]];b[r[2]]=(min(a[0],r[0]),max(a[1],r[0]))
    return b
def at(S,u,t,gap=6):
    v=S['pos'].get(u)
    if not v: return None
    ks=S.setdefault('_k',{});k=ks.get(u)
    if k is None: k=ks[u]=[x[0] for x in v]
    i=bisect.bisect(k,t);a=v[i-1] if i else None;b=v[i] if i<len(v) else None
    if a and t-a[0]>gap: a=None
    if b and b[0]-t>gap: b=None
    if a and b:
        f=(t-a[0])/max(1e-6,b[0]-a[0]);return a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f
    a=a or b;return (a[1],a[2]) if a else None
def seconds(S):
    b=series(S);o=S['from'];out=[]
    D=C.Counter();N=C.Counter()
    for r in S['dealt']: D[int(r[0]-o)]+=r[5]
    for s in range(int(S['to']-o)):
        t=o+s+.5;al=[u for u,(x,y) in b.items() if x<=t<=y];P=[p for p in (at(S,u,t) for u in al) if p];T=at(S,S['tank'],t)
        n=len(al);k=len(P)
        if not k or not T: out.append(dict(s=s,n=n,dmg=D[s],T=T));continue
        cx,cy=st.median(p[0] for p in P),st.median(p[1] for p in P)
        out.append(dict(s=s,n=n,k=k,dmg=D[s],T=T,c=(cx,cy),t8=sum(math.dist(p,T)<=8 for p in P)/k,t10=sum(math.dist(p,T)<=10 for p in P)/k,c8=sum(math.dist(p,(cx,cy))<=8 for p in P)/k,c10=sum(math.dist(p,(cx,cy))<=10 for p in P)/k,tc=math.dist(T,(cx,cy))))
    return out
if __name__=='__main__':
    import json,sys
    L=json.load(open(base.W+'logs.json'))
    if len(sys.argv)>1:
        for S in ([base.log(sys.argv[1])] if sys.argv[1].isdigit() else [x for x in base.keys(sys.argv[1]) if x['label']==sys.argv[2]]):
            pl=S['members'];nm=lambda e:e
            for r in seconds(S):
                if r['s']%3==0: print(r['s'],r['n'],r.get('k'),round(r['dmg']/1e6,1),*(f"{x} {r[x]:.2f}" for x in ('t8','t10','c8','c10','tc') if x in r),tuple(round(x) for x in r['T']) if r.get('T') else '')
        sys.exit()
    rows=[('log'+r+'+'+str(L[r][0]),base.log(r)) for r in L]+[(d+' '+S['label']+(' D' if any(t<=S['to'] for t,g in S['dead']) else ''),S) for d in('sg','sp') for S in base.keys(d)]
    print('side | seconds | units | M/s | alive mean | first 60 s alive | share with place | t8 t10 c8 c10 | tank to centre | alive by 10 s')
    for n,S in rows:
        R=seconds(S);w=lambda f,rs=R:sum(r[f]*r['n'] for r in rs if f in r)/max(1,sum(r['n'] for r in rs if f in r))
        print(n,len(R),len(series(S)),f"{sum(r['dmg'] for r in R)/len(R)/1e6:.2f}",f"{st.mean(r['n'] for r in R):.1f} {st.mean(r['n'] for r in R[:60]):.1f} {sum(r.get('k',0) for r in R)/max(1,sum(r['n'] for r in R)):.2f}",*(f"{w(f):.2f}" for f in('t8','t10','c8','c10')),f"{w('tc'):.1f}",[round(st.mean(r['n'] for r in R[i:i+10])) for i in range(0,len(R),10)])
