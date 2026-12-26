# each Volatile Totem of the wave: life, ticks, how far from Nanea and from the nearest dealer, who struck it, members alive at its summon
import sqlite3,collections as C,math,bisect,sys
from log import q
d=sqlite3.connect('arch/qe.sqlite'); d.text_factory=lambda b:b.decode('utf8','replace'); ent=dict(d.execute('select id,entry from unit')); V=[u for u,e in ent.items() if e==272074]; ph=','.join(map(str,V))
spec={g:(s,r) for g,s,r in d.execute('select guid,spec,role from keystone_member')}; st=dict(d.execute('select instance_id,started_ms from keystone_run'))
S={(i,u):(t,x,y) for i,u,t,x,y in d.execute(f'select instance_id,unit,min(t),x,y from creature_sample where unit in ({ph}) group by 1,2')}
D=C.defaultdict(list)
for i,u,t,g,a in d.execute(f'select instance_id,target,t,guid,amount from damage_done where target in ({ph}) and amount>0 order by t'): D[i,u].append((t,g,a))
H=C.defaultdict(list)
for i,u,t in d.execute('select instance_id,source,t from damage_taken where spell=1309931'): H[i,u].append(t)
M=C.defaultdict(list)
for i,g,t,x,y,hp in d.execute('select instance_id,guid,t,x,y,hp from member_sample order by t'): M[i,g].append((t,x,y,hp))
def at(k,t):
    L=M[k]; j=bisect.bisect(L,(t,)); return L[min(j,len(L)-1)] if L else None
for (i,u),(t0,x,y) in sorted(S.items(),key=lambda z:(z[0][0],z[1][0])):
    s=(t0-st[i])/1000
    if s>262: continue
    f=min(H.get((i,u),[1e18])); t0=min(t0,f-2500) if f<1e18 else t0
    v=D.get((i,u),[]); near=sorted((round(math.hypot(p[1]-x,p[2]-y)/100),spec[g][1][0]+str(spec[g][0])) for (ii,g) in list(M) if ii==i and (p:=at((i,g),t0)) and p[3]>0)
    by=C.Counter()
    for t,g,a in v: by[spec.get(g,('?',))[0]]+=a
    print(i,'%.0f'%s,'first own hit',round((v[0][0]-t0)/1e3,1) if v else None,'last',round((v[-1][0]-t0)/1e3,1) if v else None,'ticks',len({round(z/200) for z in H.get((i,u),[])}),'members alive at yd',near,'by',{k:round(z/1e3) for k,z in by.most_common(3)})
