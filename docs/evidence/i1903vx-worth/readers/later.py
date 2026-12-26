#!/usr/bin/env python3
"""later.py FILE.sqlite...: deaths, keys with a death and falls below 25 % (members but the tank) before and after second 240 of the key, the first two gathers' end."""
import sqlite3,sys
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); D=[0,0]; K=[0,0]; F=[0,0]; n=0
    for q,i,z,e in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run').fetchall():
        n+=1; e=e or c.execute('select max(t) from damage_done where instance_id=?',(i,)).fetchone()[0]; d=[t-z for t, in c.execute('select t from damage_taken where killed=1 and instance_id=? and t>?',(i,z))]
        for w in(0,1): x=sum((t>240000)==bool(w) for t in d); D[w]+=x; K[w]+=x>0
        for g, in c.execute("select guid from keystone_member where keystone_run=? and role<>'tank'",(q,)).fetchall():
            last=-1e9;p0=100
            for t,h,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',(g,z,e)):
                p=100*h/m
                if p0>=25>p and t-last>10000: F[t-z>240000]+=1; last=t
                p0=p
    print(f"{f:12} keys {n} | to 240 s: deaths {D[0]}, keys with one {K[0]}, falls {F[0]} | after: deaths {D[1]}, keys with one {K[1]}, falls {F[1]}")
