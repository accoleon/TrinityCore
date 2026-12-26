# offline: when the window opens under a rule, with the share of the pack within R yd of the tank then, 1.5 s and 5 s later. rules read the 1 s creature samples
import sqlite3,json,math,sys,statistics as S,collections as C
SPN=(268,250,66,73,104,581)
def load(db,routes=None):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; K=[]
    N={i:(e,n) for i,e,n in d.execute('select id,entry,name from unit')}
    for ki,inst,st,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by 2',(run,)).fetchall():
        if routes and rt not in routes: continue
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); tank=next(g for g,s in M.items() if s in SPN)
        W=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t>=? order by t",(run,inst,st))]
        stood=next((t for t,j in W if j['result']=='stood'),None)
        if not stood: continue
        op=next((t for t,j in W if j['result']=='opened' and t>=stood),None)
        T=d.execute('select t,x/100.0,y/100.0 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tank,stood-3000,stood+26000)).fetchall()
        U={}
        for u,b,e in d.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?',(run,inst,st,stood+20000)).fetchall():
            U.setdefault(u,[N[u][1],b,e or 1<<60,[]])[3].extend(d.execute('select t,x/100.0,y/100.0 from creature_sample where instance_id=? and unit=? and t between ? and ? order by t',(inst,u,stood-6000,stood+26000)).fetchall())
        K.append((rt,inst,stood,op,T,U))
    return K
def at(v,t):
    a=None
    for i,s in enumerate(v):
        if s[0]<=t: a=i
        else: break
    if a is None: return None
    s=v[a]
    if a+1<len(v) and v[a+1][0]-s[0]<3000:
        n=v[a+1]; f=(t-s[0])/(n[0]-s[0]); return s[1]+f*(n[1]-s[1]),s[2]+f*(n[2]-s[2])
    return s[1:]
def state(k,t,R=8):
    rt,inst,stood,op,T,U=k; p=at(T,t); o=[]
    for u,(n,b,e,v) in U.items():
        if not(b<=t<e): continue
        q=at(v,t)
        if not q: o.append((n,99,0,0)); continue
        q0=at(v,t-1000) or q; p0=at(T,t-1000) or p
        dd=math.dist(q,p); o.append((n,dd,math.dist(q,q0),math.dist(q0,p0)-dd))
    return o
if __name__=='__main__':
    RU={
     'now':lambda o,s:(sum(x[1]<=8 for x in o)>=(.6 if s>=4 else .8)*len(o)),
     '0.8':lambda o,s:(sum(x[1]<=8 for x in o)>=.8*len(o)),
     '0.8 at 10 yd':lambda o,s:(sum(x[1]<=10 for x in o)>=.8*len(o)),
     'no stander':lambda o,s:(sum(x[1]<=8 for x in o)>=.8*sum(x[1]<=8 or x[2]>=1 for x in o) and sum(x[1]<=8 for x in o)>=.5*len(o)),
     'in 1.5s':lambda o,s:(sum(x[1]<=8 or (x[2]>=2 and (x[1]-8)/max(x[2],1)<=1.5) for x in o)>=.8*len(o)),
     'in 1.5s, no stander':lambda o,s:(sum(x[1]<=8 or (x[2]>=2 and (x[1]-8)/max(x[2],1)<=1.5) for x in o)>=.8*sum(x[1]<=8 or x[2]>=1 for x in o) and sum(x[1]<=8 for x in o)>=.5*len(o)),
     'of 5 s':lambda o,s:(sum(x[1]<=8 for x in o)>=.85*sum(x[1]<=8 or (x[2]>=1 and (x[1]-8)/max(x[2],1)<=5) for x in o) and sum(x[1]<=8 for x in o)>=.6*len(o)),
    }
    for db in sys.argv[1:]:
        K=load(db,{'log-24460440'}); print('##',db)
        for name,f in RU.items():
            D=[];A=[];B=[];CX=[]
            for k in K:
                for h in range(0,60):
                    s=h/2; o=state(k,k[2]+int(s*1000))
                    if o and f(o,s): break
                sh=lambda t:(lambda o:sum(x[1]<=10 for x in o)/max(1,len(o)))(state(k,k[2]+int(t*1000)))
                D.append(s);A.append(sh(s));B.append(sh(s+1.5));CX.append(sh(s+5))
            print(f'{name:22s} open +{S.median(D):4.1f} {sorted(D)} share {S.median(A):.2f} +1.5 s {S.median(B):.2f} min {min(B):.2f} +5 s {S.median(CX):.2f}')
