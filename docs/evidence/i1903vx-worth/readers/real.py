#!/usr/bin/env python3
"""real.py FILE.sqlite...: deaths inside a key's 1920 s, a killing blow after which the member's health is above 0 within 1 s (Purgatory) not counted; keys without one, their split at second 240, and Fisher's two-sided p
of the first file's keys without a death against each other file's."""
import sqlite3,sys
from math import comb
def p(a,n,b,m):
    N=n+m;K=a+b;f=lambda x:comb(K,x)*comb(N-K,n-x)/comb(N,n); return sum(f(x) for x in range(max(0,K-m),min(K,n)+1) if f(x)<=f(a)*1.0000001)
R=[]
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); per=[]; saved=0
    for q,i,z,e in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run').fetchall():
        v=[]
        for t,g in c.execute('select t,guid from damage_taken where killed=1 and instance_id=? and t between ? and ? order by t',(i,z,min(e or 1e15,z+1920000))).fetchall():
            h=[x for x, in c.execute('select hp from member_sample where guid=? and t between ? and ?',(g,t+100,t+1100))]
            if h and min(h)>0: saved+=1
            else: v.append((t-z)/1000)
        per.append(v)
    free=[sum(not v for v in per),sum(not [x for x in v if x<=240] for v in per),sum(not [x for x in v if x>240] for v in per)]; R.append((len(per),free))
    print(f"{f:11} keys {len(per)} deaths {sum(map(len,per))} (Purgatory {saved}) | keys without a death {free[0]}, to 240 s {free[1]}, after {free[2]}"+('' if len(R)==1 else ' | p '+', '.join('%.3f'%p(R[0][1][w],R[0][0],free[w],len(per)) for w in range(3))))
