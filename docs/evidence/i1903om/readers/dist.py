import pickle,bisect,collections as C,statistics as S
R=pickle.load(open('logs.pkl','rb')); R={k:v for k,v in R.items() if (v['level'] or 0)>=18}
def at(v,t,lag=2.5):
    i=bisect.bisect_right([x[0] for x in v],t)-1
    return v[i] if i>=0 and t-v[i][0]<=lag else None
Q=lambda v:(lambda s:f"n {len(s)}: p10 {s[len(s)//10]:.0f} p25 {s[len(s)//4]:.0f} p50 {s[len(s)//2]:.0f} p75 {s[3*len(s)//4]:.0f} p90 {s[9*len(s)//10]:.0f}")(sorted(v)) if v else 'n 0'
H={}
def hp(rid,g):
    if (rid,g) not in H: H[rid,g]=([x[0] for x in R[rid]['hp'].get(g,[])],R[rid]['hp'].get(g,[]))
    return H[rid,g]
def hat(rid,g,t):
    T,v=hp(rid,g); i=bisect.bisect_left(T,t)-1
    return 100*v[i][1]/v[i][2] if i>=0 and t-T[i]<=3 else None
def mx(rid,g,t):
    T,v=hp(rid,g); i=max(0,bisect.bisect_left(T,t)-1); return v[i][2] if v else 1
def loss(rid,g,t,w=2): return 100*sum(x[1] for x in R[rid]['dmg'].get(g,[]) if t-w<=x[0]<t)/mx(rid,g,t)
def lowafter(rid,g,t,w=2):
    T,v=hp(rid,g); a=bisect.bisect_left(T,t); b=bisect.bisect_right(T,t+w); return min((100*x[1]/x[2] for x in v[a:b]),default=None)
print('== Purifying Brew')
for rid,x in R.items():
    for g,(sp,ro) in x['pl'].items():
        if 'Brewm' not in sp: continue
        br=sorted(c[0] for c in x['casts'] if c[1]==g and c[3]==119582); st=x['stag'][g]; T=[a for a,b in st]
        P=[];K=[];hh=[]
        for t in br:
            i=bisect.bisect_left(T,t)-1
            if i<0 or t-T[i]>1.2: P.append(0);K.append(0);hh.append(hat(rid,g,t));continue
            P.append(100*20*st[i][1]/mx(rid,g,t));K.append(st[i][1]/1e3);hh.append(hat(rid,g,t))
        gaps=[b-a for a,b in zip(br,br[1:])]
        print(rid,x['level'],'brews',len(br),'pool%',Q(P),'| tick k',Q(K),'| hp',Q([h for h in hh if h is not None]))
        print('   gap before the next brew',Q(gaps),'pairs within 3 s',sum(a<3 for a in gaps),'within 4.5',sum(a<4.5 for a in gaps),'of',len(gaps))
        fir=[P[i] for i in range(len(br)-1) if gaps[i]>=4.5 and (i==0 or gaps[i-1]>=4.5)]; sec=[P[i+1] for i in range(len(gaps)) if gaps[i]<4.5]; 
        print('   lone brews pool%',Q(fir),'| second of a pair pool%',Q(sec),'hp',Q([hh[i+1] for i in range(len(gaps)) if gaps[i]<4.5 and hh[i+1] is not None]))
        # peaks of pool in 5% health bins: longest time pool >=200% without brew
        for lo,hi in((0,60),(60,100),(100,150),(150,200),(200,300),(300,999)):
            n=sum(1 for a,b in st if lo<=100*20*b/mx(rid,g,a)<hi)/2; k=sum(lo<=p<hi for p in P); print(f'     pool {lo}-{hi}: {n:.0f} s, {k} brews, {60*k/max(n,1):.1f}/min',end=';')
        print()
