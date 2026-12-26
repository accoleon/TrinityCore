# Tank to Volatile Totem distance (less the totem's reach), at each half second a totem is alive: does a dealer hold a target order on it?
import sqlite3,json,math,bisect,collections as C
d=sqlite3.connect('/tmp/qe/arch/qe.sqlite'); d.text_factory=lambda b:b.decode('utf8','replace')
st=dict(d.execute('select instance_id,started_ms from keystone_run')); role={(i,g):r for i,g,r in d.execute('select k.instance_id,m.guid,m.role from keystone_member m join keystone_run k on k.run_id=m.run_id')} if 0 else {g:r for g,r in d.execute('select guid,role from keystone_member')}
print('roles',set(role.values()))
M=C.defaultdict(list)
for i,g,t,x,y in d.execute('select instance_id,guid,t,x,y from member_sample where instance_id in (10,13,14,15,16) order by t'): M[i,g].append((t,x/100,y/100))
O=C.defaultdict(list); OP={}
for i,t,p in d.execute("select instance_id,t,payload from event_row where feature='controller' and type='order' and payload like '%\"kind\":\"target\"%' and instance_id in (10,13,14,15,16) order by t"):
    j=json.loads(p); k=(i,j['bot'],j['target_guid'])
    if j['state']=='issued': OP[k]=t
    elif j['state'] in ('landed','missed','refused','cancelled','expired') and k in OP: O[i,j['target_guid']].append((OP.pop(k),t))
for (i,b,g),t in OP.items(): O[i,g].append((t,t+1500))
B=C.defaultdict(lambda:[0,0])
for i,l,u in d.execute('select distinct c.instance_id,u.low,u.id from unit u join creature_sample c on c.unit=u.id where u.entry=272074 and c.instance_id in (10,13,14,15,16)').fetchall():
    S=d.execute('select t,x,y from creature_sample where unit=? and instance_id=? order by t',(u,i)).fetchall()
    if (S[0][0]-st[i])/1000>260: continue
    x,y=S[0][1]/100,S[0][2]/100
    for t in range(S[0][0]+1000,S[-1][0],500):
        if t>st[i]+260000: break
        tk=None; near=0
        for (ii,g),L in M.items():
            if ii!=i: continue
            q=L[min(bisect.bisect(L,(t,)),len(L)-1)]
            if abs(q[0]-t)>1500: continue
            r=math.hypot(q[1]-x,q[2]-y)
            if role[g]=='tank': tk=r
            elif role[g]=='dps' and r<60: near+=1
        if tk is None or tk>60 or not near: continue
        b=min(int(tk//4)*4,40); B[b][0]+=1; B[b][1]+=any(a<=t<=e for a,e in O[i,l])
print('tank yd  samples  with a dealer ordered')
for b,(n,o) in sorted(B.items()): print('%2d-%2d  %4d  %3d%%'%(b,b+4,n,100*o/n))
