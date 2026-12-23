"""early.py: a long stand (puller away from its wait point) ended at its 8 s bound: the projected chance (the tree's BotGatherProjection.h) of the creatures fought then + the next route pull, each second, against the second and the chance at which that pull came.
Set qr. Health left of a creature = the damage it still took after that second."""
from gproj import *
import bisect
R20=ROUTE['blood']; CASES=[]
for P in Q:
    s=P['s']; lv=P['lv']; ser,ent,dead=F['DM'][s]; EN={g:(sp,e,t) for (k,g),(sp,e,t) in F['SP'].items() if k==s}
    ch=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='chain']
    for i,(t,d) in enumerate(ch):
        if d.get('result')!='stand': continue
        e=next(((u,q) for u,q in ch[i:] if q.get('result') in('collapsed','collapse_bound','begin')),None)
        if not e or e[1]['result']=='begin' or not 9<e[0]-t<31: continue
        def living(u):
            o=[]
            for g,(sp,en,t0) in EN.items():
                if en in(241812,244100,246404) or t0>u or u-t0>200: continue
                l=sum(a for x,a in ser.get(g,[]) if x>u); 
                if g not in dead: l=max(0,hp(en,lv)-sum(a for x,a in ser.get(g,[]) if x<=u)) if ser.get(g) and ser[g][-1][0]>u else 0
                if l>0: o.append((en,l))
            return o
        begun={r:min([EN[g][2] for g in EN if EN[g][0] in R20[r]] or [9e9]) for r in R20}
        nx=[r for r in sorted(R20) if begun[r]>t+3 and any(x in ENT for x in R20[r])]
        nx=[r for r in nx if begun[r]<9e9 and begun[r]-t<200][:1]
        if not nx: print(s,lv,round(t),'no next route pull'); continue
        r=nx[0]; rowd=row(s,t); mem=lambda u:[T(lv,en,0,1.,l,0) for en,l in living(u)]
        N=[T(lv,ENT[x],4.,0.,None,1) for x in R20[r] if x in ENT]
        f=lambda u: project(L,s,rowd,mem(u)+N,4.)['x']
        act=begun[r]
        print(s,lv,f'stand {t:.0f}, ended +{e[0]-t:.0f} s, pull {r} came +{act-t:.0f} s with {len(living(act-3))} living, chance then {f(act-3):.2f} | asked at +n s: living/chance', ' '.join(f'{n}:{len(living(t+n))}/{f(t+n):.2f}' for n in(8,11,14,17,20,25,30) if t+n<act), '| alone',round(project(L,s,rowd,N,4.)['x'],2))
