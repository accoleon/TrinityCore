import sqlite3,json,math,bisect,collections as C
d=sqlite3.connect('file:/tmp/qe/arch/qe.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
st=dict(d.execute('select instance_id,started_ms from keystone_run')); role={g:r for g,r in d.execute('select guid,role from keystone_member')}
I='(10,13,14,15,16)'
M=C.defaultdict(list)
for i,g,t,x,y,h in d.execute(f'select instance_id,guid,t,x,y,hp from member_sample where instance_id in {I} order by t'): M[i,g].append((t,x/100,y/100,h))
O=C.defaultdict(list); OP={}
for i,t,p in d.execute(f"select instance_id,t,payload from event_row where feature='controller' and type='order' and payload like '%\"kind\":\"target\"%' and instance_id in {I} order by t"):
    j=json.loads(p); k=(i,j['bot'],j['target_guid'])
    if j['state']=='issued': OP[k]=t
    elif j['state'] in ('landed','missed','refused','cancelled','expired') and k in OP: O[i].append((OP.pop(k),t,j['bot'],j['target_guid'],j['target']))
for (i,b,g),t in OP.items(): O[i].append((t,t+1500,b,g,'?'))
A=C.Counter();B=C.Counter();W=C.Counter()
for i,l,u in d.execute(f'select distinct c.instance_id,u.low,u.id from unit u join creature_sample c on c.unit=u.id where u.entry=272074 and c.instance_id in {I}').fetchall():
    S=d.execute('select t,x,y,hp from creature_sample where unit=? and instance_id=? order by t',(u,i)).fetchall(); x,y=S[0][1]/100,S[0][2]/100
    if (S[0][0]-st[i])/1000>260: continue
    for t in range(S[0][0]+1000,S[-1][0],500):
        if t>st[i]+260000: break
        tk=None; al=0; dead=0; ta=0
        for (ii,g),L in M.items():
            if ii!=i: continue
            q=L[min(bisect.bisect(L,(t,)),len(L)-1)]
            if abs(q[0]-t)>1500: continue
            r=math.hypot(q[1]-x,q[2]-y)
            if role[g]=='tank': tk=r; ta=q[3]>0
            elif role[g]=='dps' and r<60:
                if q[3]>0: al+=1
                else: dead+=1
        if tk is None or tk>=8 or not al+dead: continue
        on=[o for o in O[i] if o[0]<=t<=o[1]]; hit=any(o[3]==l for o in on)
        k=('dealers alive %d'%al if al else 'all dealers dead'); A[k]+=1; B[k]+=hit
        if al and not hit: W[i,'tank alive' if ta else 'tank DEAD',tuple(sorted({o[4] for o in on}))]+=1
print({k:(n,'%d%% ordered'%(100*B[k]/n)) for k,n in A.items()}); print(W)
