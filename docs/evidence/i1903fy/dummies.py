"""dummies.py DB RUN: Tuflashor (Feral) at Cleave Training Dummies: casts a minute, Rip ticks and the share of the creatures a Primal Wrath hit whose Rip ticks within 2.5 s"""
import sys
import sqlite3,json
from collections import defaultdict,Counter
c=sqlite3.connect(sys.argv[1]); r=int(sys.argv[2])
g=c.execute("select guid from bot where name='Tuflashor'").fetchone()[0]
d=[(t/1000,json.loads(p)) for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done' order by t",(r,g))]
F=[[]]
for x in d:
    if F[-1] and x[0]-F[-1][-1][0]>5: F.append([])
    F[-1].append(x)
for f in F:
    if not f: continue
    T=f[-1][0]-f[0][0]
    if T<5: continue
    C=Counter(); H=Counter(); last={}
    pw=[]; rip=defaultdict(list); pt=defaultdict(set)
    for t,p in f:
        s=p.get('spell') or 0; H[s]+=1
        if s in(285381,22568,441591) and t-last.get(s,-9)>.6: C[s]+=1; pw+= [t] if s==285381 else []
        if s in(285381,22568,441591): last[s]=t
        if s==285381: pt[pw[-1]].add(p['target_guid'])
        if s==1079: rip[p['target_guid']].append(t)
    a=b=0
    for t,G in pt.items():
        if t>f[-1][0]-2.5: continue
        a+=len(G); b+=sum(any(t<y<=t+2.5 for y in rip[k]) for k in G)
    print('fight',round(T),'s','k/s',round(sum(p['amount'] for _,p in f)/T/1e3),'casts/min PW,Bite,Ravage',[round(C[s]*60/T,1) for s in(285381,22568,441591)],'Rip ticks/min',round(H[1079]*60/T),'Rip follows PW',b,'/',a,'targets a PW',[len(x) for x in pt.values()][:12],'PW times',[round(x-f[0][0],1) for x in pw][:14])
