"""How far creatures that fight the party walk or stand from the tank to second 420: seconds per key beyond 40, 60, 80 yd, by creature, with the damage
over time on them (strikes of the worn procs centred farther than 40 yd from their caster)."""
import sqlite3,sys,math,collections as C,bisect
for a in sys.argv[1:]:
    n,p=a.split('=');c=sqlite3.connect(f'file:{p}?mode=ro',uri=True);R=c.execute('select max(run_id) from keystone_run').fetchone()[0]
    U={x:nm for x,nm in c.execute('select id,name from unit')};S=C.Counter();B=C.Counter();K=0;W=C.Counter()
    for k,i,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route!="log-23351536"',(R,)).fetchall():
        K+=1;tk=c.execute("select guid from keystone_member where keystone_run=? and role='tank'",(k,)).fetchone()
        if not tk: continue
        T=c.execute('select t,x/100.,y/100. from member_sample where run_id=? and guid=? and t between ? and ? order by t',(R,tk[0],st,st+420000)).fetchall(); ts=[q[0] for q in T]
        F=C.defaultdict(list)
        for u,b,e in c.execute('select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?',(R,i,st+420000)): F[u].append((b,e or b+60000))
        for t,u,x,y in c.execute('select t,unit,x/100.,y/100. from creature_sample where run_id=? and instance_id=? and t between ? and ?',(R,i,st,st+420000)):
            if u in F and any(b<=t<=e for b,e in F[u]):
                j=min(bisect.bisect_left(ts,t),len(ts)-1); d=math.dist((x,y),T[j][1:]); W[u]+=1
                for l in (30,40,60,80):
                    if d>l: S[l]+=1
                if d>40: B[U[u]]+=1
    tot=sum(W.values()); print(n,'keys',K,'samples a key',round(tot/K),{l:round(100*S[l]/tot,1) for l in (30,40,60,80)},'%',[(x[:18],round(v/K,1)) for x,v in B.most_common(5)])
