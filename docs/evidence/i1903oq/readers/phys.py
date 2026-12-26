import sys; sys.path.insert(0,'/tmp/oq')
from trk import *
def speed(z):
    A=[]
    for i in range(len(z)-1):
        j=i
        while j+1<len(z) and z[j+1][0]-z[i][0]<1.05: j+=1
        d=z[j][0]-z[i][0]
        if .7<d<1.2: A.append(math.dist(z[i][1:3],z[j][1:3])/d)
    A=sorted(a for a in A if a>3); return min(9,max(4.5,A[int(.8*(len(A)-1))])) if len(A)>3 else 6.5
SP={}
def phys(v,key,t0,e,ids,nx,retry,apart,rng,pre=6.,R=6.0,stack=False,prob=.33,near=.5,arc=30,every=1.0,log=None):
    pt=v.setdefault('_pt',[z[0] for z in v['pos']]); cs=[]; start=t0-pre
    for s in ids:
        z=v['cpos'].get(s)
        if not z: continue
        T=[y[0] for y in z]; p=at(z,T,start,3) or at(z,T,t0,3) or at(z,T,e,3)
        if not p: continue
        if (key,s) not in SP: SP[key,s]=speed(z)
        cs.append(dict(s=s,p=list(p),v=SP[key,s],go=False,due=None,sw=[],arc=0,next=rng.random()*every))
    if stack and cs:
        for c in cs: c['p']=list(cs[0]['p'])
    t=start; end=min(e+22,nx); dt=.05; con=R-.83
    while t<end:
        k=at(v['pos'],pt,t); t+=dt
        if not k: continue
        stun=t0<=t<e
        for c in cs:
            if stun: c['arc']=0; continue
            x,y=c['p'][0]-k[0],c['p'][1]-k[1]; d=math.hypot(x,y)
            if d>R: c['go']=True; c['arc']=0
            if c['go']:
                st=min(c['v']*dt,max(0,d-con))
                if d>.01: c['p'][0]-=x/d*st; c['p'][1]-=y/d*st
                if d-st<=con+.01: c['go']=False
            elif apart:
                if c['arc']:
                    w=math.copysign(min(abs(c['arc']),2.5*dt/max(1,d)),c['arc']); c['arc']=0 if abs(c['arc'])<=abs(w)+1e-9 else c['arc']-w
                    c['p']=[k[0]+x*math.cos(w)-y*math.sin(w),k[1]+x*math.sin(w)+y*math.cos(w)]
                else:
                    c['next']-=dt
                    if c['next']<=0:
                        c['next']+=every
                        if min((math.dist(c['p'],o['p']) for o in cs if o is not c),default=9)<near and rng.random()<prob: c['arc']=rng.choice((-1,1))*math.radians(arc)
            if t>=e:
                if c['due'] is None: c['due']=e
                if t>=c['due']:
                    if math.dist(c['p'],k)<=R: c['sw'].append(t); c['due']=t+2.0
                    else: c['due']=t+retry
        if log is not None and t>=e and int(t/dt)%20==0: log.append(S.mean([min((math.dist(c['p'],o['p']) for o in cs if o is not c),default=9)<.5 for c in cs]))
    return {c['s']:c['sw'] for c in cs}
if __name__=='__main__':
    V=(('0.1',.1,0),('0.5',.5,0),('0.1 apart',.1,1),('0.5 apart',.5,1))
    for R in(5.5,6.0):
        P=C.defaultdict(list); rng=random.Random(1); near=C.defaultdict(list)
        for k,v,e,who,sw in conc_starts(L):
            if not sf(v): continue
            P['measured'].append(profile(sw,e,1e9))
            for a,rt,ap in V:
                for st in(0,1):
                    for _ in range(4): P[a+(' stacked' if st else '')].append(profile(phys(v,k,e-2.5,e,list(sw),1e9,rt,ap,rng,R=R,stack=st,log=near[a+(' stacked' if st else '')]),e,1e9))
        print('LOGS R',R); [line(a,b) for a,b in P.items()]; print({a:round(S.mean(z),2) for a,z in near.items()})
        P=C.defaultdict(list); near=C.defaultdict(list); 
        for k,v,t,e,who,nx,sw in ourstuns():
            p=profile(sw,e,nx)
            if p[0] is None or p[0]<.9: continue
            P['measured'].append(p)
            if path(v,e,e+8)>10: P['measured, moves'].append(p)
            for a,rt,ap in V:
                for _ in range(4):
                    r=profile(phys(v,k,t,e,list(sw),nx,rt,ap,rng,R=R,log=near[a]),e,nx); P[a].append(r)
                    if path(v,e,e+8)>10: P[a+', moves'].append(r)
        print('OURS R',R); [line(a,b) for a,b in P.items()]; print({a:round(S.mean(z),2) for a,z in near.items()})
