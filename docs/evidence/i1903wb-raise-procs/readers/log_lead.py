"""The second gather of log 22980036: tank, patrolling Spirit of Hunger and the nearest creature the party has struck, every 2 s (server coordinates x = y_log ...)."""
from wl import *
f=ref('22980036');pl=f.players();A,ab=f.master();pos=f.positions()
T=f.by_role('tank')[0]
near=lambda k,t,tol=1.2:f.near(k,t,tol)
dn=[e for e in f.events('DamageDone','Friendlies',lo_s=60,hi_s=230,check=False) if e['type']=='damage'];tk=[e for e in f.events('DamageTaken','Friendlies',lo_s=60,hi_s=230,check=False)]
k=lambda e,w:f"{e.get(w+'ID')}.{e.get(w+'Instance',0) or 0}"
struck={}
for e in dn: struck.setdefault(k(e,'target'),f.fs(e['timestamp']))
sp=[q for q in pos if A.get(int(q.split('.')[0]),{}).get('gameID')==245855]
print('spirits',{q:(len(pos[q]),pos[q][0][:3],struck.get(q)) for q in sp})
for t in range(76,200,2):
    a=near(f'{T}.0',t);
    if not a: continue
    ours=lambda p:(round(p[2]),round(-p[1]))
    tr=[(q,near(q,t)) for q,s in struck.items() if s<=t+.5]
    tr=sorted(((round(((p[1]-a[1])**2+(p[2]-a[2])**2)**.5),A[int(q.split('.')[0])]['name'][:10],ours(p)) for q,p in tr if p),reverse=True)[:3]
    print(t,'tank',ours(a),'trail',tr)
