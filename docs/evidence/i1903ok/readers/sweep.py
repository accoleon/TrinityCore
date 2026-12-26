import statistics as S,sys
from sim import load,state
K=[]
for db in sys.argv[1:]: K+=[(db[-8:-7],k) for k in load(db)]
P={}
for i,(n,k) in enumerate(K):
    P[i]=[state(k,k[2]+h*500) for h in range(0,72)]
def run(sh,floor,soon,R=8):
    D=[];A=[];B=[]
    for i,(n,k) in enumerate(K):
        if k[0]!='log-24460440': continue
        for h in range(0,60):
            o=P[i][h]
            if not o: continue
            a=sum(x[1]<=R for x in o); c=sum(x[1]>R and x[2]>=1 and (x[1]-R)/x[2]<=soon for x in o)
            if a>=sh*(a+c) and a>=floor*len(o): break
        q=lambda h:sum(x[1]<=10 for x in P[i][h])/max(1,len(P[i][h]))
        D.append(h/2);A.append(q(h+2));B.append(q(h+2)/max(.01,q(h+12)))
    qq=lambda v:'/'.join(f'{x:.2f}' for x in S.quantiles(v,n=4))
    return f'open {S.median(D):.1f} {S.quantiles(D,n=4)} share +1 s {qq(A)} of +6 s {qq(B)}'
for a in ((.8,.6,1),(.8,.6,2),(.8,.6,3),(.8,.6,4),(.85,.6,2),(.85,.6,3),(.85,.65,3),(.8,.65,3),(.9,.6,3)): print(a,run(*a))
D=[];A=[];B=[]
for i,(n,k) in enumerate(K):
    if k[0]!='log-24460440': continue
    for h in range(60):
        o=P[i][h]
        if o and sum(x[1]<=8 for x in o)>=(.6 if h>=8 else .8)*len(o): break
    q=lambda h:sum(x[1]<=10 for x in P[i][h])/max(1,len(P[i][h]))
    D.append(h/2);A.append(q(h+2));B.append(q(h+2)/max(.01,q(h+12)))
print('now',S.median(D),S.quantiles(D,n=4),S.quantiles(A,n=4),S.quantiles(B,n=4))
