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
