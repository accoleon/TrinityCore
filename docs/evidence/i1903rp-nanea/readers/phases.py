"""Each Volatile Totem: who is ordered, walks, strikes, by half-seconds. FILE"""
import sqlite3,json,math,bisect,sys,collections as C,statistics as S
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
runs=d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall()
ent={u:(e,n,l) for u,e,n,l in d.execute('select id,entry,name,low from unit')}
tot=[];allrows=[]
for k,i,s0,rt in runs:
    mem={g:(n,r,s) for g,n,r,s in d.execute('select guid,name,role,spec from keystone_member where keystone_run=?',(k,))}
    M=C.defaultdict(list)
    for g,t,x,y,h in d.execute('select guid,t,x,y,hp from member_sample where instance_id=? order by t',(i,)): M[g].append((t,x/100,y/100,h))
    def at(g,t):
        L=M[g]; j=min(bisect.bisect(L,(t,)),len(L)-1); return L[j]
    V={}
    for u,t,x,y,l in d.execute('select c.unit,min(c.t),c.x,c.y,max(c.t) from creature_sample c join unit u on u.id=c.unit where u.entry=272074 and c.instance_id=? group by 1',(i,)): V[u]=[t,x/100,y/100,l]
    H=C.defaultdict(list)
    for u,t,g,sp,am in d.execute('select target,t,guid,spell,amount from damage_done where instance_id=? and amount>0 order by t',(i,)): 
        if u in V: H[u].append((t,g,sp,am))
    O=C.defaultdict(list)
    for t,p in d.execute("select t,payload from event_row where instance_id=? and feature='controller' and type='order' order by t",(i,)):
        j=json.loads(p)
        if j.get('kind')=='target': O[j['bot']].append((t,j))
    cov=C.defaultdict(list)
    for t,g,p in d.execute("select t,guid,payload from event_row where type='strike_covered' and instance_id=?",(i,)):
        j=json.loads(p); cov[g].append(t)
    for u,(t0,x,y,last) in sorted(V.items(),key=lambda z:z[1][0]):
        h=H.get(u); end=h[-1][0] if h else last
        if h: t0=min(t0,h[0][0])
        cnt=C.Counter(); low=ent[u][2]
        n=0
        for t in range(int(t0),int(end),250):
            n+=1; alive=[g for g in mem if at(g,t)[3]>0]; ordered=[]
            for g in mem:
                op=None
                for tt,j in O[mem[g][0]]:
                    if tt>t: break
                    if j['state'] in('issued','accepted','fired'): op=j['target_guid']
                    elif op==j['target_guid']: op=None
                if op==low and at(g,t)[3]>0: ordered.append(g)
            st=[z for z in h or [] if t-1500<=z[0]<t+250]
            dl=[g for g in alive if mem[g][1]=='dps']
            if len(dl)<3: cnt['deadd']+=1
            if st: cnt['struck']+=1
            elif not ordered: cnt['noorder']+=1
            else: cnt['walk']+=1
        f=[z[0] for z in h] if h else []
        dps=sum(z[3] for z in h)/max(1,(end-f[0])/1e3) if h else 0
        ref=sum(1 for g in mem for tt,j in O[mem[g][0]] if j['target_guid']==low and j['state']=='refused')
        tot.append((rt,i,round((t0-s0)/1e3),(end-t0)/1e3,{a:round(c*.25,1) for a,c in cnt.items()},round(dps/1e3),ref))
        print(*tot[-1])
for sel in ('blood','log-24953478'):
    r=[z for z in tot if z[0]==sel]; print(sel,len(r),'life',round(S.median(z[3] for z in r),1),'mean',round(S.mean(z[3] for z in r),1),{a:round(S.mean(z[4].get(a,0) for z in r),2) for a in('struck','noorder','walk','deadd')},'dps after first hit k median',S.median(z[5] for z in r),'refused orders',sum(z[6] for z in r),'totems with a refusal',sum(z[6]>0 for z in r),'their life',S.median([z[3] for z in r if z[6]] or [0]),'others',S.median([z[3] for z in r if not z[6]]))
