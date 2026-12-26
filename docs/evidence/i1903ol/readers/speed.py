# logged creatures: speed between places a second and more apart while they chase the running tank; the places of a hit creature lie on its way, so the
# upper part of the spread is the run speed (a turn, a stop or a slow only makes it less)
import glob,math,statistics as S,collections as C
from gathers import load
from multiprocessing import Pool
def one(f):
    D,tank,P,beg,end,dead=load(f); o=[]; slow=C.defaultdict(list)
    T=P[tank]
    for k,v in P.items():
        if not isinstance(k,tuple) or k not in beg: continue
        i=0
        for j in range(len(v)):
            while v[j][0]-v[i][0]>4: i+=1
            # three places on one line within 4 s, 8 yd and more
            if j-i<2: continue
            a,b=v[i],v[j]; dt=b[0]-a[0]; L=math.dist(a[1:],b[1:])
            if dt<1.5 or L<10: continue
            pl=sum(math.dist(x[1:],y[1:]) for x,y in zip(v[i:j],v[i+1:j+1]))
            if pl>1.03*L: continue
            sg=[math.dist(x[1:],y[1:])/(y[0]-x[0]) for x,y in zip(v[i:j],v[i+1:j+1]) if y[0]-x[0]>.4]
            if sg and min(sg)<.6*max(sg): continue
            o.append((k[0],L/dt)); i=j
    return f,o
if __name__=='__main__':
    n={}
    A=[]
    for f,o in Pool(12).map(one,sorted(glob.glob('log-*.pkl'))): A+=o; v=[x for _,x in o]; print(f,len(v),[round(x,1) for x in S.quantiles(v,n=10)] if len(v)>9 else v)
    B=C.Counter(round(x*2)/2 for _,x in A); print('histogram yd/s:',sorted(B.items()))
    g=C.defaultdict(list); [g[k].append(x) for k,x in A]
    for k,v in sorted(g.items(),key=lambda z:-len(z[1]))[:14]: print(k,len(v),[round(x,1) for x in S.quantiles(v,n=10)] if len(v)>9 else v)
