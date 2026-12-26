"""kills.py CONTROL... -- NOW...: The Hoardmonger's begin and kill in key seconds, fight length, deaths (all to the cut at second 620; in his fight), medians and p values (rank sum by permutation, Fisher)"""
import sqlite3,sys,json,statistics as S,random
from math import comb
def read(ds):
    o=[]
    for d in ds:
        c=sqlite3.connect('file:%s?mode=ro'%d,uri=True); run=c.execute('select max(run_id) from keystone_run').fetchone()[0]
        for kid,inst,st in c.execute('select id,instance_id,started_ms from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
            m=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)).fetchall()); q=','.join(map(str,m))
            bd=[t for t,p in c.execute(f"select t,payload from event_row where run_id=? and guid in({q}) and feature='pull' and type='carry' and payload like '%boss_done%' and payload like '%241812%' order by t",(run,))][:1]
            hits=[t for t, in c.execute(f"select t from damage_done where run_id=? and guid in({q}) and target in(select id from unit where entry=241812) and t<? order by t",(run,st+620000))]
            de=[(round((t-st)/1000,1),m[g]) for t,g in c.execute(f"select t,guid from damage_taken where run_id=? and guid in({q}) and killed=1 and t<? order by t",(run,st+620000))]
            b=(bd[0]-st)/1000 if bd else None; e=(hits[-1]-st)/1000 if hits else None
            o.append((list(m.values())[0][-2:],b,e,de,[x for x in de if b and b<=x[0]<=e+3]))
    return o
i=sys.argv.index('--'); A,B=read(sys.argv[1:i]),read(sys.argv[i+1:])
def perm(a,b):
    d=abs(S.median(a)-S.median(b)); z=a+b; random.seed(1); n=0
    for _ in range(20000): random.shuffle(z); n+=abs(S.median(z[:len(a)])-S.median(z[len(a):]))>=d-1e-9
    return n/20000
def fisher(a,b,c,d):
    n=a+b+c+d; p=lambda x:comb(a+b,x)*comb(c+d,a+c-x)/comb(n,a+c); return sum(p(x) for x in range(max(0,a+c-c-d),min(a+b,a+c)+1) if p(x)<=p(a)*1.0000001)
for x in B: print(x[0],'begin',x[1],'last hit on him',x[2],'deaths',x[3],'in his fight',x[4])
for n,f in(('begin',lambda x:x[1]),('kill',lambda x:x[2]),('fight',lambda x:x[2]-x[1])):
    a,b=[f(x) for x in A if x[1]],[f(x) for x in B if x[1]]; print(n,'control',round(S.median(a),1),'now',round(S.median(b),1),'p',perm(a,b))
da,db=sum(bool(x[4]) for x in A),sum(bool(x[4]) for x in B); print('keys with a death in his fight: control',da,'of',len(A),'now',db,'of',len(B),'p',round(fisher(da,len(A)-da,db,len(B)-db),2))
