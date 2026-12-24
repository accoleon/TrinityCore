"""gathers.py SET...: every gather a key begins in the first 300 s of its clock: begin, first contact, stand, 80 % and all of its creatures dead (seconds of the clock), median yards of the members to the tank from begin to stand, deaths until 300 s, forces' stand-in: creatures dead by 300 s."""
import sqlite3,sys,json,math,collections,statistics as st
from measure import J,chance
def load(S):
    c=sqlite3.connect(f"file:{S if '/' in S else J+S+'.sqlite'}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; out=[]
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:r for g,r in c.execute("select guid,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g]][0]; ids=",".join(map(str,mem))
        ev=[((t-s)/1000,json.loads(p)) for t,p in c.execute("select t,payload from event_row where guid=? and t between ? and ? and subsystem='Group' and feature='pull' and type='chain'",(tk,s-1000,s+300000))]
        cc=[((b-s)/1000,(e-s)/1000 if e else 999,by) for b,e,by in c.execute("select begin_ms,end_ms,end_by from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ?",(run,i,s,s+300000))]
        P=collections.defaultdict(dict)
        for t,g,x,y,hp in c.execute("select t,guid,x/100.0,y/100.0,hp from member_sample where run_id=? and instance_id=? and t between ? and ?",(run,i,s,s+300000)): P[(t-s)//1000][g]=(x,y,hp)
        G=[]; B=[t for t,p in ev if p.get("result")=="begin"]+[300]
        for b,nx in zip(B,B[1:]):
            sd=[t for t,p in ev if p.get("result")=="stand" and b<t<nx]
            if not sd: continue
            C=[x for x in cc if b-3<=x[0]<=sd[0]+8]
            if len(C)<5: continue
            y=[math.dist(P[q][g][:2],P[q][tk][:2]) for q in range(int(b),int(sd[0])) for g in mem if g!=tk and g in P[q] and tk in P[q] and P[q][g][2]>0]
            G.append((b,min(x[0] for x in C),sd[0],sorted(x[1] for x in C)[max(0,int(len(C)*.8)-1)],max(x[1] for x in C),len(C),st.median(y) if y else 0))
        dd=sum(1 for g in mem for a,b in zip(sorted(P),sorted(P)[1:]) if g in P[a] and g in P[b] and P[a][g][2]>0 and P[b][g][2]<=0)
        dmg=c.execute(f"select sum(amount) from damage_done where run_id=? and guid in({ids}) and t between ? and ?",(run,s,s+300000)).fetchone()[0]/3e8
        out.append((G,dd,sum(1 for x in cc if x[1]<=300 and x[2] not in("evade","reset")),dmg))
    return out
R={S:load(S) for S in sys.argv[1:]}
for S,k in R.items():
    print("==",S)
    for n,(G,dd,kills,dmg) in enumerate(k,1): print(n,f"deaths {dd} dead by 300 s {kills} party {dmg:.2f} M/s |"," | ".join(f"begin {g[0]:.0f} contact {g[1]:.0f} stand {g[2]:.0f} dead80 {g[3]:.0f} dead {g[4]:.0f} pack {g[5]} yd {g[6]:.0f}" for g in G[:4]))
a,*o=R
for b in o:
    print("--",b,"against",a)
    for name,f in [("deaths",lambda k:k[1]),("dead by 300 s",lambda k:k[2]),("party M/s",lambda k:k[3])]+[(f"gather {i+1} {n}",(lambda i,j:lambda k:k[0][i][j] if len(k[0])>i else None)(i,j)) for i in(0,1,2) for n,j in(("contact",1),("stand",2),("dead80",3),("dead",4),("pack",5),("yards",6))]:
        A=[f(k) for k in R[a]]; B=[f(k) for k in R[b]]; m=lambda v:st.mean([x for x in v if x is not None] or [0]); print(f"{name:18s} {m(A):7.1f} {m(B):7.1f} {chance(A,B):.3f}")
