import sqlite3,collections as C,statistics as S
import sys
for a,b in((50,60),(60,70),(70,80),(80,90)):
  for dbs in(('oq','or'),('pc',),('pj',)):
    n=C.Counter();D=[];P=[];bh=0;cn=0;low=C.Counter();exp=0
    for db in dbs:
        d=sqlite3.connect(db+'.sqlite')
        for ki,inst,st,ru in d.execute("select id,instance_id,started_ms,run_id from keystone_run where route='log-24460440'").fetchall():
            g=d.execute('select guid from keystone_member where keystone_run=? and spec=268',(ki,)).fetchone()[0]
            for o,orig,dg,pr,f,c in d.execute("select outcome,original,dodge_pct,parry_pct,front,cast_no_defense from damage_taken where run_id=? and guid=? and spell=0 and t between ? and ?",(ru,g,st+a*1000,st+b*1000)):
                n[o]+=1; D.append((dg or 0)/1e3);P.append((pr or 0)/1e3); bh+=f==0; cn+=c or 0; L=(orig or 0)>0; low['z' if not dg else 'd',L]+=1
                exp+=1-((dg or 0)+(pr or 0)*(f or 0))/1e5
    N=sum(n.values()); print(a,b,dbs,N,{k:round(v/N,3) for k,v in n.most_common()},'dodge',round(S.mean(D),1),'parry',round(S.mean(P),1),'behind',round(bh/N,3),'cast',cn,'exp landed',round(exp/N,2),dict(low))
