"""tank_soak.py WORKDIR : the tank's soak of Forceful Slam at Nalorakk: idle seconds while the order stands, melee reach of the boss, and whether a spot inside the circle in
reach exists (the circle's centre no farther from the boss than its radius and the reach together)."""
import collections as C,json,math,statistics as S,sys
from table import O,idle
A=C.defaultdict(list)
for x in O:
    if x['boss']!='Nalorakk' or x['spec'] not in('Blood','Brewmaster'): continue
    g=idle(x['casts'],x['alive'])
    for i,(t,k,p,px,py) in enumerate(x['ev']):
        if k!='encounter.stand' or '"tank_soak"' not in p: continue
        d=json.loads(p); e=t+d['lands_in_ms']/1000; out=None; boss=None
        for q in reversed(x['ev'][max(0,i-400):i+1]):
            if q[1]=='knockback.started' and '1297794' in q[2] and t-q[0]<4: b=json.loads(q[2]); boss=(b['origin_x'],b['origin_y']); break
        r=[json.loads(q[2]) for q in x['ev'][i:i+600] if q[1]=='spacing.out_of_melee' and t<=q[0]<=e+3]
        A[x['spec']].append((sum(max(0,min(b,e)-max(a,t)) for a,b in g),any(q['what']=='out' for q in r),math.dist(boss,(d['slam_x'],d['slam_y'])) if boss else None,d['radius'],e-t))
for s,v in A.items():
    D=sorted(a[2] for a in v if a[2]); print(s,len(v),'soaks of',round(S.mean(a[4] for a in v),1),'s: idle s each',round(S.mean(a[0] for a in v),2),'| out of melee reach in',sum(a[1] for a in v),'| boss to the circle centre yd quartiles',[round(D[len(D)*q//4],1) for q in(1,2,3)] if D else None,'max',round(D[-1],1) if D else None,'radius',v[0][3])
