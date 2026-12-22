"""Replay of the walk back to the stand on every recorded chain with one: the recorded stand clock, and the clock under the new rule
(within 8 yd of the stand, or a lasting ground area on the last 15 yd). Built on: p5 uf, p6 ud, c2 sb, p5 ua, p6 uf, c3 sc first gathers. Pools are those a member's hazard row named."""
from g import *
import collections as C
BUILT={('p5','uf'),('p6','ud'),('c2','sb'),('p5','ua'),('p6','uf'),('c3','sc')}
def seg(p,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1];L=dx*dx+dy*dy;t=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/L)) if L else 0
    return math.hypot(a[0]+t*dx-p[0],a[1]+t*dy-p[1])
T=C.defaultdict(C.Counter);late=[]
for r,s,p in parties():
    R=p['rows'];M=p['members'];tk=[g for g,v in M.items() if v=='Brew'][0]
    pools=[(t,d['hazard_x'],d['hazard_y'],d['radius']+1.5) for t,g,k,x,y,d in R if k=='avoid.hazard' and d.get('spell_id')==1297701 and d.get('hazard_x')]
    regs=[(t,d) for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and d.get('wait_x')]
    deaths=[(t,g) for t,g,k,x,y,d in R if k=='death.died']
    for i,(t0,d0) in enumerate(regs):
        lim=min([regs[i+1][0] if i+1<len(regs) else 1e9]+[t for t,g in deaths if g==tk and t>t0]+[t0+31])
        old=next((t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='stand' and t0<=t<=lim),None)
        S=[(t,d) for t,g,k,x,y,d in R if k=='pull.stand_pack' and t0<=t<=lim]
        w=(d0['wait_x'],d0['wait_y']);new=None;why=''
        for t,d in S:
            a=(d['tank_x'],d['tank_y']);yd=math.dist(a,w)
            if yd<=8: new,why=t,'near';break
            if yd<=15 and any(tp-6<=t<=tp+6 and seg((x,y),a,w)<=rr for tp,x,y,rr in pools): new,why=t,'ground';break
        if not S: continue
        grp='built' if (r,s) in BUILT and i==0 else 'judged'
        c=T[grp];c['chains']+=1
        c['recorded never']+=old is None;c['recorded over 6 s']+=old is not None and old-t0>6
        c['new never']+=new is None and old is None;n=min([z for z in(new,old) if z] or [None]) if (new or old) else None
        c['new over 6 s']+=n is not None and n-t0>6
        if old is None or old-t0>6: late.append((grp,r,s,i+1,'recorded',None if old is None else round(old-t0,1),'new',None if n is None else round(n-t0,1),why,'tank died +%.1f'%(lim-t0) if any(g==tk and abs(t-lim)<.01 for t,g in deaths) else ''))
for k,v in T.items(): print(k,dict(v))
for z in late: print(*z)
