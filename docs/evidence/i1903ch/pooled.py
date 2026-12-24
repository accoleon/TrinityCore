"""pooled.py: snow14 against the three snow waves together (24 keys): means and chance (200000 random splits)."""
import random,sqlite3,json,statistics as st,sys
from measure import load,J
W=sys.argv[1:]
A=load("snow14"); B=[d for w in W for d in load(w)]
def extra(p):
    c=sqlite3.connect(f"file:{p if '/' in p else J+p+'.sqlite'}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; o=[]
    for kid,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall():
        f=0
        for g, in c.execute("select guid from keystone_member where keystone_run=?",(kid,)).fetchall():
            for p_, in c.execute("select payload from event_row where guid=? and t between ? and ? and run_id=? and subsystem='Group' and feature='run' and type='keystone_forces'",(g,s,s+300000,run)):
                d=json.loads(p_); f=max([f]+[v for k,v in d.items() if k in("forces","have","total","now") and isinstance(v,(int,float))])
        o.append(dict(forces=f,died=c.execute("select count(*) from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ?",(run,i,s,s+300000)).fetchone()[0]))
    return o
for d,e in zip(A,extra("snow14")): d.update(e)
for d,e in zip(B,[e for w in W for e in extra(w)]): d.update(e)
R=random.Random(1)
def chance(a,b):
    al=a+b; o=abs(st.mean(a)-st.mean(b)); h=0; N=20000
    for _ in range(N):
        R.shuffle(al); h+=abs(st.mean(al[:len(a)])-st.mean(al[len(a):]))>=o-1e-9
    return h/N
for k in("ydmed","far35","stand","pack","dmg60","dead80","dead","deaths","left","hits","forces","died"):
    a=[d[k] for d in A if d[k] is not None]; b=[d[k] for d in B if d[k] is not None]; print(f"{k:8s} snow14 {st.mean(a):8.2f}  waves {st.mean(b):8.2f}  chance {chance(a,b):.3f}   n {len(a)}/{len(b)}")
for x in range(8): print(f"+{x*10:2d}..{x*10+10} s damage {st.mean(d['dmg'][x] for d in A):.2f} -> {st.mean(d['dmg'][x] for d in B):.2f} M/s ({chance([d['dmg'][x] for d in A],[d['dmg'][x] for d in B]):.2f}) alive {st.mean(d['alive'][x] for d in A):.1f} -> {st.mean(d['alive'][x] for d in B):.1f}")
