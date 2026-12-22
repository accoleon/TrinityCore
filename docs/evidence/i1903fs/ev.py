"""ev.py [--pick role|need] FILE[:pick] ...: recorded gathers of 7 to 10, 11 to 16 and 17 and more creatures, the losses scaled to 200, 300, 400k a second, played with each rotation file"""
import pickle,sys,collections,statistics as st; sys.path.insert(0,'/tmp/fs'); import sim
from concurrent.futures import ProcessPoolExecutor
G=[g for g in pickle.load(open('/tmp/fs/G.pkl','rb')) if g['mx']>=7]
def wins():
    W=[]
    for i,g in enumerate(G):
        end=min(g['first'] or g['n'],g['n']); 
        if end<25: continue
        L=sum(a for m in g['loss'] for t,a in g['loss'][m] if t<end)/end
        W.append((i,min(end,90),L,0 if g['mx']<=10 else 1 if g['mx']<=16 else 2))
    return W
W=wins()
import random
def dense(i,end,L,load,seed):
    """the gather with more or fewer hits of the recorded size: hits of other gathers laid over it, or hits left out (whole seconds, so a party hit stays one)"""
    g=G[i]; rng=random.Random(seed); f=load*1e3/L
    if f<1:
        keep=[rng.random()<f for _ in range(int(g['n'])+3)]; ls={m:[x for x in v if x[0]<end and keep[int(x[0])]] for m,v in g['loss'].items()}; ph=[p for p in g['phit'] if keep[int(p[0])]]
    else:
        ls={m:[x for x in v if x[0]<end] for m,v in g['loss'].items()}; ph=list(g['phit']); need=(load*1e3-L)*end; by=collections.defaultdict(list)
        for m,r in g['role'].items(): by[r].append(m)
        got=0; tries=0
        while got<need and tries<40:
            tries+=1; j,e2,L2,_=rng.choice(W)
            if j==i: continue
            h=G[j]; b2=collections.defaultdict(list)
            for m,r in h['role'].items(): b2[r].append(m)
            mp={}
            for r in by: x=by[r][:]; rng.shuffle(x); mp.update(dict(zip(b2[r],x)))
            off=rng.uniform(0,end); ln=rng.uniform(8,20)
            a0=rng.uniform(0,max(1,e2-ln))
            for m,v in h['loss'].items():
                for t,a in v:
                    if a0<=t<a0+ln and off+t-a0<end and got<need: ls[mp[m]].append((off+t-a0,a)); got+=a
            ph+=[(off+t-a0,z) for t,z in h['phit'] if a0<=t<a0+ln]
        for m in ls: ls[m].sort()
        ph.sort()
    q=dict(g); q['loss']=ls; q['phit']=ph; return q
def one(a):
    f,pick,load,seed,opt=a; R=sim.Rows(f); out=[]
    for i,end,L,b in W:
        fac=load*1e3/L if load else 1.
        if load and not .33<=fac<=3: continue
        s=sim.Sim(dense(i,end,L,load,seed*1000+i) if load else G[i],R,factor=1.,seed=seed*1000+i,pick=pick,opt=opt).run(end)
        first=min(s.dead.items(),key=lambda x:x[1])[0] if s.dead else None
        # HealingSeen
        out.append((b,end,s.eff,s.raw,s.need,G[i]['role'].get(first),s.low[2]+s.low[3],dict(s.cnt),sim.seen([(x[2],max(0,x[0]-x[1]),x[3]) for x in s.hs[:int(min(end,min(s.dead.values()) if s.dead else 1e9))]])))
    return a,out
def table(V,loads=(200,300,400),seeds=6,show=True):
    J=[(f,p,l,s,o) for f,p,o in V for l in loads for s in range(seeds)]; D=collections.defaultdict(list)
    with ProcessPoolExecutor(20) as ex:
        for a,o in ex.map(one,J): D[a[0],a[1],str(a[4]),a[2]]+=o
    res={}
    for f,p,o in V:
        for l in loads:
            v=D[f,p,str(o),l]; row=[]
            for b in(0,1,2,None):
                x=[r for r in v if b is None or r[0]==b]
                if not x: row.append('-'); continue
                T=sum(r[1] for r in x); d=collections.Counter(r[5] for r in x)
                row.append(f"{len(x)//seeds:3d} g eff {sum(r[2] for r in x)/T/1e3:4.0f} raw {sum(r[3] for r in x)/T/1e3:4.0f} died t{100*d['t']/len(x):3.0f} h{100*d['h']/len(x):3.0f} d{100*d['d']/len(x):3.0f}% low {100*sum(r[6] for r in x)/T:4.1f}%")
            res[f,p,str(o),l]=v
            if show: print(f"{f.split('/')[-1][4:-4]:>10s} {p:5s}{str(o) if o else ''} {l}k | "+' | '.join(row),flush=True)
    return res
if __name__=='__main__':
    print('W',len(W),collections.Counter(w[3] for w in W)); print('columns: 7-10, 11-16, 17+ creatures, all; low = share of time with a member under 60%')
    table([(a.split(':')[0],a.split(':')[1] if ':' in a else 'role',{}) for a in sys.argv[1:]])
