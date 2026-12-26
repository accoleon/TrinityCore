#!/usr/bin/env python3
"""At each summon of three Volatile Totems: how many dealers the first orders give each, and each dealer's yards to all three. FILE"""
import sqlite3,json,math,bisect,sys,collections as C
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
role={g:(n,r,s) for g,n,r,s in d.execute('select guid,name,role,spec from keystone_member')}; by={v[0]:g for g,v in role.items()}; st=dict(d.execute('select instance_id,started_ms from keystone_run'))
M=C.defaultdict(list)
for i,g,t,x,y,h in d.execute('select instance_id,guid,t,x,y,hp from member_sample order by t'): M[i,g].append((t,x/100,y/100,h))
T=C.defaultdict(list)
for i,l,t,x,y in d.execute('select c.instance_id,u.low,min(c.t),c.x,c.y from creature_sample c join unit u on u.id=c.unit where u.entry=272074 group by 1,2'): T[i].append((t,l,x/100,y/100))
O=C.defaultdict(list)
for i,t,p in d.execute("select instance_id,t,payload from event_row where feature='controller' and type='order' and payload like '%\"state\":\"issued\"%' and payload like '%272074%' order by t"):
    j=json.loads(p); O[i].append((t,j['bot'],j['target_guid']))
N=C.Counter(); lat=[]
for i in sorted(T):
    L=sorted(T[i]); k=0
    while k<len(L):
        w=[z for z in L if 0<=z[0]-L[k][0]<4000]; k+=len(w); t0=w[0][0]; f={}
        for t,b,g in O[i]:
            if t0-600<=t<=t0+1500 and b not in f: f[b]=(g,t-t0)
        on=C.Counter(g for g,_ in f.values()); N[tuple(sorted((on.get(z[1],0) for z in w),reverse=True))]+=1; lat+=[x for _,x in f.values()]
        print(i,'at %.0f'%((t0-st[i])/1e3),'dealers on each',[on.get(z[1],0) for z in w])
        for b,(g,x) in f.items():
            q=M[i,by[b]]; p=q[min(bisect.bisect(q,(t0,)),len(q)-1)]; print('    ',b,role[by[b]][2],'after %d ms'%x,'to',[z[1] for z in w].index(g) if g in [z[1] for z in w] else g,'yards',[round(math.hypot(p[1]-z[2],p[2]-z[3])) for z in w])
print('first sharing of the dealers over three totems',N,'order after summon ms median',sorted(lat)[len(lat)//2] if lat else None)
