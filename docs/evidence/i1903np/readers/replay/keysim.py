"""keysim.py: the recorded keys' trash decisions played in order with the base's choice and the new one. A pack an earlier choice took is gone from the later decisions; one it left stays for the next decision and, at the end of the
hall, is a pull of its own. The fight: every creature in reach takes its even part of 70 % of the party's damage, the healthiest 30 %, from its arrival on. Gives creatures a gather, the seconds of trash fight, their share with eight or
more alive (the ones just fought beside counted), the deaths expected at the corrected projection for BOTH choices, and what those cost at 100 s each. Interruptible casts and healing of the enemies are not in it."""
import choose as X, replay as R, collections as C, math
def fight(f,U,bes):
    d=f['d']; k=R.mult(f['level'])/R.mult(24); cr=[[h,0.0] for h,e in bes]; at=0; prev=None
    for key,sp in U:
        c=X.SP[sp[0]][1:]
        if prev or bes: at+=max(0,(math.dist(prev,c) if prev else 40)-25)/8
        prev=c; cr+=[[X.hp(X.SP[s][0],k),at] for s in sp if X.SP[s][0] in R.HPN] if hasattr(R,'HPN') else [[X.hp(X.SP[s][0],k),at] for s in sp]
    draw=max(13.0,at+4); t=0; big=0
    while cr and t<400:
        live=[c for c in cr if c[1]<=t and t>=(draw if c[1]>0 or not bes else 0)]; here=sum(c[1]<=t for c in cr); big+=.5*(here>=8)
        if live:
            D=d['d1']*len(live)**d['aoe_exp']*(1+.3*d['lust']*(t<draw+40)); m=max(live,key=lambda c:c[0]); 
            for c in live: c[0]-=D*.7/len(live)*.5
            m[0]-=D*.3*.5; cr=[c for c in cr if c[0]>0]
        t+=.5
    return t,big
def play(L,new):
    gone=set(); out=C.Counter(); left=[]; N=[]
    for f in L:
        s=X.setup(f)
        if not s: continue
        U,T,bes,j=s; U=[(k,[x for x in sp if x not in gone]) for k,sp in U]; U=[u for u in U if u[1]]
        if not U: continue
        g=dict(f); keep=X.units; X.units=lambda _:(U,{u[0] for u in U} & T or {U[0][0]})
        try:
            S,q,fail,forced=X.choose(g,new); X.units=lambda _:(U,{u[0] for u in S}); pr=X.chance(g,S,bes,j,True)[0]
        finally: X.units=keep
        if not S: continue
        for u in S: gone.update(u[1])
        n=sum(len(u[1]) for u in S); t,b=fight(f,S,bes); out['s']+=t; out['big']+=b; out['n']+=n; out['g']+=1; out['dead']+=pr; N.append(n); left=[(f,u) for f,u in left if u[1][0] not in gone]+[(f,u) for u in U if u not in S]
    seen=set()
    for f,u in left:
        if u[1][0] in gone: continue
        gone.update(u[1]); t,b=fight(f,[u],[]); out['s']+=t; out['big']+=b; out['n']+=len(u[1]); out['g']+=1; out['dead']+=X.chance(f,[u],[],[],True)[0]; N.append(len(u[1]))
    return out,N
K=C.defaultdict(list)
for f in R.F:
    if f['src'] in('nb','mj') and not f['o'].get('free') and not f['boss']: K[f['src'],f['level'],f['group'][-2:]].append(f)
A=C.defaultdict(C.Counter); 
for k,L in sorted(K.items()):
    L.sort(key=lambda f:f['at']); r=[]
    for new in(False,True):
        o,N=play(L,new); r.append(o); A[k[0],k[1],new].update(o); A[k[0],k[1],new]['keys']+=1; A[k[0],k[1],new]['8']+=sum(n>=8 for n in N)
    print(*k,*('| %s: %d gathers of %.1f, fight %d s, eight or more %d %%, deaths %.2f'%(w,o['g'],o['n']/o['g'],o['s'],100*o['big']/o['s'],o['dead']) for w,o in zip(('base','new'),r)))
for (s,l,n),o in sorted(A.items()): c=o['keys']; print(s,'+%d'%l,'new ' if n else 'base','%.1f creatures a gather, %.1f gathers a key, fight %d s a key, eight or more %d %%, deaths %.2f a key, with 100 s a death %d s'%(o['n']/o['g'],o['g']/c,o['s']/c,100*o['big']/o['s'],o['dead']/c,o['s']/c+100*o['dead']/c))
