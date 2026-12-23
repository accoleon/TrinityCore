# split at packs lo..hi: per spell batches/min, creatures per batch, damage per hit; standardised to the logs' state mix
from lib import *
lo,hi=int(sys.argv[2]),int(sys.argv[3]); want=sys.argv[1]; EXCL={'27596246'}
cells=C.defaultdict(list)
for g,r,X in srcs():
    if r in EXCL or want not in X: continue
    P=pack(X)
    for w in windows(g,X,want,P):
        if lo<=w['pack']<=hi: w['src']=r; cells[g,w['h'],w['m']].append(w)
ks=[(h,m) for h in(False,True) for m in(False,True) if len(cells['logs',h,m])>=4 and len(cells['ours',h,m])>=4]
T=sum(len(cells['logs',*k]) for k in ks); W={k:len(cells['logs',*k])/T for k in ks}
print(want,'pack',lo,hi,'cells',{k:(len(cells['logs',*k]),len(cells['ours',*k]),'%.2f'%W[k]) for k in ks})
def stat(g):
    A=C.defaultdict(lambda:[0,0,0,0,0,0]); n=pk=0
    for k in ks:
        c=cells[g,*k]; f=W[k]/len(c)
        for w in c:
            n+=f*w['n'];pk+=f*w['pack']
            B=C.defaultdict(list)
            for x in w['v']: B[x[1],bool(x[7])].append(x)
            for (sp,pet),v in B.items():
                v.sort(key=lambda x:x[0]); q=[];last=-9;seen=set()
                for x in v:
                    if x[0]-last>.06 : q.append([]);seen=set()
                    q[-1].append(x);last=x[0];seen.add(x[4])
                a=A[sp];a[0]+=f*len(q);a[1]+=f*len(v);a[2]+=f*sum(x[2] for x in v);a[3]+=f*sum(x[3] for x in v)
                nc=[x[2] for x in v if not x[3] and not x[6]]
                a[4]+=f*sum(nc);a[5]+=f*len(nc)
    return A,n,pk
(a,n,pk),(o,no,pko)=stat('logs'),stat('ours')
ta,to=sum(x[2] for x in a.values())/5000,sum(x[2] for x in o.values())/5000
print('k/s logs %.0f ours %.0f ratio %.2f; pack %.1f %.1f struck %.1f %.1f'%(ta,to,to/ta,pk,pko,n,no))
Z=[1e-9]*6; tot=[0,0,0,0]
R=[]
for k in set(a)|set(o):
    x,y=a.get(k,Z),o.get(k,Z)
    if x[2]<1: x=[1e-9,1e-9*(y[1]/y[0]),1e-9*y[2]/y[0],1e-9*y[3]/y[0],1,1]
    if y[2]<1: y=[1e-9,1e-9*(x[1]/x[0]),1e-9*x[2]/x[0],1e-9*x[3]/x[0],1,1]
    c0,t0_,d0=x[0],x[1]/x[0],x[2]/x[1]; c1,t1,d1=y[0],y[1]/y[0],y[2]/y[1]
    # log-mean attribution
    X,Y=x[2]/5000,y[2]/5000
    import math
    L_=(X-Y)/math.log(X/Y) if abs(X-Y)>1e-12 else X
    p=[L_*math.log(max(v,1e-12)/max(u,1e-12)) for u,v in((c0,c1),(t0_,t1),(d0,d1))]
    R.append((Y-X,k,X,Y,c0*12,c1*12,t0_,t1,d0/1000,d1/1000,x[4]/max(x[5],1e-9)/1000,y[4]/max(y[5],1e-9)/1000,100*x[3]/x[1],100*y[3]/y[1],p))
    for i in range(3): tot[i]+=p[i]
print('attributed: batches %.0f creatures per batch %.0f damage per hit %.0f k/s'%tuple(tot[:3]))
print(f"{'':32}{'':8}| k/s logs ours diff | batches/min | creatures | hit k | plain hit k | crit | by batches, creatures, hit")
for z in sorted(R)[:int(sys.argv[4])]+[None]+sorted(R)[-6:]:
    if z: print(f"{str(N.get(z[1]))[:32]:32}{z[1]:8}| {z[2]:6.0f} {z[3]:6.0f} {z[0]:6.0f} | {z[4]:6.1f} {z[5]:6.1f} | {z[6]:5.1f} {z[7]:5.1f} | {z[8]:6.1f} {z[9]:6.1f} | {z[10]:6.1f} {z[11]:6.1f} | {z[12]:3.0f} {z[13]:3.0f} | {z[14][0]:5.0f} {z[14][1]:5.0f} {z[14][2]:5.0f}")
