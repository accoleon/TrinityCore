import sys; sys.path.insert(0,'/tmp/fs'); import sim,pickle,collections,ev
from concurrent.futures import ProcessPoolExecutor
class GS(sim.Sim):
    def w(S,m,ms):
        """urgency of a member: how near its projected health is to nothing"""
        p=S.hpp(m)-S.lossp(m,ms); a=S.opt['a']; return 1+a*max(0,(60-p)/60)**1.0*(1 if p>0 else 1.3)
    def val(S,m,amt,ct):
        L=ct*1000+S.opt.get('look',1500); miss=S.max[m]-S.hp[m]+S.lossp(m,L)*S.max[m]/100*S.opt.get('pre',.7); return min(amt*1.49,miss)*S.w(m,L)
    def choose(S):
        r=super().choose()
        if r is None: return None
        # rows above the fillers keep their place: cooldowns, dispels, totems
        if r[0] not in(61295,73685,1064,8004,188443,188196,470411,51505): return r
        U=[m for m in S.role if S.up(m)]; c=[]
        k=1.25 if S.aura(73685) else 1.; tw=.8 if S.auras.get('tw',0)>0 else 1.; ul=.7 if S.aura(73685) else 1.; ns=S.aura(378081); f=0 if ns else tw*ul
        for m in U:
            if S.ready(61295): c.append((S.val(m,(57+62*S.mast(m))*1e3*k+(25e3 if S.hots.get(m,0)<S.now else 0),0)/1.22+S.opt.get('rt',0),61295,m))
            if S.ready(73685) and not S.aura(73685): c.append((S.val(m,(112+60*S.mast(m))*1e3+40e3,0)/1.22,73685,m))
            t=max(1.22,1.66*f); c.append((S.val(m,(155+110*S.mast(m))*1e3*k*1.12,1.66*f)/t,8004,m))
            v=sorted((x for x in U if x!=m),key=S.hpp)[:4]; L=[m]+v
            c.append((sum(S.val(x,(56+45*S.mast(x))*(1,.95,.9,.85,.8)[i]*1e3*k,1.66*f) for i,x in enumerate(L))/t,1064,m))
        b=max(c); 
        if b[0]<S.opt.get('min',30e3): return r if r[0] in(188443,188196,470411,51505) else (188443,S.t)
        return b[1],b[2]
def one(a):
    f,load,seed,opt=a; R=sim.Rows(f); out=[]
    for i,end,L,b in ev.W:
        fac=load*1e3/L
        if not .33<=fac<=3: continue
        s=GS(ev.dense(i,end,L,load,seed*1000+i),R,factor=1.,seed=seed*1000+i,opt=opt).run(end); first=min(s.dead.items(),key=lambda x:x[1])[0] if s.dead else None
        out.append((s.eff,s.raw,end,ev.G[i]['role'].get(first),s.low[2]+s.low[3],s.cnt[188443]))
    return a,out
if __name__=='__main__':
    V=[dict(a=a,look=l,pre=p) for a in(1,4) for l in(1500,2500) for p in(.7,1.)]; J=[('/tmp/fs/264_base.dsl',l,s,o) for o in V for l in(300,400) for s in range(6)]; D=collections.defaultdict(list)
    with ProcessPoolExecutor(20) as ex:
        for a,o in ex.map(one,J): D[str(a[3]),a[1]]+=o
    for k,x in D.items():
        d=collections.Counter(r[3] for r in x); T=sum(r[2] for r in x); print(k,f"eff {sum(r[0] for r in x)/T/1e3:.0f} raw {sum(r[1] for r in x)/T/1e3:.0f} died t{100*d['t']/len(x):.0f} h{100*d['h']/len(x):.0f} d{100*d['d']/len(x):.0f}% low {100*sum(r[4] for r in x)/T:.1f}% CL/min {60*sum(r[5] for r in x)/T:.1f}")
