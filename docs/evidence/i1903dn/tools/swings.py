# Killed Effigies beside a living Spirit: how many damage dealers' auto attacks land on each, and its life from first to last hit.
import sqlite3,sys,statistics as st
from collections import defaultdict
hi=int(sys.argv[1])*1000
for db in sys.argv[2:]:
    q=sqlite3.connect(f"file:{db}?mode=ro",uri=True); Q=lambda s,*a:q.execute(s,a).fetchall(); V=[]
    for kr,inst,s0 in Q("select id,instance_id,started_ms from keystone_run"):
        R=dict(Q("select guid,role from keystone_member where keystone_run=?",kr)); m=','.join(map(str,R)); d=','.join(str(g) for g in R if R[g]=='dps')
        for x, in Q("select id from unit where entry=245567"):
            a,b,s=Q(f"select min(t),max(t),sum(amount) from damage_done where target=? and guid in ({m}) and t between ? and ?",x,s0,s0+hi)[0]
            if not a or s<3e6: continue
            if not Q("select 1 from creature_sample c join unit u on u.id=c.unit where u.entry=245855 and c.instance_id=? and c.hp>0 and c.t>? limit 1",inst,b): continue
            V.append((Q(f"select count(distinct guid) from damage_white where target=? and guid in ({d})",x)[0][0],(b-a)/1000))
    D=defaultdict(list)
    for n,l in V: D[n].append(l)
    print(db.split('/')[-1],"n",len(V),"median life",round(st.median(l for _,l in V),1),"longest",round(max(l for _,l in V),1),{n:(len(l),round(st.median(l),1)) for n,l in sorted(D.items())})
