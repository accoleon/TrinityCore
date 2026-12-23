# low coverage batches: dealer to tank distance, and who else strikes the missed creatures at that moment
from lib import *
AR={'Rogue-Subtlety':(319175,282449,197835,280720),'Warrior-Arms':(845,50622,446005),'Shaman-Elemental':(77478,)}
OTH={'Rogue-Subtlety':(319175,197835,280720),'Warrior-Arms':(50622,845,446005),'Shaman-Elemental':(77478,),'DeathKnight-Blood':(50842,52212,206930,195292)}
lo,hi=int(sys.argv[1]),int(sys.argv[2])
pos={}
def track(g,B):
    if g not in pos: pos[g]=db.execute("select t,x,y from event where run_id=3 and guid=? and map=2825 and x is not null order by t",(g,)).fetchall()
    return pos[g]
def at(g,ms):
    T=track(g,0); i=bisect.bisect_left(T,(ms,)); 
    c=[T[j] for j in(i-1,i) if 0<=j<len(T)]
    b=min(c,key=lambda z:abs(z[0]-ms)); return b if abs(b[0]-ms)<700 else None
for s,ids in AR.items():
  for sp in ids:
    Q=C.defaultdict(lambda:[0,0,C.Counter(),[],C.Counter()])
    for g,r,X in srcs():
        if g=='logs' and r=='27596246' : continue
        tank=next((q for q in X if q in('DeathKnight-Blood','Monk-Brewmaster','Druid-Guardian')),None)
        if s not in X: continue
        H=C.defaultdict(list);E={};K=C.defaultdict(list)
        for q,p in X.items():
            for x in p['d']:
                H[x[4]].append(x[0]);E[x[4]]=x[5]
                if x[1] in OTH.get(q,()): K[x[4],q].append(x[0])
        for v in list(H.values())+list(K.values()): v.sort()
        B=base(X,s) if g=='ours' else 0
        q=[];last=-9
        for x in X[s]['d']:
            if x[1]!=sp: continue
            if x[0]-last>.06: q.append([])
            q[-1].append(x);last=x[0]
        for b in q:
            t=b[0][0];hit={x[4] for x in b}
            if any(E[c] in BOSS for c in hit): continue
            al=set(hit)
            for c,v in H.items():
                if v[0]<=t<=v[-1]:
                    i=bisect.bisect_left(v,t+.0001)
                    if t-v[i-1]<4 and i<len(v) and v[i]-t<4: al.add(c)
            if not lo<=len(al)<=hi: continue
            sh=len(hit)/len(al); k=(g,'full' if sh>=.9 else '<.5' if sh<.5 else 'part')
            a=Q[k];a[0]+=1;a[1]+=len(al)-len(hit)
            for c in al-hit:
                z=[]
                for o in OTH:
                    v=K.get((c,o))
                    if o==s or not v: continue
                    i=bisect.bisect_left(v,t)
                    if any(0<=j<len(v) and abs(v[j]-t)<1.5 for j in(i-1,i)): z.append(o.split('-')[1])
                a[2][', '.join(z) or 'none']+=1
            if g=='ours':
                m=at(X[s]['g'],(t+B)*1000);n=at(X[tank]['g'],(t+B)*1000)
                if m and n: a[3].append(((m[1]-n[1])**2+(m[2]-n[2])**2)**.5)
    print('=====',s,N.get(sp),sp)
    for g in('logs','ours'):
        n=sum(a[0] for k,a in Q.items() if k[0]==g)
        for k,a in sorted(Q.items()):
            if k[0]!=g: continue
            print(k,'%d %.0f%%'%(a[0],100*a[0]/n),'missed %.1f'%(a[1]/a[0]),'to tank yd',[round(x,1) for x in S.quantiles(a[3],n=4)] if len(a[3])>3 else '', 'struck then by:',[(w,'%.0f%%'%(100*c/max(1,a[1]))) for w,c in a[2].most_common(6)] if a[1] else '')
