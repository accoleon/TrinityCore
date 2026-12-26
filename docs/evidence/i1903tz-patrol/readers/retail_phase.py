"""retail_phase.py: for each log of +19 and more that leaves the patrolling Spirit of Hunger 11000565 alone in the second gather: the time the five are within 45 yd of its walk, the least yards
of each member to the walk itself, the share of the patrol's phases at which it never comes within 16.5 yd of a member, the longest stand of the tank there, and the summons put down within 40 yd of the
walk with the nearest the patrol can be in the free phases while they stand"""
import json,sys
from retail_walk import *
L=json.load(open('retail_walk.json')); U={l['run']:l for l in json.load(open('/home/accoleon/wowmidnight-runtime/i1903tp-work/logs.json')) if 'units' in l}
N=len(TR); print('round',N/2,'s')
TANK=('Guardian','Blood','Brewmaster','Protection','Vengeance'); HEAL=('Restoration','Holy','Discipline','Mistweaver','Preservation')
for l in L:
    if 'mem' not in l or (l['level'] or 0)<19: continue
    f=[(u['first'],u['pos'][0]) for u in U.get(l['run'],{}).get('units',[]) if u['entry']==245855 and u['pos'] and u['first']<400 and pathyd(*u['pos'][0][1:])<14]
    W=[t/2 for t in range(int(LO*2),int(HI*2)) if any((p:=at([tuple(q) for q in T],t/2)) and pathyd(*p)<45 for T in l['mem'].values())] if 0 else []
    M={m:[tuple(q) for q in T] for m,T in l['mem'].items()}
    near={}; 
    for t2 in range(int(LO*2),int(HI*2)):
        t=t2/2
        for m in M:
            p=at(M[m],t)
            if p and pathyd(*p)<45: near.setdefault(t2,{})[m]=p
    if not near: print(l['run'],'never near'); continue
    tend=min([x[0] for x in f],default=HI)
    free=[]
    for ph in range(0,N,2):
        if all(math.dist(p,TR[(t2+ph)%N])>16.5 for t2,ps in near.items() if t2/2<tend for p in ps.values()): free.append(ph)
    who={m:s for m,s in l['spec'].items()}
    least={who[m]:round(min((pathyd(*ps[m]) for ps in near.values() if m in ps),default=99)) for m in M}
    tank=next(m for m in M if any(k in who[m] for k in TANK))
    # longest stand of the tank while within 45 yd
    best=(0,0);s=None
    for t2 in sorted(near):
        p=near[t2].get(tank)
        if p is None: s=None; continue
        if s and math.dist(s[1],p)<4 and t2-s[2]<=2: s=(s[0],s[1],t2)
        else: s=(t2,p,t2)
        if (s[2]-s[0])/2>best[0]: best=((s[2]-s[0])/2,s[0]/2,tuple(round(v) for v in s[1]))
    cs=[]
    for t,m,n in l['casts']:
        if t>tend: continue
        p=at(M[str(m)],t)
        if p and pathyd(*p)<40 and LO<t<HI:
            life=int(2*(18 if 'Stream' in n or 'Storm' in n else 12))
            q=[min(math.dist(p,TR[(int(t*2)+k+ph)%N]) for k in range(life)) for ph in free]
            cs.append((t,n,round(pathyd(*p)),(round(min(q)),round(max(q))) if q else None))
    ts=sorted(near); print(l['run'],l['level'],'fought at',[round(x[0]) for x in f] or 'never','| near',ts[0]/2,'-',ts[-1]/2,f'| free phases {len(free)}/{len(range(0,N,2))}','| least yd to the walk',least,'| tank stands',best,'| casts',cs[:14])
