#!/usr/bin/env python3
"""sets.py NAME=FILE.sqlite...: per set keys timed in 1920 s, deaths (a killing blow outlived by Purgatory not counted), wipes (all five dead at once), median time, falls below 25 % of members
but the tank, the heal to full's uses and refusals. Only keys of a party with a Holy Paladin; the time holds 15 s a death, as the server counts it. p of the first set against each other: Fisher two-sided for keys, permutation over keys for rates."""
import sqlite3,sys,random,statistics as S,collections as C
from math import comb
def fisher(a,n,b,m):
    N=n+m;K=a+b;f=lambda x:comb(K,x)*comb(N-K,n-x)/comb(N,n); return min(1,sum(f(x) for x in range(max(0,K-m),min(K,n)+1) if f(x)<=f(a)*1.0000001))
def perm(a,b,n=20000):
    r=random.Random(1); d=abs(S.mean(a)-S.mean(b)); v=a+b; k=0
    for _ in range(n): r.shuffle(v); k+=abs(S.mean(v[:len(a)])-S.mean(v[len(a):]))>=d-1e-12
    return (k+1)/(n+1)
R=[]
for arg in sys.argv[1:]:
    name,f=arg.split('=',1); c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); keys=[]; why=C.Counter(); rows=[]
    for q,i,z,e in c.execute('select id,instance_id,started_ms,ended_ms from keystone_run order by instance_id').fetchall():
        end=e or c.execute('select max(t) from damage_done where instance_id=?',(i,)).fetchone()[0] or z; end=min(end,z+1920000)
        M=dict(c.execute('select guid,role from keystone_member where keystone_run=?',(q,))); names=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(q,)))
        if not c.execute("select 1 from keystone_member where keystone_run=? and role='healer' and spec=65",(q,)).fetchone(): continue
        dead=[]
        for t,g,s in c.execute('select t,guid,spell from damage_taken where killed=1 and instance_id=? and t between ? and ? order by t',(i,z,end)).fetchall():
            h=[x for x, in c.execute('select hp from member_sample where guid=? and t between ? and ?',(g,t+100,t+1100))]
            if not(h and min(h)>0): dead.append(((t-z)/1000,names.get(g),s))
        wipe=sum(1 for a in range(len(dead)) if len({x[1] for x in dead[a:a+5]})==5 and dead[a+4][0]-dead[a][0]<60) if len(dead)>4 else 0
        falls=0; low=0
        for g,r in M.items():
            last=-1e9; p0=100; since=None
            for t,h,m in c.execute('select t,hp,max_hp from member_sample where guid=? and t between ? and ? and max_hp>0 order by t',(g,z,end)):
                p=100*h/m
                if r!='tank' and p0>=25>p and t-last>10000: falls+=1; last=t
                if 0<p<25: since=since or t
                else:
                    if since and t-since>=1000: low+=1
                    since=None
                p0=p
        g=tuple(M); mark=','.join('?'*len(g))
        uses=c.execute(f'select count(distinct t) from heal_done where spell in(633,471195) and guid in ({mark}) and t between ? and ?',(*g,z,end)).fetchone()[0]
        for p,n in c.execute(f"select json_extract(payload,'$.why'),count(*) from event_row where feature='rotation' and type='full_heal' and json_extract(payload,'$.what')='declined' and guid in ({mark}) and t between ? and ? group by 1",(*g,z,end)): why[p]+=n
        keys.append(dict(i=i,s=(e-z)/1000+15*len(dead) if e else None,dead=dead,wipe=wipe,falls=falls/((end-z)/60000),nf=falls,low=low,uses=uses))
    R.append((name,keys)); k=keys; n=len(k)
    timed=sum(1 for x in k if x['s'] and x['s']<=1920); free=sum(not x['dead'] for x in k); done=[x['s'] for x in k if x['s']]
    print(f"{name}: keys {n} timed {timed} | without a death {free}, deaths {sum(len(x['dead']) for x in k)} | wipes {sum(x['wipe'] for x in k)} | median {S.median(done) if done else 0:.0f} s | falls {sum(x['nf'] for x in k)}, {S.mean(x['falls'] for x in k):.3f} a key minute | below 25 % for 1 s or more {sum(x['low'] for x in k)} | Lay on Hands {sum(x['uses'] for x in k)/n:.2f} a key | refusals {dict(why)}")
    if len(R)>1:
        o=R[0][1]; g=lambda K,w:[w(x) for x in K]
        print(f"   p against {R[0][0]}: timed {fisher(sum(1 for x in o if x['s'] and x['s']<=1920),len(o),timed,n):.3f}, without a death {fisher(sum(not x['dead'] for x in o),len(o),free,n):.3f}, deaths a key {perm(g(o,lambda x:len(x['dead'])),g(k,lambda x:len(x['dead']))):.3f}, falls {perm(g(o,lambda x:x['falls']),g(k,lambda x:x['falls'])):.3f}, time {perm([x['s'] for x in o if x['s']],done):.3f}")
    for x in k:
        for d in x['dead']: print(f"   death: instance {x['i']} second {d[0]:.1f} {d[1]} spell {d[2]}")
