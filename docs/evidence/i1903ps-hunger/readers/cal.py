import sqlite3,json,math,subprocess,sys,ast
P565=[(4166.99,-5071.39,5.261),(4162.13,-5090.81,0),(4161.43,-5116.5,0),(4167.58,-5133.18,0),(4194.32,-5151.53,5.274),(4167.58,-5133.18,0),(4161.43,-5116.5,0),(4162.13,-5090.81,0)]
P504=[(4316.55,-5015.4,5.482),(4308.75,-5053.17,0),(4300.12,-5078,0),(4300.33,-5094.36,0),(4296.27,-5114.47,0),(4299.5,-5130.6,5.017),(4296.27,-5114.47,0),(4300.33,-5094.36,0),(4300.12,-5078,0),(4308.75,-5053.17,0)]
def at(N,leave,T,v=2.5):
    seg=[(a,b,math.dist(a[:2],b[:2])/v,b[2]) for a,b in zip(N,N[1:]+N[:1])]; tot=sum(s[2]+s[3] for s in seg); t=(T-leave)%tot
    for a,b,dt,p in seg:
        if t<dt: f=t/dt; return a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1])
        t-=dt
        if t<p: return b[:2]
        t-=p
    return N[0][:2]
SP={}
o=subprocess.run(['/home/accoleon/wowmidnight/tools/observe/observe','i1903ps','db','--database','world','SELECT guid,position_x,position_y,MovementType FROM creature WHERE map=2825'],capture_output=True,text=True,cwd='/home/accoleon/wowmidnight').stdout
for l in o.splitlines():
    f=l.split()
    if len(f)==4 and f[0].isdigit(): SP[int(f[0])]=(float(f[1]),float(f[2]),int(f[3]))
def chance(W,lead,T,pats,w,paces=(8,6,4),walk=16.5,stand=24.5):
    L=[0]
    for a,b in zip(W,W[1:]): L.append(L[-1]+math.dist(a,b))
    def al(y):
        for i in range(len(W)-1):
            if y<=L[i+1]: f=(y-L[i])/max(1e-6,L[i+1]-L[i]); return W[i][0]+f*(W[i+1][0]-W[i][0]),W[i][1]+f*(W[i+1][1]-W[i][1])
        return W[-1]
    best=0
    for N,lv in pats:
        n=0
        for p in paces:
            hit=False
            for s in range(0,int(max(L[lead]/p+60,L[-1]/p))+1):
                q=at(N,lv,T+w+s); h=s*p
                if (h>=L[-1] and math.dist(q,W[-1])<=stand) or any(0<=h-45*k/4<=L[-1] and math.dist(q,al(h-45*k/4))<=walk for k in range(5)): hit=True;break
            n+=hit
        best=max(best,n/len(paces))
    return best
rows=[];r=None
for db in('os','ov','ox','oy','pd','pg'):
    d=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    for k,rn,i,st,route in d.execute('select id,run_id,instance_id,started_ms,route from keystone_run where run_id=(select max(run_id) from keystone_run)').fetchall():
        tank=d.execute('select guid from keystone_member where keystone_run=? and spec in(104,250,268)',(k,)).fetchone()[0]
        for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='walk_plan' and payload like '%planned%' and t<? order by t",(rn,i,st+300000)).fetchall():
            T=(t-st)/1000; j=json.loads(p)
            if not j.get('gather'): continue
            heads=[int(x.split('+')[0]) for x in j['order'].split(',') if x]
            pos=[SP[h][:2] for h in heads if h in SP]
            tp=d.execute('select x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(rn,tank,t)).fetchone()
            if not pos or not tp: continue
            fight=next((SP[h][:2] for h in reversed(heads) if h in SP and SP[h][2]!=2),pos[-1])
            W=[tp]+pos+[fight]
            eng=lambda s:d.execute("select min(t) from event_row where run_id=? and instance_id=? and feature='pull' and type='engaged' and payload like ? and t between ? and ?",(rn,i,f'%"spawn_id":{s},%',t,t+70000)).fetchone()[0]
            pats=[];jn=[]
            for s,N,lv in((11000504,P504,10.5),(11000565,P565,98.7)):
                if s in heads or d.execute("select 1 from event_row where run_id=? and instance_id=? and feature='pull' and type in('engaged','kill') and payload like ? and t<? limit 1",(rn,i,f'%"spawn_id":{s},%',t)).fetchone(): continue
                pats.append((N,lv)); e=eng(s); jn+= [(s,round((e-t)/1000))] if e else []
            if not pats: continue
            C=[chance(W,1,T,pats,w) for w in range(0,46,3)]
            rows.append((route[-8:],db,k,round(T),'n%d'%j['pull_n'],round(C[0],2),'JOIN' if jn else '-',jn,min((round(w*3+75*c),w*3,round(c,2)) for w,c in enumerate(C)),len(pos)))
for x in sorted(rows,key=lambda x:(x[0],x[4],x[3])): print(*x)
