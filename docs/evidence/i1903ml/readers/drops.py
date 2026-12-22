"""drops.py WORKDIR : Echoing Maul's own hit on its marked member (1242887): where it stood 4 s before, how far it walked, its distance to the tank and the boss at
the drop, its idle seconds from 5 s before to 5 s after; ours against the logs."""
import pickle,sys,math,collections as C,statistics as S
from pathlib import Path
from table import idle,yards
sys.path.insert(0,'.')
import bisect
def sampler(P):
    P=[q for q in P if q[1]];T=[q[0] for q in P]
    def f(t):
        i=bisect.bisect(T,t)
        if i==0 or i==len(T): return None
        a,b=P[i-1],P[i]
        if b[0]-a[0]>3: return None
        u=(t-a[0])/max(1e-3,b[0]-a[0]); return a[1]+(b[1]-a[1])*u,a[2]+(b[2]-a[2])*u
    return f
if __name__=='__main__':
    R,O=pickle.load(open(Path(sys.argv[1])/'bosses.pkl','rb')); G=C.defaultdict(list); A=C.defaultdict(list)
    for x in R+O:
        if x['boss']=='Nalorakk': G[x['side'],x['run'],x.get('enc')].append(x)
    for k,v in G.items():
        tk=[x for x in v if x['spec'] in('Blood','Brewmaster')]
        tf=sampler(tk[0]['pos']) if tk else (lambda t:None); bf=sampler(v[0]['bpos']) if k[0]=='log' else (lambda t:None)
        drops=C.defaultdict(list)
        for x in v:
            f=sampler(x['pos']); g=idle(x['casts'],x['alive']); last=-99
            for e in x['taken']:
                if e[2]!=1242887 or e[0]-last<6: continue
                last=t=e[0]; p,q=f(t-4),f(t); 
                if not p or not q: continue
                d=lambda h:math.dist(q,h(t)) if h(t) else None
                A[k[0],x['spec']].append((math.dist(p,q),yards(x,t-4,t),yards(x,t,t+5),d(tf),d(bf),sum(max(0,min(b,t+5)-max(a,t-5)) for a,b in g)))
    m=lambda v:round(S.median(v),1) if v else None
    for k in sorted(A,key=lambda k:(k[1],k[0])):
        v=A[k]; print(k,len(v),'moved',m([a[0] for a in v]),'yd walked before',m([a[1] for a in v]),'after',m([a[2] for a in v]),'to tank',m([a[3] for a in v if a[3] is not None]),'to boss',m([a[4] for a in v if a[4] is not None]),'idle in 10 s',round(S.mean(a[5] for a in v),1))
