import pickle,bisect,statistics as S,math
O=pickle.load(open('pool.pkl','rb')); P=[]
for ref,(ti,st,pb,ab) in O.items():
    W=[]
    for t,a in ab:
        if W and t-W[-1][0]<=15100 : W[-1][1]+=a; W[-1][2]=t
        else: W.append([t,a,t])
    tt=[x[0] for x in ti]
    cl=[]
    for b in pb:
        i=bisect.bisect_left(tt,b)
        if i==0 or b-tt[i-1]>1100: cl.append((b,0)); continue
        # pool just before the brew = 20 ticks of last tick value + staggered since
        pool=ti[i-1][1]*20+sum(v for t,v in st if tt[i-1]<t<=b); cl.append((b,.6*pool))
    last=0
    for t,a,e in W:
        P.append((ref,t,a,e,[( (t-b)/1000,c) for b,c in cl if -50<=t-b<=60000],(t-last)/1000)); last=t
use=[p for p in P if p[3]-p[1]<14000 and p[2]>260e3]
print(len(P),len(use))
def ev(f):
    R=[p[2]/f(p) for p in use if f(p)>0]; m=S.median(R); e=[abs(math.log(x/m)) for x in R]; 
    return m,S.median(e),sum(x<.06 for x in e),len(R),sorted(e)[int(.75*len(e))]
for T in(5,6,8,10,12,14,15,16,18,20,25,30,40): print('sum last',T,'s',['%.3g'%x for x in ev(lambda p:sum(c for a,c in p[4] if a<=T))])
for n in(1,2,3,4,5,6): print('last',n,['%.3g'%x for x in ev(lambda p:sum(c for a,c in sorted(p[4])[:n]))])
for T in(3,5,8,10,15,20): print('decay lin',T,['%.3g'%x for x in ev(lambda p:sum(c*max(0,1-a/T) for a,c in p[4]))])
print('since last proc',['%.3g'%x for x in ev(lambda p:sum(c for a,c in p[4] if a<=p[5]))])
for T in(10,15,20,30): print('since last proc cap',T,['%.3g'%x for x in ev(lambda p:sum(c for a,c in p[4] if a<=min(T,p[5])))])
print('max of brews in 10/15/20',[['%.3g'%x for x in ev(lambda p:max([c for a,c in p[4] if a<=T] or [0]))] for T in(10,15,20)])
mn=sorted(p[2]/1e3 for p in P)[:22]; print('smallest',[round(x) for x in mn])
print('ratio list T=10',sorted(round(p[2]/max(1,sum(c for a,c in p[4] if a<=10)),2) for p in use))
print('ratio list T=15',sorted(round(p[2]/max(1,sum(c for a,c in p[4] if a<=15)),2) for p in use))
