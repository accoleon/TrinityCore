import sqlite3,json,collections as C,statistics as S,random
R={}
for n,db in(('om','/home/accoleon/.claude-personal/jobs/dfafac33/tmp/om.sqlite'),('oq','/tmp/oq/db/oq.sqlite')):
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; A=[];B=[];Q=[]
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        M={s:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}; tk,h=M[268],M[65]
        ex=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,tk,st,st+130000)).fetchone()[0]; end=min(ex or st+115000,st+115000)
        X=d.execute('select t,source from damage_taken where run_id=? and guid=? and (spell is null or spell=0) and t between ? and ? order by t',(run,tk,st+40000,end)).fetchall()
        n2=[len({s for t,s in X if a<=t<a+2300}) for a in range(st+40000,end-2300,1000)]
        A.append(S.mean(n2)); B.append(1000*len(X)/(end-st-40000)); Q.append(B[-1]/A[-1])
        if n=='oq' and inst in(3,5):
            print('key',inst,'healer rows, s before the death')
            for t,f,ty,p in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? order by t",(run,h,ex-7000,ex+100)): print('  ',round((t-ex)/1000,2),f,ty,p[:230])
            print('  samples',[(round((t-ex)/1000,1),round(100*a/b),fl,sp) for t,a,b,fl,sp in d.execute('select t,hp,max_hp,flags,spell from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,h,ex-8000,ex))][::2])
    R[n]=B; print(n,'attackers mean %.1f, swings/s mean %.2f, swings a second per attacker %.3f'%(S.mean(A),S.mean(B),S.mean(Q)))
a,b=R['om'],R['oq']; o=S.median(b)-S.median(a); z=a+b; random.seed(1); c=0
for _ in range(20000): random.shuffle(z); c+=abs(S.median(z[10:])-S.median(z[:10]))>=abs(o)
print('permutation p of the median difference',c/20000)
