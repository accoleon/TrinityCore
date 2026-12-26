"""The share-out's plan on the wave's summons: linear harm, harm by strikes. Replays each plan with re-planning at each kill."""
import sqlite3,json,math,bisect,collections as C,statistics as S,itertools,sys
REACT=1.0;RUN=7.0;LONG=30.0
def harm(b,t,mode):
    if mode=='lin': return b['burn']*t
    per,nx=2.5,b['next']; tot=0; W=(.8,.9,1,1.1,1.2)
    for w in W:
        u=t*w; tot+=0 if u<nx else 1+math.floor((u-nx)/per)
    return b['burn']*per*tot/len(W)
def dead(B,H,on):
    n=len(B); D=[None]*n; free=[0]*len(H); at=list(on)
    for b in range(n):
        st=sorted((max(0,h['walk'][b])+(0 if h['on']==b else REACT),h['rate']) for k,h in enumerate(H) if on[k]==b)
        if not st: continue
        left,ps,s=B[b]['hp'],0,0
        for a,r in st:
            if left<=ps*(a-s): break
            left-=ps*(a-s); s=a; ps+=r
        D[b]=min(LONG,s+left/ps)
        for k in range(len(H)):
            if on[k]==b: free[k]=D[b]
    while None in D:
        best=None
        for b in range(n):
            if D[b] is not None: continue
            sec=LONG; hand=None
            for k,h in enumerate(H):
                if at[k]<0 or h['walk'][b]<0: continue
                w=math.hypot(B[b]['x']-B[at[k]]['x'],B[b]['y']-B[at[k]]['y'])/RUN
                d=free[k]+w+REACT+B[b]['hp']/h['rate']
                if d<sec: sec,hand=d,k
            if best is None or sec<best[0]: best=(sec,b,hand)
        D[best[1]]=best[0]
        if best[2] is not None: free[best[2]]=best[0]; at[best[2]]=best[1]
    return D,free
def cost(B,H,on,mode):
    D,free=dead(B,H,on); c=sum(harm(b,t,mode) for b,t in zip(B,D))
    for k,h in enumerate(H):
        if on[k]>=0: c+=h['loss']*(free[k]+max(0,h['walk'][on[k]]))
    return c
def share(B,H,mode,exact=False):
    if exact:
        opts=[[h['on']] if h['on']>=0 else [-1]+[b for b in range(len(B)) if h['walk'][b]>=0] for h in H]
        return min((cost(B,H,o,mode),o) for o in itertools.product(*opts))[1]
    on=[h['on'] for h in H]; c=cost(B,H,on,mode)
    for _ in range(len(H)*(len(B)+1)):
        best=None
        for k in range(len(H)):
            if H[k]['on']>=0: continue
            o=on[k]
            for b in range(-1,len(B)):
                if b==o or (b>=0 and H[k]['walk'][b]<0): continue
                on[k]=b; q=cost(B,H,on,mode)
                if q<c-1e-6 and (best is None or q<best[0]): best=(q,k,b)
            on[k]=o
        if not best: break
        c,k,b=best; on[k]=b
    return on
def play(B0,M,mode,exact,speed=8.0,react=1.0,dt=.1):
    B=[dict(b,left=b['hp'],i=i) for i,b in enumerate(B0)]; pos=[list(m['p']) for m in M]; on=[-1]*len(M); ready=[0]*len(M); life={}; t=0; nplan=0
    while B and t<40:
        if t>=nplan-1e-9:
            H=[dict(rate=m['rate'],loss=.3*m['rate']/sum(q['rate'] for q in M),on=next((j for j,b in enumerate(B) if b['i']==on[k] and hit[k]),-1) if t>0 else -1,walk=[max(0,math.hypot(pos[k][0]-b['x'],pos[k][1]-b['y'])-m['reach'])/RUN for b in B]) for k,m in enumerate(M)]
            BB=[dict(b,hp=b['left'],next=(2.5-t%2.5) or 2.5) for b in B]
            r=share(BB,H,mode,exact)
            for k,j in enumerate(r):
                new=B[j]['i'] if j>=0 else -1
                if new!=on[k]: on[k]=new; ready[k]=t+(react if t>0 or True else 0)*.6
            nplan=t+.5
        hit=[False]*len(M)
        for k,m in enumerate(M):
            b=next((b for b in B if b['i']==on[k]),None)
            if not b or t<ready[k]: continue
            d=math.hypot(pos[k][0]-b['x'],pos[k][1]-b['y'])
            if d>m['reach']:
                s=min(speed*dt,d-m['reach']+.01); pos[k][0]+=(b['x']-pos[k][0])/d*s; pos[k][1]+=(b['y']-pos[k][1])/d*s
            else: b['left']-=m['rate']*dt; hit[k]=True
        t+=dt
        for b in list(B):
            if b['left']<=0: life[b['i']]=t; B.remove(b)
    return sorted(life.values())+[40]*len(B)
RATE={71:115e3,261:110e3,263:100e3,262:130e3,104:62e3,250:75e3,65:35e3}
d=sqlite3.connect('file:rk.sqlite?mode=ro',uri=True)
res=C.defaultdict(list)
for k,i,s0,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=(select max(run_id) from keystone_run)').fetchall():
    mem=d.execute('select guid,spec,role from keystone_member where keystone_run=?',(k,)).fetchall()
    V=sorted(d.execute('select min(t),x,y from creature_sample c join unit u on u.id=c.unit where u.entry=272074 and instance_id=? group by unit',(i,)).fetchall())
    j=0
    while j<len(V):
        w=[v for v in V if 0<=v[0]-V[j][0]<4000]; j+=len(w)
        if len(w)<3: continue
        P={}
        for g,s,r in mem:
            q=d.execute('select x,y,hp from member_sample where guid=? and t<=? order by t desc limit 1',(g,w[0][0])).fetchone()
            if q and q[2]>0: P[g]=(q[0]/100,q[1]/100,s,r)
        if sum(p[3]=='dps' for p in P.values())<3: continue
        B=[dict(x=x/100,y=y/100,hp=408e3,burn=10.0,next=2.5) for _,x,y in w]
        def M(extra): return [dict(p=[x,y],rate=RATE[s],reach=35 if s==262 else 5) for x,y,s,r in P.values() if r=='dps' or r in extra]
        for name,mode,ex,e in (('lin','lin',0,()),('ticks','tick',0,()),('ticks exact','tick',1,()),('lin+tank','lin',0,('tank',)),('ticks+tank','tick',0,('tank',)),('ticks+tank+healer','tick',0,('tank','healer'))):
            L=play(B,M(e),mode,ex); res[rt[:5],name].append(L)
        MM=M(()); 
        for m in MM: m['rate']*=1.5
        res[rt[:5],'ticks rate*1.5'].append(play(B,MM,'tick',0))
for (r,n),L in sorted(res.items()):
    st=[sum(math.floor(x/2.5) for x in l) for l in L]
    print(r,'%-18s'%n,len(L),'life by rank',[round(S.median(l[z] for l in L),1) for z in range(3)],'median',round(S.median(x for l in L for x in l),1),'strikes a summon %.1f'%S.mean(st),'worst',max(st),'alive at 5 s %.1f'%S.mean(sum(x>=5 for x in l) for l in L))
