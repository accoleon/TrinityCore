"""like.py logs.pkl DB...: how well a touch radius R and a wander (our tornado's tracks scaled by W) explain which logged members were struck and which were not. Each member and cast is one case:
strikes seen (0 or 1) against the share of draws with a strike; log10 of the product over all cases, and the strikes expected. Places between two events more than 25 yd/s apart (a blink, a charge) are left out."""
import pickle,sys,math,bisect,random,sqlite3,collections as C
from multiprocessing import Pool
R=pickle.load(open(sys.argv[1],'rb')); TR=[]
for f in sys.argv[2:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); G=C.defaultdict(list)
    for i,u,t,x,y in c.execute("select instance_id,unit,t,x/100.0,y/100.0 from creature_sample c join unit u on u.id=c.unit where u.entry=244696 order by t"): G[i,u].append((t,x,y))
    for v in G.values():
        if v[-1][0]-v[0][0]<60000: continue
        a,b=(min(p[1] for p in v)+max(p[1] for p in v))/2,(min(p[2] for p in v)+max(p[2] for p in v))/2
        TR.append(([t-v[0][0] for t,_,_ in v],[(x-a,y-b) for _,x,y in v]))
def at(v,t,g):
    k=bisect.bisect_left(v,(t,))
    if k==0 or k>=len(v): return None
    a,b=v[k-1],v[k]; dt=b[0]-a[0]; dd=math.dist(a[1:3],b[1:3])
    if dt>g or (dd>3 and dd/max(dt,1)*1000>25): return None
    f=(t-a[0])/max(1,dt); return a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2])
CASE=[]
for r,o in R.items():
    for n,(b,c) in enumerate(zip(o['beg'],o['cast'])):
        S=[p for p in (at(v,b,5000) for v in o['P'].values()) if p]
        for u,v in o['P'].items():
            Q=[]
            for t in range(int(c),int(min(o['dur'],c+90000)),250):
                q=at(v,t,1500)
                if q:
                    near=[j for j,p in enumerate(S) if math.dist(p,q)<14]
                    if near: Q.append((t-c,q,near))
            hit=any(s[1]==u and (s[2]-1)//5==n for s in o['st']) # instances are numbered by cast, five a cast
            if Q or hit: CASE.append((S,Q,hit,r,o['sp'][u][1]))
N=200
def job(a):
    W,rad=a; rnd=random.Random(7); L=0; E=0; P2=[]
    for S,Q,hit,_,_ in CASE:
        m=0; Q2=[(t,q,j) for t,q,near in Q for j in near if math.dist(S[j],q)<=rad+5*W+.1]
        if Q2:
            for _ in range(N):
                tr=[rnd.choice(TR) for _ in S]; ph=rnd.randrange(2)
                for t,q,j in Q2:
                    if (t//250)%2!=ph: continue
                    T,X=tr[j]; k=min(len(T)-1,bisect.bisect_left(T,t)); z=X[k]
                    if math.hypot(S[j][0]+W*z[0]-q[0],S[j][1]+W*z[1]-q[1])<=rad: m+=1; break
        p=(m+.5)/(N+1); E+=m/N; L+=math.log10(p if hit else 1-p)
        if hit: P2.append(round(m/N,2))
    return W,rad,L,E,P2
if __name__=='__main__':
    print(len(CASE),'cases,',sum(c[2] for c in CASE),'struck')
    with Pool(12) as p: X=p.map(job,[(W,r) for W in (0,.5,1,1.5,2,3) for r in (1,1.5,2,2.5,3,3.5,4,5,6)],chunksize=1)
    b=max(x[2] for x in X)
    for W,r,L,E,P2 in sorted(X,key=lambda x:-x[2]): print(f'wander x{W} touch {r}: members struck expected {E:.1f} (seen 2), log10 likelihood {L-b:+.2f} to the best; chance of the two seen {P2}')
