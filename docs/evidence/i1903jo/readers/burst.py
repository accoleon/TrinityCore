"""burst.py PKL..: the first big area cooldowns of the stand: second, creatures in the pack row within 8 yd (centre) of the caster at the cast and 3 s later, creatures of the fight, targets hit and damage in the next 8 s by the whole member"""
import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
W={'Feral':[(102543,'Incarnation'),(1243807,'Frenzy')],'Arms':[(107574,'Avatar'),(446035,'Bladestorm')],'Outlaw':[(13750,'Adrenaline'),(51690,'Killing Spree')]}
for f in sys.argv[1:]:
    D=pickle.load(open(f,'rb')); D={'ref':D} if 'done' in D else D
    for n,P in D.items():
        o=[]
        dp=pos(P); pk=[(t,[(float(u[1]),float(u[2])) for u in U],d) for t,d,U in P.get('pack',[])]
        def cnt(m,t):
            p=near(dp[m],t); q=min(pk,key=lambda z:abs(z[0]-t)) if pk else None
            if not p or not q or abs(q[0]-t)>1.5: return '-'
            return f"{sum(((a-p[1])**2+(b-p[2])**2)**.5<=9 for a,b in q[1])}/{len(q[1])}"
        for m,L in W.items():
            for s,nm in L:
                ids={s} if n!='ref' else {i for i,v in P['abil'].items() if v and nm.split()[0] in str(v)}
                t=next((x[0] for x in sorted(P['casts']) if x[1]==m and x[2] in ids and x[0]>-6),None)
                if t is None: o.append(f'{nm[:6]} -'); continue
                h=[x for x in P['done'] if x[1]==m and t<=x[0]<t+8]
                o.append(f"{nm[:6]} {t:4.1f} {cnt(m,t)} {cnt(m,t+3)} hit {len({x[5] for x in h if t<=x[0]<t+3})} {sum(x[3] for x in h)/1e6:.0f}M")
        print(n,' | '.join(o),'| 0-20',{m:round(sum(x[3] for x in P['done'] if x[1]==m and 0<=x[0]<20)/1e6) for m in W})
