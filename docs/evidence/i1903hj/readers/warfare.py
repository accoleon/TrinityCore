"""warfare.py REFA.pkl : Master of Warfare's upgrade 1269391 of Slam in the five Arms logs: how many of each ability's uses bring it (applybuff within 0.12 s), counted while the
upgrade is down and the log's buff pages cover the moment; and the share of all of them"""
import sys,pickle,collections as Co,bisect
R=pickle.load(open(sys.argv[1],'rb')); T=Co.defaultdict(lambda:[0,0]); un=0;tot=0
for x,r in R.items():
    g=[a for a,i in r['players'].items() if i['spec'].endswith('Arms')]
    if not g: continue
    g=g[0]
    B=sorted((t,w,s) for t,ty,w,s,src,tg,st in r['auras'] if tg==g and ty=='Buffs'); ts=[b[0] for b in B]
    U=[(t,w) for t,w,s in B if s==1269391 and w in('applybuff','removebuff')]
    cov=lambda t:(lambda i:i>0 and i<len(ts) and ts[i]-ts[i-1]<5)(bisect.bisect_left(ts,t))
    up=lambda t:([w for u,w in U if u<t-.01] or ['removebuff'])[-1]=='applybuff'
    ev=[]
    lastBS=-9
    for c in sorted(r['casts'],key=lambda c:c[0]):
        if c[1]!=g or c[2]!='cast': continue
        if c[3]==446035: lastBS=c[0]
        n={7384:'Overpower',281000:'Execute',12294:'Mortal Strike',1464:'Slam, pressed',1269383:'Heroic Strike, pressed',167105:'Colossus Smash',845:'Cleave'}.get(c[3])
        if n=='Mortal Strike' and c[0]-lastBS<5.2: n='Mortal Strike of Bladestorm'
        if n: ev.append((c[0],n))
    pressed=[t for t,n in ev if 'pressed' in n]
    for sp,n in((1464,'Slam of Cleave'),(1269383,'Heroic Strike of Cleave')):
        for t in sorted({round(d[0],2) for d in r['damage'] if d[1]==g and d[2]==sp}):
            if not any(abs(t-u)<.1 for u in pressed): ev.append((t,n))
    A=[t for t,w in U if w=='applybuff']; tot+=len(A); hit=set()
    for t,n in ev:
        if not cov(t) or (up(t) and 'Heroic' not in n): continue
        m=[a for a in A if -.02<=a-t<=.12]; T[n][0]+=1; T[n][1]+=bool(m); hit|=set(m)
    un+=len(A)-len(hit)
for n,(a,b) in sorted(T.items()): print('%-30s uses %4d brought %3d  %.3f'%(n,a,b,b/a))
s=[v for n,v in T.items() if n not in('Cleave','Colossus Smash')]; print('single-target abilities together %.3f of %d; applications %d, without a use beside them %d'%(sum(v[1] for v in s)/sum(v[0] for v in s),sum(v[0] for v in s),tot,un))
# attempts from one upgrade's spending to the next upgrade, inside one covered stretch
H=Co.Counter(); cens=0
for x,r in R.items():
    g=[a for a,i in r['players'].items() if i['spec'].endswith('Arms')]
    if not g: continue
    g=g[0]
    B=sorted((t,w,s) for t,ty,w,s,src,tg,st in r['auras'] if tg==g and ty=='Buffs'); ts=[b[0] for b in B]
    U=[(t,w) for t,w,s in B if s==1269391 and w in('applybuff','removebuff')]
    us=[c[0] for c in sorted(r['casts'],key=lambda c:c[0]) if c[1]==g and c[2]=='cast' and c[3] in(7384,281000,12294,1464)]
    for (a,w),(b,v) in zip(U,U[1:]):
        if w!='removebuff' or v!='applybuff': continue
        seg=[q for q in ts if a<=q<=b]
        if any(q-p>12 for p,q in zip(seg,seg[1:])): cens+=1; continue
        H[sum(a+.03<t<=b+.02 for t in us)]+=1
n=sum(H.values()); mean=sum(k*v for k,v in H.items())/n
print('uses from a spent upgrade to the next one: n %d, mean %.2f (1/mean %.3f), left out across a gap %d'%(n,mean,1/mean,cens),sorted(H.items()))
def prd(c):
    out=[];s=1
    for k in range(1,60):
        p=min(1,c*k); out.append(s*p); s*=1-p
    return out
import math
def ll(p): return sum(v*math.log(max(1e-9,p[k-1])) for k,v in H.items() if 0<k<60)
flat=lambda q:[q*(1-q)**(k-1) for k in range(1,60)]
best=max((ll(prd(c/1000)),c/1000) for c in range(10,150)); bf=max((ll(flat(q/1000)),q/1000) for q in range(50,400))
m=lambda p:sum((i+1)*a for i,a in enumerate(p))
print('log likelihood: pseudo-random step .0322 %.1f; best step %.3f %.1f (average chance %.3f); best flat chance %.3f %.1f'%(ll(prd(.0322)),best[1],best[0],1/m(prd(best[1])),bf[1],bf[0]))
